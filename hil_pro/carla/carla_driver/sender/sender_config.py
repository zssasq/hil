from pydantic import BaseModel, Field


class CameraSenderConfig(BaseModel):
    name: str = Field(default="")
    ip: str = Field(default="")
    port: int = Field(default=0)
