from dataclasses import dataclass
from typing import Optional

from evaluation.core import BaseMetric, BaseMetricResult
from evaluation.core.field import count_field, mean_field, max_field, min_field


@dataclass
class AESESAResult(BaseMetricResult):
    """AES ESA 评估结果"""

    # 基础信息
    aes_active: bool = False
    esa_active: bool = False

    # 统计信息
    total_frames: int = count_field(default=0)
    aes_active_frames: int = count_field(default=0)
    esa_active_frames: int = count_field(default=0)


class AESESAMetric(BaseMetric[AESESAResult]):
    """AES 和 ESA 激活评估系统"""

    RESULT_TYPE = AESESAResult
    DESC = "AES 和 ESA 激活评估"
    TOPICS = ["/mcu/control_platform/udp", "/mcu/vehicle", "/perception/fusion/object"]

    TABLES = {
        "/mcu/control_platform/udp": [
            "header.seq",
            "CA_Data.AES_ESA.AES_ESA_ActiveFlag",
            "CA_Data.AES_ESA.AES_ESA_Mode",
        ],
        "/perception/fusion/object": [
            "timestamp",
            "perceptionObjectList.trackId",
            "perceptionObjectList.motionInfo.center.x",
            "perceptionObjectList.motionInfo.center.y",
            "perceptionObjectList.motionInfo.velocity.x",
        ],
        "/mcu/vehicle": ["flWheelSpdMps"],
    }

    CHARTS = {
        "AES_ESA_ActiveFlag": ["AES_ESA_ActiveFlag"],
        "AES_ESA_Mode": ["AES_ESA_Mode"],
        "relativeDistance": ["center.x", "center.y"],
        "speed_mps": ["flWheelSpdMps", "velocity.x"],
    }

    def eval(self) -> AESESAResult:
        """执行评估逻辑"""
        # 1. 检查数据是否存在
        if not self.dataset:
            return self.eval_error("Dataset not loaded")

        # 2. 获取数据
        try:
            control_udp_table = self.table("/mcu/control_platform/udp", remapping=True)
            fusion_object_table = self.table("/perception/fusion/object", remapping=True)
            mcu_vehicle_table = self.table("/mcu/vehicle", remapping=True)

        except Exception as e:
            return self.eval_error(f"Failed to load data: {str(e)}")

        # 3. 检查数据质量
        if control_udp_table.empty:
            return self.eval_error("/mcu/control_platform/udp data is empty.")

        if fusion_object_table.empty:
            self.add_warning("/perception/fusion/object data is empty.")

        if mcu_vehicle_table.empty:
            self.add_warning("/mcu/vehicle data is empty,speed calculation may not be accurate.")

        # 4. 检查必需字段
        required_fields = ["AES_ESA_ActiveFlag", "AES_ESA_Mode"]
        for field in required_fields:
            if field not in control_udp_table.columns:
                return self.eval_error(f"Required field not found: {field}")

        # 5. 执行计算逻辑
        aes_active_frames = 0
        esa_active_frames = 0
        try:
            # 检查AES和ESA状态
            aes_status = (control_udp_table["AES_ESA_ActiveFlag"] == 1) & (control_udp_table["AES_ESA_Mode"] == 4)
            esa_status = (control_udp_table["AES_ESA_ActiveFlag"] == 1) & (control_udp_table["AES_ESA_Mode"] == 5)

            aes_active = bool(aes_status.any())
            esa_active = bool(esa_status.any())

            # 计算统计信息
            total_frames = len(control_udp_table)
            aes_active_frames = int(aes_status.sum())
            esa_active_frames = int(esa_status.sum())

        except Exception as e:
            return self.eval_error(f"Computation failed: {str(e)}")

        # 6. 创建并返回结果
        result = self.create_result(
            passed=True,
            aes_active=aes_active,
            esa_active=esa_active,
            total_frames=total_frames,
            aes_active_frames=aes_active_frames,
            esa_active_frames=esa_active_frames,
        )

        return result
