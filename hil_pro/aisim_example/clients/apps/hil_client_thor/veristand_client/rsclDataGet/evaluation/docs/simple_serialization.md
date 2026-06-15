# 简化的序列化设计

## 概述

这个简化的设计专注于解决 `EvaluationResult` 序列化时 `result` 字段中 `MetricResult` 的正确反序列化问题，以及字段聚合配置的获取。

## 核心功能

### 1. EvaluationResult 序列化

`EvaluationResult` 包含一个 `result` 字段，其中包含多个 `MetricResult` 对象。序列化时需要：

1. **序列化**: 将 `EvaluationResult` 转换为字典，包括其中的 `MetricResult` 对象
2. **反序列化**: 从字典重建 `EvaluationResult`，并根据 `metric_name` 确定正确的 `MetricResult` 子类

### 2. 字段聚合配置

每个 `MetricResult` 子类通过 `field` 函数的 `metadata` 参数定义字段的聚合方式：

```python
@dataclass
class SsrHandsOffResult(BaseMetricResult):
    hands_off_count: int = count_field(default=0)           # 计数聚合
    avg_hands_off_duration: float = mean_field(default=0.0)  # 均值聚合
    max_hands_off_duration: float = max_field(default=0.0)   # 最大值聚合
```

## 实现细节

### 类型识别

在 `serialization.py` 中，通过简单的映射表根据 `metric_name` 确定正确的 `MetricResult` 类：

```python
def _get_metric_result_class(metric_name: str) -> Type[BaseMetricResult]:
    """根据 metric_name 获取对应的 MetricResult 类"""
    try:
        if metric_name == 'SsrHandsOffMetric':
            from evaluation.metrics.ssr.ssr_handsoff_metric import SsrHandsOffResult
            return SsrHandsOffResult
        elif metric_name == 'SsrAebMetric':
            from evaluation.metrics.ssr.ssr_aeb_metric import SsrAebResult
            return SsrAebResult
        # ... 其他映射
    except ImportError:
        pass
    
    return BaseMetricResult  # 默认返回基类
```

### 聚合配置获取

每个 `MetricResult` 通过 `get_aggregation_configs()` 方法获取字段的聚合配置：

```python
def get_aggregation_configs(self) -> Dict[str, Dict[str, Any]]:
    """获取聚合配置"""
    configs = {}
    for field in fields(self):
        metadata = field.metadata
        if 'agg_type' in metadata:
            configs[field.name] = {
                'agg_type': metadata['agg_type'],
                'agg_func': metadata.get('agg_func')
            }
    return configs
```

## 使用方式

### 1. 序列化 EvaluationResult

```python
from evaluation.core import EvaluationResultSerializer

# 创建 EvaluationResult
eval_result = EvaluationResult(
    dataset_name="test_dataset",
    passed=True,
    result=[metric_result1, metric_result2]
)

# 序列化为字典
data = EvaluationResultSerializer.to_dict(eval_result)

# 保存为 JSON 文件
EvaluationResultSerializer.to_json(eval_result, "result.json")
```

### 2. 反序列化 EvaluationResult

```python
# 从字典反序列化
loaded_eval_result = EvaluationResultSerializer.from_dict(data)

# 从 JSON 文件反序列化
loaded_eval_result = EvaluationResultSerializer.from_json("result.json")
```

### 3. 获取聚合配置

```python
# 获取字段聚合配置
configs = metric_result.get_aggregation_configs()

# 示例输出:
# {
#     'hands_off_count': {'agg_type': 'count'},
#     'avg_hands_off_duration': {'agg_type': 'mean'},
#     'max_hands_off_duration': {'agg_type': 'max'}
# }
```

## 支持的聚合类型

- `count`: 计数聚合
- `sum`: 求和聚合
- `mean`: 均值聚合
- `min`: 最小值聚合
- `max`: 最大值聚合
- `first`: 第一个值聚合
- `last`: 最后一个值聚合
- `custom`: 自定义聚合函数

## 扩展新的 MetricResult

要添加新的 `MetricResult` 类型：

1. **定义 Result 类**:
```python
@dataclass
class NewMetricResult(BaseMetricResult):
    field1: int = count_field(default=0)
    field2: float = mean_field(default=0.0)
```

2. **更新类型映射**:
在 `serialization.py` 的 `_get_metric_result_class` 函数中添加新的映射：
```python
elif metric_name == 'NewMetric':
    from evaluation.metrics.new_metric import NewMetricResult
    return NewMetricResult
```

## 优势

1. **简单**: 不需要复杂的类型注册系统
2. **直接**: 通过 `metric_name` 直接映射到对应的类
3. **可扩展**: 添加新的 MetricResult 类型只需要更新映射表
4. **类型安全**: 反序列化时能正确识别 MetricResult 类型
5. **聚合支持**: 通过字段元数据自动获取聚合配置

## 注意事项

1. **导入依赖**: 反序列化时需要能够导入对应的 MetricResult 类
2. **映射维护**: 添加新的 MetricResult 时需要更新映射表
3. **默认行为**: 如果找不到对应的类，会使用 `BaseMetricResult` 作为默认类型
