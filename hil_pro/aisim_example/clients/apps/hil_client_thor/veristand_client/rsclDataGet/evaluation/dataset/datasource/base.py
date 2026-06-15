from abc import ABC, abstractmethod
from typing import Dict, List, Any, Optional, Union, Tuple
from pathlib import Path
import logging
import pandas as pd

from evaluation.dataset.utils import FieldT


class DataSource(ABC):
    """数据源抽象基类"""

    def __init__(self, source_path: Union[str, Path]):
        self.source_path = Path(source_path)
        self._data: Dict[str, Any] = {}
        self._time_start: Optional[int] = None
        self.logger = logging.getLogger(self.__class__.__name__)

    @property
    @abstractmethod
    def topics(self) -> List[str]:
        """获取所有可用的数据主题"""
        pass

    @property
    @abstractmethod
    def time_start(self) -> int:
        """获取数据开始时间戳"""
        pass

    @abstractmethod
    def get_table(self, topic: str, fields: Optional[List[FieldT]] = None, remapping: bool = False) -> pd.DataFrame:
        """获取指定主题和字段的数据表"""
        pass

    @abstractmethod
    def get_column(self, topic: str, field: str) -> pd.Series:
        """获取指定主题和字段的数据列"""
        pass

    @abstractmethod
    def load_data(self, include_topics: List[str]) -> None:
        """加载数据"""
        pass

    @abstractmethod
    def truncate_by_time(self, begin_ts: Optional[int] = None, end_ts: Optional[int] = None) -> None:
        """根据时间戳截断数据"""
        pass

    @abstractmethod
    def get_time_range(self) -> Tuple[int, int]:
        """获取数据的时间范围（纳秒）"""
        pass

    def get_duration(self) -> float:
        """获取数据的时间范围（秒）"""
        start, end = self.get_time_range()
        return (end - start) / 1e9

    def validate_topic(self, topic: str) -> bool:
        """验证主题是否存在"""
        return topic in self.topics

    def get_available_fields(self, topic: str) -> List[str]:
        """获取主题的可用字段（子类可重写）"""
        return []


class DataLoader(ABC):
    """数据加载器抽象基类"""

    @staticmethod
    @abstractmethod
    def can_load(source_path: Union[str, Path]) -> bool:
        """检查是否可以加载指定路径的数据"""
        pass

    @staticmethod
    @abstractmethod
    def load(source_path: Union[str, Path], include_topics: List[str]) -> DataSource:
        """加载数据源"""
        pass

    @staticmethod
    def get_loader_name() -> str:
        """获取加载器名称"""
        return "UnknownLoader"
