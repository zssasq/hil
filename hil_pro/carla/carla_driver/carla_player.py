from typing import Dict, Any

import json


def load_config(config_file: str) -> Dict[str, Any]:
    with open(config_file, "r") as fp:
        json_config = json.load(fp)

    return json_config


# 读取 default.json 获取 sensor 的 meta data
# 读取 传感器配置参数，用来初始化传感器


class SensorFactory:
    @classmethod
    def create_sensors(config: Dict[str, Any]):

        for k, sensr_config in config.items():
            if "camera" in k:
                camera_config = sensr_config

    def create_camera(config, attrs):
        # CameraSensor
        # SensorManager
        # 且二者要关联起来
        # Sendor 关联
        pass
