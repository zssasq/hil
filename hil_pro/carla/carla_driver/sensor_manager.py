from abc import ABC, abstractmethod
import numpy as np
from typing import Dict, Any
import carla
import pygame
import cv2

from carla_driver.common.timer import CustomTimer
from carla_driver.sender import BaseSender, CameraSender, SenderManager
from carla_driver.sender.camera_sender import CameraSenderConfig
from carla_driver.sensors.camera_sensor import (
    BaseSensor,
    CameraSensor,
    CameraSensorConfig,
)
from carla_driver.utils import hash_string, get_ip_list


class SensorManager(ABC):

    def __init__(
        self,
        world,
        display_man,
        attached,
        sender_manager: SenderManager,
        meta_config: Dict[str, Any],
        sensor_options: Dict[str, Any],
        sensor_id: int,
    ):
        self.surface = None
        self.world = world
        self.display_man = display_man
        self.display_pos = (sensor_id // 4, sensor_id % 4)

        transform = carla.Transform(
            carla.Location(**(sensor_options.get("location"))),
            carla.Rotation(**(sensor_options.get("rotation"))),
        )

        self.sensor = self.init_sensor(transform, attached, sensor_options)
        self.sensor_options = sensor_options
        self.timer = CustomTimer()

        self.sender: BaseSender = self.init_sender(meta_config, sensor_options)
        self.data_sensor: BaseSensor = self.init_data_sensor(sensor_options)
        self.sender_manager = sender_manager
        self.sender_manager.AddSender(self.sender)

        self.time_processing = 0.0
        self.tics_processing = 0

        self.display_man.add_sensor(self)

    def get_carla_sensor(self):
        return self.sensor

    def get_data_sensor(self):
        return self.data_sensor

    def render(self):
        if self.surface is not None:
            offset = self.display_man.get_display_offset(self.display_pos)
            self.display_man.display.blit(self.surface, offset)

    def destroy(self):
        self.sensor.destroy()

    @abstractmethod
    def init_sensor(self, transform, attached, sensor_options):
        pass

    @abstractmethod
    def save_data(self, frame_data) -> None:
        pass

    @abstractmethod
    def init_sender(self, config: Dict[str, Any]) -> BaseSender:
        pass

    @abstractmethod
    def init_data_sensor(self, options: Dict[str, Any]) -> BaseSensor:
        pass


class CameraSensorManager(SensorManager):
    def init_sender(self, config: Dict[str, Any], options: Dict[str, Any]) -> BaseSender:
        topic_name = config.get("sensor_name")
        port = config.get("param").get("port", 0)
        ip = config.get("param").get("ip")
        sender_config = CameraSenderConfig(name=topic_name)

        if port == 0:
            sender_config.ip = get_ip_list()[0]
            sender_config.port = hash_string(topic_name)
        else:
            sender_config.ip = ip
            sender_config.port = port

        size = options.get("size", {"width": 0, "height": 0})
        origin_size = options.get("origin_size")
        camera_config = CameraSensorConfig(
            index=options.get("camera_idx"),
            fps=options.get("fps", 20),
            width=size["width"],
            height=size["height"],
            origin_width=origin_size["width"],
            origin_height=origin_size["height"],
            camera_name=topic_name,
        )
        sender = CameraSender(sender_config, camera_config)
        return sender

    def init_data_sensor(self, options: Dict[str, Any]) -> BaseSensor:
        camera_idx = options.get("camera_idx")
        size = options.get("size", {"width": 0, "height": 0})
        origin_size = options.get("origin_size")
        sensor_config = CameraSensorConfig(
            index=camera_idx,
            width=size["width"],
            height=size["height"],
            origin_width=origin_size["width"],
            origin_height=origin_size["height"],
        )
        sensor = CameraSensor(sensor_config)
        return sensor

    def init_sensor(self, transform, attached, sensor_options):
        camera_bp = self.world.get_blueprint_library().find("sensor.camera.rgb")
        origin_size = sensor_options.get("origin_size")
        params = dict(sensor_options.get("params"))
        params.update(
            {
                "image_size_x": str(origin_size["width"]),
                "image_size_y": str(origin_size["height"]),
                "sensor_tick": str(1 / sensor_options.get("fps", 20)),
            }
        )
        for key in params:
            camera_bp.set_attribute(key, params[key])

        camera = self.world.spawn_actor(camera_bp, transform, attach_to=attached)
        camera.listen(self.save_data)

        return camera

    def save_data(self, frame_data):
        t_start = self.timer.time()

        frame_data.convert(carla.ColorConverter.Raw)
        array = np.frombuffer(frame_data.raw_data, dtype=np.dtype("uint8"))
        array = np.reshape(array, (frame_data.height, frame_data.width, 4))
        array = array[:, :, :3]
        array = array[:, :, ::-1]

        if self.display_man.render_enabled():
            disp_size = self.display_man.get_display_size()
            image = cv2.resize(array, disp_size)
            self.surface = pygame.surfarray.make_surface(image.swapaxes(0, 1))

        if self.data_sensor and self.sender:
            data = self.data_sensor.read_data(array)
            raw_data = self.data_sensor.read_raw_data(data)
            self.sender.SetData(raw_data)

        t_end = self.timer.time()
        self.time_processing += t_end - t_start
        self.tics_processing += 1
        return super().save_data(frame_data)


class LidarSensorManager(SensorManager):
    def init_sensor(self, transform, attached, sensor_options):
        lidar_bp = self.world.get_blueprint_library().find("sensor.lidar.ray_cast")
        lidar_bp.set_attribute("range", "100")
        lidar_bp.set_attribute(
            "dropoff_general_rate",
            lidar_bp.get_attribute("dropoff_general_rate").recommended_values[0],
        )
        lidar_bp.set_attribute(
            "dropoff_intensity_limit",
            lidar_bp.get_attribute("dropoff_intensity_limit").recommended_values[0],
        )
        lidar_bp.set_attribute(
            "dropoff_zero_intensity",
            lidar_bp.get_attribute("dropoff_zero_intensity").recommended_values[0],
        )

        for key in sensor_options:
            lidar_bp.set_attribute(key, sensor_options[key])

        lidar = self.world.spawn_actor(lidar_bp, transform, attach_to=attached)

        lidar.listen(self.save_data)

        return lidar

    def save_data(self, frame_data):
        t_start = self.timer.time()

        disp_size = self.display_man.get_display_size()
        lidar_range = 2.0 * float(self.sensor_options["range"])

        points = np.frombuffer(frame_data.raw_data, dtype=np.dtype("f4"))
        points = np.reshape(points, (int(points.shape[0] / 4), 4))
        lidar_data = np.array(points[:, :2])
        lidar_data *= min(disp_size) / lidar_range
        lidar_data += (0.5 * disp_size[0], 0.5 * disp_size[1])
        lidar_data = np.fabs(lidar_data)  # pylint: disable=E1111
        lidar_data = lidar_data.astype(np.int32)
        lidar_data = np.reshape(lidar_data, (-1, 2))
        lidar_img_size = (disp_size[0], disp_size[1], 3)
        lidar_img = np.zeros((lidar_img_size), dtype=np.uint8)

        lidar_img[tuple(lidar_data.T)] = (255, 255, 255)

        if self.display_man.render_enabled():
            self.surface = pygame.surfarray.make_surface(lidar_img)

        t_end = self.timer.time()
        self.time_processing += t_end - t_start
        self.tics_processing += 1


class RadarSensorManager(SensorManager):
    def init_sensor(self, transform, attached, sensor_options):
        radar_bp = self.world.get_blueprint_library().find("sensor.other.radar")
        for key in sensor_options:
            radar_bp.set_attribute(key, sensor_options[key])

        radar = self.world.spawn_actor(radar_bp, transform, attach_to=attached)
        radar.listen(self.save_data)

        return radar

    def save_data(self, frame_data):
        t_start = self.timer.time()
        points = np.frombuffer(frame_data.raw_data, dtype=np.dtype("f4"))
        points = np.reshape(points, (len(frame_data), 4))

        t_end = self.timer.time()
        self.time_processing += t_end - t_start
        self.tics_processing += 1
