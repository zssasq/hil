"""
聚合服务模块
负责从 JSON 文件中加载 MetricResult 并进行聚合
"""

import json
from typing import Dict, Any, List, Type, Union, Optional
from pathlib import Path
from dataclasses import fields, asdict
import statistics
from collections import defaultdict
from datetime import datetime

from .result import BaseMetricResult, EvaluationResult
from .serialization import BatchResultSerializer, EvaluationResultSerializer
from .field import AggregationType


class AggregationService:
    """聚合服务"""

    def __init__(self):
        self.aggregation_functions = {
            AggregationType.COUNT: self._count_agg,
            AggregationType.SUM: self._sum_agg,
            AggregationType.MEAN: self._mean_agg,
            AggregationType.MIN: self._min_agg,
            AggregationType.MAX: self._max_agg,
            AggregationType.FIRST: self._first_agg,
            AggregationType.LAST: self._last_agg,
            AggregationType.CUSTOM: self._custom_agg,
        }

    def aggregate_metric_results(
        self, results: List[BaseMetricResult], result_class: Type[BaseMetricResult] = None
    ) -> Dict[str, Any]:
        """聚合多个 MetricResult"""
        if not results:
            raise ValueError("No results to aggregate")

        # 使用第一个结果的类型作为聚合结果的类型
        if result_class is None:
            result_class = results[0].__class__

        aggregation_configs = result_class.get_aggregation_configs()

        # 聚合每个字段
        aggregated_data = {}

        for field_name, config in aggregation_configs.items():
            agg_type = config.get("agg_type")
            agg_func = config.get("agg_func")
            values = [
                getattr(result, field_name) for result in results if result is not None and result.passed is not None
            ]
            if not values:
                aggregated_data[field_name] = None
                continue

            aggregated_value = self.aggregation_functions[agg_type](values, agg_func)
            aggregated_data[field_name] = aggregated_value

        print(aggregated_data)

        return aggregated_data

    def aggregate_evaluation_results(
        self, results: List[EvaluationResult], metric_name: Optional[str] = None
    ) -> Dict[str, Dict[str, Any]]:
        """聚合多个 EvaluationResult - 按 metric 名称分组"""
        # 按 metric 名称分组
        metric_groups = defaultdict(list)

        for eval_result in results:
            for metric_result in eval_result.result:
                metric_key = metric_result.metric_name
                if metric_name is None or metric_key == metric_name:
                    metric_groups[metric_key].append(metric_result)

        # 聚合每个 metric
        aggregated_results = {}
        for metric_name_key, metric_results in metric_groups.items():
            if metric_results:
                # 确保所有结果都是同一类型
                result_class = metric_results[0].__class__
                aggregated_results[metric_name_key] = self.aggregate_metric_results(metric_results, result_class)

        return aggregated_results

    def aggregate_from_json_files(
        self, json_files: List[Union[str, Path]], metric_name: Optional[str] = None
    ) -> Dict[str, Any]:
        """从 JSON 文件聚合 MetricResult"""
        results = []

        for json_file in json_files:
            try:
                result = EvaluationResultSerializer.from_json(json_file)
                results.append(result)
            except Exception as e:
                print(f"Warning: Failed to load {json_file}: {e}")

        if not results:
            raise ValueError("No valid results loaded from JSON files")

        return self.aggregate_evaluation_results(results, metric_name)

    def aggregate_from_directory(
        self, input_dir: Union[str, Path], metric_name: str = None
    ) -> Dict[str, Dict[str, Any]]:
        """从目录中的 JSON 文件聚合结果"""
        input_dir = Path(input_dir)

        if not input_dir.exists():
            raise FileNotFoundError(f"Input directory not found: {input_dir}")

        # 加载所有评估结果
        eval_results = BatchResultSerializer.load_batch_results(input_dir)

        return self.aggregate_evaluation_results(eval_results, metric_name)

    # 聚合函数实现
    def _count_agg(self, values: List[Any], agg_func=None) -> int:
        """计数聚合"""
        return len(values)

    def _sum_agg(self, values: List[Any], agg_func=None) -> Any:
        """求和聚合"""
        if not values:
            return 0
        return sum(values)

    def _mean_agg(self, values: List[Any], agg_func=None) -> float:
        """均值聚合"""
        if not values:
            return 0.0
        return statistics.mean(values)

    def _min_agg(self, values: List[Any], agg_func=None) -> Any:
        """最小值聚合"""
        if not values:
            return None
        return min(values)

    def _max_agg(self, values: List[Any], agg_func=None) -> Any:
        """最大值聚合"""
        if not values:
            return None
        return max(values)

    def _first_agg(self, values: List[Any], agg_func=None) -> Any:
        """第一个值聚合"""
        return values[0] if values else None

    def _last_agg(self, values: List[Any], agg_func=None) -> Any:
        """最后一个值聚合"""
        return values[-1] if values else None

    def _custom_agg(self, values: List[Any], agg_func=None) -> Any:
        """自定义聚合"""
        if agg_func and callable(agg_func):
            return agg_func(values)
        else:
            # 如果没有自定义函数，返回第一个值
            return values[0] if values else None


class AggregationReport:
    """聚合报告生成器"""

    def __init__(self, aggregation_service: AggregationService):
        self.aggregation_service = aggregation_service

    def generate_summary_report(
        self, aggregated_results: Dict[str, BaseMetricResult], output_file: Union[str, Path] = None
    ) -> Dict[str, Any]:
        """生成汇总报告"""
        report = {
            "summary": {
                "total_metrics": len(aggregated_results),
                "timestamp": datetime.now().isoformat(),
            },
            "metrics": {},
        }

        for metric_name, result in aggregated_results.items():
            report["metrics"][metric_name] = {
                "passed": result.passed,
                "execution_time": result.execution_time,
                "error_count": len(result.error_messages),
                "warning_count": len(result.warning_messages),
                "data": result.to_dict(),
            }

        if output_file:
            with open(output_file, "w", encoding="utf-8") as f:
                json.dump(report, f, indent=2, ensure_ascii=False)

        return report

    def export_aggregated_results(
        self, aggregated_results: Dict[str, Dict[str, Any]], output_dir: Union[str, Path]
    ) -> List[Path]:
        """导出聚合结果"""
        output_dir = Path(output_dir)
        output_dir.mkdir(parents=True, exist_ok=True)

        saved_files = []
        for metric_name, result in aggregated_results.items():
            filename = f"aggregated_{metric_name}.json"
            file_path = output_dir / filename

            with open(file_path, "w", encoding="utf-8") as f:
                json.dump(result, f, indent=2, ensure_ascii=False)

            saved_files.append(file_path)

        return saved_files
