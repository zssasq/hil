# Copyright 2025, AIMOTIVE
#
# This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
# express license under which they were provided to you ("License"), either under End User License Agreement,
# or Software License Agreement for the use of aiSim as the case may be.

# An example python client that can configure simulation
# Usage: -h
# -----------------------------------------------------------------------------------------------------------
import python_aisim
import datetime
import json
import argparse
import sys
import os

g_simulation_status = None
g_output = None

# This callback function is passed to the Simulation proxy class. Prints the current simulation status.
def simulation_status_callback(status):
    global g_simulation_status
    g_simulation_status = status
    g_output.write(str(status) + "\n")


# This callback function is passed to the Simulator proxy class. Prints out connection errors.
def network_error_callback(error):
    global g_output
    g_output.write("Simulation connection error: " +  str(error) + "\n")


# Class to handle command line arguments
class CommandLineArgs(argparse.ArgumentParser):
    def __init__(self):
        super().__init__(description="Configurator application")

        self.m_generic_group = self.add_argument_group('Generic arguments')
        self.m_generic_group.add_argument("--address", type=str, help="Address of the aiSim server", default="127.0.0.1:8888")

        self.simulation_group = self.add_argument_group('Simulation parameters')
        self.simulation_group.add_argument('--stepped', action='store_true', help='Use stepped Simulation', default=False)
        self.simulation_group.add_argument('--simulation_config', type=str, help='Simulation configuration', default="../data/simulation_config.json")
        self.simulation_group.add_argument('--start_timeout', type=int, metavar='sec', help='Timeout until start is called', default=120)
        self.simulation_group.add_argument('--step_timeout', type=int, metavar='sec', help='Timeout between two steps and after start and before the first step', default=0)
        self.simulation_group.add_argument('--output_file', type=str, metavar='path', help='File for output')
        self.simulation_group.add_argument('--syslog_endpoint', type=str, metavar='endpoint', help='Extra syslog backend endpoint')

        self.world_group = self.add_argument_group('World parameters')
        self.world_group.add_argument('--map', type=str, help='Map name')
        self.world_group.add_argument('--environment_config_path', type=str, help='Environment configuration path')
        self.world_group.add_argument('--world_update_interval', type=int, help='World update interval')
        self.world_group.add_argument('--vehicle_db_uri', type=str, help='Vehicle database URI')
        self.world_group.add_argument('--sensor_bracket_db_uri', type=str, help='Sensor bracket database URI')

        self.engine_group = self.add_argument_group('Engine parameters')
        self.engine_group.add_argument('--engine_render_backend', type=str, choices=["null","vulkan"], help='Sets the render engine backend', default="vulkan")
        self.engine_group.add_argument('--engine_raytrace_backend', type=str, choices=["null","vulkan"], help='Engine raytrace backend', default="vulkan")

        self.ego_group = self.add_argument_group('Ego parameters')
        self.ego_group.add_argument('--vehicle_name', type=str, help='Vehicle name', default="Toyota Camry 2018")
        self.ego_group.add_argument('--vehicle_color', type=str, help='Vehicle color', default="WhiteSolid")
        self.ego_group.add_argument('--disable_ego_render', action='store_true', help='Disable ego rendering')
        self.ego_group.add_argument('--sensor_configuration', type=str, help='Sensor configuration')
        self.ego_group.add_argument('--viewport_camera_config', type=str, help='Viewport camera configuration', default="../data/viewports/runner_viewport.json")

        self.scenarios_group = self.add_argument_group('Scenario parameters')
        self.scenarios_group.add_argument('--aimscenario_starting_speed', type=int, help='Starting speed for ego in AIM Scenario')
        self.scenarios_group.add_argument('--aimscenario_warmup_duration', type=int, help='Warmup duration for AIM Scenario')
        self.scenarios_group.add_argument('--generate_result_database', action='store_true', help='Generate result database')
        self.scenarios_group.add_argument('--scenario_update_interval', type=int, help='Scenario update interval')
        self.scenarios_group.add_argument('--random_seed', type=int, help='Random seed for AIM Scenario')
        self.scenarios_group.add_argument('--exit_on_scenario_finished', action='store_true', help='Exit on scenario finished')

        self.scenarios_group.add_argument('--aimscenario_file', type=str, action="store", help='AIM Scenario file', default="../data/scenarios/Highway_Synth_Loop.json")
        self.scenarios_group.add_argument('--openscenario_file', type=str, action="store", help='OpenScenario file')

        self.mutually_exclusive_group = self.scenarios_group.add_mutually_exclusive_group()
        self.mutually_exclusive_group.add_argument('--aim_scenario', action="store_const", dest="scenario_type", const="aim", help='AIM Scenario config file')
        self.mutually_exclusive_group.add_argument('--external_scenario', action="store_const", dest="scenario_type", const="external", help='Use external scenario')
        self.mutually_exclusive_group.add_argument('--open_scenario', action="store_const", dest="scenario_type", const="open", help='OpenSCENARIO config file')
        self.set_defaults(scenario_type='aim')


