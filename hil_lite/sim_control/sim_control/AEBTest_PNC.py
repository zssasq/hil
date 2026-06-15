#!/usr/bin/env python

# Copyright (c) SenseAuto
#
"""
Welcome to CARLA manual control.

Use ARROWS or WASD keys for control.

    W            : throttle
    S            : brake
    A/D          : steer left/right
    Q            : toggle reverse
    Space        : hand-brake
    P            : toggle autopilot
    M            : toggle manual transmission
    ,/.          : gear up/down
    CTRL + W     : toggle constant velocity mode at 60 km/h

    L            : toggle next light type
    SHIFT + L    : toggle high beam
    Z/X          : toggle right/left blinker
    I            : toggle interior light

    TAB          : change sensor position
    ` or N       : next sensor
    [1-9]        : change to sensor [1-9]
    G            : toggle radar visualization
    C            : change weather (Shift+C reverse)
    Backspace    : change vehicle

    O            : open/close all doors of vehicle
    T            : toggle vehicle's telemetry

    V            : Select next map layer (Shift+V reverse)
    B            : Load current selected map layer (Shift+B to unload)

    R            : toggle recording images to disk

    CTRL + R     : toggle recording of simulation (replacing any previous)
    CTRL + P     : start replaying last recorded simulation
    CTRL + +     : increments the start time of the replay by 1 second (+SHIFT = 10 seconds)
    CTRL + -     : decrements the start time of the replay by 1 second (+SHIFT = 10 seconds)

    F1           : toggle HUD
    H/?          : toggle help
    ESC          : quit
"""

from __future__ import print_function

import os
import sys
import argparse
import datetime
import logging
import math
import random
import weakref
import time
import traceback

import carla
import pygame
from typing import List

from sim_control import configs as conf
from sim_control.libs.object_sensor import ObjectSenor
from sim_control.components.base_component import TimerComponent
from sim_control.components.bev_object_component import BevObjectComponent
from sim_control.components.fusion_object_component import FusionObjectComponent
from sim_control.components.fusion_lane_component import FusionLaneComponent
from sim_control.components.veh_dynamic_component import VehDynamicComponent

# for local debug without J6E
from sim_control.components.mock_vehicle_component import MockVehicleComponent
from sim_control.carla_components.camera_manager import CameraManager
from sim_control.carla_components.keyboard_controller import DuralController
from sim_control.carla_components.trafic_manager import TrafficConfig, TrafficManager
from sim_control.carla_components.utils import (
    get_actor_blueprints,
    get_actor_display_name,
    find_weather_presets,
)
from sim_control.agent_input import agent_constant_spd_set
from sim_control.read_input import parse_spd_loc
from agents.navigation.global_route_planner import GlobalRoutePlanner
from agents.navigation.controller import VehiclePIDController, PIDLongitudinalController
from agents.tools.misc import (
    draw_waypoints,
    distance_vehicle,
    vector,
    is_within_distance,
    get_speed,
)

# ==============================================================================
# -- World ---------------------------------------------------------------------
# ==============================================================================


