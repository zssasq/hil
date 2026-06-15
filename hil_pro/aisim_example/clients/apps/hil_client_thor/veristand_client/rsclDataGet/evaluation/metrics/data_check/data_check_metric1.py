from dataclasses import dataclass
from pathlib import Path
from typing import List, Dict, Any, Optional
from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import count_field, mean_field, min_field, max_field, first_field, last_field, custom_field


@dataclass
class DataCheckResult1(BaseMetricResult):
    """Metric评估评估结果"""

    # 定义字段 - 根据具体需求添加
    # custom_field_1: float = mean_field(default=0.0)
    # custom_field_2: int = count_field(default=0)


class DataCheckMetric1(BaseMetric[DataCheckResult1]):
    """Metric评估评估系统"""

    RESULT_TYPE = DataCheckResult1
    DESC = "Metric评估"
    TOPICS = [
        "/perception/fusion/object",
        "/perception/nv_cameras/object",
    ]

    TABLES = {
        "/perception/fusion/object": [
            "timestamp",
            "frameTimestampNs",
            "header.time.nanoSec",
        ],
        "/perception/nv_cameras/object": [
            "timestamp",
            "frameTimestampNs",
            "header.time.nanoSec",
        ],
    }

    CHARTS = {}

    def eval(self) -> DataCheckResult1:
        """
        执行评估逻辑

        Returns:
            评估结果
        """

        fusion_object = self.table("/perception/fusion/object", remapping=True)
        nv_cameras_object = self.table("/perception/nv_cameras/object", remapping=True)

        # 如果 interval 大于 100，则重置为0
        fusion_object["frame_interval"] = fusion_object["timestamp"].diff() * 1e-6
        # fusion_object.loc[fusion_object['frame_interval'] > 100, 'frame_interval'] = 100

        nv_cameras_object["frame_interval"] = nv_cameras_object["timestamp"].diff() * 1e-6
        nv_cameras_object.loc[nv_cameras_object["frame_interval"] > 200, "frame_interval"] = 200

        self.add_chart(fusion_object, "fusion_object", y=["frame_interval"])
        self.add_chart(nv_cameras_object, "nv_cameras_object", y=["frame_interval"])

        result = self.create_result(
            passed=True,
        )

        return result
