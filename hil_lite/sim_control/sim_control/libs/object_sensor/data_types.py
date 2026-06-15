from typing import Dict, Any, List, Optional

from pydantic import BaseModel, Field

import numpy as np


class Vector3D(BaseModel):
    x: float = Field(default=0.0)
    y: float = Field(default=0.0)
    z: float = Field(default=0.0)

    def __array__(self):
        return np.array([self.x, self.y, self.z])

    def __str__(self) -> str:
        return f"Vecotr3D ({self.x}, {self.y}, {self.z})"

    def norm(self) -> float:
        return np.linalg.norm([self.x, self.y, self.z])

    def norm_2d(self) -> float:
        return np.linalg.norm([self.x, self.y])

    def squared_norm_2d(self) -> float:
        return self.x**2 + self.y**2


class ObjectItem(BaseModel):
    # data record
    timestamp_ns: int = Field(default=0)

    id: int = Field(default=0)
    # object detect
    label: int = Field(default=0)
    sub_type: int = Field(default=0)
    type_confidence: float = Field(default=1.0)
    exist_confidence: float = Field(default=1.0)
    occlusion_status: int = Field(default=0)
    # track
    track_id: int = Field(default=0)
    track_age_s: float = Field(default=1.0)
    track_status: int = Field(default=2)
    last_measure_ns: int = Field(default=0)

    bbox: Vector3D = Field(default=Vector3D())
    # motion status
    location_vcs: Vector3D = Field(default=Vector3D())
    rotation_vcs: Vector3D = Field(default=Vector3D())
    rotation_rate_vcs: Vector3D = Field(default=Vector3D())

    vel_vcs_ms: Vector3D = Field(default=Vector3D())
    accl_vcs_mss: Vector3D = Field(default=Vector3D())
    jerk_vcs_ms3: Vector3D = Field(default=Vector3D())

    vel_yaw: float = Field(default=0.0)
    vel_yaw_rate: float = Field(default=0.0)

    motion_status: int = Field(default=0)

    # walker attr
    w_on_bike: bool = Field(default=False)

    hist: Optional[List] = Field(default=None)
