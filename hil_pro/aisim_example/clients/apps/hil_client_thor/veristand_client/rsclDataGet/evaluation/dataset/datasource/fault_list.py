from typing import Dict, List, Any, Union, Optional, Tuple, Collection
from pathlib import Path
from datetime import datetime, timezone
from concurrent.futures import ThreadPoolExecutor
import logging
import re

import pandas as pd

from .base import DataSource, DataLoader
from evaluation.dataset.utils import FieldT


class FaultListParser:
    """故障列表解析器"""

    def __init__(self, tz_info: timezone = timezone.utc):
        self.tzinfo = tz_info
        self.timestamp_pattern = re.compile(r"\[(.*?)\]")
        self.occur_time_pattern = re.compile(r".*OccurTime:(\d{4}-\d{2}-\d{2}\s+\d{2}:\d{2}:\d{2}\.\d+)")
        self.key_value_pattern = re.compile(r"(\w+)\[(.+?)\](?=,|$)")

    def parse_log_line(self, line: str) -> Optional[Dict[str, Any]]:
        """解析单行日志"""
        try:
            result = {}

            # 解析时间戳
            timestamp_match = self.timestamp_pattern.match(line)
            if not timestamp_match:
                return None

            rec_time_str = timestamp_match.group(1)
            record_ns = datetime.strptime(rec_time_str, "%Y-%m-%d %H:%M:%S.%f").replace(tzinfo=self.tzinfo)
            result["record_ns"] = int(record_ns.timestamp()) * int(1e9) + int(record_ns.microsecond) * 1000

            # 解析发生时间
            occur_match = self.occur_time_pattern.match(line)
            if not occur_match:
                return None

            occur_time_str = occur_match.group(1).strip()
            occur_time = datetime.strptime(occur_time_str, "%Y-%m-%d %H:%M:%S.%f").replace(tzinfo=self.tzinfo)
            result["timestamp"] = int(occur_time.timestamp()) * int(1e9) + int(occur_time.microsecond) * 1000

            # 解析键值对
            matches = self.key_value_pattern.findall(line)
            for key, value in matches:
                result[key] = value

            return result

        except (ValueError, AttributeError) as e:
            logging.debug(f"解析行失败: {line[:100]}... 错误: {e}")
            return None

    def parse_file(self, file_path: Path) -> List[Dict[str, Any]]:
        """解析单个文件"""
        fault_list = []

        try:
            file_path = Path(file_path)
            with open(file_path, "r", encoding="utf-8") as fp:
                for line_no, line in enumerate(fp, 1):
                    line = line.strip()
                    if not line:
                        continue

                    item = self.parse_log_line(line)
                    if item:
                        item["line_no"] = line_no
                        item["file_name"] = file_path.name
                        fault_list.append(item)

        except Exception as e:
            logging.error(f"读取文件 {file_path} 时出错: {e}")

        return fault_list


class FaultLoader:
    """故障列表加载器"""

    def __init__(self, max_workers: int = None):
        self.max_workers = max_workers or 4
        self.parser = FaultListParser()

    def load_fault_list(self, *fault_files: str) -> List[Dict[str, Any]]:
        """加载多个故障文件"""
        if not fault_files:
            return []

        all_faults = []

        # 使用线程池并行处理文件
        with ThreadPoolExecutor(max_workers=self.max_workers) as executor:
            future_to_file = {executor.submit(self.parser.parse_file, Path(file)): file for file in fault_files}

            for future in future_to_file:
                try:
                    fault_list = future.result()
                    all_faults.extend(fault_list)
                except Exception as e:
                    file_path = future_to_file[future]
                    logging.error(f"处理文件 {file_path} 时出错: {e}")

        # 按时间戳排序
        all_faults.sort(key=lambda item: item["timestamp"])

        logging.info(f"从 {len(fault_files)} 个文件加载了 {len(all_faults)} 条故障记录")
        return all_faults

    def load_fault_list_from_dir(self, fault_file_dir: str) -> List[Dict[str, Any]]:
        """从目录加载故障列表"""
        search_dir = Path(fault_file_dir)

        if not search_dir.exists():
            logging.warning(f"目录不存在: {fault_file_dir}")
            return []

        fault_files = list(search_dir.glob("*_fault_list"))

        if not fault_files:
            logging.info(f"目录中未找到故障列表文件: {fault_file_dir}")
            return []

        logging.info(f"找到故障列表文件: {[f.name for f in fault_files]}")
        return self.load_fault_list(*[str(f) for f in fault_files])

    def load_fault_list_df(self, fault_file_dir: str) -> pd.DataFrame:
        """加载故障列表为 DataFrame"""
        fault_list = self.load_fault_list_from_dir(fault_file_dir)

        if not fault_list:
            return pd.DataFrame()

        return pd.DataFrame(fault_list)


