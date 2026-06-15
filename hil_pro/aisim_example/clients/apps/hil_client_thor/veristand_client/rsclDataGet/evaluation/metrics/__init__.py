from pathlib import Path

# 从 core 模块导入基础类
from evaluation.core import (
    BaseMetric,
    BaseMetricResult,
    MetricResult,
    EvaluationResult,
    AggregationType,
    agg_field,
    count_field,
    sum_field,
    mean_field,
    min_field,
    max_field,
    first_field,
    last_field,
    custom_field,
    GenericAggregator,
    create_aggregator,
    METRICS_ROOT,
)

# 具体的 metric 实现通过动态加载使用，不需要静态导入


__all__ = [
    "BaseMetric",
    "BaseMetricResult",
    "MetricResult",
    "AggregationType",
    "agg_field",
    "count_field",
    "sum_field",
    "mean_field",
    "min_field",
    "max_field",
    "first_field",
    "last_field",
    "custom_field",
    "GenericAggregator",
    "create_aggregator",
    "METRICS_ROOT",
]
