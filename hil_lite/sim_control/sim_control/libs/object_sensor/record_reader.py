import importlib
from typing import Any, TypeVar, Iterator
from io import FileIO
import json

from pydantic import BaseModel

T = TypeVar("T", bound=BaseModel)


class RecordReader:
    def __init__(self, filename: str) -> None:
        self._filename = filename
        self._file: FileIO = None

    def __iter__(self) -> Iterator[T]:
        self.open()
        return self

    def __next__(self) -> T:
        if self._file is None:
            raise ValueError("File is not open. Call open() before iterating.")
        line = self._file.readline()
        if line:
            line = line.strip()

            data_loaded = json.loads(line)
            module_name = data_loaded["module"]
            class_name = data_loaded["type"]
            model_data = data_loaded["data"]

            # 动态导入模块和类定义
            module = importlib.import_module(module_name)
            model_class = getattr(module, class_name)

            return model_class(**model_data)
        else:
            raise StopIteration

    def open(self):
        if self._file is None:
            self._file = open(self._filename, "r")

    def close(self):
        if self._file:
            self._file.close()
            self._file = None

    def __enter__(self):
        """支持 with 语法，自动打开文件"""
        self.open()
        return self

    def __exit__(self, exc_type, exc_val, exc_tb):
        """支持 with 语法，自动关闭文件"""
        self.close()