class FaultListDataSource(DataSource):
    """
    故障列表数据源实现

    如果是回灌数据，rsclbag的timestamp和fault的时间不一致，
        timestamp是数据的原始时间，rec_time是回灌时间，
        fault时间也是回灌时间，所以使用 offset 来修正 fault list 的时间
    offset_time = timestamp - record_ns
    fault list 的时间 = timestamp + offset_time

    如果是原始数据，offset 为 0
    """

    def __init__(self, source_path: Union[str, Path], offset_ns: int = 0):
        super().__init__(source_path)
        self._fault_data: pd.DataFrame = None
        self._offset_ns = offset_ns

    @property
    def topics(self) -> List[str]:
        return ["fault_list"]  # 故障列表只有一个主题

    @property
    def time_start(self) -> int:
        if self._time_start is not None:
            return self._time_start

        if self._fault_data is not None and not self._fault_data.empty:
            self._time_start = int(self._fault_data["timestamp"].min())
        else:
            self._time_start = 0

        return self._time_start

    def get_table(self, topic: str, fields: Optional[List[FieldT]] = None, remapping: bool = False) -> pd.DataFrame:
        """获取故障列表数据表"""
        if topic != "fault_list":
            raise ValueError(f"FaultListDataSource only supports 'fault_list' topic, got: {topic}")

        if self._fault_data is None:
            raise ValueError("Fault data not loaded")

        # 过滤字段
        available_fields = (
            [f for f in fields if f in self._fault_data.columns]
            if fields
            else [col for col in self._fault_data.columns]
        )

        if not available_fields:
            raise ValueError(f"None of the requested fields {fields} found in fault data")

        return self._fault_data[available_fields]

    def get_column(self, topic: str, field: str) -> pd.Series:
        """获取故障列表数据列"""
        if topic != "fault_list":
            raise ValueError(f"FaultListDataSource only supports 'fault_list' topic, got: {topic}")

        if self._fault_data is None:
            raise ValueError("Fault data not loaded")

        if field not in self._fault_data.columns:
            raise ValueError(f"Field {field} not found in fault data")

        return self._fault_data[field].copy()

    def load_data(self, include_topics: List[str]) -> None:
        """加载故障列表数据"""
        if "fault_list" not in include_topics:
            return

        try:
            fault_list = FaultLoader().load_fault_list_from_dir(str(self.source_path))
            self._fault_data = pd.DataFrame(fault_list)
            self._fault_data["timestamp"] += self._offset_ns
            self._fault_data["record_ns"] += self._offset_ns

            self.logger.info(f"Loaded {len(fault_list)} fault records, offset: {self._offset_ns}")
        except Exception as e:
            self.logger.error(f"Failed to load fault list data: {e}")
            raise

    def truncate_by_time(self, begin_ts: Optional[int] = None, end_ts: Optional[int] = None) -> None:
        """根据时间截断数据"""
        if (begin_ts is None and end_ts is None) or self._fault_data is None:
            return

        if "timestamp" in self._fault_data.columns:
            mask = pd.Series([True] * len(self._fault_data), index=self._fault_data.index)

            if begin_ts is not None:
                mask &= self._fault_data["timestamp"] >= begin_ts
            if end_ts is not None:
                mask &= self._fault_data["timestamp"] <= end_ts

            self._fault_data = self._fault_data[mask].copy()

        self._time_start = None
        self.logger.info(f"Truncated data: {begin_ts} to {end_ts}")

    def get_time_range(self) -> Tuple[int, int]:
        """获取数据的时间范围（纳秒）"""
        if self._fault_data is None or self._fault_data.empty or "timestamp" not in self._fault_data.columns:
            return 0, 0

        return self._fault_data["timestamp"].iat[0], self._fault_data["timestamp"].iat[-1]

    def get_available_fields(self, topic: str) -> List[str]:
        if topic != "fault_list":
            raise ValueError(f"FaultListDataSource only supports 'fault_list' topic, got: {topic}")

        if self._fault_data is None:
            raise ValueError("Fault data not loaded")

        return list(self._fault_data.columns)


class FaultListLoader(DataLoader):
    """故障列表数据加载器"""

    @staticmethod
    def can_load(source_path: Union[str, Path], include_topics: Collection[str]) -> bool:
        """检查是否包含故障列表文件"""
        path = Path(source_path)
        if not path.is_dir() or "fault_list" not in include_topics:
            return False

        # 检查是否包含 *_fault_list 文件
        return any(path.glob("*_fault_list"))

    @staticmethod
    def load(source_path: Union[str, Path], include_topics: List[str], offset_ns: int = 0) -> FaultListDataSource:
        """加载故障列表数据源"""
        data_source = FaultListDataSource(source_path, offset_ns)
        data_source.load_data(include_topics)
        return data_source

    @staticmethod
    def get_loader_name() -> str:
        return "FaultListLoader"
