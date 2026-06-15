# Copyright 2025, AIMOTIVE
#
# This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
# express license under which they were provided to you ("License"), either under End User License Agreement,
# or Software License Agreement for the use of aiSim as the case may be.

# A python client that serves as a smoke test. Checks if a simulation can run and has successful scenario result.
# Usage: -h
# -----------------------------------------------------------------------------------------------------------

import argparse
import atexit
import json
import os
import platform
import re
import subprocess
import sys
import threading
import shlex
import time

import python_aisim

import configurator
import runner

g_fixed_scenario = """
{
    "ApplyWarmupDelayOnPositions": true,
    "Conditions": [
        {
            "AllowOvertakeFromRight": false,
            "AutoActivated": true,
            "ConditionId": 0,
            "ExpectedDistance": 0.02,
            "Name": "Pass",
            "ScaleToTargetSpeed": true,
            "Type": "TravelDistance"
        },
        {
            "AllowOvertakeFromRight": false,
            "AutoActivated": true,
            "ConditionId": 1,
            "MaximumDuration": 2.0,
            "Name": "Fail",
            "Result": "Fail",
            "ScaleToTargetSpeed": true,
            "Type": "Base"
        }
    ],
    "EngageModeTriggerFail": "None",
    "Event": [
        {
            "CalculateDistanceOnSpline": false,
            "Id": 0,
            "Init": false,
            "Name": "Custom Event 1",
            "RepetitionCount": 0,
            "Sequential": true,
            "Snapshot": false,
            "TestBeforeRepetition": false,
            "Timer": 4.0,
            "TriggeredEvents": [
                {
                    "EventType": "GoalFailed",
                    "TriggerName": "Fail"
                }
            ],
            "WaitForCompletion": false
        }
    ],
    "Id": "pass_after_20meters",
    "Objects": [
        {
            "%VARIANT_TYPE_INDEX": 1,
            "AssignVehicleToLane": true,
            "AutoActivated": true,
            "Color": "WhiteSolid",
            "KeepSafetyGap": true,
            "Name": "Ford Fusion 2017",
            "ObjectId": 0,
            "OffsetAlongSpline": true,
            "OverrideRotation": false,
            "OverrideVehicleDynamics": false,
            "PlayerId": 0,
            "Positions": {
                "Editor_Country": {
                    "Position": {
                        "X": 2108.4890365600586,
                        "Y": 175.0,
                        "Z": 0.0
                    },
                    "Rotation": {
                        "%VARIANT_TYPE_INDEX": 0,
                        "X": 0.0,
                        "Y": -0.0,
                        "Z": -180.0
                    }
                }
            },
            "RestrictToMap": false,
            "ReverseSplineDirection": false,
            "StartingSpeed": 20.0,
            "Static": false,
            "Type": "ScenarioVehicle",
            "VehicleId": 0
        }
    ],
    "Revision": "0.5",
    "ScenarioVersion": 11,
    "SelfDriveModes": {
        "Editor_Country": "Off"
    },
    "Title": "",
    "Warmup": 0.0
}
"""

g_flash_lidar_sensor_config = """
{
  "sensors": {
    "lidar_sensor": {
      "update_interval": 40000,
      "mounting": {
        "position": [ 1.0, 0.0, 3.0 ],
        "rotation": {
          "pitch": 0.0,
          "roll": 0.0,
          "yaw": 0.0
        }
      },
      "type": "flashlidar",
      "max_stored_cycles": 2,
      "distance_min_meter": 0.0,
      "distance_max_meter": 10.0,
      "distance_accuracy_meter": 0.0,
      "vertical_resolution_deg": 1,
      "horizontal_resolution_deg": 1,
      "vertical_fov_deg": 10,
      "horizontal_fov_deg": 10,
      "frame_rate": 25
    }
  }
}
"""

