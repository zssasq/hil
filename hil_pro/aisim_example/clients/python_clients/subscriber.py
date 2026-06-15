# Copyright 2025, AIMOTIVE
#
# This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
# express license under which they were provided to you ("License"), either under End User License Agreement,
# or Software License Agreement for the use of aiSim as the case may be.

# An example python client that can run a stepped simulation and capture and print sensor information
# Usage: -h

import runner
import python_aisim

g_sensors = []
g_runner_obj = None
g_simulation_state = None


def empty_camera_callback(msg):
    pass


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
            g_runner_obj.print(str(status.scenario_result))
            g_runner_obj.stop()
    except Exception as e:
        g_runner_obj.print(f"Error in simulation status callback: {e}\n")

def empty_network_error_callback(error):
    pass


def camera_callback(msg):
    try:
        g_runner_obj.print(f"Sensor name: {msg.m_name}")
        g_runner_obj.print(f"\tTimestamp: {msg.m_timestamp}")

        if isinstance(msg, python_aisim.aisim.sensors.camera.ColorImageMessage):
            g_runner_obj.print(f"\tMessage type: ColorImageMessage\n")
            g_runner_obj.print(f"\tColor image type: {msg.m_color_image.m_image_type}\n")
        elif isinstance(msg, python_aisim.aisim.sensors.camera.SegmentationImageMessage):
            g_runner_obj.print(f"\tMessage type: SegmentationImageMessage\n")
            g_runner_obj.print(f"\tSegmentation image width and height: {msg.m_segmentation_image.m_width}, {msg.m_segmentation_image.m_height}\n")
        elif isinstance(msg, python_aisim.aisim.sensors.camera.DepthImageMessage):
            g_runner_obj.print(f"\tMessage type: DepthImageMessage\n")
            g_runner_obj.print(f"\tDepth image type: {msg.m_depth_image.m_depth_type}\n")
        elif isinstance(msg, python_aisim.aisim.sensors.camera.VelocityImageMessage):
            g_runner_obj.print(f"\tMessage type: VelocityImageMessage\n")
            g_runner_obj.print(f"\tVelocity image type: {msg.m_velocity_image.m_velocity_type}\n")
        elif isinstance(msg, python_aisim.aisim.sensors.camera.VisibilityMaskGTImageMessage):
            g_runner_obj.print(f"\tMessage type: VisibilityMaskGTImageMessage\n")
            g_runner_obj.print(f"\tVisibility mask GT image width and height: {msg.m_segmentation_image.m_width}, {msg.m_segmentation_image.m_height}\n")
        elif isinstance(msg, python_aisim.aisim.sensors.camera.ObjectIdImageMessage):
            g_runner_obj.print(f"\tMessage type: ObjectIdImageMessage\n")
            g_runner_obj.print(f"\tObject ID image type: {msg.m_object_id_image.m_image_type}\n")
        elif isinstance(msg, python_aisim.aisim.sensors.camera.InstanceIdImageMessage):
            g_runner_obj.print(f"\tMessage type: InstanceIdImageMessage\n")
            g_runner_obj.print(f"\tInstance ID type: {msg.m_instance_id_image.m_image_type}\n")
        elif isinstance(msg, python_aisim.aisim.sensors.camera.BoundingBoxCameraMessage):
            g_runner_obj.print(f"\tMessage type: BoundingBoxCameraMessage\n")
            g_runner_obj.print(f"\tNumber of objects with bounding boxes: {len(msg.m_bounding_box_messages.m_objects)}\n")
        elif isinstance(msg, python_aisim.aisim.sensors.camera.LaneSeparatorCameraMessage):
            g_runner_obj.print(f"\tMessage type: LaneSeparatorCameraMessage\n")
            g_runner_obj.print(f"\tNumber of lane separators: {len(msg.m_lane_separator_messages.m_lane_separators)}\n")
        else:
            g_runner_obj.print(f"\tWarning: Unknown message type!\n")

    except Exception as error:
        g_runner_obj.print(f"Error in camera callback: {error}\n")


def clock_callback(msg):
    try:
        g_runner_obj.print(f"Sensor name: {msg.m_name}")
        g_runner_obj.print(f"\tTimestamp: {msg.m_timestamp}")
        g_runner_obj.print(f"\tUTC timestamp: {msg.m_utc_timestamp}")
        g_runner_obj.print(f"\tGPS timestamp: {msg.m_gps_timestamp}")
    except Exception as error:
        g_runner_obj.print(f"Error in clock callback: {error}\n")


def gps_callback(msg):
    try:
        g_runner_obj.print(f"Sensor name: {msg.m_name}")
        g_runner_obj.print(f"\tTimestamp: {msg.m_timestamp}")
        g_runner_obj.print(f"\tGeographic coordinate system: {msg.m_gcs_coordinates}"),
        g_runner_obj.print(f"\tECEF coordinates: {msg.m_ecef_coordinates}")
        g_runner_obj.print(f"\tECEF matrix: {msg.m_ecef_matrix}")
        g_runner_obj.print(f"\tSensor's heading angle: {msg.m_heading}")
        g_runner_obj.print(f"\tSensor's velocity in NED: {msg.m_velocity}")
    except Exception as error:
        g_runner_obj.print(f"Error in gps callback: {error}\n")


def imu_callback(msg):
    try:
        g_runner_obj.print(f"Sensor name: {msg.m_name}")
        g_runner_obj.print(f"\tTimestamp: {msg.m_timestamp}")
        g_runner_obj.print(f"\tAcceleration: {msg.m_acceleration}")
        g_runner_obj.print(f"\tAngular velocity: {msg.m_angular_velocity}")
        g_runner_obj.print(f"\tThe sensor's orientation: {msg.m_orientation_ned}")
    except Exception as error:
        g_runner_obj.print(f"Error in imu callback: {error}\n")


