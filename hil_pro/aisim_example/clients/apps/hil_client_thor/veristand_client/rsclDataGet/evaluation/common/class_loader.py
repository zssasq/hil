from __future__ import annotations
import sys
import inspect
from pathlib import Path
from types import ModuleType
from typing import Dict, Iterable, List, Optional, Tuple, Type, Union, TypeVar
import importlib.util
import logging

_T = TypeVar("_T")


def load_classes(
    base: Type[_T],
    search_dir: Union[str, Path],
    recursive: bool = True,
    root: Optional[str] = None,
    include_patterns: Tuple[str, ...] = ("*.py",),
    exclude_files: Tuple[str, ...] = ("__init__.py",),
    exclude_dirs: Tuple[str, ...] = ("__pycache__", ".venv", ".git"),
) -> Dict[str, Type[_T]]:
    """
    加载指定目录下的所有子类为 base 的类
    """

    load_func = _import_module_from_file if root is None else _import_module_by_name

    search_dir = Path(search_dir).resolve()
    if not search_dir.is_dir():
        raise NotADirectoryError(f"{search_dir} is not a directory")

    modules: List[ModuleType] = []
    for file in _iter_python_files(search_dir, recursive, include_patterns, exclude_files, exclude_dirs):
        mod = load_func(file, root)
        if mod is not None:
            modules.append(mod)

    subclasses: Dict[str, Type[_T]] = {}
    for mod in modules:
        for _, obj in inspect.getmembers(mod, inspect.isclass):
            if obj is base:
                continue
            if issubclass(obj, base) and obj.__module__ == mod.__name__:
                key = f"{obj.__module__}.{obj.__name__}", obj.__name__
                subclasses[key] = obj
    return subclasses


def load_instances(
    base: Type[_T],
    search_dir: Union[str, Path],
    recursive: bool = True,
    root: Optional[str] = None,
    include_patterns: Tuple[str, ...] = ("*.py",),
    exclude_files: Tuple[str, ...] = ("__init__.py",),
    exclude_dirs: Tuple[str, ...] = ("__pycache__", ".venv", ".git"),
    *,
    init_kwargs: Optional[dict] = None,
    require_default_ctor: bool = True,
) -> Dict[str, _T]:
    """
    加载指定目录下的所有子类为 base 的类
    并返回实例化后子的类对象
        - require_default_ctor=True 时，仅实例化无参构造（或用 init_kwargs）。
    """
    init_kwargs = init_kwargs or {}
    classes = load_classes(base, search_dir, recursive, root, include_patterns, exclude_files, exclude_dirs)
    instances: Dict[str, _T] = {}
    for name, cls in classes.items():
        sig = inspect.signature(cls)
        if require_default_ctor:
            # 允许 kwargs 覆盖；若构造需位置参数则跳过
            if all(
                p.default is not inspect._empty or p.kind in (p.VAR_POSITIONAL, p.VAR_KEYWORD) or p.name in init_kwargs
                for p in sig.parameters.values()
            ):
                instances[name] = cls(**init_kwargs)
        else:
            instances[name] = cls(**init_kwargs)
    return instances


def load_class_by_name(
    class_name: str, base_cls: Type[_T], directory: str = "", root: Optional[str] = None
) -> Type[_T]:
    """
    在指定目录下动态加载类，要求必须是 base_cls 的子类，并根据 class_name 返回类对象。
    导入逻辑与常规 import 一致（走 sys.modules 缓存）

    :param class_name: 指定要加载的类名
    :param base_cls: 要继承的基类
    :param directory: 扫描的目录
    :return: 匹配到的类
    """
    load_func = _import_module_from_file if root is None else _import_module_by_name

    search_dir = Path(directory).resolve()
    if not search_dir.is_dir():
        raise NotADirectoryError(f"{search_dir} is not a directory")

    for file in search_dir.glob("**/*.py"):
        if file.name.startswith("__"):
            continue

        module = load_func(file, root)
        if module is None:
            raise ImportError(f"Could not import module from {file}")

        for name, obj in inspect.getmembers(module, inspect.isclass):
            if issubclass(obj, base_cls) and obj is not base_cls and name == class_name:
                return obj

    raise ImportError(f"Class {class_name} not found in {directory}")


def _iter_python_files(
    root: Path,
    recursive: bool = True,
    include_patterns: Tuple[str, ...] = ("*.py",),
    exclude_files: Tuple[str, ...] = ("__init__.py",),
    exclude_dirs: Tuple[str, ...] = ("__pycache__", ".venv", ".git"),
) -> Iterable[Path]:
    if not recursive:
        files = [p for pat in include_patterns for p in root.glob(pat)]
        return (f for f in files if f.name not in exclude_files)

    for dirpath, _, _ in _walk_pruned(root, exclude_dirs):
        d = Path(dirpath)
        matched: List[Path] = []
        for pat in include_patterns:
            matched.extend(d.glob(pat))

        for f in matched:
            if f.name not in exclude_files and f.is_file():
                yield f


def _walk_pruned(root: Path, exclude_dirs: Tuple[str, ...]):
    for dirpath, dirnames, filenames in __import__("os").walk(root):
        dirnames[:] = [dn for dn in dirnames if dn not in exclude_dirs]
        yield dirpath, dirnames, filenames


def _import_module_from_file(file: Path, root_dir: Optional[Path] = None) -> Optional[ModuleType]:
    """
    使用 importlib 从任意文件路径导入为唯一模块，避免命名冲突。
    """
    module_name = f"_dyn_{file.stem}_{hash(file.resolve()) & 0xffffffff}"
    if module_name in sys.modules:
        module = sys.modules[module_name]
        logging.info(f"Load {module_name} from cache(sys.modules)")
    else:
        spec = importlib.util.spec_from_file_location(module_name, file)
        if spec is None or spec.loader is None:
            return None
        module = importlib.util.module_from_spec(spec)
        sys.modules[module_name] = module
        # 执行模块顶层代码（注意副作用）
        spec.loader.exec_module(module)
        logging.info(f"Load {module_name} from {file}")

    return module


def _import_module_by_name(file: Path, root_dir: Path) -> Optional[ModuleType]:
    """
    使用 importlib 从 sys.path 导入为唯一模块
    """
    rel_path = file.relative_to(root_dir)

    module_parts = [p.stem for p in rel_path.parents if str(p) != "."][::-1]
    module_name = ".".join(module_parts + [file.stem])

    logging.info(f"Load {module_name} from {file}")
    module = importlib.import_module(module_name)

    return module
