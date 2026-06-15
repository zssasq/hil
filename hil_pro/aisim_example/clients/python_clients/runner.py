# Copyright 2025, AIMOTIVE
#
# This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
# express license under which they were provided to you ("License"), either under End User License Agreement,
# or Software License Agreement for the use of aiSim as the case may be.

# An example python client that can run a stepped simulation
# Usage: -h
# -----------------------------------------------------------------------------------------------------------

import argparse
import datetime
import sys
import time
import os

import python_aisim


# Global runner object. This object is created if the current file is run as a script and it is None if it is imported as a module.
# This global variable is used by the simulation, viewport image callback, and network_error callback functions.
g_runner_object = None
g_simulation_state = None

# This callback function is passed to the Simulation proxy class. It only prints the simulation status if it is different from the previous one.
def simulation_status_callback(status):
    global g_runner_object, g_simulation_state
    try:
        if status.state is python_aisim.aisim.simulation.State.FINISHED:
            g_runner_object.stop()
        if g_simulation_state != status.state:
            g_runner_object.print(str(status))
            g_simulation_state = status.state
        if status.end_reason:
            g_runner_object.print(str(status.end_reason))
        if status.scenario_result:
            g_runner_object.print("Scenario result: ", str(status.scenario_result))
            g_runner_object.stop()
    except Exception as e:
        g_runner_object.print(f"Error in simulation status callback: {e}\n")


# This callback function is passed to the Simulator proxy class. It prints out connection errors.
def network_error_callback(error):
    g_runner_object.print("Simulation connection error: " + str(error) + "\n")


class CommandLineArgs(argparse.ArgumentParser):
    def __init__(self):
        super().__init__(description="Simulator runner")

        self.add_argument('-a', '--address', type=str, default='127.0.0.1:8888', help="Server address")
        self.add_argument('-s', '--simulation', type=int, dest='simulation_id', help="Simulation id")
        self.add_argument('-o', '--output', type=str, dest='output_file', help="Output file")
        self.mutually_exclusive_group = self.add_mutually_exclusive_group()
        self.mutually_exclusive_group.add_argument('--stepped', type=int, action="store", help="Set the step interval for the Stepped Simulation")
        self.mutually_exclusive_group.add_argument('--max_latency', type=int, action="store", help="Use RealTime simulation with the given max latency", default=40000)


class RunnerApplication:
    def __init__(self, args, camera_image_callback, network_error_callback, simulation_status_callback):
        self.args = args
        self.simulator = None
        self.simulation = None
        self.viewport_camera = None
        self.network_error_callback = network_error_callback
        self.camera_image_callback = camera_image_callback
        self.simulation_status_callback = simulation_status_callback
        self.output = sys.stdout
        self.simulation_finished = False
        self.pre_step_callback =  lambda *args: None
        self.post_step_callback =  lambda *args: None
        self.pre_start_callback =  lambda *args: None
        self.post_start_callback =  lambda *args: None

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_value, traceback):
        self.simulator.Stop()

    def __init_output(self):
        if not self.args.output_file:
            return

        file_name = str(self.args.output_file)
        output_dir = os.path.dirname(file_name)
        if output_dir and not os.path.exists(output_dir):
            os.makedirs(output_dir)
        self.output = open(file_name, 'w')
        if not self.output:
            self.print("Cannot open output file: " + file_name + "\n")
            sys.exit(1)

        self.print("Log opened on path: " + file_name + "\n")


    # Connects to the server.
    def __connect_to_simulator(self):
        try:
            addr = python_aisim.aisim.network.TcpUdpEndpoint(self.args.address)
            self.simulator = python_aisim.aisim.simulator.Simulator(addr, self.network_error_callback)
            version = self.simulator.GetVersion()
            self.print(f"Connected to the simulator. Simulator version: " + str(version) + "\n")
        except Exception as error:
            self.print(f"Error: Failed to connect to the Simulator. Error message:\t" + str(error) + "\n")
            sys.exit(1)


    # Connects to the previously created simulation.
    def __connect_to_simulation(self):
        simulation_id = None
        try:
            if self.args.simulation_id:
                simulation_id = self.args.simulation_id
            else:
                simulation_id = self.simulator.GetSimulationInfo().simulation_id

            if self.args.stepped:
                self.simulation = python_aisim.aisim.simulation.SteppedSimulationProxy(self.simulator, simulation_id, self.simulation_status_callback)
                self.print(f"Connected to stepped simulation.\n")
            else:
                self.simulation = python_aisim.aisim.simulation.RealTimeSimulationProxy(self.simulator, simulation_id, self.simulation_status_callback)
                self.print(f"Connected to real-time simulation.\n")

        except Exception as error:
            self.print(f"Error: Failed to connect to the Simulation. Error message:\n\t" + str(error) + "\n")
            sys.exit(1)


    # Connects the previously created viewport_camera.
    def __connect_to_viewport_camera(self):
        try:
            ego_names = self.simulation.GetEgoVehicles()
            ego = python_aisim.aisim.ego_vehicle.EgoVehicleProxy(self.simulation, str(ego_names[0]), None)
            self.viewport_camera = python_aisim.aisim.viewport_camera.ViewportCameraProxy(ego, "viewport_camera", self.camera_image_callback, None)
        except Exception as error:
            self.print(f"Error: No viewport_camera created. Error message:\n\t" + str(error) + "\n")


    def print(self, *message):
        print(*message, file=self.output)


    def initialize(self):
        self.__init_output()
        self.__connect_to_simulator()
        self.__connect_to_simulation()
        self.__connect_to_viewport_camera()


    # Run a stepped or a realtime simulation until stop is called.
    # When the scenario is finished, stop is called.
    def run_simulation(self):
        try:
            self.print("Running simulation:\n")
            self.pre_start_callback()
            if self.args.stepped:
                self.simulation.Start()
                self.post_start_callback()
                while not self.simulation_finished:
                    self.pre_step_callback()
                    self.simulation.Step(datetime.timedelta(microseconds=self.args.stepped))
                    self.post_step_callback()
            else:
                self.simulation.Start(datetime.timedelta(microseconds=self.args.max_latency))
                self.post_start_callback()
                while not self.simulation_finished:
                    time.sleep(0.2)

        except Exception as error:
            if not self.simulation_finished:
                self.print(f"Error: Failed to run the simulation:\n\t" + str(error) + "\n")
                sys.exit(1)


    def stop(self):
        self.simulation_finished = True

if __name__ == "__main__":
    import sdl_render_camera

    parser = CommandLineArgs()
    args = parser.parse_args()
    # Constructor does not connect to the proxies.
    with RunnerApplication(args, sdl_render_camera.sdl_render_image_callback, network_error_callback, simulation_status_callback) as runner_application:
        g_runner_object = runner_application
        sdl_render_camera.g_runner_object = g_runner_object

        # Register step callback functions
        g_runner_object.pre_start_callback = lambda *args: print("PreStart called")
        g_runner_object.post_start_callback = lambda *args: print("PostStart called")
        g_runner_object.pre_step_callback = lambda *args: print("PreStep called")
        g_runner_object.post_step_callback = lambda *args: print("PostStep called")

        # Initialize connects to the proxies.
        g_runner_object.initialize()
        g_runner_object.run_simulation()
        sdl_render_camera.close_render_thread()