g_simulation_config = """
{
    "collect_hardware_info": false,
    "engine": {
        "fbx_pom_scale_validation": false,
        "object_map_dump_uri": "",
        "performance_settings": {
            "allow_shader_execution_reorder": true,
            "allow_sv_ao_maps": true,
            "cascaded_shadow_blend": true,
            "cascaded_shadow_resolution": 2048,
            "enable_float32_distortion_direction": false,
            "enable_float32_distortion_solid_angle": false,
            "enable_float32_hdr": false,
            "enable_reflection_planes": false,
            "encode_gbuffer_normals": false,
            "max_bindless_texture_resources": 65536,
            "max_bloom_depth": 4,
            "max_precipitation_particle_count": 6000000,
            "shadow_pool_best_resolution_group_count": 8,
            "shadow_pool_resolution": 4096,
            "single_vs_cube_cam_pixel_count_ratio_threshold": 1.0,
            "texture_mip_bias_config": []
        },
        "raytrace_backend": "dummy",
        "render_backend": "vulkan",
        "render_list_dump_filter": "none",
        "render_validation_mode": "off"
    },
    "performance_data_collecting": false,
    "world": {
        "environment_config": {
            "post_process": {
                "ao_intensity": 0.5,
                "ao_radius": 0.25
            },
            "road_surface": {
                "bitumen_line_visibility": 0.0,
                "crack_visibility": 0.0,
                "lane_decal_visibility": 0.0,
                "old_roadmarking_visibility": 0.0,
                "patch_visibility": 0.0,
                "pothole_visibility": 0.0,
                "roadmark_brdf": "Unchanged",
                "roadmark_deterioration": 0.0
            },
            "version": 2,
            "weather": {
                "enabled_light_control_groups": [],
                "global_camera_exposure_parameters": {
                    "f_stop": 1.7999999523162842,
                    "sensitivity": 100.0,
                    "shutter_speed": 0.0010000000474974513
                },
                "global_reflected_illuminance": 0.0,
                "precipitation": {
                    "environment_coverage": 0.0,
                    "environment_coverage_opacity": 1.0,
                    "environment_coverage_sharpness": 16.0,
                    "exposure_time_factor": 0.609499990940094,
                    "intensity": 0.0,
                    "raindrop_radius": 0.0020000000949949026,
                    "simulation_base_bias": -1.0,
                    "simulation_base_slope_scale": 10.0,
                    "simulation_horizontal_range": 32.0,
                    "simulation_vertical_range": 18.0,
                    "snowflake_radius": 0.0010779999429360032,
                    "type": "Rain"
                },
                "sky_glow": {
                    "color_temperature": 2700.0,
                    "illuminance": 0.00019999999494757503
                },
                "sky_model": "ClearSky",
                "sun_position": {
                    "elevation": 45.0,
                    "heading": 0.0
                }
            }
        },
        "map_name": "Editor_Country",
        "update_interval": 40000
    }
}
"""

g_runner_object = None
g_scenario_result = None
g_script_output = sys.stdout


def set_script_output(script_output_file):
    global g_script_output
    if script_output_file:
        try:
            script_output_dir = os.path.dirname(script_output_file)
            if script_output_dir and not os.path.exists(script_output_dir):
                os.makedirs(script_output_dir)
            g_script_output = open(script_output_file, 'w')
            script_print("Script log opened on path: " + script_output_file + "\n")
        except IOError:
            print("Cannot open output file: " + script_output_file + "\n")
            sys.exit(1)


def close_script_output():
    global g_script_output
    if g_script_output != sys.stdout:
        g_script_output.close()
atexit.register(close_script_output)


def script_print(*message):
    global g_script_output
    print(*message, file=g_script_output)


def empty_camera_callback(msg):
    pass


def simulation_status_callback(status):
    global g_runner_object, g_scenario_result
    try:
        g_runner_object.print(status)
        if status.scenario_result:
            g_scenario_result = status.scenario_result
            g_runner_object.stop()
        if status.end_reason:
            g_runner_object.print(f"Simulation end reason: {status.end_reason}\n")
        if status.state is python_aisim.aisim.simulation.State.FINISHED:
            g_runner_object.print(f"Simulation state FINISHED received.\n")
            g_runner_object.stop()
    except Exception as e:
        g_runner_object.print(f"Error in simulation status callback: {e}\n")


