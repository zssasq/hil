from .dataset import Dataset, DataMeta, FieldT

from .datasource import DataSource, DataLoader
from .datasource import RsclbagDataSource, RsclbagLoader
from .datasource import FaultListDataSource, FaultListLoader
from .datasource import CsvDataSource, CsvLoader

# 向后兼容的导入
from .dataset import Dataset as OriginalDataset

# 导出所有公共接口
__all__ = [
    # 基础类
    "DataSource",
    "DataLoader",
    # 数据集
    "Dataset",
    "DataMeta",
    "FieldT",
    # 数据源实现
    "RsclbagDataSource",
    "RsclbagLoader",
    "FaultListDataSource",
    "FaultListLoader",
    "CsvDataSource",
    "CsvLoader",
    # 向后兼容
    "OriginalDataset",
]
