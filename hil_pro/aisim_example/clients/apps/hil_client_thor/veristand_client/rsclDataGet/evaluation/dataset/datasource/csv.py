from typing import Dict, List, Any, Union, Optional, Tuple
import pandas as pd
from pathlib import Path
import logging

from .base import DataSource, DataLoader
from evaluation.dataset.utils import FieldT


class CsvDataSource(DataSource):
    """CSV 数据源实现"""

    def __init__(self, source_path: Union[str, Path]):
        super().__init__(source_path)
        self._csv_data: Dict[str, pd.DataFrame] = {}

    @property
    def topics(self) -> List[str]:
        return list(self._csv_data.keys())

    @property
    def time_start(self) -> int:
        if self._time_start is not None:
            return self._time_start

        # 从所有 CSV 文件中找到最早的时间戳
        earliest_times = []
        for df in self._csv_data.values():
            if "timestamp" in df.columns and not df.empty:
                earliest_times.append(df["timestamp"].min())

        self._time_start = min(earliest_times) if earliest_times else 0
        return self._time_start

    def get_table(self, topic: str, fields: Optional[List[FieldT]] = None, remapping: bool = False) -> pd.DataFrame:
        """获取 CSV 数据表"""
        if not self.validate_topic(topic):
            raise ValueError(f"Topic {topic} not found in CSV data")

        df = self._csv_data[topic]
        available_fields = [f for f in fields if f in df.columns] if fields else [col for col in df.columns]

        if not available_fields:
            raise ValueError(f"None of the requested fields {fields} found in CSV data")

        return df[available_fields].copy()

    def get_column(self, topic: str, field: str) -> pd.Series:
        """获取 CSV 数据列"""
        if not self.validate_topic(topic):
            raise ValueError(f"Topic {topic} not found in CSV data")

        if field not in self._csv_data[topic].columns:
            raise ValueError(f"Field {field} not found in CSV data")

        return self._csv_data[topic][field].copy()

    def get_available_fields(self, topic: str) -> List[str]:
        """获取可用字段"""
        if topic in self._csv_data:
            return list(self._csv_data[topic].columns)
        return []

    def load_data(self, include_topics: List[str]) -> None:
        """加载 CSV 数据"""
        loaded_count = 0
        for csv_file in self.source_path.glob("*.csv"):
            topic_name = csv_file.stem  # 使用文件名作为主题名

            if include_topics and topic_name not in include_topics:
                continue

            try:
                df = pd.read_csv(csv_file)
                self._csv_data[topic_name] = df
                loaded_count += 1
                self.logger.debug(f"Loaded CSV file: {csv_file.name}")
            except Exception as e:
                self.logger.error(f"Failed to load CSV file {csv_file}: {e}")

        self.logger.info(f"Loaded {loaded_count} CSV files")

    def truncate_by_time(self, begin_ts: Optional[int] = None, end_ts: Optional[int] = None):
        """根据时间截断数据"""
        if begin_ts is None and end_ts is None:
            return

        for topic, df in self._csv_data.items():
            if "timestamp" in df.columns:
                mask = pd.Series([True] * len(df), index=df.index)

                if begin_ts is not None:
                    mask &= df["timestamp"] >= begin_ts
                if end_ts is not None:
                    mask &= df["timestamp"] <= end_ts

                self._csv_data[topic] = df[mask].copy()

        self._time_start = None
        self.logger.info(f"Truncated data: {begin_ts} to {end_ts}")

    def get_time_range(self) -> Tuple[int, int]:
        """获取数据的时间范围（秒）"""
        if not self._csv_data:
            return 0, 0

        all_timestamps = []
        for df in self._csv_data.values():
            if "timestamp" in df.columns and not df.empty:
                all_timestamps.extend(df["timestamp"].tolist())

        if not all_timestamps:
            return 0, 0

        start_time = min(all_timestamps)
        end_time = max(all_timestamps)

        return start_time, end_time


class CsvLoader(DataLoader):
    """CSV 数据加载器"""

    @staticmethod
    def can_load(source_path: Union[str, Path]) -> bool:
        """检查是否包含 CSV 文件"""
        path = Path(source_path)
        if not path.is_dir():
            return False

        return any(path.glob("*.csv"))

    @staticmethod
    def load(source_path: Union[str, Path], include_topics: List[str]) -> CsvDataSource:
        """加载 CSV 数据源"""
        data_source = CsvDataSource(source_path)
        data_source.load_data(include_topics)
        return data_source

    @staticmethod
    def get_loader_name() -> str:
        return "CsvLoader"
