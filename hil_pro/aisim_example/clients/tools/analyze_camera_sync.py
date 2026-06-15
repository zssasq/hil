import pandas as pd
import matplotlib.pyplot as plt
import glob
import os
import argparse
from typing import List
# 读取 CSV 文件
def read_csv(dir_name):
    files = glob.glob(os.path.join(dir_name, "*.csv"))
    data = []
    names = []
    for i, file_path in enumerate(files):
        data_name = os.path.splitext(os.path.basename(file_path))[0]
        try:
            frame = pd.read_csv(file_path, delimiter=",")
            frame["camera"] = i
            data.append(frame)
            names.append(data_name)
        except Exception as e:
            print(f"Load csv ({file_path}) failed: {e}")

    return data, names


def read_txt(dir_name):
    files = glob.glob(os.path.join(dir_name, "*.txt"))
    data = []
    names = []
    for i, file_path in enumerate(files):
        frame = pd.read_csv(
            file_path, delimiter=",", header=None, names=["frame", "send_time"]
        )
        frame["send_time"] = frame["send_time"] / 1000000
        frame["camera"] = i
        data.append(frame)

        data_name = os.path.splitext(os.path.basename(file_path))[0]
        names.append(data_name)

    return data, names


def draw_scatter(data_arr:List[pd.DataFrame], names:List[str]):
    figure = plt.figure(figsize=(14, 8))
    ax = figure.subplots()
    camera_num = len(names)
    data_col = "hw_time"
    time_start = min([d[data_col].iloc[0] for d in data_arr])
    for i, data in enumerate(data_arr):
        x_data = data[data_col] - time_start
        if "front_main" in names[i] or "center_camera_fov30" in names[i]:
            ax.scatter(x_data, data["camera"], label=names[i], marker="x")
            ax.vlines(x=x_data, ymin=0, ymax=camera_num)
        else:
            ax.scatter(x_data, data["camera"], label=names[i])
    ax.set_xlabel("send time(ms)")
    ax.set_ylabel("camera id")
    ax.legend()
    figure.suptitle(f"camera frame time sync")
    figure.tight_layout()
    figure.show()


# 主函数
def main():
    parser = argparse.ArgumentParser("Analyze Message")
    parser.add_argument(
        "input", type=str, default="/tmp/cherry_aisim", help="Sensor log dir"
    )
    parser.add_argument(
        "--output", "-o", type=str, default=None, help="save chart to local path"
    )
    parser.add_argument("--text", "-t", action="store_true", help="load text file")
    args = parser.parse_args()

    all_cameras, name_mapping = (
        read_csv(args.input) if not args.text else read_txt(args.input)
    )

    draw_scatter(all_cameras, name_mapping)

    plt.show()


if __name__ == "__main__":
    main()
