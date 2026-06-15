# Dataset TimeOffset 功能

## 概述

Dataset现在支持时间偏移(timeoffset)功能，允许对数据源中的数据进行时间截断操作。这个功能对于分析特定时间段的数据非常有用。

## 功能特性



### 1. 精确时间截断 (Precise Time Truncation)
- 支持根据开始时间和结束时间截断数据
- 可以只设置开始时间或结束时间
- 支持精确到纳秒的时间控制

### 2. 时间范围查询
- 获取数据的时间范围（开始时间和结束时间）
- 支持多数据源的时间范围合并



## 架构设计


### 数据集（Dataset）
在 `Dataset` 类中，定义了如下方法：
```python
 def truncate_by_time(self, start_time: Optional[float] = None, end_time: Optional[float] = None):
    """根据时间截断数据"""

def get_time_range(self) -> Tuple[int, int]:
    """获取数据的时间范围（秒）"""
    
def get_duration(self) -> float:
    """获取数据的时间范围（秒）"""
        
```

### 抽象基类 (DataSource)
在`DataSource`基类中定义了以下抽象方法：

```python
@abstractmethod
def truncate_by_time(self, start_ts: Optional[int] = None, end_ts: Optional[int] = None) -> None:
    """根据时间戳截断数据"""
    pass

@abstractmethod
def get_time_range(self) -> tuple[float, float]:
    """获取数据的时间范围（秒）"""

def get_duration(self) -> float:
    """获取数据的持续时长"""

```

### 具体实现

#### RsclbagDataSource
- 支持RSCL bag数据的时间偏移和截断
- 保存原始数据用于重置
- 自动更新缓存

#### CsvDataSource
- 支持CSV数据的时间偏移和截断
- 基于pandas DataFrame操作
- 支持timestamp列的时间处理

#### FaultListDataSource
- 支持故障列表数据的时间偏移和截断
- 基于DataFrame的时间过滤
- 支持故障记录的时间范围查询

## 使用方法

### 1. 创建Dataset时设置时间截断

```python
# 创建Dataset，从开始时间截断2秒的数据
dataset = Dataset.load(source_path, include_topics, time_offset=2.0)
```

### 2. 动态设置时间截断

```python
# 设置时间截断（从开始时间截断3秒）
dataset.time_offset = 3.0    

# 获取当前时间截断偏移
offset = dataset.time_offset
```

### 3. 精确时间截断

```python
# 截断数据（保留3秒到7秒之间的数据）
dataset.truncate_by_time(3.0, 7.0)

# 只设置开始时间
dataset.truncate_by_time(start_time=2.0)

# 只设置结束时间
dataset.truncate_by_time(end_time=8.0)
```

### 4. 获取时间范围

```python
# 获取数据的时间范围
start_time, end_time = dataset.get_time_range()
print(f"数据时间范围: {start_time:.1f}s - {end_time:.1f}s")
```



## 实现细节

### 时间精度
- 内部使用纳秒精度存储时间戳
- 用户接口使用秒为单位
- 自动处理秒到纳秒的转换

### 缓存管理
- 时间偏移和截断操作会清除相关缓存
- 确保数据一致性
- 自动重新计算`time_start`

### 错误处理
- 优雅处理空数据情况
- 提供详细的日志信息
- 支持部分数据源失败的情况

## 测试

### 单元测试
- 测试各种数据源的时间偏移功能
- 测试时间截断功能
- 测试时间范围查询
- 测试数据重置功能

### 集成测试
- 测试Dataset级别的功能
- 测试多数据源的时间处理
- 测试与Metric的集成

## 使用示例

```python
from evaluation.dataset.dataset import Dataset

# 1. 创建Dataset并从开始时间截断1.5秒的数据
dataset = Dataset.load("/path/to/data", ["topic1", "topic2"], time_offset=1.5)

# 2. 获取数据（已经截断了前1.5秒）
df = dataset.table("topic1")
print(f"数据点数量: {len(df)}")

# 3. 进一步截断数据（保留2秒到6秒之间的数据）
dataset.truncate_by_time(2.0, 6.0)

# 4. 获取时间范围
start, end = dataset.get_time_range()
print(f"分析时间范围: {start:.1f}s - {end:.1f}s")

# 5. 在Metric中使用
class MyMetric(BaseMetric):
    def eval(self):
        # 获取截断后的数据
        df = self.dataset.table("topic1")
        # 进行Metric计算
        return result
```

## 注意事项

1. **时间截断是累积的**：多次调用`set_time_offset`会累积截断量
2. **截断操作不可逆**：除非调用`reset_to_original()`
3. **性能考虑**：时间截断操作会清除缓存，可能影响性能
4. **数据一致性**：确保所有数据源都有timestamp字段
5. **截断语义**：`time_offset`是从开始时间截断的秒数，不是时间戳偏移

## 未来扩展

1. **更多时间操作**：支持时间窗口滑动、时间采样等
2. **时间同步**：支持多数据源的时间同步
3. **时间格式支持**：支持更多时间格式的输入
4. **性能优化**：优化大数据集的时间处理性能
