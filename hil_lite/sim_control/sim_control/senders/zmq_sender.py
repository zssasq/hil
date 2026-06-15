from typing import Any
from dataclasses import dataclass
import zmq

from sim_control.senders.base_sender import BaseSender, SenderConfig


class ZmqSenderConfig(SenderConfig):
    port: int = 0


class ZmqSender(BaseSender):
    def __init__(self, config: ZmqSenderConfig) -> None:
        super().__init__(config)
        self._context: zmq.Context[zmq.Socket[bytes]] = zmq.Context()
        self._socket: zmq.socket.Socket = None

    def open(self) -> bool:
        if self._socket:
            return True
        config: ZmqSenderConfig = self.config
        bind_addr = f"tcp://*:{config.port}"
        socket = self._context.socket(zmq.PUB)
        socket.setsockopt(zmq.LINGER, 0)
        socket.setsockopt(zmq.SNDHWM, 10)
        socket.bind(bind_addr)
        self._socket = socket
        return True

    def close(self) -> bool:
        if not self._socket:
            return True
        self._socket.close()
        self._context.destroy()
        self._socket = None
        return True

    def send(self, data: bytes) -> bool:
        if not self._socket:
            return False
        self._socket.send(data)
        return True

    def __del__(self):
        self.close()