def empty_network_error_callback(error):
    pass


class CommandLineArgs(argparse.ArgumentParser):
    def __init__(self):
        super().__init__(description="Smoke test")

        server_group = self.add_mutually_exclusive_group()
        server_group.add_argument('--connect_to_server', type=str, dest="server_address", help="Connect to an aiSim server running at this address")
        server_group.add_argument('--start_server_command', type=str, dest="start_server_command", help="Start an aiSim server with the given command. For example: --start_server_command=\"C:/aimsim/aisim-5.2.99/bin/aisim-5.2.99.exe --asset_dirs \"../aisim_asset\" --port 8999\"")

        self.add_argument('--server_output', type=str, dest='server_output_file', default="server_out.txt", help="If the server was started by this script (with the --start_server argument), its output is saved to this file.")
        self.add_argument('--simulation_output', type=str, dest='simulation_output_file', default="simulation_output.txt", help="Output of the configurator and runner applications is saved to this file")
        self.add_argument('--script_output', type=str, dest='script_output_file', help="Save the output of this script to this file. If not specified, output is printed to stdout")

        self.add_argument('--raytrace', action='store_true', help="Mount a small resolution flash lidar to the ego vehicle")


class ServerManager:
    def __init__(self, server_command, server_output):
        self.server_start_command = server_command
        self.server_output = server_output
        self.server_process = None
        self.server_thread_obj = None


    def __server_thread(self):
        if platform.system() == 'Windows':
            command_list = shlex.split(self.server_start_command)
        else:
            command_list = self.server_start_command
        self.server_process = subprocess.Popen(command_list, shell=True, stdout=self.server_output, stderr=self.server_output)
        script_print(f"Server started with command: {self.server_start_command}\n")
        script_print(f"Server PID: {self.server_process.pid}\n")
        script_print(f"Server log: {self.server_output.name}\n")
        self.server_process.wait()
        script_print("Server thread stopped\n")


    def start(self):
        self.server_thread_obj = threading.Thread(target=self.__server_thread)
        self.server_thread_obj.daemon = True
        self.server_thread_obj.start()


    def terminate(self):
        if self.server_process and self.server_process.poll() is None:  # Check if the process is still running
            self.server_process.terminate()
            script_print(f"Terminating server process with PID: {self.server_process.pid}\n")
            self.server_process.wait()
            script_print(f"Server process terminated with exit code {self.server_process.returncode}\n")
        else:
            script_print("Server process already terminated.\n")


    def get_server_address(self):
        match = re.search(r'(--port|-p)[ =](\d+)', self.server_start_command)
        if match:
            return "127.0.0.1:" + match.group(2)
        else:
            return "127.0.0.1:8888"


def get_server_path_from_working_directory():
    working_directory = os.path.dirname(os.path.abspath(__file__))

    base_dir = os.path.join(working_directory, "..", "..", "..", "..")

    version = None
    for entry in os.listdir(base_dir):
        if re.match(r"aisim-\d+\.\d+\.\d+", entry) and os.path.isdir(os.path.join(base_dir, entry)):
            version = entry.split('-')[-1]
            break

    if not version:
       script_print(f"Could not find the server folder in folder: {base_dir}\nPlease specify the aiSim server path by the --start_server argument!\n")
       sys.exit(-1)

    if platform.system() == 'Windows':
        server_path = os.path.join(base_dir, f"aisim-{version}", "bin", f"aisim-{version}.exe")
    else:
        server_path = os.path.join(base_dir, f"aisim-{version}", "bin", f"aisim-{version}")

    server_path = os.path.normpath(server_path)
    if not os.path.exists(server_path):
        script_print(f"File does not exist: {server_path}\nPlease specify an existing server path by the --start_server argument!\n")

    script_print(f"Found server: {server_path}\n")

    return server_path

