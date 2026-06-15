import os
import yaml
from typing import Dict, Any, List
from collections.abc import Iterable
from itertools import product
import logging


def deep_merge_dict(d1: Dict, d2: Dict) -> Dict:
    """
    合并两个dict
    """
    result = dict(d1)
    for key, value in d2.items():
        if key in result and isinstance(result[key], dict) and isinstance(value, dict):
            result[key] = deep_merge_dict(result[key], value)
        else:
            result[key] = value
    return result


def load_testcase(case_file: str, include_dirs: List[str] = None) -> Dict[str, Any]:
    """
    加载 testcase, 需要递归处理 include
    include 的基础路径:
        1.指定了 common_dir , 以 common_dir 为基础路径
        2.以testcase 文件所在目录为基础的include目录
        3.绝对路径，直接加载指定文件

    """

    def load_yaml(yaml_file: str, _include_dirs: List[str]):
        if not os.path.isfile(yaml_file):
            logging.warning("file not exists: %s", yaml_file)
            return {}

        try:
            logging.debug("loading file: %s", yaml_file)
            with open(yaml_file, "r") as f:
                content: Dict[str, Any] = yaml.safe_load(f)
        except Exception as e:
            logging.exception("Load yaml file error")
            return {}

        if not isinstance(content, dict):
            return {}

        common_dir = content.get("common_dir")
        if common_dir is None:
            pass
        elif isinstance(common_dir, str):
            _include_dirs = _include_dirs + [common_dir]
        elif isinstance(common_dir, list):
            _include_dirs = _include_dirs + common_dir
        else:
            logging.warning("Invalid common_dir: %s", str(common_dir))

        include_files = content.get("include")
        if include_files and isinstance(include_files, list):
            candidate_files = [os.path.join(d, f) for d, f in set(product(_include_dirs, include_files))]

            for candidate_file in candidate_files:
                if not os.path.isfile(candidate_file):
                    continue

                include_content = load_yaml(candidate_file, _include_dirs)
                content = deep_merge_dict(include_content, content)
        elif include_files:
            logging.warning("Invalid include identify: %s", str(include_files))

        return content

    case_dir = os.path.dirname(os.path.abspath(case_file))
    l_include_dirs = ([] if include_dirs is None else include_dirs) + [case_dir]

    return load_yaml(case_file, l_include_dirs)