# This class configures a simulation, with the provided command-line arguments and callback functions.
class ConfiguratorApplication:
    def __init__(self, args, network_error_callback = network_error_callback, simulation_status_callback = simulation_status_callback):
        self.args = args
        self.simulation_config = None
        self.ego_config = None
        self.scenario_config = None
        self.simulator = None
        self.simulation = None
        self.scenario = None
        self.ego_vehicle = None
        self.sensor_config = None
        self.viewport_camera_config = None
        self.network_error_callback = network_error_callback
        self.simulation_status_callback = simulation_status_callback

        self.__init_output()
        self.__load_configuration()

    # Configure a simulation
    def run(self):
        self.__connect_to_simulator()
        self.__create_simulation()
        self.__create_scenario()
        self.__create_ego()

    # Initializes output; output can be either sys.stdout or a file output. If no file was provided by command-line args, the default is sys.stdout.
    def __init_output(self):
        global g_output
        if not self.args.output_file:
            g_output = sys.stdout
            return

        file_name = str(self.args.output_file)
        output_dir = os.path.dirname(file_name)
        if output_dir and not os.path.exists(output_dir):
            os.makedirs(output_dir)
        g_output = open(file_name, 'w')
        if not g_output:
            g_output.write("Cannot open output file: " + file_name + "\n")
            sys.exit(1)

        g_output.write("Log opened on path: " + file_name + "\n")


    # Loads and stores the config files provided by command-line arguments
    def __load_configuration(self):
        g_output.write("Parsing configs...\n")
        try:
            if self.args.simulation_config:
                with open(self.args.simulation_config) as sim_config_file:
                    self.simulation_config = python_aisim.aisim.simulation.Config.from_json(sim_config_file.read())

            self.ego_config = python_aisim.aisim.ego_vehicle.Config()

            if self.args.sensor_configuration:
                with open(self.args.sensor_configuration) as sensor_config_file:
                    self.sensor_config = json.loads(sensor_config_file.read())

            if self.args.viewport_camera_config:
                with open(self.args.viewport_camera_config) as viewport_camera_config_file:
                    viewport_camera_config_json = json.loads(viewport_camera_config_file.read())
                    if len(viewport_camera_config_json["cameras"]) > 1:
                        g_output.write("Warning: Only one viewport camera is supported! The first one will be used.\n")

                    unused, first_camera_value = next(iter(viewport_camera_config_json["cameras"].items()))
                    self.viewport_camera_config = python_aisim.aisim.viewport_camera.Config.from_json(json.JSONEncoder().encode(first_camera_value))

            if self.args.scenario_type == "aim":
                if not self.args.aimscenario_file:
                    g_output.write("--aimscenario_file is required when using --aimscenario")
                    sys.exit(1)
                self.scenario_config = python_aisim.aisim.scenarios.aimscenario.Config()
                with open(self.args.aimscenario_file) as scenario_file:
                    self.scenario_config.scenario_text = scenario_file.read()
            elif self.args.scenario_type == "external":
                self.scenario_config = python_aisim.aisim.scenarios.externalscenario.Config()
            elif self.args.scenario_type == "open":
                if not self.args.openscenario_file:
                    g_output.write("Error: --openscenario_file is required when using --openscenario")
                    sys.exit(1)
                with open(self.args.openscenario_file) as openscenario_file:
                    openscenario_file_content = openscenario_file.read()

                self.scenario_config = python_aisim.aisim.scenarios.openscenario.Config()
                self.scenario_config.scenario_xosc = openscenario_file_content

            self.__overwrite_config_values()
        except Exception as error:
            g_output.write("Loading configs failed. Error:" + str(error) + "\n")
            sys.exit(1)

    # Overwrites config values, if a value was provided by a command-line argument
    def __overwrite_config_values(self):
        if self.simulation_config:
            if self.args.map:
                self.simulation_config.world.map_name = self.args.map
            if self.args.environment_config_path:
                with open(self.args.environment_config_path) as environment_config_file:
                    environment_config = python_aisim.aisim.environment.EnvironmentConfig.from_json(environment_config_file.read())
                    self.simulation_config.world.environment_config = environment_config
            if self.args.world_update_interval:
                self.simulation_config.world.update_interval = self.args.world_update_interval
            if self.args.vehicle_db_uri:
                self.simulation_config.world.vehicle_db = self.args.vehicle_db_uri
            if self.args.sensor_bracket_db_uri:
                self.simulation_config.world.sensor_bracket_db = self.args.sensor_bracket_db_uri
            if self.args.engine_render_backend:
                if self.args.engine_render_backend == "null":
                    self.simulation_config.engine.render_backend = python_aisim.aisim.simulation.GraphicsBackend.DUMMY
                elif self.args.engine_render_backend == "vulkan":
                    self.simulation_config.engine.render_backend = python_aisim.aisim.simulation.GraphicsBackend.VULKAN
            if self.args.engine_raytrace_backend:
                if self.args.engine_raytrace_backend == "null":
                    self.simulation_config.engine.raytrace_backend = python_aisim.aisim.simulation.GraphicsBackend.DUMMY
                elif self.args.engine_raytrace_backend == "vulkan":
                    self.simulation_config.engine.raytrace_backend = python_aisim.aisim.simulation.GraphicsBackend.VULKAN
        if self.ego_config:
            if self.args.vehicle_name:
                self.ego_config.vehicle_model = self.args.vehicle_name
            if self.args.vehicle_color:
                self.ego_config.vehicle_color = self.args.vehicle_color
            if self.args.disable_ego_render:
                self.ego_config.disable_render = True
        if self.scenario_config:
            if(self.args.aimscenario_starting_speed):
                self.scenario_config.starting_speed_kmph = self.args.aimscenario_starting_speed
            if(self.args.aimscenario_warmup_duration):
                self.scenario_config.warmup_duration_in_sec = self.args.aimscenario_warmup_duration
            if(self.args.generate_result_database):
                self.scenario_config.generate_result_database = True
            if(self.args.scenario_update_interval):
                self.scenario_config.update_interval = self.args.scenario_update_interval
            if(self.args.random_seed):
                self.scenario_config.random_seed = self.args.random_seed
            if(self.args.exit_on_scenario_finished):
                self.scenario_config.exit_on_scenario_finished = True

    # Creates a Simulator proxy object, that connects to the server and registers the network_error_callback
    def __connect_to_simulator(self):
        addr = python_aisim.aisim.network.TcpUdpEndpoint(self.args.address)
        self.simulator = python_aisim.aisim.simulator.Simulator(addr, self.network_error_callback)
        try:
            version = self.simulator.GetVersion()
            g_output.write(f"Connected to the simulator. Simulator version: " + str(version) + "\n")
        except Exception as error:
            g_output.write(f"Error: Failed to connect to the Simulator. Error message:\n\t" + str(error) + "\n")
            sys.exit(1)

    # Creates a Stepped or RealTime simulation proxy object with the provided config and arguments, registers the simulation_status_callback
    def __create_simulation(self):
        global g_simulation_status
        g_output.write("Creating simulation\n")
        step_timeout = datetime.timedelta(seconds=self.args.step_timeout)
        start_timeout = datetime.timedelta(seconds=self.args.start_timeout)

        syslog_endpoint = None
        if self.args.syslog_endpoint:
            syslog_endpoint = self.args.syslog_endpoint

        if self.args.stepped:
            self.simulation = python_aisim.aisim.simulation.SteppedSimulationProxy(self.simulator, start_timeout, step_timeout, syslog_endpoint, self.simulation_status_callback, self.simulation_config, None)
        else:
            self.simulation = python_aisim.aisim.simulation.RealTimeSimulationProxy(self.simulator, start_timeout, syslog_endpoint, self.simulation_status_callback, self.simulation_config)

        # Wait for simulation creation, simulation_status_callback sets g_simulation_status variable with the actual simulation state. Wait until the state changes from Config state.
        while not g_simulation_status or g_simulation_status.state != python_aisim.aisim.simulation.State.CONFIG:
            pass

        if g_simulation_status.state is python_aisim.aisim.simulation.State.FINISHED:
            g_output.write(f"Failed to create simulation.\n\tReason: " + g_simulation_status.end_reason + "\n")
            sys.exit(1)

        g_output.write(f"\nSimulation created with id: " + str(self.simulation.GetId()) + "\n")

    # Creates scenario proxy object
    def __create_scenario(self):
        g_output.write("Creating scenario\n")
        if self.args.scenario_type == "aim":
            g_output.write(f"\nCreating AimScenario\n")
            self.scenario = python_aisim.aisim.scenarios.aimscenario.AimScenarioProxy(self.simulation, lambda *args: None, self.scenario_config)
        if self.args.scenario_type == "external":
            g_output.write(f"\nCreating External Scenario\n")
            self.scenario = python_aisim.aisim.scenarios.externalscenario.ExternalScenarioProxy(self.simulation, self.scenario_config)
        if self.args.scenario_type == "open":
            g_output.write(f"\nCreating OpenScenario\n")
            self.scenario = python_aisim.aisim.scenarios.openscenario.OpenScenarioProxy(self.simulation, self.scenario_config)

    # Creates Ego vehicle, creates Viewport camera, HighLevelDriving, ads sensors and sensor brackets
    def __create_ego(self):
        g_output.write("Creating Ego\n")
        self.ego_vehicle = python_aisim.aisim.ego_vehicle.EgoVehicleProxy(self.simulation, "ego", self.ego_config)

        g_output.write("Creating Viewport Camera\n")
        if self.args.viewport_camera_config:
            python_aisim.aisim.viewport_camera.ViewportCameraProxy(self.ego_vehicle, "viewport_camera", lambda *args: None, self.viewport_camera_config)

        g_output.write("Creating HighlevelDriving for Ego\n")
        python_aisim.aisim.high_level_driving.HighLevelDrivingProxy(self.ego_vehicle, "driving", python_aisim.aisim.high_level_driving.Config())
        self.__create_sensors()
        self.__add_sensor_brackets()

    # Create each sensor provided by the sensor config
    def __create_sensors(self):
        g_output.write("Creating Sensors\n")
        if not self.sensor_config:
            return
        for name, sensor_config in self.sensor_config["sensors"].items():
            self.__create_sensor(name, sensor_config)

    # Create sensor brackets provided by sensor config
    def __add_sensor_brackets(self):
        if self.sensor_config and "sensor_brackets" in self.sensor_config:
            g_output.write("Adding Sensor Brackets\n")
            for name, sensor_bracket_json in self.sensor_config["sensor_brackets"].items():
                g_output.write("\tAdding sensor bracket " + name + "\n")
                sensor_bracket_config = python_aisim.aisim.sensors.common.SensorBracketConfig().from_json(json.JSONEncoder().encode(sensor_bracket_json))
                self.ego_vehicle.AddSensorBracket(name, sensor_bracket_config)

    # Creates sensor proxy objects, only the sensors below are exported to the Python API
    def __create_sensor(self, name, config):
        if config["type"] == "camera":
            g_output.write(f"\tCreating sensor: {name} (Camera)\n")
            camera_config = python_aisim.aisim.sensors.camera.Config().from_json(json.JSONEncoder().encode(config))
            python_aisim.aisim.sensors.camera.CameraSensorProxy(self.ego_vehicle, name, lambda *args: None, camera_config)
        elif config["type"] == "clock":
            g_output.write(f"\tCreating sensor: {name} (Clock)\n")
            clock_config = python_aisim.aisim.sensors.clock.Config().from_json(json.JSONEncoder().encode(config))
            python_aisim.aisim.sensors.clock.ClockSensorProxy(self.ego_vehicle, name, lambda *args: None, clock_config)
        elif config["type"] == "gps":
            g_output.write(f"\tCreating sensor: {name} (GPS)\n")
            gps_config = python_aisim.aisim.sensors.gps.Config().from_json(json.JSONEncoder().encode(config))
            python_aisim.aisim.sensors.gps.GpsSensorProxy(self.ego_vehicle, name, lambda *args: None, gps_config)
        elif config["type"] == "imu":
            g_output.write(f"\tCreating sensor: {name} (IMU)\n")
            imu_config = python_aisim.aisim.sensors.imu.Config().from_json(json.JSONEncoder().encode(config))
            python_aisim.aisim.sensors.imu.ImuSensorProxy(self.ego_vehicle, name, lambda *args: None, imu_config)
        elif config["type"] == "lidar":
            g_output.write(f"\tCreating sensor: {name} (Lidar)\n")
            lidar_config = python_aisim.aisim.sensors.lidar.Config().from_json(json.JSONEncoder().encode(config))
            python_aisim.aisim.sensors.lidar.LidarSensorProxy(self.ego_vehicle, name, lambda *args: None, lidar_config)
        elif config["type"] == "osi_ground_truth":
            g_output.write(f"\tCreating sensor: {name} (Osi Ground Truth)\n")
            osi_gt_config = python_aisim.aisim.sensors.osi_ground_truth.Config().from_json(json.JSONEncoder().encode(config))
            python_aisim.aisim.sensors.osi_ground_truth.OSIGroundTruthProxy(self.ego_vehicle, name, lambda *args: None, osi_gt_config)
        elif config["type"] == "radar":
            g_output.write(f"\tCreating sensor: {name} (Radar)\n")
            radar_config = python_aisim.aisim.sensors.radar.Config().from_json(json.JSONEncoder().encode(config))
            python_aisim.aisim.sensors.radar.RadarSensorProxy(self.ego_vehicle, name, lambda *args: None, radar_config)
        elif config["type"] == "vehicle":
            g_output.write(f"\tCreating sensor: {name} (Vehicle)\n")
            radar_config = python_aisim.aisim.sensors.vehicle.Config().from_json(json.JSONEncoder().encode(config))
            python_aisim.aisim.sensors.vehicle.VehicleSensorProxy(self.ego_vehicle, name, lambda *args: None, radar_config)
        else:
            g_output.write(f"\tCould not create Sensor: {name}, " + config["type"] + "\n")

if __name__ == "__main__":
    parser = CommandLineArgs()
    args = parser.parse_args()
    configurator = ConfiguratorApplication(args)
    configurator.run()
