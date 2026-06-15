from pydantic import BaseModel, Field


# 从 senseauto-config 中加载
class CameraSensorConfig(BaseModel):
    camera_name: str = Field(default="")
    index: int = Field(default=0)
    width: int = Field(default=0)
    height: int = Field(default=0)
    origin_width: int = Field(default=0)
    origin_height: int = Field(default=0)
    fps: float = Field(default=20)
