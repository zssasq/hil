# Copyright 2025, AIMOTIVE
#
# This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
# express license under which they were provided to you ("License"), either under End User License Agreement,
# or Software License Agreement for the use of aiSim as the case may be.

# An example python client that can run a stepped simulation and control ego vehicle
# Usage: -h

import runner
import python_aisim
import sdl_render_camera

import math
from shapely.geometry import Polygon
import numpy as np

g_runner_obj = None
g_simulation_state = None
g_high_level_driving = None
g_osi_gt_proxy = None
g_emergency_braking_flag = False
sin_step_count = 20


def simulation_status_callback(status):
    global g_runner_obj, g_simulation_state
    try:
        if status.state is python_aisim.aisim.simulation.State.FINISHED:
            g_runner_obj.stop()
        if g_simulation_state != status.state:
            g_runner_obj.print(str(status))
            g_simulation_state = status.state
        if status.end_reason:
            g_runner_obj.print(str(status.end_reason))
        if status.scenario_result:
            g_runner_obj.print("Scenario result: ", str(status.scenario_result))
            g_runner_obj.stop()
    except Exception as e:
        g_runner_obj.print(f"Error in simulation status callback: {e}\n")


def empty_network_error_callback(error):
    pass


def pre_step_callback():
    global g_high_level_driving, sin_step_count

    # Steer the vehicle in a sine pattern
    g_high_level_driving.Steer(math.sin(sin_step_count * 0.08) * 8.0)

    # Use emergency brake if about to collide
    if g_emergency_braking_flag:
        g_runner_obj.print("Break flag received!")
        g_high_level_driving.EmergencyBrake(-1.0)  # Full braking

    sin_step_count += 1


def osi_gt_callback(msg):
    global g_emergency_braking_flag
    try:
        ego_object = get_ego_object(msg)
        for exo_object in msg.m_moving_objects:
                ttc = calculate_ttc(ego_object, exo_object)

                # Set braking flag if TTC is below threshold
                if ttc is not None and ttc < 1.6:
                    g_emergency_braking_flag = True
                    break
                else:
                    g_emergency_braking_flag = False
    except Exception as error:
        g_runner_obj.print(f"Error in OSI GT callback function. Error message:\n\t" + str(error) + "\n")


def get_ego_object(msg):
    for object in msg.m_moving_objects:
        if object.m_id == msg.m_host_vehicle_id:
            return object


def get_bbox_polygon(position, dimensions, yaw):
    # Rear vertices
    veh_back_left = [
        position.x - (dimensions.y / 2) * math.sin(yaw),
        position.y + (dimensions.y / 2) * math.cos(yaw)
    ]
    veh_back_right = [
        position.x + (dimensions.y / 2) * math.sin(yaw),
        position.y - (dimensions.y / 2) * math.cos(yaw)
    ]

    # Front vertices
    veh_front_left = [
        position.x - (dimensions.y / 2) * math.sin(yaw) + dimensions.x * math.cos(yaw),
        position.y + (dimensions.y / 2) * math.cos(yaw) + dimensions.x * math.sin(yaw)
    ]
    veh_front_right = [
        position.x + (dimensions.y / 2) * math.sin(yaw) + dimensions.x * math.cos(yaw),
        position.y - (dimensions.y / 2) * math.cos(yaw) + dimensions.x * math.sin(yaw)
    ]

    return Polygon([veh_back_left, veh_back_right, veh_front_right, veh_front_left])


def calculate_ttc(ego, exo):
    if ego.m_id == exo.m_id:
        return None

    ego_pos = ego.m_base.m_position
    ego_vel = ego.m_base.m_velocity
    exo_pos = exo.m_base.m_position
    exo_vel = exo.m_base.m_velocity

    relative_position = [exo_pos.x - ego_pos.x, exo_pos.y - ego_pos.y, exo_pos.z - ego_pos.z]
    relative_velocity = [exo_vel.x - ego_vel.x, exo_vel.y - ego_vel.y, exo_vel.z - ego_vel.z]

    # The ego vehicles path is its bounding box with the longitudinal dimension elongated
    ego_path_poly = get_bbox_polygon(ego_pos, ego.m_base.m_dimension + python_aisim.aisim.api.float3(ego.m_base.m_dimension.x*6, 0, 0), ego.m_base.m_orientation.yaw)
    exo_bbox_poly = get_bbox_polygon(exo_pos, exo.m_base.m_dimension, exo.m_base.m_orientation.yaw)

    # if the exo vehicles bounding box is not in ego's path, then no collision
    if not ego_path_poly.intersects(exo_bbox_poly):
        return None # Not in ego's path

    relative_velocity_magnitude = np.linalg.norm(relative_velocity)
    if relative_velocity_magnitude <= 0:
        g_runner_obj.print(f"not approaching: {relative_velocity_magnitude}")
        return None  # No collision if other vehicle is not approaching

    distance_magnitude = np.linalg.norm(relative_position)
    if distance_magnitude <= 0:
        g_runner_obj.print(f"already collided")
        return None  # Already collided or invalid data

    return distance_magnitude / relative_velocity_magnitude


def create_osi_gt_sensor(ego):
        global g_osi_gt_proxy
        for sensor in ego.GetSensorInfo():
            if sensor.library_name == "osi_ground_truth_sensor":
                g_runner_obj.print(f"Creating OSI GT sensor: {sensor.name}")
                g_osi_gt_proxy = python_aisim.aisim.sensors.osi_ground_truth.OSIGroundTruthProxy(ego, sensor.name, osi_gt_callback, None)
                break


def get_engage_mode():
    engage_mode = python_aisim.aisim.sensors.common.DetailedVehicleEngageMode()
    engage_mode.m_longitudinal.m_enabled = True
    engage_mode.m_longitudinal.m_modifiers.m_use_accel_decel = True
    engage_mode.m_longitudinal.m_modifiers.m_use_emergency_brake = True
    engage_mode.m_lateral.m_enabled = True
    engage_mode.m_lateral.m_modifiers.m_use_steering_wheel_angle_req = True
    return engage_mode

if __name__ == "__main__":
    parser = runner.CommandLineArgs()
    args = parser.parse_args()

    with runner.RunnerApplication(args, sdl_render_camera.sdl_render_image_callback, empty_network_error_callback, simulation_status_callback) as runner_application:
        g_runner_obj = runner_application
        sdl_render_camera.g_runner_object = g_runner_obj
        g_runner_obj.initialize()
        g_runner_obj.pre_step_callback = pre_step_callback

        ego_names = g_runner_obj.simulation.GetEgoVehicles()
        ego = python_aisim.aisim.ego_vehicle.EgoVehicleProxy(g_runner_obj.simulation, str(ego_names[0]), None)

        create_osi_gt_sensor(ego)

        g_high_level_driving = python_aisim.aisim.high_level_driving.HighLevelDrivingProxy(ego, "driving", None)
        g_high_level_driving.EngageMode(get_engage_mode())

        g_runner_obj.run_simulation()

        sdl_render_camera.close_render_thread()
