from abc import ABC, abstractmethod

from time import time_ns
from numpy.typing import NDArray

from carla_driver.camera_image import RawData


class BaseSensor(ABC):

    @abstractmethod
    def read_data(self, data: NDArray) -> bytes:
        pass

    def read_raw_data(self, data: bytes) -> RawData:
        res_data = RawData()
        res_data.data = data
        res_data.cap_len = len(data)
        res_data.time_ns = time_ns()
        res_data.request_ns = time_ns()
        return res_data
