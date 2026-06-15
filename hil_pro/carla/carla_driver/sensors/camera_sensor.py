import numpy as np
from numpy.typing import NDArray

from time import time_ns
import carla_driver.camera_image as im
from .base_sensor import BaseSensor
from .sensor_config import CameraSensorConfig


class CameraSensor(BaseSensor):
    def __init__(self, config: CameraSensorConfig) -> None:
        super().__init__()

        self._config = config

    def read_data(self, data: NDArray) -> bytes:
        header = im.CameraHeader(
            image_format=im.ImageFormat.HEVC,
            crc32=0xFFFF,
        )
        header.sync.sync0 = 0xAA
        header.sync.sync1 = 0xBB
        header.idx = self._config.index
        header.width = self._config.width
        header.height = self._config.height
        header.send_time_ns = time_ns()
        header.exposure_time_ns = time_ns()
        header.data_len = data.nbytes

        return header.pack() + data.tobytes()