class World(object):
    def __init__(self, carla_client, carla_world, hud, args):
        self.client = carla_client
        self.world = carla_world
        self.sync = args.sync
        self.rolename = "hero"
        self.actor_role_name = args.rolename
        try:
            self.map = self.world.get_map()
        except RuntimeError as error:
            print("RuntimeError: {}".format(error))
            print("  The server could not send the OpenDRIVE (.xodr) file:")
            print("  Make sure it exists, has the same name of your town, and is correct.")
            sys.exit(1)
        self.hud = hud
        self.player = None
        self.gnss_sensor = None
        self.imu_sensor = None
        self.radar_sensor = None
        self.camera_manager = None
        self._weather_presets = find_weather_presets()
        self._weather_index = 0
        self._gamma = args.gamma
        self.restart()
        self.world.on_tick(hud.on_world_tick)
        self.recording_enabled = False
        self.recording_start = 0
        self.constant_velocity_enabled = False
        self.show_vehicle_telemetry = False
        self.doors_are_open = False
        self.current_map_layer = 0
        self.map_layer_names = [
            carla.MapLayer.NONE,
            carla.MapLayer.Buildings,
            carla.MapLayer.Decals,
            carla.MapLayer.Foliage,
            carla.MapLayer.Ground,
            carla.MapLayer.ParkedVehicles,
            carla.MapLayer.Particles,
            carla.MapLayer.Props,
            carla.MapLayer.StreetLights,
            carla.MapLayer.Walls,
            carla.MapLayer.All,
        ]
        self._sampling_resolution = 2.0
        self.global_planner = GlobalRoutePlanner(self.map, self._sampling_resolution)

    def set_init_spd(self, spd):
        self.player.set_target_velocity(spd)

    def spawn_target_vehicle(self, distance=20.0):
        # 获取自车的位置和朝向
        ego_transform = self.player.get_transform()
        ego_location = ego_transform.location
        ego_rotation = ego_transform.rotation

        # 获取车辆蓝图
        vehicle_blueprint = self.world.get_blueprint_library().filter("vehicle.*")[1]

        car_num = 2
        for i in range(car_num):

            # 计算目标车的位置
            forward_vector = ego_rotation.get_forward_vector()
            target_location = ego_location + forward_vector * (distance + 1 * i)
            # 设置目标车的生成点
            target_transform = carla.Transform(target_location, ego_rotation)

            # 尝试生成目标车
            target_vehicle = self.world.try_spawn_actor(vehicle_blueprint, target_transform)

            while target_vehicle is None:
                distance += 5
                target_location = ego_location + forward_vector * distance
                target_transform = carla.Transform(target_location, ego_rotation)
                target_vehicle = self.world.try_spawn_actor(vehicle_blueprint, target_transform)

        # 尝试生成小孩
        child_blueprint = self.world.get_blueprint_library().filter("walker.pedestrian.*")[0]
        transform = target_transform
        # Calculate the new transform for the child model
        forward_vector = transform.get_forward_vector()
        transform.location = transform.location + forward_vector * 5
        transform.rotation = carla.Rotation(yaw=0)
        spawn_point = carla.Transform(location=transform.location, rotation=carla.Rotation(yaw=0))
        child_actor = self.world.try_spawn_actor(child_blueprint, spawn_point)

        while child_actor is None:
            distance += 5
            transform.location = transform.location + forward_vector * 5
            spawn_point = carla.Transform(
                location=transform.location, rotation=carla.Rotation(yaw=0)
            )
            child_actor = self.world.try_spawn_actor(child_blueprint, spawn_point)

        return target_vehicle

    def cal_target_route(self, vehicle=None, lanechange="left", target_dis=20):
        # 实例化道路规划模块
        grp = GlobalRoutePlanner(self.map, 2)
        # 获取npc车辆当前所在的waypoint
        current_location = vehicle.get_transform().location
        current_waypoint = self.map.get_waypoint(current_location)
        # 选择变道方向
        if "left" in lanechange:
            target_org_waypoint = current_waypoint.get_left_lane()
        elif "right" in lanechange:
            target_org_waypoint = current_waypoint.get_right_lane()
        elif "No" in lanechange:
            target_org_waypoint = current_waypoint

        # 获取终点的位置
        target_location = target_org_waypoint.next(target_dis)[0].transform.location
        # 根据起点和重点生成规划路径
        route = grp.trace_route(current_location, target_location)

        return route

    def draw_target_line(self, waypoints):
        # 获取世界和调试助手
        debug = self.world.debug
        # 设置绘制参数
        life_time = 60.0  # 点和线将持续显示的时间（秒）
        color = carla.Color(255, 0, 0)
        thickness = 0.3  # 线的厚度
        for i in range(len(waypoints) - 1):
            debug.draw_line(
                waypoints[i][0].transform.location + carla.Location(z=0.5),
                waypoints[i + 1][0].transform.location + carla.Location(z=0.5),
                thickness=thickness,
                color=color,
                life_time=life_time,
            )

    def draw_current_point(self, current_point):
        self.world.debug.draw_point(current_point, size=0.1, color=carla.Color(r=255), life_time=60)

    def tarce_route(self, ego_init_pos, ego_tar_pos):
        # 定义起点和终点的位置

        start_location = carla.Location(x=ego_init_pos[0], y=ego_init_pos[1], z=ego_init_pos[2])
        # end_location = carla.Location(x=300, y=129.5, z=0)
        end_location = carla.Location(x=ego_tar_pos[0], y=ego_tar_pos[1], z=ego_tar_pos[2])

        # 获取起点和终点的航路点
        start_waypoint = self.map.get_waypoint(start_location)
        end_waypoint = self.map.get_waypoint(end_location)

        # 创建全局路径规划器
        grp = GlobalRoutePlanner(self.map, sampling_resolution=0.5)
        # 规划路径
        trace = grp.trace_route(start_waypoint.transform.location, end_waypoint.transform.location)

        # 获取路径规划结果
        route = trace
        return route

    def pure_pursuit_control(self, veh_pos, ref_point, l_d):

        L = 2.98
        alpha = math.atan2(ref_point[1] - veh_pos[1], ref_point[0] - veh_pos[0])
        delta = math.atan2(2 * L * l_d * math.sin(alpha), l_d)
        delta = delta * 21 / 540
        if delta >= 0:
            delta_out = min(0.8, delta)
        else:
            delta_out = max(-0.8, delta)
        return -delta_out

    def restart(self):
        self.player_max_speed = 1.589
        self.player_max_speed_fast = 3.713
        # Keep same camera config if the camera manager exists.
        cam_index = self.camera_manager.index if self.camera_manager is not None else 0
        cam_pos_index = (
            self.camera_manager.transform_index if self.camera_manager is not None else 0
        )

        # Get the ego vehicle
        while self.player is None:
            print("Waiting for the ego vehicle...")
            time.sleep(1)
            possible_vehicles = self.world.get_actors().filter("vehicle.*")
            for vehicle in possible_vehicles:
                if vehicle.attributes["role_name"] == self.rolename:
                    print("Ego vehicle found")
                    self.player = vehicle
                    break

        self.player_name = self.player.type_id

        # waypoint_list = self.set_init_pos(8, -1)
        # ego_spawn_point = waypoint_list[0]
        # # blueprint = get_actor_blueprints(self.world, 'vehicle.mercedes.coupe_2020') [0]
        # blueprint = self.world.get_blueprint_library().filter("vehicle.*")[0]

        # blueprint.set_attribute("role_name", self.actor_role_name)
        # if blueprint.has_attribute("terramechanics"):
        #     blueprint.set_attribute("terramechanics", "true")
        # if blueprint.has_attribute("color"):
        #     color = random.choice(blueprint.get_attribute("color").recommended_values)
        #     blueprint.set_attribute("color", color)
        # if blueprint.has_attribute("driver_id"):
        #     driver_id = random.choice(blueprint.get_attribute("driver_id").recommended_values)
        #     blueprint.set_attribute("driver_id", driver_id)
        # if blueprint.has_attribute("is_invincible"):
        #     blueprint.set_attribute("is_invincible", "true")
        # # set the max speed
        # if blueprint.has_attribute("speed"):
        #     self.player_max_speed = float(blueprint.get_attribute("speed").recommended_values[1])
        #     self.player_max_speed_fast = float(
        #         blueprint.get_attribute("speed").recommended_values[2]
        #     )

        # # Spawn the player.
        # if self.player is not None:
        #     self.destroy()
        #     # self.player = self.world.try_spawn_actor(blueprint, conf.ego_spawn_point)
        #     self.player = self.world.try_spawn_actor(blueprint, ego_spawn_point)
        #     self.show_vehicle_telemetry = False
        #     self.modify_vehicle_physics(self.player)
        # while self.player is None:
        #     if not self.map.get_spawn_points():
        #         print("There are no spawn points available in your map/town.")
        #         print("Please add some Vehicle Spawn Point to your UE4 scene.")
        #         sys.exit(1)
        #     # self.player = self.world.try_spawn_actor(blueprint, conf.ego_spawn_point)
        #     self.player = self.world.spawn_actor(blueprint, ego_spawn_point.transform)
        #     self.show_vehicle_telemetry = False
        #     self.modify_vehicle_physics(self.player)
        #     # self.player.set_target_velocity(carla.Vector3D(0,-10,0))

        # Set up the sensors.
        self.gnss_sensor = GnssSensor(self.player)
        self.imu_sensor = IMUSensor(self.player)
        self.camera_manager = CameraManager(self.player, self.hud, self._gamma)
        self.camera_manager.transform_index = cam_pos_index
        self.camera_manager.set_sensor(cam_index, notify=False)
        actor_type = get_actor_display_name(self.player)
        self.hud.notification(actor_type)

        self.traffic_manager = TrafficManager(
            self.client, self.world, TrafficConfig(sync_mode=self.sync)
        )

        # components
        self.object_sonsor = ObjectSenor(self.world)
        object_component_deps = {"object_sensor": self.object_sonsor}
        self.components: List[TimerComponent] = [
            FusionLaneComponent(conf.fusion_lane_config, self.player),
            FusionObjectComponent(conf.fusion_object_config, object_component_deps),
            BevObjectComponent(conf.bev_object_config, object_component_deps),
        ]
        for comp in self.components:
            comp.start()

        if self.sync:
            self.world.tick()
        else:
            self.world.wait_for_tick()

        self.traffic_manager.start()

    def next_weather(self, reverse=False):
        self._weather_index += -1 if reverse else 1
        self._weather_index %= len(self._weather_presets)
        preset = self._weather_presets[self._weather_index]
        self.hud.notification("Weather: %s" % preset[1])
        self.player.get_world().set_weather(preset[0])

    def next_map_layer(self, reverse=False):
        self.current_map_layer += -1 if reverse else 1
        self.current_map_layer %= len(self.map_layer_names)
        selected = self.map_layer_names[self.current_map_layer]
        self.hud.notification("LayerMap selected: %s" % selected)

    def load_map_layer(self, unload=False):
        selected = self.map_layer_names[self.current_map_layer]
        if unload:
            self.hud.notification("Unloading map layer: %s" % selected)
            self.world.unload_map_layer(selected)
        else:
            self.hud.notification("Loading map layer: %s" % selected)
            self.world.load_map_layer(selected)

    def toggle_radar(self):
        if self.radar_sensor is None:
            self.radar_sensor = RadarSensor(self.player)
        elif self.radar_sensor.sensor is not None:
            self.radar_sensor.sensor.destroy()
            self.radar_sensor = None

    def modify_vehicle_physics(self, actor):
        # If actor is not a vehicle, we cannot use the physics control
        try:
            physics_control = actor.get_physics_control()
            physics_control.use_sweep_wheel_collision = True
            actor.apply_physics_control(physics_control)
        except Exception:
            pass

    def tick(self, clock):
        self.hud.tick(self, clock)

    def render(self, display):
        self.camera_manager.render(display)
        self.hud.render(display)

    def destroy_sensors(self):
        self.camera_manager.sensor.destroy()
        self.camera_manager.sensor = None
        self.camera_manager.index = None

    def destroy(self):
        for comp in self.components:
            comp.stop()

        self.traffic_manager.destory()
        self.traffic_manager = None

        if self.radar_sensor is not None:
            self.toggle_radar()
        sensors = [
            self.camera_manager.sensor,
            self.gnss_sensor.sensor,
            self.imu_sensor.sensor,
        ]
        for sensor in sensors:
            if sensor is not None:
                sensor.stop()
                sensor.destroy()
        if self.player is not None:
            self.player.destroy()


