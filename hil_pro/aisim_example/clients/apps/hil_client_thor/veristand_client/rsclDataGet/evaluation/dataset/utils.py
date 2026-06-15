# coding=utf-8
"""
数据集工具函数
提供数据处理、字段提取、缓存等功能
"""
import re
import logging
import hashlib
import json
from functools import lru_cache
from copy import deepcopy

from typing import Any, Dict, List, Union, Optional, Tuple, Callable, Iterable, Literal
import pandas as pd
import numpy as np
from pathlib import Path


# 字段类型定义
FieldT = Union[str, Tuple[str, str], List[Union[str, str]]]


@lru_cache(maxsize=128)
def make_unique_suffixes_cached(keys: Tuple[str, ...]) -> List[str]:
    """缓存的唯一后缀生成"""
    strings = list(keys)
    parts = [s.split(".") for s in strings]
    result = [None] * len(strings)

    for length in range(1, max(len(p) for p in parts) + 1):
        suffix_map = {}
        for i, p in enumerate(parts):
            if result[i] is None:
                suffix = ".".join(p[-length:])
                if suffix not in suffix_map:
                    suffix_map[suffix] = []
                suffix_map[suffix].append(i)

        for suffix, idxs in suffix_map.items():
            if len(idxs) == 1:
                result[idxs[0]] = suffix

    return result


def make_unique_suffixes(keys: Iterable[str]) -> List[str]:
    """生成唯一后缀"""
    return make_unique_suffixes_cached(tuple(keys))


def build_fields_mapping(fields: List[FieldT], remapping: bool = False) -> Dict[str, Optional[str]]:
    new_fields = []
    for field in fields:
        if isinstance(field, str):
            new_field = field, None
        elif isinstance(field, (tuple, list)):
            if len(field) == 0:
                logging.warning(f"Empty field: {field}")
                continue
            elif len(field) == 1:
                new_field = field[0], None
            else:
                new_field = field[0], field[1]
        else:
            raise ValueError(f"Invalid field type: {type(new_field)}")
        new_fields.append(new_field)

    fields_mapping = {field: new_name for field, new_name in new_fields}

    if remapping:
        to_mapping_fields = [field for field, new_name in new_fields if new_name is None]
        remapped_fields = make_unique_suffixes(to_mapping_fields)
        for field, new_name in zip(to_mapping_fields, remapped_fields):
            if field != new_name:
                fields_mapping[field] = new_name

    return fields_mapping


def flatten_data(data: Any, prefix: str = "", max_depth: int = 10, current_depth: int = 0) -> Dict[str, Any]:
    """
    将嵌套的数据结构扁平化为字典

    Args:
        data: 要扁平化的数据
        prefix: 当前路径前缀
        max_depth: 最大递归深度
        current_depth: 当前递归深度

    Returns:
        扁平化后的字典
    """
    if current_depth >= max_depth:
        return {prefix: str(data) if data is not None else None}

    result = {}

    if isinstance(data, dict):
        for key, value in data.items():
            new_prefix = f"{prefix}.{key}" if prefix else key
            flattened = flatten_data(value, new_prefix, max_depth, current_depth + 1)
            result.update(flattened)
    elif isinstance(data, (list, set)):
        for i, item in enumerate(data):
            new_prefix = f"{prefix}[{i}]" if prefix else f"[{i}]"
            flattened = flatten_data(item, new_prefix, max_depth, current_depth + 1)
            result.update(flattened)
    elif isinstance(data, np.generic):
        result[prefix] = data.item()
    else:
        # 基本类型
        result[prefix] = data

    return result


def extract_fields(
    data: Union[Dict[str, Any], List[Dict[str, Any]]], fields: List[str]
) -> Union[Dict[str, Any], List[Dict[str, Any]]]:
    """从嵌套dict中提取部分字段，保持原有结构。
    若指定下标则作为新字段名 ('d[0]')，若为[*]或省略则保持list结构。
    """

    def merge_nested(base: Any, update: Any) -> Any:
        """递归合并dict/list结构"""
        if isinstance(base, dict) and isinstance(update, dict):
            for k, v in update.items():
                if k in base:
                    base[k] = merge_nested(base[k], v)
                else:
                    base[k] = deepcopy(v)
        elif isinstance(base, list) and isinstance(update, list):
            while len(base) < len(update):
                base.append({})
            for i in range(len(update)):
                base[i] = merge_nested(base[i], update[i])
        else:
            return deepcopy(update)
        return base

    def build_structure(path, value, p_idx: int = 0):
        """根据路径重建层级，处理下标逻辑"""
        if p_idx >= len(path):
            return value

        key, idx = path[p_idx]

        if isinstance(value, list):
            if idx is None:
                return {key: build_structure(path, value, p_idx + 1)}
            # 通配符或自动展开：保持list
            elif idx == "*":
                # print(f"key: {key}, idx: {idx}, value: {value}")
                return {key: [build_structure(path, v, p_idx + 1) for v in value]}
            else:
                raise ValueError(f"Invalid index: {idx}")
        else:
            if idx is not None:
                key = f"{key}[{idx}]"
            return {key: build_structure(path, value, p_idx + 1)}

    def extract_single_item(d: Dict[str, Any], paths: List[Tuple[str, Union[int, str, None]]]) -> Dict[str, Any]:
        result = {}
        for field, path in paths.items():
            if field in d:
                result[field] = d[field]
                continue
            value = get_by_path(d, path)
            if value is not None:
                partial = build_structure(path, value, 0)
                result = merge_nested(result, partial)
        return result

    # keep all data
    if not fields:
        return data

    # 预解析所有字段的路径
    parsed_paths = {field: parse_field_path(field) for field in fields}

    if isinstance(data, list):
        # 批量提取
        results = []
        for d in data:
            results.append(extract_single_item(d, parsed_paths))
        return results
    else:
        return extract_single_item(data, parsed_paths)


