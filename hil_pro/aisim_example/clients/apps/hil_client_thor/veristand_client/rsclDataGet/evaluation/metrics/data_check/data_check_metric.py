from dataclasses import dataclass
from pathlib import Path
from typing import List, Dict, Any, Optional
from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import count_field, mean_field, min_field, max_field, first_field, last_field, custom_field
import numpy as np


@dataclass
class DataCheckResult(BaseMetricResult):
    """Metric评估评估结果"""

    # 定义字段 - 根据具体需求添加
    # custom_field_1: float = mean_field(default=0.0)
    # custom_field_2: int = count_field(default=0)


class DataCheckMetric(BaseMetric[DataCheckResult]):
    """Metric评估评估系统"""

    RESULT_TYPE = DataCheckResult
    DESC = "Metric评估"
    TOPICS = [
        "/perception/fusion/object",
        "/perception/nv_cameras/object",
        "/perception/center_camera_fov120/object",
        "/perception/center_camera_fov120/object_model",
        "/tap/as_cmd",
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
        "/perception/center_camera_fov120/object": [
            "timestamp",
            "frameTimestampNs",
            "header.time.nanoSec",
        ],
        "/perception/center_camera_fov120/object_model": [
            "timestamp",
            "frameTimestampNs",
            "header.time.nanoSec",
        ],
        "/tap/as_cmd": [
            "header.seq",
            "lgsf.aebStatus",
            "lgsf.aebReq",
            "lgsf.aebTarDec",
            "lgsf.lgsfTarget.posX",
            "lgsf.lgsfTarget.posY",
            "lgsf.lgsfTarget.spdX",
            "lgsf.lgsfTarget.spdY",
            "lgsf.fcwMode",
            "lgsf.fcwStatus",
        ],
    }

    CHARTS = {}

    def eval(self) -> DataCheckResult:
        """
        执行评估逻辑

        Returns:
            评估结果
        """

        fusion_object = self.table("/perception/fusion/object", remapping=True)
        nv_cameras_object = self.table("/perception/nv_cameras/object", remapping=True)
        center_camera_fov120_object = self.table("/perception/center_camera_fov120/object", remapping=True)
        center_camera_fov120_object_model = self.table("/perception/center_camera_fov120/object_model", remapping=True)
        tap_as_cmd = self.table("/tap/as_cmd", remapping=True)

        fusion_object["frame_interval"] = fusion_object["timestamp"].diff() * 1e-6
        nv_cameras_object["frame_interval"] = nv_cameras_object["timestamp"].diff() * 1e-6
        center_camera_fov120_object["frame_interval"] = center_camera_fov120_object["timestamp"].diff() * 1e-6
        center_camera_fov120_object_model["frame_interval"] = (
            center_camera_fov120_object_model["timestamp"].diff() * 1e-6
        )
        tap_as_cmd["frame_interval"] = tap_as_cmd["timestamp"].diff() * 1e-6

        def calc_frame_fps_sliding_window(df, time_col="timestamp", window_sec=1.0, fps_col="frame_fps"):
            if df is None or df.empty or time_col not in df.columns:
                return df
            times = df[time_col].values
            window_ns = int(window_sec * 1e9)
            n = len(times)
            fps_array = np.zeros(n)
            left = 0
            for right in range(n):
                curr_time = times[right]
                window_start = curr_time - window_ns
                # 移动左指针，窗口左端大于等于window_start
                while left < right and times[left] < window_start:
                    left += 1
                count_in_window = right - left + 1
                fps_array[right] = count_in_window / window_sec

            df["time_s"] = (df[time_col] - self.dataset.time_start) * 1e-9
            df[fps_col] = fps_array
            return df

        fusion_object = calc_frame_fps_sliding_window(
            fusion_object, time_col="timestamp", window_sec=1.0, fps_col="frame_fps"
        )
        nv_cameras_object = calc_frame_fps_sliding_window(
            nv_cameras_object, time_col="timestamp", window_sec=1.0, fps_col="frame_fps"
        )
        center_camera_fov120_object = calc_frame_fps_sliding_window(
            center_camera_fov120_object, time_col="timestamp", window_sec=1.0, fps_col="frame_fps"
        )
        center_camera_fov120_object_model = calc_frame_fps_sliding_window(
            center_camera_fov120_object_model, time_col="timestamp", window_sec=1.0, fps_col="frame_fps"
        )
        tap_as_cmd = calc_frame_fps_sliding_window(
            tap_as_cmd, time_col="timestamp", window_sec=1.0, fps_col="frame_fps"
        )
        self.add_chart(fusion_object, "fusion_object", x="time_s", y=["frame_interval", "frame_fps"])
        self.add_chart(nv_cameras_object, "nv_cameras_object", x="time_s", y=["frame_interval", "frame_fps"])
        self.add_chart(
            center_camera_fov120_object, "center_camera_fov120_object", x="time_s", y=["frame_interval", "frame_fps"]
        )
        self.add_chart(
            center_camera_fov120_object_model,
            "center_camera_fov120_object_model",
            x="time_s",
            y=["frame_interval", "frame_fps"],
        )

        self.add_chart(tap_as_cmd, "tap_as_cmd_frame_interval", x="time_s", y=["frame_interval"])
        self.add_chart(tap_as_cmd, "tap_as_cmd_frame_fps", x="time_s", y=["frame_fps"])

        result = self.create_result(
            passed=True,
        )

        return result