# ==============================================================================
# -- HUD -----------------------------------------------------------------------
# ==============================================================================


class HUD(object):
    def __init__(self, width, height):
        self.dim = (width, height)
        font = pygame.font.Font(pygame.font.get_default_font(), 20)
        font_name = "courier" if os.name == "nt" else "mono"
        fonts = [x for x in pygame.font.get_fonts() if font_name in x]
        default_font = "ubuntumono"
        mono = default_font if default_font in fonts else fonts[0]
        mono = pygame.font.match_font(mono)
        self._font_mono = pygame.font.Font(mono, 12 if os.name == "nt" else 14)
        self._notifications = FadingText(font, (width, 40), (0, height - 40))
        self.help = HelpText(pygame.font.Font(mono, 16), width, height)
        self.server_fps = 0
        self.frame = 0
        self.simulation_time = 0
        self._show_info = True
        self._info_text = []
        self._server_clock = pygame.time.Clock()

        self._show_ackermann_info = False
        self._ackermann_control = carla.VehicleAckermannControl()

    def on_world_tick(self, timestamp):
        self._server_clock.tick()
        self.server_fps = self._server_clock.get_fps()
        self.frame = timestamp.frame
        self.simulation_time = timestamp.elapsed_seconds

    def tick(self, world, clock):
        self._notifications.tick(world, clock)
        if not self._show_info:
            return
        t = world.player.get_transform()
        v = world.player.get_velocity()
        c = world.player.get_control()
        compass = world.imu_sensor.compass
        heading = "N" if compass > 270.5 or compass < 89.5 else ""
        heading += "S" if 90.5 < compass < 269.5 else ""
        heading += "E" if 0.5 < compass < 179.5 else ""
        heading += "W" if 180.5 < compass < 359.5 else ""

        vehicles = world.world.get_actors().filter("vehicle.*")
        self._info_text = [
            "Server:  % 16.0f FPS" % self.server_fps,
            "Client:  % 16.0f FPS" % clock.get_fps(),
            "",
            "Vehicle: % 20s" % get_actor_display_name(world.player, truncate=20),
            "Map:     % 20s" % world.map.name.split("/")[-1],
            "Simulation time: % 12s" % datetime.timedelta(seconds=int(self.simulation_time)),
            "",
            "Speed:   % 15.0f km/h" % (3.6 * math.sqrt(v.x**2 + v.y**2 + v.z**2)),
            "Compass:% 17.0f\N{DEGREE SIGN} % 2s" % (compass, heading),
            "Accelero: (%5.1f,%5.1f,%5.1f)" % (world.imu_sensor.accelerometer),
            "Gyroscop: (%5.1f,%5.1f,%5.1f)" % (world.imu_sensor.gyroscope),
            "Location:% 20s" % ("(% 5.3f, % 5.3f)" % (t.location.x, t.location.y)),
            "",
        ]
        if isinstance(c, carla.VehicleControl):
            self._info_text += [
                ("Throttle:", c.throttle, 0.0, 1.0),
                ("Steer:", c.steer, -1.0, 1.0),
                ("Brake:", c.brake, 0.0, 1.0),
                ("Reverse:", c.reverse),
                ("Hand brake:", c.hand_brake),
                ("Manual:", c.manual_gear_shift),
                "Gear:        %s" % {-1: "R", 0: "N"}.get(c.gear, c.gear),
            ]
            if self._show_ackermann_info:
                self._info_text += [
                    "",
                    "Ackermann Controller:",
                    "  Target speed: % 8.0f km/h" % (3.6 * self._ackermann_control.speed),
                ]
        elif isinstance(c, carla.WalkerControl):
            self._info_text += [("Speed:", c.speed, 0.0, 5.556), ("Jump:", c.jump)]

        if len(vehicles) > 1:
            self._info_text += ["Nearby vehicles:"]
            distance = lambda l: math.sqrt(
                (l.x - t.location.x) ** 2 + (l.y - t.location.y) ** 2 + (l.z - t.location.z) ** 2
            )
            vehicles = [
                (distance(x.get_location()), x) for x in vehicles if x.id != world.player.id
            ]
            for d, vehicle in sorted(vehicles, key=lambda vehicles: vehicles[0]):
                if d > 200.0:
                    break
                vehicle_type = get_actor_display_name(vehicle, truncate=22)
                vel = math.sqrt(vehicle.get_velocity().x ** 2 + vehicle.get_velocity().y ** 2) * 3.6
                self._info_text.append("% 4.1fm %s,  %2.6f kph " % (d, vehicle_type, vel))

    def show_ackermann_info(self, enabled):
        self._show_ackermann_info = enabled

    def update_ackermann_control(self, ackermann_control):
        self._ackermann_control = ackermann_control

    def toggle_info(self):
        self._show_info = not self._show_info

    def notification(self, text, seconds=2.0):
        self._notifications.set_text(text, seconds=seconds)

    def error(self, text):
        self._notifications.set_text("Error: %s" % text, (255, 0, 0))

    def render(self, display):
        if self._show_info:
            info_surface = pygame.Surface((220, self.dim[1]))
            info_surface.set_alpha(100)
            display.blit(info_surface, (0, 0))
            v_offset = 4
            bar_h_offset = 100
            bar_width = 106
            for item in self._info_text:
                if v_offset + 18 > self.dim[1]:
                    break
                if isinstance(item, list):
                    if len(item) > 1:
                        points = [
                            (x + 8, v_offset + 8 + (1.0 - y) * 30) for x, y in enumerate(item)
                        ]
                        pygame.draw.lines(display, (255, 136, 0), False, points, 2)
                    item = None
                    v_offset += 18
                elif isinstance(item, tuple):
                    if isinstance(item[1], bool):
                        rect = pygame.Rect((bar_h_offset, v_offset + 8), (6, 6))
                        pygame.draw.rect(display, (255, 255, 255), rect, 0 if item[1] else 1)
                    else:
                        rect_border = pygame.Rect((bar_h_offset, v_offset + 8), (bar_width, 6))
                        pygame.draw.rect(display, (255, 255, 255), rect_border, 1)
                        f = (item[1] - item[2]) / (item[3] - item[2])
                        if item[2] < 0.0:
                            rect = pygame.Rect(
                                (bar_h_offset + f * (bar_width - 6), v_offset + 8),
                                (6, 6),
                            )
                        else:
                            rect = pygame.Rect((bar_h_offset, v_offset + 8), (f * bar_width, 6))
                        pygame.draw.rect(display, (255, 255, 255), rect)
                    item = item[0]
                if item:  # At this point has to be a str.
                    surface = self._font_mono.render(item, True, (255, 255, 255))
                    display.blit(surface, (8, v_offset))
                v_offset += 18
        self._notifications.render(display)
        self.help.render(display)


