# 基于 Pydantic 的序列化解决方案

## 概述

基于 Pydantic 的解决方案解决了 `dataclass` 的局限性，提供了更强大的类型验证、序列化和反序列化功能。

## 为什么选择 Pydantic？

### dataclass 的局限性

1. **缺乏运行时类型验证**: `dataclass` 不提供运行时类型检查
2. **序列化复杂**: 需要手动处理复杂的序列化逻辑
3. **字段验证有限**: 缺乏字段级别的验证机制
4. **类型转换不支持**: 不支持自动类型转换
5. **错误信息不详细**: 错误信息不够清晰

### Pydantic 的优势

1. **强大的类型验证**: 提供运行时类型检查和验证
2. **自动序列化**: 内置 JSON 序列化和反序列化
3. **丰富的验证器**: 支持字段级别和模型级别的验证
4. **自动类型转换**: 支持自动类型转换
5. **详细的错误信息**: 提供清晰的验证错误信息
6. **性能优化**: 使用 Rust 实现，性能优异

## 核心组件

### 1. BaseMetricResult (Pydantic 版本)

```python
from pydantic import BaseModel, Field, validator

class BaseMetricResult(BaseModel):
    """基础 Metric 结果类 - 基于 Pydantic"""
    
    metric_name: str
    dataset_name: str
    
    execution_time: NonNegativeFloat = Field(default=0.0, description="执行时间（秒）")
    passed: Optional[bool] = Field(default=None, description="是否通过")
    timestamp: int = Field(default_factory=lambda: int(datetime.now().timestamp()))
    error_messages: List[str] = Field(default_factory=list, description="错误信息列表")
    warning_messages: List[str] = Field(default_factory=list, description="警告信息列表")
    
    @validator('metric_name')
    def validate_metric_name(cls, v):
        """验证 metric_name"""
        if not v or not isinstance(v, str):
            raise ValueError('metric_name 必须是非空字符串')
        return v
    
    def add_error(self, message: str) -> None:
        """添加错误信息"""
        self.error_messages.append(str(message))
    
    def to_dict(self) -> Dict[str, Any]:
        """转换为字典"""
        return self.dict()
    
    def to_json(self) -> str:
        """转换为 JSON 字符串"""
        return self.json()
```

### 2. 聚合字段定义

```python
def count_field(default: int = 0, description: str = None) -> Field:
    """计数聚合字段"""
    return Field(
        default=default,
        description=description or "计数聚合字段",
        agg_type="count"
    )

def mean_field(default: float = 0.0, description: str = None) -> Field:
    """均值聚合字段"""
    return Field(
        default=default,
        description=description or "均值聚合字段",
        agg_type="mean"
    )
```

### 3. 具体的 MetricResult 实现

```python
class SsrHandsOffResult(BaseMetricResult):
    """SSR 脱手检测结果 - 基于 Pydantic"""
    
    metric_name: Literal["SsrHandsOffMetric"] = "SsrHandsOffMetric"
    
    # 基础统计
    hands_off_count: int = count_field(default=0, description="脱手次数")
    total_duration: float = sum_field(default=0.0, description="总脱手时长")
    avg_hands_off_duration: float = mean_field(default=0.0, description="平均脱手时长")
    max_hands_off_duration: float = max_field(default=0.0, description="最大脱手时长")
    min_hands_off_duration: float = min_field(default=0.0, description="最小脱手时长")
    
    # 通过率
    pass_rate: float = mean_field(default=0.0, description="通过率")
    
    @validator('hands_off_count')
    def validate_counts(cls, v):
        """验证计数字段"""
        if v < 0:
            raise ValueError('计数字段不能为负数')
        return v
    
    @validator('pass_rate')
    def validate_pass_rate(cls, v):
        """验证通过率"""
        if not 0 <= v <= 1:
            raise ValueError('通过率必须在 0 到 1 之间')
        return v
```

