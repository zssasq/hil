# SSR Metrics 模块

本模块包含 SSR 相关的评估指标实现。

## 创建新的 Metric

参考 `ssr_metric_template.py` 文件，按照以下步骤创建新的 metric：

1. 定义 Result 类，继承 `BaseMetricResult`
2. 使用聚合字段函数定义需要聚合的字段
3. 定义 Metric 类，继承 `BaseMetric[YourResultClass]`
4. 设置 `RESULT_TYPE` 类变量为你的 Result 类
5. 实现 `eval` 方法（`create_result` 已由基类自动实现）
6. 在 `eval` 方法中使用错误处理机制

## 错误处理

每个 metric 都集成了错误处理机制：

- `add_eval_error()` - 添加错误但不停止评估
- `add_eval_warning()` - 添加警告
- `check_data_requirement()` - 检查数据要求
- `check_logic_requirement()` - 检查逻辑要求

错误信息会自动收集到结果对象的 `error_messages`、`warning_messages` 等字段中。