# ==============================================================================
# -- FadingText ----------------------------------------------------------------
# ==============================================================================


class FadingText(object):
    def __init__(self, font, dim, pos):
        self.font = font
        self.dim = dim
        self.pos = pos
        self.seconds_left = 0
        self.surface = pygame.Surface(self.dim)

    def set_text(self, text, color=(255, 255, 255), seconds=2.0):
        text_texture = self.font.render(text, True, color)
        self.surface = pygame.Surface(self.dim)
        self.seconds_left = seconds
        self.surface.fill((0, 0, 0, 0))
        self.surface.blit(text_texture, (10, 11))

    def tick(self, _, clock):
        delta_seconds = 1e-3 * clock.get_time()
        self.seconds_left = max(0.0, self.seconds_left - delta_seconds)
        self.surface.set_alpha(500.0 * self.seconds_left)

    def render(self, display):
        display.blit(self.surface, self.pos)


# ==============================================================================
# -- HelpText ------------------------------------------------------------------
# ==============================================================================


class HelpText(object):
    """Helper class to handle text output using pygame"""

    def __init__(self, font, width, height):
        lines = __doc__.split("\n")
        self.font = font
        self.line_space = 18
        self.dim = (780, len(lines) * self.line_space + 12)
        self.pos = (0.5 * width - 0.5 * self.dim[0], 0.5 * height - 0.5 * self.dim[1])
        self.seconds_left = 0
        self.surface = pygame.Surface(self.dim)
        self.surface.fill((0, 0, 0, 0))
        for n, line in enumerate(lines):
            text_texture = self.font.render(line, True, (255, 255, 255))
            self.surface.blit(text_texture, (22, n * self.line_space))
            self._render = False
        self.surface.set_alpha(220)

    def toggle(self):
        self._render = not self._render

    def render(self, display):
        if self._render:
            display.blit(self.surface, self.pos)


