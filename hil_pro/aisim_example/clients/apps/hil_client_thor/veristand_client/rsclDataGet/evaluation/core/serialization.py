"""
MetricResult 序列化/反序列化模块
支持 JSON 格式的保存和加载
"""

import json
import logging
from typing import Dict, Any, List, Type, Union
from pathlib import Path
from dataclasses import asdict, fields
from datetime import datetime

from evaluation.core import BaseMetric, BaseMetricResult, EvaluationResult, METRICS_ROOT
from evaluation.common.class_loader import load_classes

_metric_classes: Dict[str, Type[BaseMetricResult]] = {}


def _get_metric_result_class(metric_name: str) -> Type[BaseMetricResult]:
    """根据 metric_name 获取对应的 MetricResult 类"""
    # 简单的映射表，可以根据需要扩展
    global _metric_classes
    if not _metric_classes:
        metric_classes = load_classes(BaseMetric, METRICS_ROOT)
        _metric_classes = {s_name: cls for (_, s_name), cls in metric_classes.items()}

    try:
        metric_class = _metric_classes.get(metric_name, BaseMetric)
        return metric_class.RESULT_TYPE
    except Exception as e:
        raise e


def register_metric_result(metric_class: Type[BaseMetricResult]) -> None:
    """注册 MetricResult 类"""
    global _metric_classes
    _metric_classes[metric_class.metric_name] = metric_class


class MetricResultSerializer:
    """MetricResult 序列化器"""

    @staticmethod
    def to_dict(result: BaseMetricResult) -> Dict[str, Any]:
        """将 MetricResult 转换为字典"""
        data = asdict(result)

        # 处理特殊字段
        if "timestamp" in data and isinstance(data["timestamp"], (int, float)):
            # timestamp 已经是时间戳，直接使用
            pass
        elif "timestamp" in data and isinstance(data["timestamp"], datetime):
            data["timestamp"] = data["timestamp"].timestamp()

        return data

    @staticmethod
    def to_json(result: BaseMetricResult, file_path: Union[str, Path]) -> None:
        """将 MetricResult 保存为 JSON 文件"""
        data = MetricResultSerializer.to_dict(result)

        with open(file_path, "w", encoding="utf-8") as f:
            json.dump(data, f, indent=2, ensure_ascii=False)

    @staticmethod
    def from_dict(data: Dict[str, Any], result_class: Type[BaseMetricResult] = None) -> BaseMetricResult:
        """从字典创建 MetricResult"""
        if result_class is None:
            result_class = BaseMetricResult

        # 处理 timestamp 字段
        if "timestamp" in data and isinstance(data["timestamp"], (int, float)):
            # 保持时间戳格式
            pass

        return result_class(**data)

    @staticmethod
    def from_json(file_path: Union[str, Path], result_class: Type[BaseMetricResult] = None) -> BaseMetricResult:
        """从 JSON 文件加载 MetricResult"""
        with open(file_path, "r", encoding="utf-8") as f:
            data = json.load(f)

        return MetricResultSerializer.from_dict(data, result_class)


class EvaluationResultSerializer:
    """EvaluationResult 序列化器"""

    @staticmethod
    def to_dict(result: EvaluationResult) -> Dict[str, Any]:
        """将 EvaluationResult 转换为字典"""
        data = asdict(result)

        # 序列化每个 metric result
        data["result"] = [MetricResultSerializer.to_dict(r) for r in result.result]

        return data

    @staticmethod
    def to_json(result: EvaluationResult, file_path: Union[str, Path]) -> None:
        """将 EvaluationResult 保存为 JSON 文件"""
        data = EvaluationResultSerializer.to_dict(result)

        with open(file_path, "w", encoding="utf-8") as f:
            json.dump(data, f, indent=2, ensure_ascii=False)

    @staticmethod
    def from_json(file_path: Union[str, Path]) -> EvaluationResult:
        """从 JSON 文件加载 EvaluationResult"""
        with open(file_path, "r", encoding="utf-8") as f:
            data = json.load(f)

        return EvaluationResultSerializer.from_dict(data)

    @staticmethod
    def from_dict(data: Dict[str, Any]) -> EvaluationResult:
        """从字典创建 EvaluationResult"""
        metric_results = []
        for result_data in data.get("result", []):
            # 根据 metric_name 确定正确的类型
            metric_name = result_data.get("metric_name")
            print(result_data)
            if metric_name:
                result_class = _get_metric_result_class(metric_name)
                metric_result = result_class(**result_data)
            else:
                metric_result = BaseMetricResult(**result_data)
            metric_results.append(metric_result)

        data["result"] = metric_results
        return EvaluationResult(**data)


class BatchResultSerializer:
    """批量结果序列化器 - 与 FsProcess 导出逻辑兼容"""

    @staticmethod
    def save_batch_results(results: List[EvaluationResult], output_dir: Union[str, Path]) -> List[Path]:
        """保存批量评估结果"""
        output_dir = Path(output_dir)
        output_dir.mkdir(parents=True, exist_ok=True)

        saved_files = []
        for i, result in enumerate(results):
            # 使用数据集名称或索引作为文件名
            filename = f"{result.dataset_name}_{i}.json" if result.dataset_name else f"result_{i}.json"
            file_path = output_dir / filename

            EvaluationResultSerializer.to_json(result, file_path)
            saved_files.append(file_path)

        return saved_files

    @staticmethod
    def load_batch_results(input_dir: Union[str, Path]) -> List[EvaluationResult]:
        """加载批量评估结果"""
        input_dir = Path(input_dir)

        if not input_dir.exists():
            raise FileNotFoundError(f"Input directory not found: {input_dir}")

        results = []
        for json_file in input_dir.glob("*.json"):
            try:
                result = EvaluationResultSerializer.from_json(json_file)
                results.append(result)
            except Exception as e:
                logging.warning(f"Warning: Failed to load {json_file}: {e}")

        return results

    @staticmethod
    def load_from_fs_process_json(json_file: Union[str, Path]) -> List[EvaluationResult]:
        """从 FsProcess 导出的 JSON 文件加载结果"""
        with open(json_file, "r", encoding="utf-8") as f:
            data = json.load(f)

        results = []
        for item_data in data:
            try:
                # 直接创建 EvaluationResult
                result = EvaluationResultSerializer.from_dict(item_data)
                results.append(result)
            except Exception as e:
                logging.warning(f"Warning: Failed to parse result item: {e}")

        return results

    @staticmethod
    def export_fs_process_compatible_json(results: List[EvaluationResult], output_file: Union[str, Path]) -> None:
        """导出与 FsProcess 兼容的 JSON 格式"""
        data = []
        for result in results:
            data.append(EvaluationResultSerializer.to_dict(result))

        with open(output_file, "w", encoding="utf-8") as f:
            json.dump(data, f, indent=2, ensure_ascii=False)


# 便捷函数
def save_metric_result(result: BaseMetricResult, file_path: Union[str, Path]) -> None:
    """保存单个 MetricResult"""
    MetricResultSerializer.to_json(result, file_path)


def load_metric_result(file_path: Union[str, Path], result_class: Type[BaseMetricResult] = None) -> BaseMetricResult:
    """加载单个 MetricResult"""
    return MetricResultSerializer.from_json(file_path, result_class)


def save_evaluation_result(result: EvaluationResult, file_path: Union[str, Path]) -> None:
    """保存 EvaluationResult"""
    EvaluationResultSerializer.to_json(result, file_path)


def load_evaluation_result(file_path: Union[str, Path]) -> EvaluationResult:
    """加载 EvaluationResult"""
    return EvaluationResultSerializer.from_json(file_path)
