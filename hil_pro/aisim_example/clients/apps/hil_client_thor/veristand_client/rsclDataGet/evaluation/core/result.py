from typing import Protocol, Dict, Any, List, Optional
from dataclasses import dataclass, fields, field, asdict
from datetime import datetime


class MetricResult(Protocol):
    """Metric 结果协议"""

    def to_dict(self) -> Dict[str, Any]:
        """转换为字典"""
        ...

    @classmethod
    def get_aggregation_configs(cls) -> Dict[str, Dict[str, Any]]:
        """获取聚合配置"""
        ...


@dataclass
class BaseMetricResult:
    """基础 Metric 结果类"""

    metric_name: str
    dataset_name: str

    execution_time: float = field(default=0.0)
    passed: Optional[bool] = field(default=None)
    timestamp: int = field(default_factory=lambda: int(datetime.now().timestamp() * 1000))
    error_messages: List[str] = field(default_factory=list)
    warning_messages: List[str] = field(default_factory=list)

    def to_dict(self) -> Dict[str, Any]:
        """转换为字典"""
        result = {}
        for field in fields(self):
            value = getattr(self, field.name)
            if isinstance(value, datetime):
                result[field.name] = value.isoformat()
            else:
                result[field.name] = value
        return result

    @classmethod
    def get_aggregation_configs(cls) -> Dict[str, Dict[str, Any]]:
        """获取聚合配置"""
        configs = {}
        for field in fields(cls):
            metadata = field.metadata
            if "agg_type" in metadata:
                configs[field.name] = {"agg_type": metadata["agg_type"], "agg_func": metadata.get("agg_func")}
        return configs


@dataclass
class EvaluationResult:
    dataset_name: str
    passed: Optional[bool] = field(default=None)
    result: List[BaseMetricResult] = field(default_factory=list)
    error_messages: List[str] = field(default_factory=list)

    def to_dict(self) -> Dict[str, Any]:
        return asdict(self)
