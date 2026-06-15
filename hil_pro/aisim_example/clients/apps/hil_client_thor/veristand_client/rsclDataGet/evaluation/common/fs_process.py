import os
import fnmatch
import logging
from pathlib import Path, PurePath
from dataclasses import dataclass, asdict
from concurrent.futures import ThreadPoolExecutor, ProcessPoolExecutor, as_completed
from enum import Enum
from typing import List, Dict, Optional, Callable, Literal, TypeVar, Generic, Union, Protocol
from tqdm import tqdm
from abc import ABC, abstractmethod

from evaluation.dataset.utils import normalize_to_dataframe
from evaluation.common.exceptions import EvaluationError

T = TypeVar("T")


@dataclass
class ProcessItem:
    """处理项目信息"""

    src_path: str  # 原始路径
    dst_path: str  # 输出路径
    name: str  # 文件/目录名
    rel_dir: str  # 相对输入目录的路径
    is_dir: bool  # 是否为目录
    stem: str  # 文件名，不含后缀
    ext: str  # 文件后缀


@dataclass
class ProcessSummary:
    """处理结果统计"""

    total: int
    success: int
    fail: int
    error: int


class AsyncType(Enum):
    """异步处理类型"""

    NONE = 0
    THREAD = 1
    PROCESS = 2


class BaseProcessor(ABC, Generic[T]):
    """基础处理器抽象类"""

    @abstractmethod
    def process_item(self, item: ProcessItem) -> T:
        """处理单个项目"""
        pass

    @abstractmethod
    def handle_error(self, item: ProcessItem, error: Exception) -> T:
        """处理错误"""
        pass


