# 增强的序列化系统

## 概述

增强的序列化系统提供了更优雅的类型注册和反序列化机制，解决了当前序列化实现中的一些问题：

1. **自动类型发现**: 自动扫描和注册所有 MetricResult 类型
2. **智能类型识别**: 支持通过类名和 metric_name 两种方式识别类型
3. **策略模式**: 支持多种序列化策略，易于扩展
4. **类型安全**: 更好的类型检查和错误处理
5. **向后兼容**: 保持与现有代码的兼容性

## 核心组件

### 1. MetricResultTypeRegistry

类型注册表，负责管理所有 MetricResult 类型的注册和查找。

```python
from evaluation.core.enhanced_serialization import MetricResultTypeRegistry

# 创建注册表
registry = MetricResultTypeRegistry()

# 自动发现和注册类型
registry._auto_discover()

# 手动注册类型
registry.register(MyMetricResult)

# 获取类型
result_class = registry.get_class("MyMetric")
result_class = registry.get_class("MyMetricResult")
```

### 2. EnhancedMetricResultSerializer

增强的 MetricResult 序列化器，支持自动类型识别。

```python
from evaluation.core.enhanced_serialization import EnhancedMetricResultSerializer

# 创建序列化器
serializer = EnhancedMetricResultSerializer(registry)

# 序列化
data = serializer.to_dict(metric_result)
serializer.to_json(metric_result, "result.json")

# 反序列化（自动类型识别）
result = serializer.from_dict(data)
result = serializer.from_json("result.json")
```

### 3. SerializationManager

序列化管理器，支持多种序列化策略。

```python
from evaluation.core.enhanced_serialization import SerializationManager, JSONSerializationStrategy

# 创建管理器
strategy = JSONSerializationStrategy(registry)
manager = SerializationManager(strategy)

# 保存和加载
manager.save(obj, "file.json")
obj = manager.load("file.json")

# 批量操作
saved_files = manager.save_batch(objects, "output_dir")
objects = manager.load_batch("input_dir")
```

## 使用方式

### 1. 基本使用

```python
from evaluation.core.enhanced_serialization import (
    register_metric_result,
    save_metric_result,
    load_metric_result
)

# 注册自定义 MetricResult
@dataclass
class MyMetricResult(BaseMetricResult):
    metric_name: Literal["MyMetric"] = "MyMetric"
    value: int = count_field(default=0)

# 注册类型
register_metric_result(MyMetricResult)

# 使用
result = MyMetricResult(dataset_name="test", value=100)
save_metric_result(result, "result.json")
loaded_result = load_metric_result("result.json")
```

### 2. 高级使用

```python
from evaluation.core.enhanced_serialization import (
    get_registry,
    get_serialization_manager
)

# 获取全局注册表
registry = get_registry()
print("所有注册的类型:", registry.get_all_classes())
print("所有 metric_name:", registry.get_all_metric_names())

# 获取全局序列化管理器
manager = get_serialization_manager()

# 批量处理
results = [result1, result2, result3]
saved_files = manager.save_batch(results, "output_dir")
loaded_results = manager.load_batch("output_dir")
```

### 3. 自定义序列化策略

```python
from evaluation.core.enhanced_serialization import SerializationStrategy

class CustomSerializationStrategy(SerializationStrategy):
    def serialize(self, obj: Any) -> Dict[str, Any]:
        # 自定义序列化逻辑
        pass
    
    def deserialize(self, data: Dict[str, Any]) -> Any:
        # 自定义反序列化逻辑
        pass

# 使用自定义策略
manager = SerializationManager(CustomSerializationStrategy())
```

## 优势

### 1. 自动类型发现

系统会自动扫描 `evaluation.metrics` 包中的所有 MetricResult 类型，无需手动注册。

```python
# 自动发现所有类型
registry = MetricResultTypeRegistry()
# 所有 MetricResult 子类都会被自动注册
```

### 2. 智能类型识别

支持通过类名和 metric_name 两种方式识别类型：

```python
# 通过 metric_name 识别
result_class = registry.get_class("SsrHandsOffMetric")

# 通过类名识别
result_class = registry.get_class("SsrHandsOffResult")
```

### 3. 类型安全

反序列化时会自动确定正确的类型，避免类型错误：

```python
# 自动类型识别
data = {"metric_name": "SsrHandsOffMetric", "dataset_name": "test"}
result = serializer.from_dict(data)  # 自动识别为 SsrHandsOffResult
assert isinstance(result, SsrHandsOffResult)
```

### 4. 策略模式

支持多种序列化策略，易于扩展：