## 使用方式

### 1. 基本使用

```python
from evaluation.core.pydantic_models import SsrHandsOffResult

# 创建结果
result = SsrHandsOffResult(
    dataset_name="test_dataset",
    hands_off_count=10,
    pass_rate=0.85,
    passed=True
)

# 自动验证
print(result.hands_off_count)  # 10
print(result.pass_rate)        # 0.85

# 序列化
data = result.dict()
json_str = result.json()

# 反序列化
reconstructed = SsrHandsOffResult(**data)
```

### 2. 验证功能

```python
# 有效数据
try:
    result = SsrHandsOffResult(
        dataset_name="test_dataset",
        hands_off_count=10,
        pass_rate=0.85
    )
    print("✓ 验证通过")
except ValidationError as e:
    print(f"✗ 验证失败: {e}")

# 无效数据
try:
    result = SsrHandsOffResult(
        dataset_name="test_dataset",
        hands_off_count=-5,  # 负数，应该失败
        pass_rate=0.85
    )
except ValidationError as e:
    print(f"✓ 正确捕获验证错误: {e}")
```

### 3. 序列化和反序列化

```python
from evaluation.core.pydantic_serialization import get_pydantic_serialization_manager

# 获取序列化管理器
manager = get_pydantic_serialization_manager()

# 保存到文件
manager.save_metric_result(result, "result.json")

# 从文件加载
loaded_result = manager.load_metric_result("result.json")

# 验证类型
assert isinstance(loaded_result, SsrHandsOffResult)
```

### 4. 批量操作

```python
# 批量保存
results = [result1, result2, result3]
saved_files = manager.save_batch_results(results, "output_dir")

# 批量加载
loaded_results = manager.load_batch_results("input_dir")
```

## 高级功能

### 1. 自定义验证器

```python
class MyMetricResult(BaseMetricResult):
    value: int = count_field(default=0)
    score: float = mean_field(default=0.0)
    
    @validator('value')
    def validate_value(cls, v):
        """自定义验证器"""
        if v < 0:
            raise ValueError('值不能为负数')
        if v > 1000:
            raise ValueError('值不能超过 1000')
        return v
    
    @validator('score')
    def validate_score(cls, v):
        """验证分数"""
        if not 0 <= v <= 100:
            raise ValueError('分数必须在 0 到 100 之间')
        return v
```

### 2. 模型级验证

```python
class MyMetricResult(BaseMetricResult):
    min_value: float = min_field(default=0.0)
    max_value: float = max_field(default=0.0)
    
    @root_validator
    def validate_min_max(cls, values):
        """模型级验证"""
        min_val = values.get('min_value')
        max_val = values.get('max_value')
        
        if min_val is not None and max_val is not None:
            if min_val > max_val:
                raise ValueError('最小值不能大于最大值')
        
        return values
```

### 3. 类型转换

```python
class MyMetricResult(BaseMetricResult):
    count: int = count_field(default=0)
    rate: float = mean_field(default=0.0)
    
    # Pydantic 会自动进行类型转换
    result = MyMetricResult(
        dataset_name="test",
        count="10",      # 字符串会自动转换为整数
        rate="0.85"      # 字符串会自动转换为浮点数
    )
    
    assert isinstance(result.count, int)
    assert isinstance(result.rate, float)
```

### 4. 字段别名

```python
class MyMetricResult(BaseMetricResult):
    count: int = Field(alias="total_count", default=0)
    rate: float = Field(alias="success_rate", default=0.0)
    
    # 可以使用别名创建
    result = MyMetricResult(
        dataset_name="test",
        total_count=10,    # 使用别名
        success_rate=0.85  # 使用别名
    )
```

## 性能优化

### 1. 模型缓存

```python
# Pydantic 会自动缓存模型定义
# 第一次创建后，后续创建会更快
result1 = SsrHandsOffResult(dataset_name="test1")
result2 = SsrHandsOffResult(dataset_name="test2")  # 更快
```

