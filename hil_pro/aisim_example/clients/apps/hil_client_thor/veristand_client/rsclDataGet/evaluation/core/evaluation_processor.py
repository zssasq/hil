import logging
import json
from typing import Dict, Any, List, Optional, Union, Tuple
from pathlib import Path
from functools import reduce


from evaluation.common.fs_process import BaseProcessor, ProcessItem
from evaluation.common.exceptions import EvaluationError
from evaluation.dataset import Dataset, DataMeta
from evaluation.common.class_loader import load_classes
from evaluation.runtime import RuntimeConfig, RUNTIME_CONFIG
from evaluation.core import BaseMetric, EvaluationResult, METRICS_ROOT


class EvaluationProcessor(BaseProcessor[EvaluationResult]):
    """评估处理器 - 专门处理评估任务"""

    def __init__(
        self,
        metrics: Optional[List[str]] = None,
        metric_classes: Optional[Dict[str, type]] = None,
        config: Optional[RuntimeConfig] = None,
    ):
        self._ext_metrics = metrics or []
        self._metric_classes = metric_classes or self._load_metric_classes()
        self._config = config or RUNTIME_CONFIG

    def _load_metric_classes(self) -> Dict[str, type]:
        """加载 metric 类"""
        return {s_name: cls for (_, s_name), cls in load_classes(BaseMetric, METRICS_ROOT).items()}

    def process_item(self, item: ProcessItem) -> EvaluationResult:
        """处理单个评估项目"""
        try:
            logging.info(f"Processing dataset: {item.name}")

            # 加载 metrics 配置
            metrics_with_params = self._load_metrics_config(item.src_path)

            # 验证和选择 metrics
            valid_metrics, invalid_metrics = self._validate_metrics(metrics_with_params)

            if invalid_metrics:
                logging.warning(f"Unsupported metrics: {' '.join(invalid_metrics)}")

            if not valid_metrics:
                raise EvaluationError(f"No valid metrics found for dataset: {item.name}")

            # 创建 metric 实例
            metric_instances = self._create_metric_instances(valid_metrics, metrics_with_params, item)

            # 加载数据集
            dataset = self._load_dataset(metric_instances, item)

            # 运行评估
            return self._run_evaluation(metric_instances, item, dataset)

        except Exception as e:
            logging.error(f"Failed to process dataset {item.name}: {e}")
            raise

    def handle_error(self, item: ProcessItem, error: Exception) -> EvaluationResult:
        """处理评估错误"""
        return EvaluationResult(
            dataset_name=item.name,
            passed=None,
            error_messages=[str(error)],
        )

    def _load_metrics_config(self, search_dir: str) -> Dict[str, Dict[str, Any]]:
        """加载 metrics 配置"""
        try:
            metric_file = Path(search_dir) / "metrics.json"
            if not metric_file.exists():
                logging.info(f"No metrics.json found in {search_dir}, using default metrics")
                return {}

            with open(metric_file, "r", encoding="utf-8") as f:
                metric_config = json.load(f)

            return self._parse_metric_config(metric_config)

        except Exception as e:
            logging.error(f"Failed to load metrics config: {e}")
            return {}

    def _parse_metric_config(self, config: Dict[str, Any]) -> Dict[str, Dict[str, Any]]:
        """解析 metrics 配置"""
        import copy

        comm_param = config.get("params", {})
        metrics = config.get("metrics", [])
        metrics_with_params = {}

        for metric in metrics:
            if isinstance(metric, str):
                metrics_with_params[metric] = copy.deepcopy(comm_param)
            elif isinstance(metric, dict) and "name" in metric:
                metric_params = {**comm_param, **metric.get("params", {})}
                metrics_with_params[metric["name"]] = metric_params
            else:
                logging.warning(f"Invalid metric config: {metric}")

        return metrics_with_params

    def _validate_metrics(self, metrics_with_params: Dict[str, Dict[str, Any]]) -> Tuple[List[str], List[str]]:
        """验证和过滤 metrics"""
        selected_metrics = set(list(metrics_with_params.keys()) + self._ext_metrics)
        invalid_metrics = selected_metrics - self._metric_classes.keys()
        valid_metrics = list(selected_metrics.intersection(self._metric_classes.keys()))
        return valid_metrics, list(invalid_metrics)

    def _create_metric_instances(
        self, valid_metrics: List[str], metrics_with_params: Dict[str, Dict[str, Any]], item: ProcessItem
    ) -> List[BaseMetric]:
        """创建 metric 实例"""
        metric_clses = [cls for (metric_name, cls) in self._metric_classes.items() if metric_name in valid_metrics]

        data_meta = DataMeta(item.name, item.src_path, item.rel_dir, item.dst_path)
        metric_instances = []

        for cls in metric_clses:
            try:
                params = metrics_with_params.get(cls.name, {})
                logging.debug(f"Created metric {cls.name} with params: {params}")

                instance = cls(meta=data_meta, **params)
                metric_instances.append(instance)
            except Exception as e:
                logging.error(f"Failed to create metric {cls.name}: {e}")
                raise

        return metric_instances

    def _load_dataset(self, metric_instances: List[BaseMetric], item: ProcessItem) -> Dataset:
        """加载数据集"""

        # 收集所有需要的 topics
        topic_filter = reduce(lambda t, metric: t.union(metric._topics), metric_instances, set())
        logging.info(f"Topics to load: {topic_filter}")

        dataset = Dataset.load(
            item.src_path, topic_filter, begin_time=self._config.begin_time, end_time=self._config.end_time
        )

        if not dataset:
            raise EvaluationError(f"Could not load dataset: {item.name}")

        return dataset

    def _run_evaluation(
        self, metric_instances: List[BaseMetric], item: ProcessItem, dataset: Dataset
    ) -> EvaluationResult:
        """运行评估"""
        passed = True
        eval_result = EvaluationResult(passed=passed, error_messages=[], result=[], dataset_name=item.name)

        for metric in metric_instances:
            try:
                metric.set_dataset(dataset)
                metric.meta = DataMeta(item.name, item.src_path, item.rel_dir, item.dst_path)
                metric.setup()

                metric_res = metric.run_eval()
                passed = passed and metric_res.passed

                eval_result.result.append(metric_res)

                self._export_metric_results(metric, item.dst_path)

            except Exception as e:
                # 数据载入或者导出异常
                logging.error(f"Metric {metric.name} failed: {e}")
                passed = False
                eval_result.error_messages.append(str(e))
            finally:
                try:
                    metric.teardown()
                except Exception as e:
                    logging.warning(f"Failed to teardown metric {metric.name}: {e}")

        eval_result.passed = passed

        self.export_evaluation_result(eval_result, item.dst_path)

        return eval_result

    def _export_metric_results(self, metric: BaseMetric, output_dir: Union[str, Path]) -> None:
        """导出 metric 结果"""
        try:
            if self._config.export_table:
                metric.export_tables(output_dir)

            chart_files = []
            if self._config.export_plot != "none":
                if self._config.export_plot == "png":
                    chart_files.append(Path(output_dir) / f"{metric.meta.name}_{metric.name}.png")
                elif self._config.export_plot == "html":
                    chart_files.append(Path(output_dir) / f"{metric.meta.name}_{metric.name}.html")
                elif self._config.export_plot == "all":
                    chart_files.append(Path(output_dir) / f"{metric.meta.name}_{metric.name}.png")
                    chart_files.append(Path(output_dir) / f"{metric.meta.name}_{metric.name}.html")
                else:
                    logging.warning(f"Invalid export plot type: {self._config.export_plot}")

                for chart_file in chart_files:
                    metric.export_charts(chart_file)
        except Exception as e:
            logging.warning(f"Failed to export results for {metric.name}: {e}")

    def export_evaluation_result(self, evaluation_result: EvaluationResult, output_dir: Union[str, Path]) -> None:
        """导出 evaluation 结果"""
        try:
            with open(Path(output_dir) / "evaluation_result.json", "w", encoding="utf-8") as f:
                json.dump(evaluation_result.to_dict(), f, indent=2, ensure_ascii=False)
        except Exception as e:
            logging.error(f"Failed to export evaluation result: {e}")
            for metric_result in evaluation_result.to_dict().get("result", []):
                try:
                    json.dumps(metric_result)
                except Exception as e:
                    logging.debug(f"Failed to export metric result: {metric_result}")
