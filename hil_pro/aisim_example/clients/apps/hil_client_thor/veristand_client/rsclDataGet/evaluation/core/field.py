from dataclasses import field as dataclass_field
from dataclasses import MISSING
from typing import Any, Callable, List, Optional, Type, Union
from enum import Enum


class AggregationType(Enum):
    """聚合类型"""

    COUNT = "count"
    SUM = "sum"
    MEAN = "mean"
    MEDIAN = "median"
    MIN = "min"
    MAX = "max"
    STD = "std"
    FIRST = "first"
    LAST = "last"
    CUSTOM = "custom"


def agg_field(
    *,
    default: Any = MISSING,
    default_factory: Type[Callable[[], Any]] = MISSING,
    agg_type: AggregationType = AggregationType.MEAN,
    agg_func: Optional[Callable[[List[Any]], Any]] = None,
    **kwargs
):
    """
    增强的 field 函数，支持聚合配置

    Args:
        default: 默认值
        default_factory: 默认工厂函数
        agg_type: 聚合类型
        agg_func: 自定义聚合函数（当 agg_type=CUSTOM 时使用）
        **kwargs: 其他 dataclass field 参数
    """
    metadata = kwargs.get("metadata", {})
    metadata["agg_type"] = agg_type
    metadata["agg_func"] = agg_func

    return dataclass_field(
        default=default,
        default_factory=default_factory,
        metadata=metadata,
        **{k: v for k, v in kwargs.items() if k != "metadata"}
    )


# 便捷函数
def count_field(default: int = 0, **kwargs):
    """计数字段"""
    return agg_field(default=default, agg_type=AggregationType.SUM, **kwargs)


def sum_field(default: Union[int, float] = 0, **kwargs):
    """求和字段"""
    return agg_field(default=default, agg_type=AggregationType.SUM, **kwargs)


def mean_field(default: Optional[float] = None, **kwargs):
    """均值字段"""
    return agg_field(default=default, agg_type=AggregationType.MEAN, **kwargs)


def min_field(default: Optional[Union[int, float]] = None, **kwargs):
    """最小值字段"""
    return agg_field(default=default, agg_type=AggregationType.MIN, **kwargs)


def max_field(default: Optional[Union[int, float]] = None, **kwargs):
    """最大值字段"""
    return agg_field(default=default, agg_type=AggregationType.MAX, **kwargs)


def first_field(default: Any = None, **kwargs):
    """第一个值字段"""
    return agg_field(default=default, agg_type=AggregationType.FIRST, **kwargs)


def last_field(default: Any = None, **kwargs):
    """最后一个值字段"""
    return agg_field(default=default, agg_type=AggregationType.LAST, **kwargs)


def custom_field(default: Any = None, agg_func: Callable[[List[Any]], Any] = None, **kwargs):
    """自定义聚合字段"""
    return agg_field(default=default, agg_type=AggregationType.CUSTOM, agg_func=agg_func, **kwargs)
