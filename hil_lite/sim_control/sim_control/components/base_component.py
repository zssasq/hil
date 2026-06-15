from abc import ABC, abstractmethod
from typing import List, Any, Dict
from threading import Thread
from queue import Queue
import time
import traceback
import pygame


class BaseComponent(ABC):
    @abstractmethod
    def start(self) -> bool:
        pass

    @abstractmethod
    def stop(self) -> bool:
        pass


class SyncComponent(BaseComponent):
    """
    Sync Component 同步组件，用户主动调用 tick 更新数据

    tick 时数据被放入到一个队列中
    component 使用独立的线程，从队列中读取数据并处理
    """

    def __init__(self, config: Dict[str, Any] = None) -> None:
        self._thread: Thread = None
        self.queue = Queue()
        self.config = config
        self._is_running: bool = False
        self.on_init()

    @abstractmethod
    def on_init(self) -> bool:
        pass

    @abstractmethod
    def on_tick(self, data: Any) -> Any:
        """
        处理具体的逻辑
        """
        pass

    @abstractmethod
    def on_stop(self) -> bool:
        pass

    def start(self) -> bool:
        if self._is_running:
            return True
        self._is_running = True
        self._thread = Thread(target=self._thread_work)
        self._thread.start()

    def tick(self, data: Any) -> None:
        self.queue.put(data)

    def stop(self) -> bool:
        if not self._is_running:
            return True
        if not self.on_stop():
            return False
        assert self._thread.is_alive()
        self.queue.put(None)
        self._is_running = False
        self._thread.join()
        return True

    def _thread_work(self) -> None:
        while self._is_running:
            try:
                recv = self.queue.get()
                if recv is None:
                    break

                self.on_tick(recv)
                self.queue.task_done()
            except Exception as e:
                pass


class TimerComponent(BaseComponent):
    """
    Timer Component 使用线程按照一定的频率运行

    用户实现 on_tick 处理具体的业务逻辑
    """

    def __init__(self, config: Dict[str, Any] = None, deps: Any = None) -> None:
        self._thread: Thread = None
        self.config = config
        self._is_running: bool = False
        self._fps = config.get("fps", 10.0)
        self._deps = deps
        self._name = config.get("name", self.__class__.__name__)
        self._clock = pygame.time.Clock()
        self.on_init()

    @abstractmethod
    def on_init(self) -> bool:
        pass

    @abstractmethod
    def on_tick(self, ts: float) -> None:
        """
        处理具体的逻辑
        """
        pass

    @abstractmethod
    def on_stop(self) -> bool:
        pass

    def start(self) -> bool:
        if self._is_running:
            return True
        self._is_running = True
        self._thread = Thread(target=self._thread_work, name=self._name)
        self._thread.start()

    def stop(self) -> bool:
        if not self._is_running:
            return True
        if not self.on_stop():
            return False
        if self._thread.is_alive():
            self._is_running = False
            self._thread.join()

        return True

    def _thread_work(self) -> None:
        while self._is_running:
            try:
                self.on_tick(time.time())
            except Exception as e:
                traceback.print_exc()
                pass

            elapsed_time = self._clock.tick_busy_loop(self._fps)
            # elapsed_time = self._clock.tick(self._fps)
            print(f"{self._name} cost (ms) : {elapsed_time}")
