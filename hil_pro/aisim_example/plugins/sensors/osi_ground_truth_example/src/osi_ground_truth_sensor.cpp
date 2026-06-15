/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/sensors/osi_ground_truth_example/osi_ground_truth_sensor.h>

#include <aimotive/simengine/common/geometry_tools.h>
#include <aimotive/simengine/core/actor.h>

#include <aimotive/simulator/logger/logger.h>
#include <aimotive/simulator/sensor_api/sensor_api.h>
#include <aimotive/simulator/sensor_api/i_high_level_vehicle_control.h>
#include <aimotive/simulator/sensors/common/lane_base.h>
#include <aimotive/simulator/utils/formatters/formatters.h>

#include <aimotive/trafficlib/base/i_driver.h>
#include <aimotive/trafficlib/base/i_traffic_spline.h>
#include <aimotive/trafficlib/base/i_vehicle.h>

namespace example::sensors::osi_ground_truth {


OSIGroundTruthSensor::OSIGroundTruthSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
    : aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::SensorCapture>(
        std::move(name),
        simulation,
        ego_vehicle)
    , m_sensor_api(std::make_unique<aim::sim::SensorAPI>(*simulation, *ego_vehicle))
{
    SIM_INFO("OSI GT sensor '{}' on vehicle: '{}' created", m_name, m_sensor_api->GetEgoName());
    EnableSubscriptions();

    m_serializer->StartListening(m_sensor_api->GetMainInterface());
}

OSIGroundTruthSensor::~OSIGroundTruthSensor()
{
    SIM_DEBUG("Destructing sensor: {} on vehicle: {}", m_name, m_sensor_api->GetEgoName());
    m_serializer.reset();
    m_subscription_handler.reset();
}

void OSIGroundTruthSensor::Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx)
{
    auto& msg = s_ctx.m_msg;

    osi3::GroundTruth
        osi_gt;  // moving object --> vehicle - https://opensimulationinterface.github.io/open-simulation-interface/structosi3_1_1MovingObject.html

    msg.m_vehicle_name = m_sensor_api->GetEgoName();
    msg.m_name = m_name;
    msg.m_timestamp = ctx.m_simulation_time;
    msg.m_sequence_number = s_ctx.m_sequence_number;

    auto exos = m_sensor_api->GetExoVehicles();
    for (auto exo : exos)
    {
        auto moving_object = osi_gt.add_moving_object();

        moving_object->set_type(osi3::MovingObject_Type::MovingObject_Type_TYPE_VEHICLE);

        auto* vehicle_classification = new osi3::MovingObject_VehicleClassification();
        vehicle_classification->set_type(osi3::MovingObject_VehicleClassification_Type::MovingObject_VehicleClassification_Type_TYPE_SMALL_CAR);
        vehicle_classification->set_role(osi3::MovingObject_VehicleClassification_Role::MovingObject_VehicleClassification_Role_ROLE_CIVIL);
        vehicle_classification->set_has_trailer(false);
        moving_object->set_allocated_vehicle_classification(vehicle_classification);

        auto* base_moving = new osi3::BaseMoving();

        auto& exo_actor = exo->GetActorInterface();

        const auto& v1 = exo_actor.GetHighLevelVehicle()->GetLinearVelocity();
        const auto& v2 = static_cast<glm::dvec3>(m_sensor_api->GetEgoActor().GetLinearVelocity());

        const auto& ego_space_matrix = glm::mat4x4(m_sensor_api->GetEgoGlobalReferencePom());
        const auto inverse_ego_space_matrix = glm::inverse(ego_space_matrix);

        auto rel_v_world = v1 - v2;
        auto rel_v_ego = inverse_ego_space_matrix * glm::vec4(rel_v_world, 0.f);

        auto exo_position = glm::vec4(exo_actor.GetGlobalPosition(), 1.f);
        auto* position = new osi3::Vector3d();
        position->set_x(exo_position.x);
        position->set_y(exo_position.y);
        position->set_z(exo_position.z);
        base_moving->set_allocated_position(position);

        auto* orientation = new osi3::Orientation3d();
        float yaw, pitch, roll = 0.0f;
        aim::sim::geometry_tools::ExtractEulerZYX(exo_actor.GetGlobalPom(), yaw, pitch, roll);

        orientation->set_yaw(yaw);
        orientation->set_pitch(pitch);
        orientation->set_roll(roll);
        base_moving->set_allocated_orientation(orientation);

        auto* velocity = new osi3::Vector3d();
        velocity->set_x(rel_v_ego.x);
        velocity->set_y(rel_v_ego.y);
        velocity->set_z(rel_v_ego.z);
        base_moving->set_allocated_velocity(velocity);

        auto acc_world_space = exo_actor.GetLinearAcceleration();
        auto acceleration_in_ego_space = inverse_ego_space_matrix * glm::vec4(acc_world_space - m_sensor_api->GetEgoActor().GetLinearAcceleration(), 0.0f);

        auto* acceleration = new osi3::Vector3d();
        acceleration->set_x(acceleration_in_ego_space.x);
        acceleration->set_y(acceleration_in_ego_space.y);
        acceleration->set_z(acceleration_in_ego_space.z);
        base_moving->set_allocated_acceleration(acceleration);


        const auto& actor_obb_half_extent = exo_actor.GetOBBWithoutAttachments().GetHalfExtent();
        auto* dimension = new osi3::Dimension3d();
        dimension->set_length(actor_obb_half_extent.x * 2.0f);
        dimension->set_width(actor_obb_half_extent.y * 2.0f);
        dimension->set_height(actor_obb_half_extent.z * 2.0f);
        base_moving->set_allocated_dimension(dimension);

        moving_object->set_allocated_base(base_moving);

        auto* id = new osi3::Identifier;
        id->set_value(exo_actor.GetObjectID());
        moving_object->set_allocated_id(id);

        const auto& connected_lanes = m_sensor_api->GetLaneBase()->UpdateConnectedLanes(ego_space_matrix);

        if (auto* vehicle = dynamic_cast<aim::Traffic::IVehicle*>(exo))
        {
            if (const auto* lane = vehicle->GetDriver().GetRealSpline())
            {
                for (const auto& idx_lane : connected_lanes)
                {
                    auto it = std::find_if(
                        idx_lane.second.cbegin(), idx_lane.second.cend(),
                        [lane](const auto& item)
                        {
                            return dynamic_cast<aim::sim::Behaviour*>(&item.m_spline)->GetActor()->GetObjectID()
                                   == dynamic_cast<const aim::sim::Behaviour*>(lane)->GetActor()->GetObjectID();
                        });

                    if (it != idx_lane.second.cend())
                    {
                        auto lane_id = moving_object->add_assigned_lane_id();


                        lane_id->set_value(it->m_relative_lane_index);
                        break;
                    }
                }
            }
        }
    }

    auto* timestamp = new osi3::Timestamp();
    timestamp->set_seconds(std::chrono::floor<std::chrono::seconds>(msg.m_timestamp).count());
    timestamp->set_nanos(
        static_cast<google::protobuf::uint32>(std::chrono::duration_cast<std::chrono::nanoseconds>(msg.m_timestamp % std::chrono::seconds(1)).count()));
    osi_gt.set_allocated_timestamp(timestamp);

    msg.m_gt = osi_gt.DebugString();
    auto* gt = new osi3::GroundTruth(osi_gt);

    osi3::HostVehicleData* host_vehicle_data = new osi3::HostVehicleData();
    osi3::BaseMoving* base_moving = new osi3::BaseMoving();

    osi3::Vector3d* position = new osi3::Vector3d();
    auto ego_position = m_sensor_api->GetEgoGlobalReferencePom()[3];
    position->set_x(ego_position.x);
    position->set_y(ego_position.y);
    position->set_z(ego_position.z);

    osi3::Orientation3d* orientation = new osi3::Orientation3d();
    float yaw, pitch, roll;
    aim::sim::geometry_tools::ExtractEulerZYX(glm::mat4x4(m_sensor_api->GetEgoGlobalReferencePom()), yaw, pitch, roll);
    orientation->set_yaw(yaw);
    orientation->set_pitch(pitch);
    orientation->set_roll(roll);

    base_moving->set_allocated_position(position);
    base_moving->set_allocated_orientation(orientation);
    host_vehicle_data->set_allocated_location(base_moving);

    osi3::SensorData sd;
    auto* osi_sensor_view = sd.add_sensor_view();

    osi_sensor_view->set_allocated_global_ground_truth(gt);
    osi_sensor_view->set_allocated_host_vehicle_data(host_vehicle_data);

    auto* sensor_view_timestamp = new osi3::Timestamp(gt->timestamp());
    osi_sensor_view->set_allocated_timestamp(sensor_view_timestamp);

    m_os.str(std::string());
    m_os.str().clear();
    osi_sensor_view->SerializeToOstream(&m_os);
}

void OSIGroundTruthSensor::SendMsg([[maybe_unused]] SensorContext& s_ctx)
{
    if (!m_os.str().empty())
    {
        m_udp_socket->Send(m_os);
    }
}

void OSIGroundTruthSensor::CheckConfigAndCreateLocals(const interface::InitRequest&, interface::InitResponse&)
{
    m_udp_socket = std::make_unique<aim::sim::UdpSender>(m_config.address, m_config.port);
}
}
