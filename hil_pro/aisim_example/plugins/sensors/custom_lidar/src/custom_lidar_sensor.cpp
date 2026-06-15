/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/sensors/custom_lidar/custom_lidar_sensor.h>

#include <aimotive/simulator/resources/lidar/config/raytracer_config_creators.h>
#include <aimotive/simulator/resources/lidar/raytracer/flash_lidar_raytracer.h>
#include <aimotive/simulator/resources/lidar/raytracer/lidar_raytracer.h>
#include <aimotive/simulator/scheduler/scheduler.h>
#include <aimotive/simulator/sensor_api/i_actor.h>
#include <aimotive/simulator/sensor_api/i_high_level_vehicle_control.h>
#include <aimotive/simulator/sensor_api/i_sensor_api.h>
#include <aimotive/simulator/simulation/step_context.h>
#include <aimotive/simulator/utils/segmentation_settings/segmentation_manager.h>

#include "aimotive/simengine/asset/i_mesh_asset.h"
#include <aimotive/simengine/common/mesh_data.h>
#include <aimotive/simengine/core/asset_manager.h>
#include <aimotive/simengine/core/engine.h>
#include <aimotive/simengine/core/mesh_properties.h>
#include <aimotive/simengine/file_system/file_system.h>
#include <aimotive/simengine/render/immediate_primitives.h>
#include <aimotive/simulator/sensors/lidar/interface/lidar_sensor_messages.h>
#include <aimotive/simulator/sensor_api/sensor_api.h>
#include <aimotive/simulator/sensor_api/i_actor.h>
#include <aimotive/simulator/utils/simutils/gps_calculator.h>

#include <aimotive/vehicle_dynamics/high_level_control.h>

#include <aimotive/simulator/utils/simutils/multi_value.h>