def run_configurator(server_address, raytrace, simulation_output):
    configurator_parser = configurator.CommandLineArgs()
    configurator_args = configurator_parser.parse_args([]) #Parse with empty list to avoid command-line parsing

    configurator_args.scenario_type = None
    configurator_args.address = server_address
    configurator_args.simulation_config = None
    configurator_args.viewport_camera_config = None
    configurator_args.output_file = simulation_output

    configurator_obj = configurator.ConfiguratorApplication(configurator_args)
    configurator_obj.args.scenario_type = "aim"
    configurator_obj.scenario_config = python_aisim.aisim.scenarios.aimscenario.Config()
    configurator_obj.scenario_config.scenario_text = g_fixed_scenario
    configurator_obj.simulation_config = python_aisim.aisim.simulation.Config.from_json(g_simulation_config)
    if raytrace:
        configurator_obj.sensor_config = json.loads(g_flash_lidar_sensor_config)
    script_print("Starting Configurator Application...\n")
    script_print(f"Configurator Application log: {simulation_output}\n")
    configurator_obj.run()
    script_print("Configurator Application finished.\n")



def run_runner(server_address, simulation_output):
    global g_runner_object
    runner_parser = runner.CommandLineArgs()
    runner_args = runner_parser.parse_args([]) #Parse with empty list to avoid command-line parsing
    runner_args.address = server_address
    runner_args.output_file = simulation_output

    g_runner_object = runner.RunnerApplication(runner_args, empty_camera_callback, empty_network_error_callback, simulation_status_callback)
    g_runner_object.initialize()
    script_print("Starting Runner Application...\n")
    script_print(f"Runner Application log: {simulation_output}\n")
    g_runner_object.run_simulation()
    script_print("Simulation ended.\n")

def check_simulator_running(server_address):
    endpoint = python_aisim.aisim.network.TcpUdpEndpoint(server_address)
    simulator = python_aisim.aisim.simulator.Simulator(endpoint, lambda: None)

    try:
        version = simulator.GetVersion()
        script_print(f"Simulator started, version: " + str(version) + "\n")
        return True
    except Exception as error:
        script_print(f"Error: Failed to connect to the Simulator. Error message:\n\t" + str(error) + "\n")
        return False

if __name__ == "__main__":
    smoke_test_parser = CommandLineArgs()
    smoke_test_args = smoke_test_parser.parse_args()

    set_script_output(smoke_test_args.script_output_file)

    if not smoke_test_args.start_server_command and not smoke_test_args.server_address:
        script_print("No server path or server address argument specified. Searching for server executable...\n")
        smoke_test_args.start_server_command = get_server_path_from_working_directory()
    server_manager = None
    server_address = smoke_test_args.server_address
    if smoke_test_args.start_server_command:
        output_dir = os.path.dirname(str(smoke_test_args.server_output_file))
        if output_dir and not os.path.exists(output_dir):
            os.makedirs(output_dir)
        server_output = open(smoke_test_args.server_output_file, 'w')

        server_manager = ServerManager(smoke_test_args.start_server_command, server_output)
        server_manager.start()
        server_address = server_manager.get_server_address()

        retries = 5
        while retries > 0:
            if check_simulator_running(server_address):
                break
            else:
                retries -= 1
                time.sleep(1)

        if retries < 1:
            script_print(f"Failed to start server\n")
            sys.exit(-1)

    run_configurator(server_address, smoke_test_args.raytrace, smoke_test_args.simulation_output_file)
    run_runner(server_address, smoke_test_args.simulation_output_file)

    if server_manager:
        server_manager.terminate()

    if g_scenario_result:
        script_print(f"Simulation terminated with the following scenario result:\n{g_scenario_result}\n")
        scenario_result_json = json.loads(g_scenario_result)
        if scenario_result_json["Result"]["Result"] == "Passed":
            script_print("Simulation finished with PASSED scenario result.\n")
        else:
            script_print("Simulation finished with FAILED scenario result.\n")
            sys.exit(-1)
    else:
        script_print(f"Simulation terminated without a scenario result!\n")
        sys.exit(-1)
