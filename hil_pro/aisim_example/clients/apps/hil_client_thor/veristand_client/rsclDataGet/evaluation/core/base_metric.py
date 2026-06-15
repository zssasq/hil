from abc import ABC, abstractmethod
from typing import TypeVar, Generic, Type, List, Dict, Any, Optional, Iterable, Union, Literal
import time
import logging
from pathlib import Path
import copy
import pandas as pd

from evaluation.dataset import Dataset, DataMeta, FieldT
from evaluation.core.result import BaseMetricResult
from evaluation.common.plotting import PlotService
from evaluation.common.exceptions import EvaluationError, MetricError

T = TypeVar("T", bound=BaseMetricResult)

METRICS_ROOT = str(Path(__file__).parent.parent / "metrics")


class classproperty(property):
    def __get__(self, obj, cls):
        return self.fget(cls)

    def __set__(self, obj, value):
        return self.fset(type(obj), value)


class BaseMetric(ABC, Generic[T]):
    """泛型基础评估指标类"""

    DESC: str = ""
    TOPICS: List[str] = []
    TABLES: Dict[str, Iterable[FieldT]] = {}
    CHARTS: Dict[str, Iterable[str]] = {}
    PARAMETERS: Dict[str, Any] = {}

    RESULT_TYPE: Type[T] = BaseMetricResult

    def __init__(self, *args, meta: DataMeta = None, **kwargs):
        self._dataset: Dataset = None
        self.meta: DataMeta = meta
        self.parameters: Dict[str, Any] = {**self.PARAMETERS, **kwargs}

        self.result: Dict[str, Any] = {}
        self.custom_dataframes: Dict[str, Any] = {}
        self.charts_generated: List[str] = []

        self.logger = logging.getLogger(f"{self.__class__.__name__}")

        self._topics = copy.deepcopy(self.TOPICS)
        self._tables = copy.deepcopy(self.TABLES)
        self._charts = copy.deepcopy(self.CHARTS)

        # 简化的错误收集
        self.errors: List[str] = []
        self.warnings: List[str] = []

        self.plot_service = PlotService()

    @classproperty
    def name(cls) -> str:
        return cls.__name__

    @property
    def dataset(self) -> Dataset:
        return self._dataset

    def set_dataset(self, dataset: Dataset) -> None:
        self._dataset = dataset

    def create_result(self, **kwargs) -> T:
        """创建结果对象 - 子类需要设置 RESULT_TYPE 类变量"""
        if not hasattr(self, "RESULT_TYPE"):
            raise NotImplementedError("Subclasses must define RESULT_TYPE class variable")

        # 设置默认参数
        default_kwargs = {"metric_name": self.name, "dataset_name": self.meta.name if self.meta else "unknown"}

        # 合并用户提供的参数
        default_kwargs.update(kwargs)

        # 创建结果对象
        return self.RESULT_TYPE(**default_kwargs)

    @abstractmethod
    def eval(self) -> T:
        """
        执行评估逻辑 - 子类需要实现
        直接返回 MetricResult 对象
        """
        pass

    def setup(self):
        """评估前准备"""
        pass

    def teardown(self):
        """评估后清理"""
        pass

    def run_eval(self) -> T:
        """运行评估并返回结果"""
        start_time = time.time()

        try:
            self.logger.info(f"Starting evaluation: {self.name}")
            self._clear_errors()
            result = self.eval()
            self._add_errors_to_result(result)
        except EvaluationError as e:
            self.logger.error(f"Evaluation failed : {e}")
            self._add_error(f"Evaluation failed : {str(e)}")
            result = self.create_result()
            self._add_errors_to_result(result)
        except Exception as e:
            # 单个 metric 评估异常，单个metric不通过
            self.logger.error(f"Evaluation failed : {e}", exc_info=True)
            self._add_error(f"Unexpected exception: {str(e)}")
            result = self.create_result()
            self._add_errors_to_result(result)
        finally:
            result.execution_time = time.time() - start_time
            return result

    def _add_errors_to_result(self, result: T):
        """将错误信息添加到结果中"""
        # 直接设置错误和警告信息
        result.error_messages = self.errors.copy()
        result.warning_messages = self.warnings.copy()

    # 简化的错误处理方法
    def _add_error(self, message: str):
        """添加错误"""
        self.errors.append(message)

    def _add_warning(self, message: str):
        """添加警告"""
        self.warnings.append(message)

    def _clear_errors(self):
        """清除所有错误和警告"""
        self.errors.clear()
        self.warnings.clear()

    # 便捷方法，供子类使用
    def add_error(self, message: str):
        """添加错误"""
        self._add_error(message)

    def add_warning(self, message: str):
        """添加警告"""
        self._add_warning(message)

    def eval_error(self, message: str):
        raise MetricError(message)

    def eval_failed(self, message: str) -> T:
        return self.create_result(passed=False, error_messages=[message])

    def check_data_requirement(self, condition: bool, message: str) -> bool:
        """检查数据要求，不满足时记录错误"""
        if not condition:
            self.add_error(f"Data requirement not met: {message}")
            return False
        return True

    def add_topic(self, *topic: str):
        """添加主题"""
        return self.add_topics(topic)

    def add_topics(self, topics: Iterable[str]):
        """添加多个主题"""
        for topic in topics:
            if topic not in self._topics:
                self._topics.append(topic)

    def add_table(self, name: str, fields: Iterable[FieldT]):
        """动态更改 tables 的定义"""
        self.add_topic(name)
        self._tables[name] = fields

    def table(self, name: str, remapping: bool = False) -> Any:  # 返回 pd.DataFrame
        """获取数据表"""
        if name not in self._tables:
            raise ValueError(f"Not found table {name} in {self.name} class")

        return self.dataset.table(name, self._tables[name], remapping)

    def export_table(self, data: Any, name: str):
        """将自定义的 data 添加到待导出列表"""
        self.custom_dataframes[name] = data

    def export_tables(self, save_path: Optional[Union[str, Path]] = None):
        """导出所有的 tables"""
        if save_path is None:
            save_path = self.meta.out_path if self.meta else "./output"

        export_root = Path(save_path)
        export_root.mkdir(parents=True, exist_ok=True)

        def topic_to_filename(t_name: str):
            return t_name.strip("/").replace("/", "_")

        for topic_name, cols in self._tables.items():
            try:
                table_name = f"{topic_name}/{self.name}"
                data = self.dataset.table(topic_name, cols, remapping=True)
                file_name = export_root / f"{topic_to_filename(table_name)}.csv"
                data.to_csv(file_name, index=False)
            except Exception as e:
                self.logger.warning(f"Skip to export table {topic_name}: {e}")
                continue

        for t_name, t_data in self.custom_dataframes.items():
            try:
                file_name = export_root / f"{t_name}_{self.name}.csv"
                t_data.to_csv(file_name, index=False)
            except Exception as e:
                self.logger.warning(f"skip to export table {t_name}: {e}")
                continue

    def add_chart(
        self,
        data: pd.DataFrame,
        chart_name: str,
        x: str = "timestamp",
        y: Optional[Union[str, Iterable[str]]] = None,
        mode: Literal["line", "scatter"] = "line",
    ):
        """
        添加自定义的chart, 如果 chart_name 已经存在,会和已经存在的 chart 合并
        """
        if y is None:
            y = [col for col in data.columns if col != x]
        elif isinstance(y, str):
            y = [y]
        else:
            y = [it for it in y]

        self.plot_service.add_chart(data, chart_name, x, y, mode)

    def _export_default_charts(self):
        if len(self._charts) == 0:
            logging.warning("No default chart for export")
            return

        df_mapping: Dict[str, pd.DataFrame] = {}
        time_start = self.dataset.time_start
        for t_name, cols in self._tables.items():
            data = self.dataset.table(t_name, cols, remapping=True)
            data["time_s"] = (data["timestamp"] - time_start) * 1e-9
            df_mapping[t_name] = data

        if len(df_mapping) == 0:
            logging.error("table is empty, do not export charts")
            return

        for chart_name, series_list in self._charts.items():
            grouped_series: Dict[str, List[str]] = {}
            for series in series_list:
                if (
                    series in ("timestamp", "record_ns", "seq_num", "seq", "header.seq", "nanoSec")
                    or "nanoSec" in series
                ):
                    continue

                find_series = False
                for df_name, df in df_mapping.items():
                    for col in df.columns:
                        if col == series or col.endswith(f".{series}"):
                            grouped_series[df_name] = [col] + (grouped_series.get(df_name, []))
                            find_series = True
                            break
                if not find_series:
                    logging.warning(f"Chart '{chart_name}': No data columns found for series({series}) in any table")

            for df_name, cols in grouped_series.items():
                self.plot_service.add_chart(df_mapping.get(df_name), chart_name, "time_s", cols)

    def export_charts(self, figure_file: str = None):
        """
        导出 charts 到文件
        """
        self._export_default_charts()

        if figure_file is None:
            figure_file = Path(self.meta.out_path, f"{self.name}.png")
        self.plot_service.export(figure_file)
