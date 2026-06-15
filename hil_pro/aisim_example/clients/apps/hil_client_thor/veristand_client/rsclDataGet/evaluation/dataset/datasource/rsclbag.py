from typing import Dict, List, Any, Union, Optional, Tuple
import pandas as pd
import numpy as np
from pathlib import Path
import logging

from .base import DataSource, DataLoader
from .load_rsclbag import read_bags
from evaluation.dataset.utils import (
    FieldT,
    create_cache_key,
    get_all_nested_fields,
    extract_fields,
    build_fields_mapping,
    normalize_to_dataframe,
    get_nested_value,
)


class RsclbagDataSource(DataSource):
    """RSCL bag 数据源实现"""

    def __init__(self, source_path: Union[str, Path]):
        super().__init__(source_path)
        self._table_cache: Dict[str, pd.DataFrame] = {}
        self._column_cache: Dict[str, np.ndarray] = {}

    @property
    def topics(self) -> List[str]:
        return list(self._data.keys())

    @property
    def time_start(self) -> int:
        if self._time_start is not None:
            return self._time_start

        if not self._data:
            return 0

        time_s = []
        for msgs in self._data.values():
            if len(msgs) > 0:
                time_s.append(msgs[0]["timestamp"])

        self._time_start = min(time_s) if time_s else 0
        return self._time_start

    def get_record_offset(self) -> int:
        """获取topic的记录时间戳和原始时间戳的偏移量（纳秒）"""
        if not self._data:
            return 0

        offsets = []
        for msgs in self._data.values():
            if len(msgs) > 0:
                offset = msgs[0]["record_ns"] - msgs[0]["timestamp"]
                logging.info(f"Record offset: {offset}")
                offsets.append(offset)

        return int(sum(offsets) / len(offsets)) if offsets else 0

    def get_table(self, topic: str, fields: Optional[List[FieldT]] = None, remapping: bool = False) -> pd.DataFrame:
        """获取数据表"""
        if not self.validate_topic(topic):
            raise ValueError(f"Topic {topic} not found in data source")

        # TODO: 需要优化缓存机制
        cache_key = create_cache_key(topic, remapping, fields=fields)

        if cache_key in self._table_cache:
            return self._table_cache[cache_key]

        message_list = self._data[topic]

        if fields:
            if "timestamp" not in fields:
                fields = ["timestamp"] + list(fields)
        else:
            fields = self.get_available_fields(topic)

        try:
            fields_mapping = build_fields_mapping(fields, remapping)
            new_fields = [field for field in fields_mapping.keys()]
            df_columns = {field: new_name for field, new_name in fields_mapping.items() if new_name is not None}
            table_data = extract_fields(message_list, new_fields)

            df = normalize_to_dataframe(table_data)
            if len(new_fields) > 0:
                df = df[new_fields]

            df.rename(columns=df_columns, inplace=True)

            self._table_cache[cache_key] = df
            return df
        except Exception as e:
            self.logger.error(f"Failed to extract data for topic {topic}: {e}")
            self.logger.exception(e)
            raise

    def get_column(self, topic: str, field: str) -> pd.Series:
        """获取数据列"""
        if not self.validate_topic(topic):
            raise ValueError(f"Topic {topic} not found in data source")

        cache_key = f"{topic}/{field}"

        if cache_key in self._column_cache:
            return pd.Series(self._column_cache[cache_key])

        message_list = self._data[topic]

        try:
            data = [get_nested_value(d, field) for d in message_list]
            column_data = np.array(data)
            self._column_cache[cache_key] = column_data
            return pd.Series(column_data)
        except Exception as e:
            self.logger.error(f"Failed to extract column {field} from topic {topic}: {e}")
            raise

    def get_available_fields(self, topic: str) -> List[str]:
        """获取可用字段"""
        if topic in self._data and self._data[topic]:
            return get_all_nested_fields(self._data[topic])
        return []

    def load_data(self, include_topics: List[str]) -> None:
        """加载 RSCL bag 数据"""
        try:
            self._data = read_bags(str(self.source_path), set(include_topics))
            self.logger.info(f"Loaded {len(self._data)} topics from RSCL bag")
        except Exception as e:
            self.logger.error(f"Failed to load RSCL bag data: {e}")
            raise

    def truncate_by_time(self, begin_ts: Optional[int] = None, end_ts: Optional[int] = None):
        """根据时间截断数据"""
        if begin_ts is None and end_ts is None:
            return

        # 清除缓存
        self._table_cache.clear()
        self._column_cache.clear()

        for topic, msgs in self._data.items():
            filtered_msgs = []
            for msg in msgs:
                if "timestamp" in msg:
                    timestamp = msg["timestamp"]
                    if begin_ts is not None and timestamp < begin_ts:
                        continue
                    if end_ts is not None and timestamp > end_ts:
                        continue
                    filtered_msgs.append(msg)
            self._data[topic] = filtered_msgs

        self._time_start = None

        self.logger.info(f"Truncated data: {begin_ts} to {end_ts}")

    def get_time_range(self) -> Tuple[int, int]:
        """获取数据的时间范围（秒）"""
        if not self._data:
            return 0, 0

        start_times = []
        end_times = []
        for msgs in self._data.values():
            if len(msgs) > 0:
                start_time = msgs[0]["timestamp"]
                end_time = msgs[-1]["timestamp"]
                start_times.append(start_time)
                end_times.append(end_time)

        if not start_times or not end_times:
            return 0, 0

        start_time = min(start_times)
        end_time = max(end_times)

        return start_time, end_time


class RsclbagLoader(DataLoader):
    """RSCL bag 数据加载器"""

    @staticmethod
    def can_load(source_path: Union[str, Path]) -> bool:
        """检查是否为 RSCL bag 目录"""
        path = Path(source_path)
        if not path.is_dir():
            return False

        # 检查是否包含 .rsclbag 文件
        return any(path.glob("*.rsclbag"))

    @staticmethod
    def load(source_path: Union[str, Path], include_topics: List[str]) -> RsclbagDataSource:
        """加载 RSCL bag 数据源"""
        data_source = RsclbagDataSource(source_path)
        data_source.load_data(include_topics)
        return data_source

    @staticmethod
    def get_loader_name() -> str:
        return "RsclbagLoader"
