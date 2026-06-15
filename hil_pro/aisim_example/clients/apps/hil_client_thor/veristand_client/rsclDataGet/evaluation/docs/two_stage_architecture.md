# 两阶段评估架构

## 概述

两阶段评估架构将 metric 运行和结果聚合分离为两个独立的阶段，提供了更大的灵活性和可扩展性。

## 架构设计

```
阶段1: Metric 运行
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   数据集1       │    │   数据集2       │    │   数据集N       │
│   ┌─────────┐   │    │   ┌─────────┐   │    │   ┌─────────┐   │
│   │ Metrics │   │    │   │ Metrics │   │    │   │ Metrics │   │
│   │ 运行    │   │    │   │ 运行    │   │    │   │ 运行    │   │
│   └─────────┘   │    │   └─────────┘   │    │   └─────────┘   │
│        │        │    │        │        │    │        │        │
│        ▼        │    │        ▼        │    │        ▼        │
│   JSON 文件     │    │   JSON 文件     │    │   JSON 文件     │
└─────────────────┘    └─────────────────┘    └─────────────────┘

阶段2: 结果聚合
┌─────────────────────────────────────────────────────────────────┐
│                    聚合服务                                      │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐             │
│  │ JSON 文件1  │  │ JSON 文件2  │  │ JSON 文件N  │             │
│  └─────────────┘  └─────────────┘  └─────────────┘             │
│         │                │                │                    │
│         └────────────────┼────────────────┘                    │
│                          ▼                                     │
│                  聚合 MetricResult                              │
│                          │                                     │
│                          ▼                                     │
│              生成汇总报告和导出文件                              │
└─────────────────────────────────────────────────────────────────┘
```

## 核心组件

### 1. 序列化模块 (`serialization.py`)

负责 MetricResult 的 JSON 序列化和反序列化：

- `MetricResultSerializer`: 单个 MetricResult 的序列化
- `EvaluationResultSerializer`: EvaluationResult 的序列化
- `BatchResultSerializer`: 批量结果的序列化，与 FsProcess 导出格式兼容

### 2. 聚合服务 (`aggregation_service.py`)

负责从 JSON 文件中聚合结果：

- `AggregationService`: 核心聚合服务，支持按 metric 名称分组聚合
- `AggregationReport`: 聚合报告生成器

### 3. 聚合命令行工具 (`aggregate.py`)

提供命令行接口进行聚合操作。

## 使用方式

### 阶段1：运行 Metrics 并保存 JSON

```bash
# 运行评估，自动保存 JSON 结果
python -m evaluation.main -d ./data -o ./output -m SsrHandsOffMetric
```

这会在 `./output/json_results/` 目录下生成 JSON 文件。

### 阶段2：聚合结果

```bash
# 从目录聚合所有结果
python -m evaluation.aggregate -i ./output/json_results -o ./aggregated_results

# 只聚合特定 metric
python -m evaluation.aggregate -i ./output/json_results -o ./aggregated_results -m SsrHandsOffMetric

# 生成汇总报告
python -m evaluation.aggregate -i ./output/json_results -o ./aggregated_results --summary-report

# 从 FsProcess 导出的 JSON 文件聚合
python -m evaluation.aggregate --fs-process-json ./output/summary.json -o ./aggregated_results

# 从特定文件聚合
python -m evaluation.aggregate -f result1.json result2.json -o ./aggregated_results
```

## 编程接口

### 1. 序列化 MetricResult

```python
from evaluation.core import save_metric_result, load_metric_result

# 保存结果
result = metric.run_eval()
save_metric_result(result, "result.json")

# 加载结果
loaded_result = load_metric_result("result.json", SsrHandsOffResult)
```

### 2. 聚合服务

```python
from evaluation.core import AggregationService, AggregationReport

# 创建聚合服务
aggregation_service = AggregationService()

# 从 JSON 文件聚合
json_files = ["result1.json", "result2.json", "result3.json"]
aggregated_result = aggregation_service.aggregate_from_json_files(
    json_files, 
    SsrHandsOffResult
)

# 从目录聚合
aggregated_results = aggregation_service.aggregate_from_directory(
    "./json_results", 
    "SsrHandsOffMetric"
)

# 生成报告
report_generator = AggregationReport(aggregation_service)
report = report_generator.generate_summary_report(aggregated_results)
```

## 聚合类型

支持的聚合类型（在 `field.py` 中定义）：

- `COUNT`: 计数
- `SUM`: 求和
- `MEAN`: 均值
- `MIN`: 最小值
- `MAX`: 最大值
- `FIRST`: 第一个值
- `LAST`: 最后一个值
- `CUSTOM`: 自定义聚合函数

## FsProcess 集成

### 兼容性

两阶段架构与现有的 `FsProcess` 完全兼容：

1. **导出格式兼容**: `FsProcess.export_json()` 现在支持序列化，使用 `metric_name` 字段进行类型识别
2. **加载支持**: `BatchResultSerializer.load_from_fs_process_json()` 可以加载 FsProcess 导出的 JSON 文件
3. **聚合支持**: 聚合工具支持 `--fs-process-json` 参数直接处理 FsProcess 导出文件

### 使用方式

```bash
# 使用 FsProcess 运行评估（自动导出序列化 JSON）
python -m evaluation.main -d ./data -o ./output -m SsrHandsOffMetric

# 从 FsProcess 导出的 JSON 文件聚合
python -m evaluation.aggregate --fs-process-json ./output/summary.json -o ./aggregated_results
```

## 优势

### 1. 灵活性
- 可以独立运行 metrics 和聚合
- 支持不同时间点的聚合
- 可以重新聚合而不重新运行 metrics
- 与现有 FsProcess 完全兼容

### 2. 可扩展性
- 易于添加新的聚合类型
- 支持自定义聚合函数
- 可以处理大量数据集

### 3. 可维护性
- 清晰的职责分离
- 独立的错误处理
- 便于调试和测试

### 4. 性能
- 可以并行运行多个 metrics
- 聚合阶段可以处理大量数据
- 支持增量聚合

## 文件结构

```
evaluation/
├── core/
│   ├── serialization.py          # 序列化模块
│   ├── aggregation_service.py    # 聚合服务
│   └── ...
├── aggregate.py                  # 聚合命令行工具
├── examples/
│   └── two_stage_usage.py       # 使用示例
└── docs/
    └── two_stage_architecture.md # 本文档
```

## 示例

完整的使用示例请参考 `evaluation/examples/two_stage_usage.py`。

## 注意事项

1. **类型安全**: 聚合时需要指定正确的 Result 类型
2. **字段兼容性**: 确保所有要聚合的结果具有相同的字段结构
3. **错误处理**: JSON 文件损坏时会跳过该文件并记录警告
4. **内存使用**: 大量数据聚合时注意内存使用情况