# ==============================================================================
# -- GnssSensor ----------------------------------------------------------------
# ==============================================================================


class GnssSensor(object):
    def __init__(self, parent_actor):
        self.sensor = None
        self._parent = parent_actor
        self.lat = 0.0
        self.lon = 0.0
        world = self._parent.get_world()
        bp = world.get_blueprint_library().find("sensor.other.gnss")
        self.sensor = world.spawn_actor(
            bp, carla.Transform(carla.Location(x=1.0, z=2.8)), attach_to=self._parent
        )
        # We need to pass the lambda a weak reference to self to avoid circular
        # reference.
        weak_self = weakref.ref(self)
        self.sensor.listen(lambda event: GnssSensor._on_gnss_event(weak_self, event))

    @staticmethod
    def _on_gnss_event(weak_self, event):
        self = weak_self()
        if not self:
            return
        self.lat = event.latitude
        self.lon = event.longitude


# ==============================================================================
# -- IMUSensor -----------------------------------------------------------------
# ==============================================================================


class IMUSensor(object):
    def __init__(self, parent_actor):
        self.sensor = None
        self._parent = parent_actor
        self.accelerometer = (0.0, 0.0, 0.0)
        self.gyroscope = (0.0, 0.0, 0.0)
        self.compass = 0.0
        world = self._parent.get_world()
        bp = world.get_blueprint_library().find("sensor.other.imu")
        self.sensor = world.spawn_actor(bp, carla.Transform(), attach_to=self._parent)
        # We need to pass the lambda a weak reference to self to avoid circular
        # reference.
        weak_self = weakref.ref(self)
        self.sensor.listen(lambda sensor_data: IMUSensor._IMU_callback(weak_self, sensor_data))

    @staticmethod
    def _IMU_callback(weak_self, sensor_data):
        self = weak_self()
        if not self:
            return
        limits = (-99.9, 99.9)
        self.accelerometer = (
            max(limits[0], min(limits[1], sensor_data.accelerometer.x)),
            max(limits[0], min(limits[1], sensor_data.accelerometer.y)),
            max(limits[0], min(limits[1], sensor_data.accelerometer.z)),
        )
        self.gyroscope = (
            max(limits[0], min(limits[1], math.degrees(sensor_data.gyroscope.x))),
            max(limits[0], min(limits[1], math.degrees(sensor_data.gyroscope.y))),
            max(limits[0], min(limits[1], math.degrees(sensor_data.gyroscope.z))),
        )
        self.compass = math.degrees(sensor_data.compass)


