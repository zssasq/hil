from pydantic import BaseModel
from typing import Any, TypeVar
from datetime import datetime
import os
import json
from threading import RLock

T = TypeVar("T", bound=BaseModel)


class RecordWriter:
    def __init__(self, filename: str = None) -> None:
        if filename is None:
            tmp_filename = f"object_sensor_{datetime.now().strftime('%Y-%m-%d-%H-%M-%S')}.log"
            self.filename = os.path.join("/tmp", "sim_control", tmp_filename)
        else:
            self.filename = filename

        data_dir = os.path.dirname(self.filename)
        os.makedirs(data_dir, exist_ok=True)

        self._file = open(self.filename, "w")

        self._lock = RLock()

    def record(self, model: T) -> None:
        d_type = type(model)
        if d_type is BaseModel:
            raise TypeError("Expected a subclass of BaseModel, not BaseModel itself.")

        data = {"type": d_type.__name__, "module": d_type.__module__, "data": model.model_dump()}
        with self._lock:
            self._file.write(json.dumps(data) + "\n")

    def close(self):
        if not self._file.closed:
            self._file.close()

    def __del__(self):
        self.close()
