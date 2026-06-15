import numpy as np
import matplotlib.pyplot as plt
import argparse
import re
from datetime import datetime
import os
from typing import Collection, List, Dict


def get_timestamp(line: str) -> int:
    date_str = line[1:21]
    current_year = datetime.now().year
    full_date_str = f"{current_year}{date_str}"
    dt = datetime.strptime(full_date_str, "%Y%m%d %H:%M:%S.%f")
    timestamp_seconds = dt.timestamp()

    timestamp_microseconds = timestamp_seconds * 1_000
    return timestamp_microseconds


def read_log(filename: str, patterns: Collection[str]) -> Dict[str, List[int]]:
    data: Dict[str, List[int]] = {}
    for p in patterns:
        data[p] = []
    with open(filename, "r") as fp:
        for line in fp:
            for p in patterns:
                if line.find(p) > -1:
                    ts = get_timestamp(line)
                    data[p].append(ts)
                    break
    return data


def draw_chart(name: str, data: List[float], output: str):
    if len(data) == 0:
        return
    data = np.array(data)
    interval = data[1:] - data[:-1]
    fig = plt.figure()

    plt.plot(interval)
    plt.title(name)
    plt.xlabel("frame id")
    plt.ylabel("interval(ms)")

    if output:
        save_file = os.path.join(output, f"{name}.png")
        plt.savefig(save_file, format="png", dpi=300)  # 保存为 PNG 格式

    calc_aggr(name, interval)


def calc_aggr(name: str, data: List[float]):
    mmin, mmax, mavg = np.min(data), np.max(data), np.average(data)
    print(name)
    print(f"\t avg:{mavg}, min:{mmin}, max:{mmax}")


def main():
    parser = argparse.ArgumentParser("FPS view by log")
    parser.add_argument("file", type=str, help="log file path")
    parser.add_argument("--pattern", "-p", type=str, nargs="+", help="pattern for line")
    parser.add_argument(
        "--output", "-o", type=str, default=None, help="save chart to local path"
    )
    args = parser.parse_args()

    if args.output:
        os.makedirs(args.output, exist_ok=True)

    data = read_log(args.file, args.pattern)
    for name, values in data.items():
        draw_chart(name, values, args.output)

    if args.output is None:
        plt.show()


if __name__ == "__main__":
    main()