namespace example::sensors::custom_lidar {

namespace {
const std::string g_raytracer_layer = "raytracer";
}

using namespace aim::sim;
using namespace aim::sim::sensors;

CustomLidarSensor::CustomLidarSensor(std::string name, simulation::ISimulation* simulation, ego_vehicle::IEgoVehicle* ego_vehicle)
    : common::AsyncInitSensor<lidar::interface::InitRequest, lidar::interface::GetConfigRequest, lidar::interface::LidarMessage>(
        std::move(name),
        simulation,
        ego_vehicle,
        true)
    , m_sensor_api(std::make_unique<SensorAPI>(*simulation, *ego_vehicle))
{
    SIM_INFO("Custom lidar sensor '{}' on vehicle: '{}' created", m_name, m_sensor_api->GetEgoActor().GetName());
    EnableSubscriptions();

    m_serializer->StartListening(m_simulation->GetMainInterface());
}

CustomLidarSensor::~CustomLidarSensor()
{
    SIM_DEBUG("Destructing sensor: {} on vehicle: {}", m_name, m_sensor_api->GetEgoActor().GetName());
    m_serializer.reset();
    m_subscription_handler.reset();
}

void CustomLidarSensor::CheckConfigAndCreateLocals([[maybe_unused]] const lidar::interface::InitRequest& req, lidar::interface::InitResponse& resp)
{
    try
    {
        nlohmann::json dump(m_config);

        if (dump.contains("scanning_pattern_content"))
        {
            dump.erase("scanning_pattern_content");
        }
        if (dump.contains("vertical_scanning_pattern_content"))
        {
            dump.erase("vertical_scanning_pattern_content");
        }

        SIM_INFO("Initializing Lidar sensor: {}, with config: {}", m_name, dump.dump());

        m_outage_data = m_config.outage_data;
        if (m_config.update_intervals.size() != 1)
        {
            throw AimSimException("Update intervals must have exactly 1 value");
        }
        if (m_config.update_intervals[0].count() % m_simulation->GetConfig().world.update_interval.count() != 0)
        {
            throw AimSimException("Update interval must be the multiple of world's update interval");
        }
        if (m_config.offset != time::Duration(0))
        {
            throw AimSimException("Lidar sensor doesn't support offset");
        }

        CreateRaytracer();
    } catch (const AimSimException& ex)
    {
        resp.m_error_message = ex.what();
    }
}

void CustomLidarSensor::Start()
{
    try
    {
        m_raytracer->Init();
    } catch (const AimSimException& e)
    {
        SIM_SYSTEM_ERROR(e.what());
        m_sensor_api->StopSimulation("Internal lidar raytrace error");
    } catch (const std::exception& e)
    {
        SIM_SYSTEM_ERROR(e.what());
        m_sensor_api->StopSimulation("Internal lidar raytrace error");
    }
}


void CustomLidarSensor::Capture(simulation::StepContext& ctx, SensorContext& s_ctx)
{
    if (ctx.m_simulation_time.count() % m_raytracer->GetBaseConfig().m_update_interval.count() != 0)
    {
        EraseMyContext();
        return;
    }

    if (IsOnOutage())
    {
        EraseMyContext();
        return;
    }

    try
    {
        HandleVisualizationEnabledChanged();
        raytracers::lidar::LidarSimulationParameters params;
        params.m_simulation_time = ctx.m_simulation_time;
        params.m_ego_pom = static_cast<glm::mat4x4>(m_sensor_api->GetEgoGlobalReferencePom());
        if (auto* high_level_vehicle = m_ego_vehicle->GetEgoActor()->GetHighLevelVehicle())
        {
            params.m_ego_linear_velocity = high_level_vehicle->GetLinearVelocityGlobal();
            params.m_ego_angular_velocity = high_level_vehicle->GetAngularVelocityGlobal();
        }
        m_raytracer->StepSimulation(params);
        auto& resources = m_raytracer->GetResources();
        auto raytracer = static_cast<Raytracer*>(m_raytracer.get());
        m_sensor_api->GetRaytraceServiceInterface().DispatchRaytracer(resources, *raytracer);
        m_detected_object_map = std::make_unique<common::DetectedObjectMap>(*m_sensor_api, ctx.m_system_simulation_start_time, params.m_ego_pom);
    } catch (const AimSimException& e)
    {
        SIM_USER_ERROR(e.what());
        m_sensor_api->StopSimulation("Internal lidar raytrace error");
    } catch (const std::exception& e)
    {
        SIM_SYSTEM_ERROR(e.what());
        m_sensor_api->StopSimulation("Internal lidar raytrace error");
    }

    if (m_raytracer->IsDataReady())
    {
        auto result = m_raytracer->Capture();

        size_t result_size = 0;
        for (const auto& [scanning_start_simulation_time, laser_array, laser_return_array, lidar_custom_result] : result)
        {
            result_size += laser_return_array.size();
            (void)scanning_start_simulation_time;
            (void)laser_array;
            (void)lidar_custom_result;
        }

        const auto max_rt_depth = m_raytracer->GetBaseConfig().m_max_rt_depth;
        AIMSIM_ASSERT(max_rt_depth == 1 || max_rt_depth == 2);

        auto& msg = s_ctx.m_msg;
        msg.m_vehicle_name = m_sensor_api->GetEgoActor().GetName();
        msg.m_name = m_name;
        msg.m_timestamp = ctx.m_simulation_time;
        msg.m_utc_timestamp = ctx.m_system_simulation_start_time + ctx.m_simulation_time;
        msg.m_gps_timestamp = GPSCalculator::GetGpsTimeStamp(msg.m_utc_timestamp);
        msg.m_sequence_number = msg.m_timestamp.count() / m_config.update_intervals[0].count();
        msg.m_has_secondary_returns = max_rt_depth == 2;
        msg.m_measurements.reserve(result_size);

        for (const auto& [scanning_start_simulation_time, laser_array, laser_return_array, lidar_custom_result] : result)
        {
            AIMSIM_ASSERT(!m_raytracer->HasValidCustomDataResult() || (lidar_custom_result.size() / sizeof(CustomData)) == laser_return_array.size());
            const CustomData* custom_result = reinterpret_cast<const CustomData*>(lidar_custom_result.data());

            for (size_t l = 0; l < laser_return_array.size(); l += max_rt_depth)
            {
                const auto& laser_firing = laser_return_array[l];
                const auto& laser = laser_array.get()[laser_firing.m_laser_id];
                lidar::interface::LidarLaserFiring firing;

                auto time_offset = scanning_start_simulation_time + time::SecToDurationInMicrosec(laser.m_time_offset);

                uint8_t rejected_count = 0;
                auto laser_return = &firing.m_first_return;
                if (!m_reject_zero_distance_points || laser_firing.m_distance > 0.0f)
                {
                    laser_return->m_distance = laser_firing.m_distance;
                    laser_return->m_object_id = laser_firing.m_object_id;
                    laser_return->m_instance_id = laser_firing.m_instance_id;
                    laser_return->m_segmentation_id = laser_firing.m_segmentation_data;
                    laser_return->m_intensity = laser_firing.m_intensity;
                    laser_return->m_radial_speed = laser_firing.m_radial_speed;
                    if (std::find(m_segmentation_ids.begin(), m_segmentation_ids.end(), laser_firing.m_segmentation_data) != m_segmentation_ids.end())
                    {
                        auto instance_id = (!m_detailed_instanced_meshes || laser_firing.m_instance_id == std::numeric_limits<uint32_t>::max())
                                               ? std::nullopt
                                               : std::optional<uint32_t>(laser_firing.m_instance_id);
                        m_detected_object_map->AddObject(laser_firing.m_object_id, laser_firing.m_segmentation_data, time_offset, instance_id);
                    }
                    if (!lidar_custom_result.empty())
                    {
                        const CustomData& custom_laser_data = custom_result[l];
                        if (custom_laser_data.intensity >= 0.0f)
                        {
                            laser_return->m_intensity = custom_laser_data.intensity;
                        }
                        if (custom_laser_data.custom_segmentation_id < 255)
                        {
                            laser_return->m_segmentation_id = uint8_t(custom_laser_data.custom_segmentation_id);
                        }
                    }
                    if (max_rt_depth == 2)
                    {
                        firing.m_second_return.emplace();
                        laser_return = &(*firing.m_second_return);
                    }
                }
                else
                {
                    rejected_count++;
                }

                if (max_rt_depth == 2)
                {
                    const auto& secondary_laser_firing = laser_return_array[l + 1];
                    if (!m_reject_zero_distance_points || (secondary_laser_firing.m_distance > 0.0f))
                    {
                        laser_return->m_distance = secondary_laser_firing.m_distance;
                        laser_return->m_object_id = secondary_laser_firing.m_object_id;
                        laser_return->m_instance_id = secondary_laser_firing.m_instance_id;
                        laser_return->m_segmentation_id = secondary_laser_firing.m_segmentation_data;
                        laser_return->m_intensity = secondary_laser_firing.m_intensity;
                        laser_return->m_radial_speed = secondary_laser_firing.m_radial_speed;
                        if (std::find(m_segmentation_ids.begin(), m_segmentation_ids.end(), secondary_laser_firing.m_segmentation_data)
                            != m_segmentation_ids.end())
                        {
                            auto instance_id = (!m_detailed_instanced_meshes || laser_firing.m_instance_id == std::numeric_limits<uint32_t>::max())
                                                   ? std::nullopt
                                                   : std::optional<uint32_t>(laser_firing.m_instance_id);
                            m_detected_object_map->AddObject(
                                secondary_laser_firing.m_object_id, secondary_laser_firing.m_segmentation_data, time_offset, instance_id);
                        }
                        if (!lidar_custom_result.empty())
                        {
                            const CustomData& custom_laser_data = custom_result[l + 1];
                            if (custom_laser_data.intensity >= 0.0f)
                            {
                                laser_return->m_intensity = custom_laser_data.intensity;
                            }
                            if (custom_laser_data.custom_segmentation_id < 255)
                            {
                                laser_return->m_segmentation_id = uint8_t(custom_laser_data.custom_segmentation_id);
                            }
                        }
                    }
                    else
                    {
                        firing.m_second_return.reset();
                        rejected_count++;
                    }
                }

                if (rejected_count != 2)
                {
                    AIMSIM_ASSERT(rejected_count < 2);
                    msg.m_measurements.emplace_back(std::move(firing));
                }
            }
        }
        msg.m_detected_objects = std::move(m_detected_object_map->GetObjects());
    }
}

void CustomLidarSensor::CreateRaytracer()
{
    auto resp = m_scheduler->GetMyContext<lidar::interface::InitResponse>();
    if (m_sensor_api->GetRaytraceBackend() != simulation::interface::GraphicsBackend::VULKAN)
    {
        const std::string raytrace_backend = "null";
        SIM_WARNING("Bad Raytrace engine backend");
        throw AimSimException(
            "Custom Lidar sensor requires VULKAN raytrace engine backend to function correctly, but currently it is set to " + raytrace_backend
            + ". Please update the configurations accordingly.");
    }

    /*
        The next few lines define the data coming from the geometry
        The variables are added using the CustomStructDescriptor::AddMember() function.
        After listing the data members, their accumulated size (in bytes) should be set using CustomStructDescriptor::SetSizeInBytes()
        The texture does not have to be specified here.
    */
    auto descriptor = std::make_optional<raytracers::lidar::custom_data::CustomDataDescriptor>();
    {
        raytracers::lidar::custom_data::CustomStructDescriptor input_desc("CustomGeometryData");
        input_desc.AddMember("uint custom_segmentation_id");
        input_desc.SetSizeInBytes(4);
        descriptor->AddInputGeometryDataStructDefinition(std::move(input_desc));
    }

    /*
        The next few lines define the data the lidar laser stores, the setup is similiar to the previous step.
        If a texture is used, a variable storing the result of the texture sampling has to be defined here.
    */
    {
        raytracers::lidar::custom_data::CustomStructDescriptor result_desc("CustomLidarResult");
        result_desc.AddMember("uint custom_segmentation_id");
        result_desc.AddMember("float intensity");
        result_desc.SetSizeInBytes(8);
        descriptor->AddResultStructDefinition(std::move(result_desc));
    }

    /*
        The next few lines define the initial values of the data the lidar laser stores.
        When a laser hits a mesh without a defined custom data, it will contain these default values.
    */
    descriptor->AddInitResult("custom_segmentation_id", "255u");  //initialize to "Don't care" segmentation id
    descriptor->AddInitResult("intensity", "-1.0f");              //initialize to invalid intensity

    /*
        The next few lines connect the data coming from the geometry to the data the lidar laser stores.
    */
    descriptor->ConnectTextureDataToResult("intensity", "r");
    descriptor->ConnectInputDataToResult("custom_segmentation_id", "custom_segmentation_id");

    /*
        The custom data setup function provided here, will parse the attributes of a loaded mesh, and copy it into the mesh's geometry data.
    */
    descriptor->SetCustomDataSetupFunction(
        [&](const IMeshAsset& mesh)
        {
            raytracers::lidar::custom_data::CustomGeometryDataElement cgd_element;
            auto attributes = mesh.GetDefaultMeshProperties().m_attributes.get_as<std::vector<MultiValueObject>>("custom_attributes");
            if (attributes)
            {
                auto& asset_manager = m_simulation->GetEngine()->GetAssetManager();
                for (const auto& attribute : *attributes)
                {
                    auto type = attribute.get_as<std::string>("type");
                    if (type && *type == "CustomParameters")
                    {
                        auto values = attribute.get_as<MultiValueObject>("values");
                        if (values)
                        {
                            auto my_value = values->get_as<uint32_t>("CustomSegmentationId");
                            auto my_texture_uri = values->get_as<std::string>("CustomIntensityMap");
                            if (my_value)
                            {
                                cgd_element.m_custom_input_data.resize(sizeof(*my_value));
                                std::memcpy(cgd_element.m_custom_input_data.data(), &(*my_value), sizeof(*my_value));
                            }
                            if (my_texture_uri)
                            {
                                try
                                {
                                    auto mvo = io::JsonFileToMultiValueObject(*my_texture_uri);
                                    cgd_element.m_texture_asset = asset_manager->FindTextureAsset(*my_texture_uri).Get();
                                    if (cgd_element.m_texture_asset == nullptr)
                                    {
                                        auto texture = asset_manager->ImportTexture(*my_texture_uri, mvo);
                                        cgd_element.m_texture_asset = asset_manager->AddTextureAsset(std::move(texture)).Get();
                                    }
                                } catch (const AimSimException& e)
                                {
                                    SIM_USER_ERROR("Error occured: {}", e.what());
                                    m_sensor_api->StopSimulation("Invalid custom data");
                                }
                            }
                        }
                        break;
                    }
                }
            }

            return cgd_element;
        });
    if (std::holds_alternative<resources::lidar::config::interface::LidarConfig>(m_config.lidar_config))
    {
        auto& config = std::get<resources::lidar::config::interface::LidarConfig>(m_config.lidar_config);
        m_visualization_config = config.visualization;
        glm::vec3 rotation = { m_config.mounting.rotation.yaw, m_config.mounting.rotation.pitch, m_config.mounting.rotation.roll };
        rotation = glm::radians(rotation);
        SIM_INFO(
            "Custom Lidar sensor '{}-{}' initialized with timing: {} and with offset: {},{},{}", m_sensor_api->GetEgoActor().GetName(), m_name,
            m_config.update_intervals, m_config.mounting.position.x, m_config.mounting.position.y, m_config.mounting.position.z);

        auto rt_config = resources::lidar::config::CreateLidarRaytracerConfig(m_name, config, m_config.update_intervals[0], m_config.mounting);
        auto raytracer = std::make_unique<raytracers::lidar::LidarRaytracer>(
            *m_sensor_api, std::move(rt_config), m_name + "_raytracer", m_sensor_api->GetEgoActor(), std::move(descriptor));
        m_segmentation_ids = m_sensor_api->GetSegmentationManager().TranslateLabelsToIds(config.semantic_classes_to_dynobj_capture);
        m_raytracer = std::move(raytracer);
    }
    else if (std::holds_alternative<resources::lidar::config::interface::FlashLidarConfig>(m_config.lidar_config))
    {
        auto& config = std::get<resources::lidar::config::interface::FlashLidarConfig>(m_config.lidar_config);
        m_visualization_config = config.visualization;
        glm::vec3 rotation = { m_config.mounting.rotation.yaw, m_config.mounting.rotation.pitch, m_config.mounting.rotation.roll };
        rotation = glm::radians(rotation);
        SIM_INFO(
            "Custom Flash Lidar sensor '{}-{}' initialized with timing: {} and with offset: {},{},{}", m_sensor_api->GetEgoActor().GetName(), m_name,
            m_config.update_intervals, m_config.mounting.position.x, m_config.mounting.position.y, m_config.mounting.position.z);

        auto rt_config = resources::lidar::config::CreateFlashLidarRaytracerConfig(m_name, config, m_config.update_intervals[0], m_config.mounting);
        auto raytracer =
            std::make_unique<raytracers::lidar::FlashLidarRaytracer>(*m_sensor_api, std::move(rt_config), m_name + "_raytracer", std::move(descriptor));
        m_segmentation_ids = m_sensor_api->GetSegmentationManager().TranslateLabelsToIds(config.semantic_classes_to_dynobj_capture);
        m_raytracer = std::move(raytracer);
    }
    else
    {
        SIM_USER_ERROR("Invalid config type arrived in sensors init message: {}", m_name)
        throw AimSimException("Invalid Init message");
    }

    bool enable_visualization = m_visualization_config.has_value() ? m_visualization_config->enabled : false;
    m_raytracer->SetVisualizationEnabled(enable_visualization);
}

bool CustomLidarSensor::IsOnOutage() const
{
    if (!m_outage_data)
    {
        return false;
    }

    const EngineTime& engine_time = m_sensor_api->GetEngineTime();
    time::Duration frame_start_time = engine_time.GetFrameStartTime();
    return (frame_start_time >= m_outage_data->outage_start) && (frame_start_time <= m_outage_data->outage_end);
}

void CustomLidarSensor::HandleVisualizationEnabledChanged()
{
    auto active = m_visualizer_leaves[g_raytracer_layer]->m_active;
    if (m_raytracer->GetVisualizationEnabled() == active)
    {
        return;
    }
    SIM_INFO("Lidar sensor ({}) got VisulaizationRequest! enabled: {}", m_name, active);
    if (m_visualization_config.has_value())
    {
        m_visualization_config->enabled = active;
    }
    else
    {
        resources::lidar::config::interface::LidarVisualizationConfig config;
        config.enabled = active;
        config.color = api::float3(255.0, 0.0, 0.0);
        m_visualization_config = config;
    }
    m_raytracer->SetVisualizationEnabled(active);
}

void CustomLidarSensor::Visualize(const std::string& layer, std::shared_ptr<ImmediatePrimitives>& ip) const
{
    if (layer != g_raytracer_layer)
    {
        return;
    }
    ip = std::make_shared<ImmediatePrimitives>(ImmediatePrimitivesType::GBuffer_3D);
    ip->AddGpuPointSpritesInWorld(
        m_raytracer->GetVisualizationPositionBuffer(), m_raytracer->GetVisualizationColorBuffer(), m_visualization_config->point_size);
}

void CustomLidarSensor::RegisterOnDebugVisualizer()
{
    auto path_vector = m_sensor_api->GetEgoVisualizePath();
    std::deque<std::string> path{ path_vector.begin(), path_vector.end() };
    RegisterVisualizerLayer(m_name, path);
    path.push_back(m_name);
    RegisterVisualizerLeaf(g_raytracer_layer, path, m_visualization_config.has_value() && m_visualization_config->enabled);
}

}  // namespace aim::sim::sensors::custom_lidar
