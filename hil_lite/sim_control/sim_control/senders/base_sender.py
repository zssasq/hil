from typing import Any
from abc import ABC, abstractmethod
from pydantic import BaseModel


class SenderConfig(BaseModel):
    type: str


class BaseSender(ABC):
    def __init__(self, config: Any) -> None:
        self.config = config

    @abstractmethod
    def open(self) -> bool:
        pass

    @abstractmethod
    def close(self) -> bool:
        pass

    @abstractmethod
    def send(self, data: Any) -> bool:
        pass