@lru_cache(maxsize=128)
def parse_field_path(path: str) -> List[Tuple[str, Union[int, Literal["*"], None]]]:
    """将路径 'a.b[1].c[*]' 解析为 [('a', None), ('b', 1), ('c', '*')]"""
    parts = []
    for part in path.split("."):
        while part:
            m = re.match(r"([^\[\]]+)(?:\[(.*?)\])?", part)
            if not m:
                break
            key, idx = m.groups()
            if idx == "*":
                parts.append((key, "*"))
            elif idx is not None:
                parts.append((key, int(idx)))
            else:
                parts.append((key, None))
            part = part[m.end() :]
    return parts


def get_by_path(
    obj: Any, path: List[Tuple[str, Union[int, Literal["*"], None]]], p_idx: int = 0, default: Any = None
) -> Any:
    """根据路径提取数据"""
    if obj is None or p_idx >= len(path):
        return deepcopy(obj) if obj is not None else default

    key, idx = path[p_idx]

    if key not in obj:
        return default
    value = obj[key]

    # 情况一：明确索引
    if isinstance(idx, int):
        if not isinstance(value, list) or idx >= len(value):
            return default
        return get_by_path(value[idx], path, p_idx + 1, default)

    # 情况二：通配符或省略
    elif idx == "*" or (idx is None and isinstance(value, list)):
        path[p_idx] = (key, "*")
        return [get_by_path(v, path, p_idx + 1, default) for v in value]

    # 情况三：普通字段
    else:
        return get_by_path(value, path, p_idx + 1, default)


def get_nested_value(data: Dict[str, Any], field: str, default: Any = None) -> Any:
    """
    从嵌套字典中获取值

    Args:
        data: 嵌套字典
        field: 字段路径列表，如 'a.b.c', 'a.b[1].c[*]'
        default: 默认值

    Returns:
        获取到的值
    """

    if field in data:
        return data[field]

    path = parse_field_path(field)
    return get_by_path(data, path, default=default)


def get_all_nested_fields(
    data: List[Dict[str, Any]], max_depth: int = 5, sample_size: int = 5, sort: bool = False
) -> List[str]:
    """
    获取所有嵌套字段路径

    Args:
        data: 数据列表
        max_depth: 最大递归深度

    Returns:
        所有字段路径列表
    """
    if not data:
        return []

    all_fields = {}

    for item in data[:sample_size]:
        flattened = flatten_data(item, max_depth=max_depth)
        all_fields.update(flattened)

    if sort:
        return sorted(list(all_fields.keys()))
    else:
        return list(all_fields.keys())


def normalize_to_dataframe(data: List[Dict[str, Any]]) -> pd.DataFrame:
    df = pd.json_normalize(data)

    # 循环：优先处理 list 列（行展开），再处理 dict 列（列展开）
    def row_expanded(item: Any) -> bool:
        # 如果 item 是 list，并且长度大于 0，并且第一个元素是 dict，则返回 True
        return isinstance(item, list) and len(item) > 0 and isinstance(item[0], dict)

    while True:
        # 找到需要 explode 的列（列值是 list）
        list_cols = [c for c in df.columns if df[c].apply(row_expanded).any()]
        if list_cols:
            for c in list_cols:
                df = df.explode(c, ignore_index=True)
            # 继续下一轮（因为 explode 出来的单元可能还是 dict/list）
            continue

        # 找到需要横向展开的 dict 列
        dict_cols = [c for c in df.columns if df[c].apply(lambda x: isinstance(x, dict)).any()]
        if dict_cols:
            for c in dict_cols:
                # 将该列的 dict 展开为多列，加前缀
                expanded = pd.json_normalize(df[c]).add_prefix(f"{c}.")
                df = pd.concat([df.drop(columns=[c]), expanded], axis=1)
            continue

        break

    return df


def hash_file(file_path: Union[str, Path]) -> str:
    """
    获取文件哈希值
    """
    file_path = Path(file_path)
    if not file_path.exists():
        return ""

    hash_md5 = hashlib.md5()
    with open(file_path, "rb") as f:
        for chunk in iter(lambda: f.read(4096), b""):
            hash_md5.update(chunk)
    return hash_md5.hexdigest()


def hash_data(data: Any) -> str:
    """
    获取数据的哈希值
    """
    try:
        data_str = json.dumps(data, sort_keys=True, default=str)
        return hashlib.md5(data_str.encode()).hexdigest()
    except:
        return hashlib.md5(str(data).encode()).hexdigest()


def create_cache_key(*args, **kwargs) -> str:
    """
    创建缓存键
    """
    key_data = (args, tuple(sorted(kwargs.items())))
    return hash_data(key_data)
