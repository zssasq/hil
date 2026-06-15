import json
import time
from dataclasses import dataclass, asdict
from typing import List, Optional


@dataclass
class Poi:
    poiId: str
    name: str
    lon: float
    lat: float


@dataclass
class RoutePayload:
    destPoi: Poi
    viaPois: Optional[List[Poi]] = None


@dataclass
class Message:
    command: str
    timestamp: int
    payload: dict

    def to_json(self) -> str:
        """序列化为 JSON 字符串"""
        return json.dumps(asdict(self), ensure_ascii=False)


@dataclass
class ResponseMsg:
    response_type : str
    response_command : str
    response_code : int
    response_msg : str
    response_timestamp : int

    @classmethod
    def is_success(cls, data: bytes) -> bool:
        """
        判断接收到的字节流中 response_code 是否等于 0
        """
        try:
            decoded = data.decode("utf-8")
            msg = json.loads(decoded)
            return msg.get("code") == 0
        except Exception as e:
            print("解析失败：", e)
            return False
