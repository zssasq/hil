from typing import List, Dict, Any, TypeVar, Generic, Type, Union, Optional
from dataclasses import fields
import statistics
from collections import Counter

from evaluation.core.result import BaseMetricResult

T = TypeVar("T", bound=BaseMetricResult)


class GenericAggregator(Generic[T]):
    """泛型聚合器"""

    def __init__(self, result_type: Type[T]):
        self.result_type = result_type
        self.aggregation_functions = {
            "count": self._count,
            "sum": self._sum,
            "mean": self._mean,
            "median": self._median,
            "min": self._min,
            "max": self._max,
            "std": self._std,
            "first": self._first,
            "last": self._last,
        }

    def aggregate_results(self, results: List[T]) -> Dict[str, Any]:
        """聚合结果列表"""
        if not results:
            return {}

        # 验证所有结果都是同一类型
        if not all(isinstance(r, self.result_type) for r in results):
            raise TypeError(f"All results must be of type {self.result_type}")

        # 获取字段配置
        field_configs = results[0].get_aggregation_configs()

        aggregated = {
            "metric_name": results[0].metric_name,
            "result_type": self.result_type.__name__,
            "total_datasets": len(results),
            "passed_datasets": sum(1 for r in results if r.passed),
            "failed_datasets": sum(1 for r in results if not r.passed),
        }

        # 聚合每个字段
        for field_name, config in field_configs.items():
            values = [getattr(result, field_name) for result in results]
            values = [v for v in values if v is not None]  # 过滤 None 值

            if not values:
                aggregated[field_name] = None
                continue

            agg_type = config["agg_type"]
            if agg_type == "custom" and config["agg_func"]:
                aggregated[field_name] = config["agg_func"](values)
            elif agg_type in self.aggregation_functions:
                aggregated[field_name] = self.aggregation_functions[agg_type](values)
            else:
                aggregated[field_name] = values[0]  # 默认取第一个值

        return aggregated

    def _count(self, values: List[Any]) -> int:
        return len(values)

    def _sum(self, values: List[Any]) -> Union[int, float]:
        try:
            return sum(values)
        except TypeError:
            return None

    def _mean(self, values: List[Any]) -> Optional[float]:
        try:
            return statistics.mean(values)
        except (TypeError, statistics.StatisticsError):
            return None

    def _median(self, values: List[Any]) -> Optional[float]:
        try:
            return statistics.median(values)
        except (TypeError, statistics.StatisticsError):
            return None

    def _min(self, values: List[Any]) -> Any:
        try:
            return min(values)
        except (TypeError, ValueError):
            return None

    def _max(self, values: List[Any]) -> Any:
        try:
            return max(values)
        except (TypeError, ValueError):
            return None

    def _std(self, values: List[Any]) -> Optional[float]:
        try:
            return statistics.stdev(values) if len(values) > 1 else 0.0
        except (TypeError, statistics.StatisticsError):
            return None

    def _first(self, values: List[Any]) -> Any:
        return values[0] if values else None

    def _last(self, values: List[Any]) -> Any:
        return values[-1] if values else None


# 便捷函数
def create_aggregator(result_type: Type[T]) -> GenericAggregator[T]:
    """创建泛型聚合器"""
    return GenericAggregator(result_type)
