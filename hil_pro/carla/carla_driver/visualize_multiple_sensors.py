#!/usr/bin/env python

# Copyright (c) 2020 Computer Vision Center (CVC) at the Universitat Autonoma de
# Barcelona (UAB).
#
# This work is licensed under the terms of the MIT license.
# For a copy, see <https://opensource.org/licenses/MIT>.

"""
Script that render multiple sensors in the same pygame window

By default, it renders four cameras, one LiDAR and one Semantic LiDAR.
It can easily be configure for any different number of sensors. 
To do that, check lines 290-308.
"""
import os
import carla
import argparse
import random
from typing import Dict, Any
import json

try:
    import pygame
    from pygame.locals import K_ESCAPE
    from pygame.locals import K_q
except ImportError:
    raise RuntimeError("cannot import pygame, make sure pygame package is installed")

from carla_driver.common.timer import CustomTimer
from carla_driver.sensor_manager import (
    CameraSensorManager,
    LidarSensorManager,
    RadarSensorManager,
)
from carla_driver.sender import SenderManager


def load_config(config_file: str) -> Dict[str, Any]:
    with open(config_file, "r") as fp:
        json_config = json.load(fp)
    return json_config


class DisplayManager:
    def __init__(self, grid_size, window_size):
        pygame.init()
        pygame.font.init()
        self.display = pygame.display.set_mode(window_size, pygame.HWSURFACE | pygame.DOUBLEBUF)

        self.grid_size = grid_size
        self.window_size = window_size
        self.sensor_list = []

    def get_window_size(self):
        return [int(self.window_size[0]), int(self.window_size[1])]

    def get_display_size(self):
        return [
            int(self.window_size[0] / self.grid_size[1]),
            int(self.window_size[1] / self.grid_size[0]),
        ]

    def get_display_offset(self, gridPos):
        dis_size = self.get_display_size()
        return [int(gridPos[1] * dis_size[0]), int(gridPos[0] * dis_size[1])]

    def add_sensor(self, sensor):
        self.sensor_list.append(sensor)

    def get_sensor_list(self):
        return self.sensor_list

    def render(self):
        if not self.render_enabled():
            return

        for s in self.sensor_list:
            s.render()

        pygame.display.flip()

    def destroy(self):
        for s in self.sensor_list:
            s.destroy()

    def render_enabled(self):
        return self.display != None


def run_simulation(args, client):
    """This function performed one test run using the args parameters
    and connecting to the carla client passed.
    """

    display_manager = None
    vehicle = None
    vehicle_list = []
    timer = CustomTimer()
    sender_manager = SenderManager()

    try:
        # Getting the world and
        world = client.get_world()
        original_settings = world.get_settings()

        if args.sync:
            traffic_manager = client.get_trafficmanager(8000)
            settings = world.get_settings()
            traffic_manager.set_synchronous_mode(True)
            settings.synchronous_mode = True
            settings.fixed_delta_seconds = 0.05
            world.apply_settings(settings)

        # Instanciating the vehicle to which we attached the sensors
        bp = world.get_blueprint_library().filter("charger_2020")[0]
        vehicle = world.spawn_actor(bp, random.choice(world.get_map().get_spawn_points()))
        vehicle_list.append(vehicle)
        vehicle.set_autopilot(True)

        # Display Manager organize all the sensors an its display in a window
        # If can easily configure the grid and the total window size
        display_manager = DisplayManager(grid_size=[3, 4], window_size=[args.width, args.height])

        # Then, SensorManager can be used to spawn RGBCamera, LiDARs and SemanticLiDARs as needed
        # and assign each of them to a grid position,
        config_path = os.path.join(os.path.dirname(__file__), "config")
        config_file = os.path.join(config_path, "default.json")
        configs = load_config(config_file)

        sensor_attrs_file = os.path.join(config_path, "sensor_attr.json")
        sensors_attrs = load_config(sensor_attrs_file)

        # configs 只能用于初始化 sender
        for k, sensor_config in configs.items():
            sensor_attrs = sensors_attrs.get(k)
            sensor_id = sensor_attrs.get("camera_idx")
            if "camera" in k:
                CameraSensorManager(
                    world,
                    display_manager,
                    vehicle,
                    sender_manager,
                    sensor_config,
                    sensor_attrs,
                    sensor_id,
                )
            elif "lidar" in k:
                LidarSensorManager(
                    world,
                    display_manager,
                    vehicle,
                    sender_manager,
                    sensor_config,
                    sensor_attrs,
                    sensor_id,
                )
            elif "radar" in k:
                RadarSensorManager(
                    world,
                    display_manager,
                    vehicle,
                    sender_manager,
                    sensor_config,
                    sensor_attrs,
                    sensor_id,
                )

        sender_manager.Start()
        # Simulation loop
        call_exit = False
        time_init_sim = timer.time()
        while True:
            # Carla Tick
            if args.sync:
                world.tick()
            else:
                world.wait_for_tick()

            # Render received data
            display_manager.render()

            for event in pygame.event.get():
                if event.type == pygame.QUIT:
                    call_exit = True
                elif event.type == pygame.KEYDOWN:
                    if event.key == K_ESCAPE or event.key == K_q:
                        call_exit = True
                        break

            if call_exit:
                break

    finally:
        if display_manager:
            display_manager.destroy()

        client.apply_batch([carla.command.DestroyActor(x) for x in vehicle_list])

        world.apply_settings(original_settings)

        sender_manager.Stop()
        sender_manager.Join()


def main():
    argparser = argparse.ArgumentParser(description="CARLA Sensor tutorial")
    argparser.add_argument(
        "--host",
        metavar="H",
        default="127.0.0.1",
        help="IP of the host server (default: 127.0.0.1)",
    )
    argparser.add_argument(
        "-p",
        "--port",
        metavar="P",
        default=2000,
        type=int,
        help="TCP port to listen to (default: 2000)",
    )
    argparser.add_argument("--sync", action="store_true", help="Synchronous mode execution")
    argparser.add_argument(
        "--async", dest="sync", action="store_false", help="Asynchronous mode execution"
    )
    argparser.set_defaults(sync=True)
    argparser.add_argument(
        "--res",
        metavar="WIDTHxHEIGHT",
        default="1280x720",
        help="window resolution (default: 1280x720)",
    )

    args = argparser.parse_args()

    args.width, args.height = [int(x) for x in args.res.split("x")]

    try:
        client = carla.Client(args.host, args.port)
        client.set_timeout(5.0)

        run_simulation(args, client)

    except KeyboardInterrupt:
        print("\nCancelled by user. Bye!")


if __name__ == "__main__":

    main()
