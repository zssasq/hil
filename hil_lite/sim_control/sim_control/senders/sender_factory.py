from typing import Any, Dict

from sim_control.senders.base_sender import BaseSender
from sim_control.senders.zmq_sender import ZmqSender, ZmqSenderConfig


class SenderFactory:
    @staticmethod
    def create_sender(config: Dict[str, Any]) -> BaseSender:
        if config.get("type") == "zmq":
            return ZmqSender(ZmqSenderConfig(**config))
        return None