def lidar_callback(msg):
    try:
        g_runner_obj.print(f"Sensor name: {msg.m_name}")
        g_runner_obj.print(f"\tTimestamp: {msg.m_timestamp}")
        g_runner_obj.print(f"\tUTC Timestamp: {msg.m_utc_timestamp}")
        g_runner_obj.print(f"\tGPS Timestamp: {msg.m_gps_timestamp}")
        g_runner_obj.print(f"\tHas secondary returns: {msg.m_has_secondary_returns}")
        g_runner_obj.print(f"\tmeasurement's size: {len(msg.m_measurements)}")
        if msg.m_measurements:
            g_runner_obj.print(f"\tFirst measurement: {msg.m_measurements[0]}")
        g_runner_obj.print(f"\tDetected objects size: {len(msg.m_detected_objects)}")
        if msg.m_detected_objects:
            g_runner_obj.print(f"\t\tFirst detected object: {msg.m_detected_objects[0]}")
    except Exception as error:
        g_runner_obj.print(f"Error in lidar callback: {error}\n")


def radar_callback(msg):
    try:
        g_runner_obj.print(f"Sensor name: {msg.m_name}")
        g_runner_obj.print(f"\tTimestamp: {msg.m_timestamp}")
        g_runner_obj.print(f"\tMounting: {msg.m_mounting}")
        g_runner_obj.print(f"\tNumber of detected objects: {len(msg.m_objects)}")
        if msg.m_objects:
            g_runner_obj.print(f"\t\tFirst object: {msg.m_objects[0]}")
        g_runner_obj.print(f"\tNumber of targets detected: {len(msg.m_targets)}")
        if msg.m_targets:
            g_runner_obj.print(f"\t\tFirst target: {msg.m_targets[0]}")
    except Exception as error:
        g_runner_obj.print(f"Error in radar callback: {error}\n")


def vehicle_callback(msg):
    try:
        g_runner_obj.print(f"Sensor name: {msg.m_name}")
        g_runner_obj.print(f"\tTimestamp: {msg.m_timestamp}")
        g_runner_obj.print(f"\tVehicle Speed: {msg.m_vehicle_state.m_vehicle_speed_mps} m/s")
        g_runner_obj.print(f"\tYaw rate of the vehicle: {msg.m_vehicle_state.m_yaw_rate_rps} rad/s")
    except Exception as error:
        g_runner_obj.print(f"Error in vehicle callback: {error}\n")


# Subscribe to all sensors previously configured and register a callback to it that prints information out.
def subscribe_to_all_sensors():
    global g_sensors
    try:
        ego_names = g_runner_obj.simulation.GetEgoVehicles()
        ego = python_aisim.aisim.ego_vehicle.EgoVehicleProxy(g_runner_obj.simulation, str(ego_names[0]), None)
        sensor_descriptions = ego.GetSensorInfo()

        for sensor in sensor_descriptions:
                g_runner_obj.print(sensor.name, sensor.library_name)
                if sensor.library_name == "sensors_camera":
                    g_runner_obj.print(f"Subscribing to sensor: {sensor.name} (sensors_camera)\n")
                    g_sensors.append(python_aisim.aisim.sensors.camera.CameraSensorProxy(ego, sensor.name, camera_callback, None))
                elif sensor.library_name == "gps_sensor":
                    g_runner_obj.print(f"Subscribing to sensor: {sensor.name} (gps_sensor)\n")
                    g_sensors.append(python_aisim.aisim.sensors.gps.GpsSensorProxy(ego, sensor.name, gps_callback, None))
                elif sensor.library_name == "clock_sensor":
                    g_runner_obj.print(f"Subscribing to sensor: {sensor.name} (clock_sensor)\n")
                    g_sensors.append(python_aisim.aisim.sensors.clock.ClockSensorProxy(ego, sensor.name, clock_callback, None))
                elif sensor.library_name == "imu_sensor":
                    g_runner_obj.print(f"Subscribing to sensor: {sensor.name} (imu_sensor)\n")
                    g_sensors.append(python_aisim.aisim.sensors.imu.ImuSensorProxy(ego, sensor.name, imu_callback, None))
                elif sensor.library_name == "lidar_sensor":
                    g_runner_obj.print(f"Subscribing to sensor: {sensor.name} (lidar_sensor)\n")
                    g_sensors.append(python_aisim.aisim.sensors.lidar.LidarSensorProxy(ego, sensor.name, lidar_callback, None))
                elif sensor.library_name == "radar_sensor":
                    g_runner_obj.print(f"Subscribing to sensor: {sensor.name} (radar_sensor)\n")
                    g_sensors.append(python_aisim.aisim.sensors.radar.RadarSensorProxy(ego, sensor.name, radar_callback, None))
                elif sensor.library_name == "vehicle_sensor":
                    g_runner_obj.print(f"Subscribing to sensor: {sensor.name} (vehicle_sensor)\n")
                    g_sensors.append(python_aisim.aisim.sensors.vehicle.VehicleSensorProxy(ego, sensor.name, vehicle_callback, None))
                else:
                    g_runner_obj.print(f"Cannot subscribe to {sensor.name} sensor: Unknown sensor type")
    except Exception as error:
        g_runner_obj.print(f"Error subscribing to sensor: {error}\n")

if __name__ == "__main__":
    parser = runner.CommandLineArgs()
    args = parser.parse_args()
    g_runner_obj = runner.RunnerApplication(args, empty_camera_callback, empty_network_error_callback, simulation_status_callback)
    g_runner_obj.initialize()
    subscribe_to_all_sensors()
    g_runner_obj.run_simulation()