# ==============================================================================
# -- RadarSensor ---------------------------------------------------------------
# ==============================================================================


class RadarSensor(object):
    def __init__(self, parent_actor):
        self.sensor = None
        self._parent = parent_actor
        bound_x = 0.5 + self._parent.bounding_box.extent.x
        bound_y = 0.5 + self._parent.bounding_box.extent.y
        bound_z = 0.5 + self._parent.bounding_box.extent.z

        self.velocity_range = 7.5  # m/s
        world = self._parent.get_world()
        self.debug = world.debug
        bp = world.get_blueprint_library().find("sensor.other.radar")
        bp.set_attribute("horizontal_fov", str(35))
        bp.set_attribute("vertical_fov", str(20))
        self.sensor = world.spawn_actor(
            bp,
            carla.Transform(
                carla.Location(x=bound_x + 0.05, z=bound_z + 0.05),
                carla.Rotation(pitch=5),
            ),
            attach_to=self._parent,
        )
        # We need a weak reference to self to avoid circular reference.
        weak_self = weakref.ref(self)
        self.sensor.listen(lambda radar_data: RadarSensor._Radar_callback(weak_self, radar_data))

    @staticmethod
    def _Radar_callback(weak_self, radar_data):
        self = weak_self()
        if not self:
            return
        # To get a numpy [[vel, altitude, azimuth, depth],...[,,,]]:
        # points = np.frombuffer(radar_data.raw_data, dtype=np.dtype('f4'))
        # points = np.reshape(points, (len(radar_data), 4))

        current_rot = radar_data.transform.rotation
        for detect in radar_data:
            azi = math.degrees(detect.azimuth)
            alt = math.degrees(detect.altitude)
            # The 0.25 adjusts a bit the distance so the dots can
            # be properly seen
            fw_vec = carla.Vector3D(x=detect.depth - 0.25)
            carla.Transform(
                carla.Location(),
                carla.Rotation(
                    pitch=current_rot.pitch + alt,
                    yaw=current_rot.yaw + azi,
                    roll=current_rot.roll,
                ),
            ).transform(fw_vec)

            def clamp(min_v, max_v, value):
                return max(min_v, min(value, max_v))

            norm_velocity = detect.velocity / self.velocity_range  # range [-1, 1]
            r = int(clamp(0.0, 1.0, 1.0 - norm_velocity) * 255.0)
            g = int(clamp(0.0, 1.0, 1.0 - abs(norm_velocity)) * 255.0)
            b = int(abs(clamp(-1.0, 0.0, -1.0 - norm_velocity)) * 255.0)
            self.debug.draw_point(
                radar_data.transform.location + fw_vec,
                size=0.075,
                life_time=0.06,
                persistent_lines=False,
                color=carla.Color(r, g, b),
            )


# ==============================================================================
# -- game_loop() ---------------------------------------------------------------
# ==============================================================================


