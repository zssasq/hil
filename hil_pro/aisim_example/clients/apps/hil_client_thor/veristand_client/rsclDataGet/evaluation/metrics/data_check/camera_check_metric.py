from dataclasses import dataclass
from pathlib import Path
from typing import List, Dict, Any, Optional
from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import count_field, mean_field, min_field, max_field, first_field, last_field, custom_field


@dataclass
class CameraChcekResult(BaseMetricResult):
    """Metric评估结果"""

    # 定义字段 - 根据具体需求添加
    # custom_field_1: float = mean_field(default=0.0)
    # custom_field_2: int = count_field(default=0)


class CameraChcekMetric(BaseMetric[CameraChcekResult]):
    """Metric评估系统"""

    RESULT_TYPE = CameraChcekResult
    DESC = "Camera Frame Time Check"
    TOPICS = [
        "/sensor/camera/center_camera_fov120/encode",
        "/sensor/camera/center_camera_fov30/encode",
        "/sensor/camera/left_front_camera/encode",
        "/sensor/camera/left_rear_camera/encode",
        "/sensor/camera/rear_camera/encode",
        "/sensor/camera/right_front_camera/encode",
        "/sensor/camera/right_rear_camera/encode",
        "/sensor/camera/front_camera_fov195/encode",
        "/sensor/camera/left_camera_fov195/encode",
        "/sensor/camera/rear_camera_fov195/encode",
        "/sensor/camera/right_camera_fov195/encode",
    ]

    TABLES = {
        "/sensor/camera/center_camera_fov120/encode": [],
        "/sensor/camera/center_camera_fov30/encode": [],
        "/sensor/camera/left_front_camera/encode": [],
        "/sensor/camera/left_rear_camera/encode": [],
        "/sensor/camera/rear_camera/encode": [],
        "/sensor/camera/right_front_camera/encode": [],
        "/sensor/camera/right_rear_camera/encode": [],
        "/sensor/camera/front_camera_fov195/encode": [],
        "/sensor/camera/left_camera_fov195/encode": [],
        "/sensor/camera/rear_camera_fov195/encode": [],
        "/sensor/camera/right_camera_fov195/encode": [],
    }

    CHARTS = {}

    def eval(self) -> CameraChcekResult:
        """
        执行评估逻辑

        Returns:
            评估结果
        """

        result = self.create_result(
            passed=True,
        )

        for idx, topic in enumerate(self.TOPICS):

            try:
                data = self.table(topic, remapping=True)
            except Exception as e:
                self.logger.error(f"Failed to get table {topic}: {e}")
                continue

            col_name = topic.split("/")[-2]
            data[col_name] = idx

            h, w = data.iloc[0]["height"], data.iloc[0]["width"]
            self.logger.info(f"topic: {topic}, image size: {w}x{h}")

            self.add_chart(data, "timestamp", x="timestamp", y=[col_name], mode="scatter")
            self.add_chart(data, "nanoSec", x="nanoSec", y=[col_name], mode="scatter")
            self.add_chart(data, "sendTime", x="sendTime", y=[col_name], mode="scatter")

        return result
