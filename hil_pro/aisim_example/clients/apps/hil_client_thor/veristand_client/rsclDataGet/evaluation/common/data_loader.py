from typing import Dict, List, Any

from pathlib import Path

import yaml
import csv
import pandas as pd
import json

from evaluation.common.exceptions import EvaluationError


def load_txt(file: str) -> List[str]:
    content = []
    with open(file, "r") as fp:
        content = fp.readlines()

    return content


def load_yaml(file: str) -> Any:
    content = None
    with open(file, "r") as fp:
        content = yaml.safe_load(fp)
    return content


def load_json(file: str) -> Any:
    with open(file, "r") as fp:
        data = json.load(fp)
    return data


def load_csv(file: str) -> List[Dict[str, Any]]:
    content = []
    with open(file, "r") as fp:
        reader = csv.DictReader(fp)
        content = list(reader)
    return content


def load_dataframe(file: str) -> pd.DataFrame:
    file_path = Path(file)
    if ".csv" == file_path.suffix:
        return pd.read_csv(file)
    elif ".xlsx" == file_path.suffix:
        return pd.read_excel(file)
    else:
        raise EnvironmentError(f"Not supported file: {file}")