def game_loop(args):

    # xodr_path = "/home/stit21/Downloads/AEBcase0925_1/AEBcase0925/AEB-CSTA-LN-50-30kph.xosc"
    xodr_path = args.xosc
    conf.scene_config["xosc_path"] = xodr_path

    pygame.init()
    pygame.font.init()
    world = None
    original_settings = None

    waypoints = None
    waypoint_index = 0
    need_cal_route = True
    cut_in_flag = False
    arrive_target_point = False
    target_distance_threshold = 1  # 切换waypoint的距离
    start_sim_time = time.time()

    try:
        client = carla.Client(args.host, args.port)
        client.set_timeout(2000.0)

        # sim_world = client.load_world("Town01")
        sim_world = client.get_world()
        if args.sync:
            original_settings = sim_world.get_settings()
            settings = sim_world.get_settings()
            if not settings.synchronous_mode:
                settings.synchronous_mode = True
                settings.fixed_delta_seconds = 0.025
            sim_world.apply_settings(settings)

            traffic_manager = client.get_trafficmanager()
            traffic_manager.set_synchronous_mode(True)

        if args.autopilot and not sim_world.get_settings().synchronous_mode:
            print(
                "WARNING: You are currently in asynchronous mode and could "
                "experience some issues with the traffic simulation"
            )

        display = pygame.display.set_mode(
            (args.width, args.height), pygame.HWSURFACE | pygame.DOUBLEBUF
        )
        display.fill((0, 0, 0))
        pygame.display.flip()

        hud = HUD(args.width, args.height)
        world = World(client, sim_world, hud, args)

        # world.set_init_spd(carla.Vector3D(0, -8, 0))
        # target_id = world.spawn_target_vehicle(80)

        if args.sync:
            sim_world.tick()
        else:
            sim_world.wait_for_tick()

        clock = pygame.time.Clock()

        dural_controller = DuralController(world, False)
        veh_dynamic_component = None

        try:
            if args.no_soc:
                mock_component_deps = {"world": sim_world, "ego": world.player}
                veh_dynamic_component = MockVehicleComponent(
                    conf.veh_dynamic_config, mock_component_deps
                )
            else:
                veh_dynamic_component = VehDynamicComponent(conf.veh_dynamic_config, world.player)
            veh_dynamic_component.start()
        except Exception as e:
            print(e)
            print("[ EXPECTION ] Unable to setup threads")
            traceback.print_exc()

        spectator = sim_world.get_spectator()

        target_spd, ego_tar_loc, ego_init_pos, yawrate = parse_spd_loc(xodr_path)

        # agent = agent_constant_spd_set(world, ego_loc, target_spd)
        """
        使用agent时，使用ego_loc进行了目的地的设置，使用的方法是agent中的set destination方法
        该方法主要使用了 GlobalRoutePlanner 类进行路径规划，完成规划后，开始进行控制
        读取场景终点，将ego 当前位置作为起点，规划一条轨迹
        """
        waypoints = world.tarce_route(ego_init_pos, ego_tar_loc)
        for i in range(0, len(waypoints)):

            print("+++++++++++++waypoint++++++++++++++++++++++")
            print(
                "x:",
                waypoints[i][0].transform.location.x,
                "y",
                waypoints[i][0].transform.location.y,
            )
            print("+++++++++++++waypoint++++++++++++++++++++++")

        # planner_waypoints=world.cal_target_route(world.player,"No",10)
        # town04,直线
        # agent = agent_constant_spd_set(world, [-334.686, 9.285, 0.4], target_spd)
        # agent = agent_constant_spd_set(world, [-334.686, 16.285, 0.4], target_spd)

        # agent=agent_constant_spd_set(world,[300,129.5,0],10)

        # town01, 转弯
        # agent = agent_constant_spd_set(world,[300,129.5,0.5],30)

        # town04,转弯
        # agent=agent_constant_spd_set(world,[-400,129.5,0],20)

        # physics_control = world.player.get_physics_control()
        # physics_control.max_brake_torque = 5000
        # args_lateral_dict = {"K_P": 0.5, "K_D": 0.05, "K_I": 0.20, "dt": 1.0 / 60.0}      #
        args_lateral_dict = {"K_P": 1.5, "K_D": 0.05, "K_I": 0.50, "dt": 1.0 / 60.0}
        # args_lateral_dict = {"K_P": 1.6, "K_D": 0.05, "K_I": 10.50, "dt": 1.0 / 60.0}      # just for straight

        args_long_dict = {"K_P": 0.3, "K_D": 0.0, "K_I": 0.15, "dt": 1.0 / 60.0}
        PID = VehiclePIDController(world.player, args_lateral_dict, args_long_dict)
        steer_K_1 = 0.0
        steer_rate_limit = 100 / 60
        PP_angle_rate_limit = 100 / 60
        pp_control_K_1 = 0.0
        while True:
            if args.sync:
                sim_world.tick()
            clock.tick_busy_loop(60)

            aeb_brakedeep = veh_dynamic_component.get_ipb_brakedeep()
            aeb_flag = veh_dynamic_component.get_aeb_active()
            fcw_flag = veh_dynamic_component.get_fcw_active()

            current_location = world.player.get_transform().location
            current_waypoint = world.map.get_waypoint(current_location)
            print("++++++++++++++++++++++++++++++++++++")
            print("Current_waypoint:", current_waypoint)
            # print("next waypoint:",current_waypoint.next(5)[0].transform.location)

            print("++++++++++++++++++++++++++++++++++++")
            aim_dis = 10
            if waypoints is not None and waypoint_index < len(waypoints):
                # 获取当前目标路点
                target_waypoint = waypoints[waypoint_index + aim_dis][0]
                close_waypoint = waypoints[waypoint_index][0]
                # 获取车辆当前位置
                transform = world.player.get_transform()
                # 绘制当前运行的点
                world.draw_current_point(transform.location)
                # 计算车辆与当前目标路点的距离
                distance_to_waypoint = distance_vehicle(close_waypoint, transform)
                print("++++++++++++++planning_result++++++++++++++++++")
                print("distance_to_waypoint:", distance_to_waypoint)
                print("waypoint_index:", waypoint_index)
                print("aim_waypoint_index", waypoint_index + 10)
                print("++++++++++++++planning_result++++++++++++++++++")

                # 如果车辆距离当前路点的距离小于阈值，则更新到下一个路点
                if distance_to_waypoint < target_distance_threshold:

                    waypoint_index += 1  # 移动到下一个路点
                    if waypoint_index >= len(waypoints):
                        arrive_target_point = True
                        print("npc_vehicle had arrive target point.")
                        # print("ref:",target_waypoint)
                        break  # 如果没有更多的路点，退出循环
                else:
                    # 计算控制命令s
                    control = PID.run_step(target_spd, target_waypoint)
                    ego_vehicle_pos = [
                        world.player.get_transform().location.y,
                        world.player.get_transform().location.x,
                    ]
                    ref_point = [
                        target_waypoint.transform.location.y,
                        target_waypoint.transform.location.x,
                    ]
                    # print("ego_pos:",ego_vehicle_pos)
                    # print("tar_pos:",target_waypoint.transform.location.y,target_waypoint.transform.location.x)
                    # PP_angle=0
                    PP_angle = world.pure_pursuit_control(ego_vehicle_pos, ref_point, 0.05)
                    if abs(pp_control_K_1 - PP_angle) > PP_angle_rate_limit:
                        PP_angle_out = 0.4 * PP_angle + 0.6 * pp_control_K_1
                    else:
                        PP_angle_out = PP_angle
                    print("+++++++++++++Control+++++++++++++++")
                    print("PP_angle:", PP_angle)
                    # 应用控制命令
                    print("feedback_angle:", control.steer)
                    print("+++++++++++++Control+++++++++++++++")

                    # steer_K = 0.6 * control.steer + PP_angle_out
                    steer_K = 1.0 * control.steer + PP_angle_out  # just for straight

                    # throttle_K=control.throttle

                    # world.draw_target_line(waypoints)

                    if abs(steer_K - steer_K_1) > steer_rate_limit:
                        if steer_K - steer_K_1 > 0:
                            steer_out = steer_K_1 + steer_rate_limit
                        else:
                            steer_out = steer_K_1 - steer_rate_limit
                    else:
                        steer_out = 0.5 * steer_K + 0.5 * steer_K_1

                    if steer_out >= 0:
                        steer_out = min(steer_out, 1)
                    else:
                        steer_out = max(steer_out, -1)

                    control.steer = steer_out

                    # control.steer=PP_angle
                    world.player.apply_control(control)
                    steer_K_1 = control.steer
                    pp_control_K_1 = PP_angle

            if aeb_flag:
                print("\naeb response: ", aeb_flag, " aeb brakedeep: ", aeb_brakedeep)

                # control = agent.run_step()
                # agent.stop_constant_velocity()
                # control1=carla.VehicleControl(throttle=0.0,brake=1.0)
                control1 = dural_controller.aeb_control(world, aeb_brakedeep)
                world.player.apply_control(control1)

                aeb_actived_flg = True

                # agent.set_target_speed(0)
                print("ego decel in braking in 1: ", world.player.get_acceleration().x)
                print("ego velocity in braking in 1: ", world.player.get_velocity().x)
                print("ego gear in braking in 1:", dural_controller._control.gear)

            else:
                pass
                # dural_controller.parse_events(client, world, clock, args.sync)
                # control = agent.run_step()
                # control.manual_gear_shift = False
                # world.player.apply_control(control)

                print("ego decel in braking in 2: ", world.player.get_acceleration().x)
                print("ego decel in braking in 2: ", world.player.get_velocity().x)

            if fcw_flag:
                world.hud.notification(
                    "\n                                  FCW Actived,level=%d" % fcw_flag, seconds=2
                )

            transform = world.player.get_transform()
            spectator.set_transform(
                carla.Transform(
                    transform.location + carla.Location(z=80), carla.Rotation(pitch=-90)
                )
            )

            world.tick(clock)
            world.render(display)
            pygame.display.flip()

    finally:
        if veh_dynamic_component is not None:
            veh_dynamic_component.stop()

        if original_settings:
            sim_world.apply_settings(original_settings)

        if world and world.recording_enabled:
            client.stop_recorder()

        if world is not None:
            world.destroy()

        # can_model.stop()
        # can_model.join()

        pygame.quit()


