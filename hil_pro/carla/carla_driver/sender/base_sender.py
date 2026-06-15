from abc import ABC, abstractmethod

from typing import List
import traceback
from threading import Thread, Lock
from queue import Queue

from carla_driver.common.frame_rate import FrameRate
from carla_driver.camera_image import RawData


class BaseSender(ABC):
    def __init__(self, topic_name: str = "") -> None:
        self._is_ready = False
        self._is_start = False
        self._lock = Lock()
        self._queue = Queue(10)
        self._topic_name = topic_name
        self._enable_thread = False
        self._thread: Thread = None
        self._frame_rate = FrameRate()

    def Start(self) -> bool:
        if not self._is_ready:
            return False
        self._enable_thread = True
        self._is_start = True
        self._thread = Thread(target=self.thead_worker, name=self._topic_name)
        self._thread.start()
        self._frame_rate.start()
        return True

    def Stop(self) -> bool:
        if not self._is_ready:
            return False
        self._enable_thread = False
        self._queue.put(None)
        return True

    def Join(self) -> None:
        if not self._is_ready:
            return False
        if not self._is_start:
            return True
        self._thread.join()
        self._is_start = False
        return True

    def SetData(self, data: RawData):
        self._queue.put(data)

    @abstractmethod
    def Send(self, data: RawData) -> None:
        pass

    def is_ready(self) -> bool:
        return self._is_ready

    def is_stop(self) -> bool:
        return not self._enable_thread

    def thead_worker(self) -> None:
        while self._enable_thread:
            try:
                data = self._queue.get()
                self._queue.task_done()
                self.Send(data)
                self._frame_rate.update()
                fps = self._frame_rate.calculate_fps()
                print(
                    f"{self._topic_name} frame: {self._frame_rate.frame_count}, fps: {fps:.4f}",
                )
                if data is None:
                    break

            except Exception as e:
                print(e)
                traceback.print_exc()

            # print(self._topic_name + " send data ")

    def __del__(self):
        self.Stop()
        self.Join()
