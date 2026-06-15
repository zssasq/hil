from typing import Dict, List, Any, Union, Optional, Tuple
import pandas as pd
from pathlib import Path
import logging
from dataclasses import dataclass, asdict

from .datasource.base import DataSource, DataLoader
from .datasource.rsclbag import RsclbagDataSource, RsclbagLoader
from .datasource.fault_list import FaultListDataSource, FaultListLoader
from .datasource.csv import CsvDataSource, CsvLoader

from ..common.exceptions import DatasetError


# 向后兼容的类型定义
FieldT = Union[str, Tuple[str, str], List[str]]


@dataclass
class DataMeta:
    """数据元信息"""

    name: str
    src_path: str
    rel_dir: str
    out_path: str

    def to_dict(self) -> Dict[str, Any]:
        return asdict(self)


class Dataset:
    """统一的数据集接口"""

    def __init__(
        self, data_sources: List[DataSource], begin_time: Optional[float] = None, end_time: Optional[float] = None
    ):
        self._data_sources = data_sources
        self._begin_time = begin_time
        self._end_time = end_time
        self._combined_topics = self._get_combined_topics()
        self._time_start = self._get_dataset_time_start()
        self.logger = logging.getLogger(self.__class__.__name__)

        # 应用时间截断到所有数据源
        self.truncate_by_time(begin_time, end_time)

    @property
    def topics(self) -> List[str]:
        """获取所有可用的主题"""
        return self._combined_topics

    @property
    def time_start(self) -> int:
        """获取最早的时间戳"""
        return self._time_start

    def table(self, topic: str, fields: Optional[List[FieldT]] = None, remapping: bool = False) -> pd.DataFrame:
        """获取数据表"""
        for source in self._data_sources:
            if topic in source.topics:
                try:
                    return source.get_table(topic, fields, remapping)
                except Exception as e:
                    self.logger.error(f"Failed to get table {topic} from {source.__class__.__name__}: {e}")
                    continue

        raise DatasetError(f"Topic {topic} not found in any data source")

    def column(self, topic: str, field: str) -> pd.Series:
        """获取数据列"""
        for source in self._data_sources:
            if topic in source.topics:
                try:
                    return source.get_column(topic, field)
                except Exception as e:
                    self.logger.error(f"Failed to get column {field} from topic {topic}: {e}")
                    continue

        raise DatasetError(f"Topic {topic} not found in any data source")

    def get_available_fields(self, topic: str) -> List[str]:
        """获取主题的可用字段"""
        for source in self._data_sources:
            if topic in source.topics:
                return source.get_available_fields(topic)
        return []

    def _get_combined_topics(self) -> List[str]:
        """获取所有数据源的合并主题列表"""
        topics = []
        for source in self._data_sources:
            topics.extend(source.topics)
        return list(set(topics))  # 去重

    def _get_dataset_time_start(self) -> int:
        """获取所有数据源中最早的时间戳"""
        # 如果 datasources中包含rsclbag datasource，以其作为时间基准
        for source in self._data_sources:
            if isinstance(source, RsclbagDataSource):
                return source.time_start

        time_starts = [source.time_start for source in self._data_sources if source.time_start > 0]
        return min(time_starts) if time_starts else 0

    def truncate_by_time(self, begin_time: Optional[float] = None, end_time: Optional[float] = None):
        """根据时间截断数据"""
        begin_ts = (int(begin_time * 1e9) + self._time_start) if begin_time is not None else None
        end_ts = (int(end_time * 1e9) + self._time_start) if end_time is not None else None
        for source in self._data_sources:
            source.truncate_by_time(begin_ts, end_ts)
            self.logger.info(f"Truncated data in {source.__class__.__name__} from {begin_time} to {end_time}")

        self._time_start = self._get_dataset_time_start()

    def get_time_range(self) -> Tuple[int, int]:
        """获取数据的时间范围（秒）"""
        start_times = []
        end_times = []

        for source in self._data_sources:
            start, end = source.get_time_range()
            if start == 0 and end == 0:
                continue

            start_times.append(start)
            end_times.append(end)

        if not start_times:
            return 0, 0

        return min(start_times), max(end_times)

    def get_duration(self) -> float:
        """获取数据的时间范围（秒）"""
        start, end = self.get_time_range()
        return (end - start) * 1e-9

    @staticmethod
    def load(
        source_path: Union[str, Path],
        include_topics: List[str],
        begin_time: Optional[float] = None,
        end_time: Optional[float] = None,
    ) -> "Dataset":
        """自动检测并加载数据源"""
        path = Path(source_path)
        data_sources = []

        rscl_datasource = RsclbagLoader.load(path, include_topics)
        data_sources.append(rscl_datasource)

        if FaultListLoader.can_load(path, include_topics):
            record_offset = rscl_datasource.get_record_offset()
            fault_datasource = FaultListLoader.load(path, include_topics, -record_offset)
            data_sources.append(fault_datasource)
            logging.info(f"Successfully loaded fault list data with {FaultListLoader.get_loader_name()}")

        if CsvLoader.can_load(path):
            csv_datasource = CsvLoader.load(path, include_topics)
            data_sources.append(csv_datasource)
            logging.info(f"Successfully loaded csv data with {CsvLoader.get_loader_name()}")

        if not data_sources:
            raise DatasetError(f"No supported data sources found in {source_path}")

        # 创建数据集对象
        dataset = Dataset(data_sources, begin_time, end_time)

        return dataset

    def __bool__(self):
        """逻辑运算时 None 当作 False"""
        return bool(self._data_sources)

    def export_table(self, save_path: Union[str, Path]):
        """导出数据表"""
        export_root = Path(save_path)
        export_root.mkdir(parents=True, exist_ok=True)

        def topic_to_filename(t_name: str):
            return t_name.strip("/").replace("/", "_")

        for source in self._data_sources:
            for topic in source.topics:
                try:
                    # 获取所有可用字段
                    fields = source.get_available_fields(topic)
                    if fields:
                        table_data = source.get_table(topic, fields)
                        file_name = export_root / f"{topic_to_filename(topic)}.csv"
                        table_data.to_csv(file_name, index=False)
                        logging.debug(f"Exported table: {file_name}")
                except Exception as e:
                    logging.error(f"Failed to export table for topic {topic}: {e}")
