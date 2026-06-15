class EvaluationError(Exception):
    """评估基础异常"""

    pass


class DatasetError(EvaluationError):
    """数据集异常"""

    pass


class MetricError(EvaluationError):
    """指标异常"""

    pass


class ConfigurationError(EvaluationError):
    """配置异常"""

    pass


class ValidationError(EvaluationError):
    """验证异常"""

    pass