### 2. 序列化优化

```python
# 使用 pydantic_encoder 进行优化
from pydantic.json import pydantic_encoder

json_str = json.dumps(result.dict(), default=pydantic_encoder)
```

### 3. 批量操作

```python
# 批量操作比单个操作更高效
manager = get_pydantic_serialization_manager()
saved_files = manager.save_batch_results(results, "output_dir")
loaded_results = manager.load_batch_results("input_dir")
```

## 错误处理

### 1. 验证错误

```python
try:
    result = SsrHandsOffResult(
        dataset_name="test",
        hands_off_count=-5
    )
except ValidationError as e:
    print(f"验证失败: {e}")
    for error in e.errors():
        print(f"字段: {error['loc']}, 错误: {error['msg']}")
```

### 2. 序列化错误

```python
try:
    data = result.dict()
except Exception as e:
    print(f"序列化失败: {e}")
```

### 3. 反序列化错误

```python
try:
    result = SsrHandsOffResult(**data)
except ValidationError as e:
    print(f"反序列化失败: {e}")
```

## 迁移指南

### 从 dataclass 迁移

1. **替换基类**:
```python
# 旧方式
from dataclasses import dataclass
@dataclass
class MyResult(BaseMetricResult):
    pass

# 新方式
from pydantic import BaseModel
class MyResult(BaseMetricResult):  # BaseMetricResult 现在是 Pydantic 模型
    pass
```

2. **更新字段定义**:
```python
# 旧方式
from dataclasses import field
count: int = field(default=0)

# 新方式
from pydantic import Field
count: int = Field(default=0, description="计数")
```

3. **添加验证器**:
```python
# 新功能：添加验证器
@validator('count')
def validate_count(cls, v):
    if v < 0:
        raise ValueError('计数不能为负数')
    return v
```

4. **更新序列化**:
```python
# 旧方式
from dataclasses import asdict
data = asdict(result)

# 新方式
data = result.dict()  # 更简单
json_str = result.json()  # 直接转 JSON
```

## 最佳实践

### 1. 模型定义

```python
class MyMetricResult(BaseMetricResult):
    # 使用 Literal 类型明确指定 metric_name
    metric_name: Literal["MyMetric"] = "MyMetric"
    
    # 使用聚合字段
    count: int = count_field(default=0, description="计数")
    rate: float = mean_field(default=0.0, description="比率")
    
    # 添加验证器
    @validator('count')
    def validate_count(cls, v):
        if v < 0:
            raise ValueError('计数不能为负数')
        return v
```

### 2. 错误处理

```python
try:
    result = MyMetricResult(**data)
except ValidationError as e:
    # 处理验证错误
    for error in e.errors():
        print(f"字段 {error['loc']}: {error['msg']}")
except Exception as e:
    # 处理其他错误
    print(f"创建失败: {e}")
```

### 3. 性能优化

```python
# 使用批量操作
manager = get_pydantic_serialization_manager()
saved_files = manager.save_batch_results(results, "output_dir")

# 使用模型缓存
# Pydantic 会自动缓存模型定义
```

### 4. 类型安全

```python
# 使用类型提示
def process_result(result: SsrHandsOffResult) -> None:
    # 类型检查器会验证类型
    print(result.hands_off_count)
```

## 总结

基于 Pydantic 的解决方案提供了：

1. **更强的类型验证**: 运行时类型检查和验证
2. **更简单的序列化**: 内置 JSON 序列化和反序列化
3. **更丰富的验证**: 字段级别和模型级别的验证
4. **更好的错误处理**: 详细的验证错误信息
5. **更高的性能**: 使用 Rust 实现，性能优异
6. **更好的开发体验**: 更清晰的 API 和错误信息

这个解决方案完全解决了 `dataclass` 的局限性，为序列化和反序列化提供了更强大、更灵活的基础。