# ==============================================================================
# -- main() --------------------------------------------------------------------
# ==============================================================================


def main():
    argparser = argparse.ArgumentParser(description="CARLA Manual Control Client")
    argparser.add_argument(
        "-v",
        "--verbose",
        action="store_true",
        dest="debug",
        help="print debug information",
    )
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
    argparser.add_argument("-a", "--autopilot", action="store_true", help="enable autopilot")
    argparser.add_argument(
        "--res",
        metavar="WIDTHxHEIGHT",
        default="800x600",
        help="window resolution (default: 1280x720)",
    )

    argparser.add_argument(
        "--rolename",
        metavar="NAME",
        default="hero",
        help='actor role name (default: "hero")',
    )
    argparser.add_argument(
        "--gamma",
        default=2.2,
        type=float,
        help="Gamma correction of the camera (default: 2.2)",
    )
    argparser.add_argument(
        "--sync",
        action="store_true",
        default=True,
        help="Activate synchronous mode execution",
    )

    argparser.add_argument(
        "--no-soc",
        action="store_true",
        help="Activate synchronous mode execution",
    )

    argparser.add_argument(
        "--xosc",
        default="",
        help="run xosc file",
    )

    args = argparser.parse_args()

    args.width, args.height = [int(x) for x in args.res.split("x")]

    log_level = logging.DEBUG if args.debug else logging.INFO
    logging.basicConfig(format="%(levelname)s: %(message)s", level=log_level)

    logging.info("listening to server %s:%s", args.host, args.port)

    print(__doc__)

    try:

        game_loop(args)

    except KeyboardInterrupt:
        print("\nCancelled by user. Bye!")


if __name__ == "__main__":

    main()