class FsProcessor(Generic[T]):
    """文件系统处理器 - 纯粹的文件处理基类"""

    def __init__(
        self,
        input_dir: Union[str, Path],
        output_dir: Union[str, Path],
        processor: Optional[BaseProcessor[T]] = None,
        recursive: int = 0,
        keep_fs_tree: bool = True,
        filters: List[str] = None,
        excludes: List[str] = None,
        f_type: Literal["file", "dir", "both"] = "dir",
        pool_type: AsyncType = AsyncType.THREAD,
        workers: int = 4,
        show_progress: bool = True,
    ):
        self._input_dir = Path(input_dir)
        self._output_dir = Path(output_dir)
        self._f_type = f_type
        self._filters = filters or []
        self._excludes = excludes or []
        self._recursive = recursive
        self._keep_fs_tree = keep_fs_tree

        self._async_type = pool_type
        self._workers = workers
        self._show_progress = show_progress

        self._processor = processor
        self._summary = ProcessSummary(0, 0, 0, 0)
        self._process_list: List[ProcessItem] = []
        self._process_results: List[T] = []

        # 验证输入目录
        if not self._input_dir.exists():
            raise FileNotFoundError(f"Input directory does not exist: {self._input_dir}")

        # 创建输出目录
        self._output_dir.mkdir(parents=True, exist_ok=True)

    @property
    def process_list(self) -> List[ProcessItem]:
        """获取处理列表"""
        return self._process_list.copy()

    @property
    def results(self) -> List[T]:
        """获取处理结果"""
        return self._process_results.copy()

    @property
    def summary(self) -> ProcessSummary:
        """获取处理统计"""
        return self._summary

    def _match_filters(self, filename: str) -> bool:
        """判断文件是否匹配过滤规则"""
        if not self._filters:
            return True
        return any(fnmatch.fnmatch(filename, pattern) for pattern in self._filters)

    def _is_excluded(self, filename: str) -> bool:
        """判断文件是否被排除"""
        if not self._excludes:
            return False
        return any(fnmatch.fnmatch(filename, pattern) for pattern in self._excludes)

    def _get_output_path(self, rel_root: str, name: str) -> str:
        """根据模式生成输出路径"""
        if self._keep_fs_tree:
            dst_dir = self._output_dir / rel_root
            dst_dir.mkdir(parents=True, exist_ok=True)
            return str(dst_dir / name)
        else:
            return str(self._output_dir / name)

    def _get_process_targets(self) -> List[ProcessItem]:
        """获取处理目标列表"""
        process_list = []

        for root, dirs, files in os.walk(self._input_dir):
            rel_root = Path(root).relative_to(self._input_dir)
            depth = len(rel_root.parts)

            # 检查递归深度
            if self._recursive != -1 and depth > self._recursive:
                dirs[:] = []
                continue

            # 处理目录
            if self._f_type in ("dir", "both"):
                for d in dirs:
                    if not self._match_filters(d) or self._is_excluded(d):
                        continue

                    src_path = os.path.join(root, d)
                    dst_path = self._get_output_path(rel_root, d)
                    info = ProcessItem(src_path, dst_path, d, str(rel_root), True, d, "")
                    process_list.append(info)

            # 处理文件
            if self._f_type in ("file", "both"):
                for f in files:
                    if not self._match_filters(f) or self._is_excluded(f):
                        continue

                    src_path = os.path.join(root, f)
                    dst_path = self._get_output_path(rel_root, f)
                    f_p = PurePath(f)
                    info = ProcessItem(src_path, dst_path, f, str(rel_root), False, f_p.stem, f_p.suffix)
                    process_list.append(info)

        process_list.sort(key=lambda x: x.src_path)

        self._summary.total = len(process_list)
        self._process_list = process_list
        return process_list

    def run(self) -> None:
        """执行处理"""
        if not self._processor:
            raise ValueError("No processor provided")

        files_to_process = self._get_process_targets()

        if not files_to_process:
            logging.warning("No matching files/directories found")
            return

        if self._async_type == AsyncType.NONE:
            self._sync_process(files_to_process)
        else:
            self._async_process(files_to_process)

    def _async_process(self, data_list: List[ProcessItem]) -> None:
        """异步处理"""
        executor_cls = ThreadPoolExecutor if self._async_type == AsyncType.THREAD else ProcessPoolExecutor

        with executor_cls(max_workers=self._workers) as executor:
            # 提交任务
            future_to_item = {executor.submit(self._process_single_item, item): item for item in data_list}

            # 处理结果， 如何区分成功和失败和异常？
            with tqdm(total=len(data_list), desc="Processing", disable=not self._show_progress) as pbar:
                for future in as_completed(future_to_item):
                    item = future_to_item[future]
                    try:
                        result = future.result()
                        self._process_results.append(result)
                        if result.passed:
                            self._summary.success += 1
                        else:
                            self._summary.fail += 1
                    except Exception as e:
                        error_result = self._processor.handle_error(item, e)
                        self._process_results.append(error_result)
                        self._summary.error += 1
                        logging.error(f"Failed to process {item.name}: {e}")
                    finally:
                        pbar.update(1)

    def _sync_process(self, data_list: List[ProcessItem]) -> None:
        """同步处理"""
        with tqdm(total=len(data_list), desc="Processing", disable=not self._show_progress) as pbar:
            for item in data_list:
                try:
                    result = self._process_single_item(item)
                    self._process_results.append(result)

                    if result.passed:
                        self._summary.success += 1
                    else:
                        self._summary.fail += 1
                except Exception as e:
                    error_result = self._processor.handle_error(item, e)
                    self._process_results.append(error_result)
                    self._summary.error += 1
                    logging.error(f"Failed to process {item.name}: {e}")
                finally:
                    pbar.update(1)

    def _process_single_item(self, item: ProcessItem) -> T:
        """处理单个项目"""
        return self._processor.process_item(item)

    def export_csv(self, filename: str) -> None:
        """导出为 CSV 格式"""
        export_file = self._output_dir / filename

        data = []
        for result in self._process_results:
            if hasattr(result, "to_dict"):
                serialized_result = result.to_dict()
                data.append(serialized_result)
            else:
                data.append(result)

        # 展平嵌套结构
        flattened_data = normalize_to_dataframe(data)
        flattened_data.to_csv(export_file, index=False)
        logging.info(f"Exported results to {export_file}")

    def export_json(self, filename: str) -> None:
        """导出为 JSON 格式 - 支持序列化"""
        export_file = self._output_dir / filename

        data = []
        for result in self._process_results:
            # 如果结果有 to_dict 方法，使用它
            if hasattr(result, "to_dict"):
                serialized_result = result.to_dict()
                data.append(serialized_result)
            else:
                data.append(result)

        import json

        with open(export_file, "w", encoding="utf-8") as fp:
            json.dump(data, fp, indent=2, ensure_ascii=False)
        logging.info(f"Exported results to {export_file}")

    def export(self, filename: Optional[str] = None) -> None:
        """根据文件扩展名选择导出格式"""
        if filename is None:
            return
        export_file = PurePath(filename)
        if export_file.suffix == ".json":
            self.export_json(filename)
        elif export_file.suffix == ".csv":
            self.export_csv(filename)
        else:
            raise ValueError(f"Unsupported export format: {export_file.suffix}")

    def print_summary(self) -> None:
        """打印处理统计"""
        print("\n📊 处理完成统计:")
        print(f"  ✅ 成功: {self._summary.success}")
        print(f"  ❌ 失败: {self._summary.fail}")
        print(f"  ❌ 异常: {self._summary.error}")
        print(f"  📂 总数: {self._summary.total}")

        if self._summary.total > 0:
            success_rate = (self._summary.success / self._summary.total) * 100
            print(f"  📈 成功率: {success_rate:.1f}%")
