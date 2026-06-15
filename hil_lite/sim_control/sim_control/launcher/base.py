from typing import Union, List, Iterable as IterableT, Optional
from collections.abc import Iterable
from abc import ABC, abstractmethod
from pydantic import BaseModel, Field
from enum import IntEnum


CMD = Union[str, IterableT[str]]

CONTAINER_NAME = "j6e_x86"


class Status(IntEnum):
    ready = 0
    pending = 1
    starting = 2
    running = 3
    terminating = 4
    terminated = 5
    success = 6
    failed = 7


class TestCase(BaseModel):
    name: str = Field(default="")
    is_record: bool = Field(default=False)


class TestCaseRunner(ABC):
    @abstractmethod
    def start(self, testcase: TestCase) -> None:
        pass

    @abstractmethod
    def stop(self) -> None:
        pass


class BaseComponent(ABC):
    @abstractmethod
    def check_status(self) -> None:
        pass

    @abstractmethod
    def start(self) -> None:
        pass

    @abstractmethod
    def stop(self) -> None:
        pass


class CommonComponent(BaseModel, BaseComponent):
    name: str = Field()
    status: Status = Field(default=Status.ready)

    parent: Optional["CommonComponent"] = Field(default=None, exclude=True)
    children: Optional[List["CommonComponent"]] = Field(default=None)