```python
# JSON 策略
json_strategy = JSONSerializationStrategy()

# 可以轻松添加其他策略
# pickle_strategy = PickleSerializationStrategy()
# yaml_strategy = YAMLSerializationStrategy()
```

### 5. 向后兼容

保持与现有代码的兼容性：

```python
# 现有的便捷函数仍然可用
from evaluation.core.enhanced_serialization import save_metric_result, load_metric_result

# 使用方式不变
save_metric_result(result, "result.json")
loaded_result = load_metric_result("result.json")
```

## 扩展性

### 1. 添加新的序列化格式

```python
class YAMLSerializationStrategy(SerializationStrategy):
    def serialize(self, obj: Any) -> Dict[str, Any]:
        # YAML 序列化逻辑
        pass
    
    def deserialize(self, data: Dict[str, Any]) -> Any:
        # YAML 反序列化逻辑
        pass
```

### 2. 添加新的类型识别方式

```python
class EnhancedMetricResultTypeRegistry(MetricResultTypeRegistry):
    def _extract_metric_name(self, result_class: Type[BaseMetricResult]) -> Optional[str]:
        # 自定义类型识别逻辑
        pass
```

### 3. 添加新的序列化功能

```python
class AdvancedSerializationManager(SerializationManager):
    def save_with_compression(self, obj: Any, file_path: Union[str, Path]) -> None:
        # 压缩序列化
        pass
    
    def load_with_validation(self, file_path: Union[str, Path]) -> Any:
        # 带验证的加载
        pass
```

## 性能优化

### 1. 缓存机制

注册表使用缓存机制，避免重复扫描：

```python
# 第一次扫描后，结果会被缓存
registry = MetricResultTypeRegistry()
# 后续访问会使用缓存
```

### 2. 延迟加载

只有在需要时才进行类型识别：

```python
# 只有在反序列化时才进行类型识别
result = serializer.from_dict(data)
```

### 3. 批量操作

支持批量保存和加载，提高效率：

```python
# 批量操作比单个操作更高效
saved_files = manager.save_batch(results, "output_dir")
loaded_results = manager.load_batch("input_dir")
```

## 错误处理

### 1. 类型识别失败

```python
# 如果找不到对应的类型，会返回 BaseMetricResult
result_class = registry.get_class("UnknownMetric")
assert result_class == BaseMetricResult
```

### 2. 序列化失败

```python
try:
    data = serializer.to_dict(obj)
except ValueError as e:
    print(f"序列化失败: {e}")
```

### 3. 反序列化失败

```python
try:
    result = serializer.from_dict(data)
except Exception as e:
    print(f"反序列化失败: {e}")
```

## 最佳实践

### 1. 类型定义

```python
@dataclass
class MyMetricResult(BaseMetricResult):
    # 使用 Literal 类型明确指定 metric_name
    metric_name: Literal["MyMetric"] = "MyMetric"
    
    # 使用聚合字段
    value: int = count_field(default=0)
    score: float = mean_field(default=0.0)
```

### 2. 类型注册

```python
# 在模块级别注册类型
register_metric_result(MyMetricResult)
```

### 3. 错误处理

```python
try:
    result = load_metric_result("result.json")
    if not isinstance(result, MyMetricResult):
        print("警告: 类型不匹配")
except Exception as e:
    print(f"加载失败: {e}")
```

### 4. 性能优化

```python
# 使用批量操作
manager = get_serialization_manager()
saved_files = manager.save_batch(results, "output_dir")
loaded_results = manager.load_batch("input_dir")
```

## 迁移指南

### 从旧系统迁移

1. **替换导入**:
```python
# 旧方式
from evaluation.core.serialization import MetricResultSerializer

# 新方式
from evaluation.core.enhanced_serialization import EnhancedMetricResultSerializer
```

2. **更新序列化器**:
```python
# 旧方式
serializer = MetricResultSerializer()

# 新方式
serializer = EnhancedMetricResultSerializer()
```

3. **利用新功能**:
```python
# 使用自动类型识别
result = serializer.from_dict(data)  # 自动识别类型

# 使用批量操作
manager = get_serialization_manager()
saved_files = manager.save_batch(results, "output_dir")
```

## 总结

增强的序列化系统提供了：

1. **更好的类型管理**: 自动发现和注册类型
2. **更智能的类型识别**: 支持多种识别方式
3. **更灵活的架构**: 策略模式支持扩展
4. **更好的性能**: 缓存和批量操作
5. **更好的错误处理**: 完善的异常处理机制
6. **向后兼容**: 保持现有代码的兼容性

这个系统解决了当前序列化实现中的主要问题，为未来的扩展提供了良好的基础。
