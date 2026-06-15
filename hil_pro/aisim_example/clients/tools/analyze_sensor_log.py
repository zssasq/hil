import pandas as pd
import matplotlib.pyplot as plt
import glob
import os
import argparse

# 读取 CSV 文件
def read_csv(file_path):
    return pd.read_csv(file_path, delimiter=",").diff()


# 数据分析：计算各列的基本统计信息
def analyze_data(df, columns, data_name=""):
    desc = df.describe()

    print(f"Data Analysis {data_name}:")
    print(desc)

    df_statistic = {}
    for column in columns:
        mean = desc[column]["mean"]
        bias_10 = bias_stat(df[column], mean, 0.10)
        bias_5 = bias_stat(df[column], mean, 0.05)
        statistic = {
            "mean": mean,
            "std": desc[column]["std"],
            "bias_10": bias_10,
            "bias_5": bias_5,
            "fps": 1000 / mean,
        }
        df_statistic[column] = statistic

    return df_statistic


# 可视化：绘制各列数据的折线图
def plot_line_chart(df, statistic, columns, data_name=""):
    figure = plt.figure(figsize=(14, 8))

    # 2. 使用不同的坐标轴
    axes = figure.subplots(nrows=len(columns))

    for i, column in enumerate(columns):
        ax1 = axes[i]

        ax1.plot(df[column], linestyle="-", linewidth=2)
        ax1.set_xlabel("Index")
        ax1.set_ylabel(f"{column} (ms)", color="blue")
        ax1.tick_params(axis="y", labelcolor="blue")

        mean = statistic[column]["mean"]
        bias_10, lower1, upper1 = statistic[column]["bias_10"]
        bias_5, lower2, upper2 = statistic[column]["bias_5"]

        ax1.axhline(y=mean, color="g", linestyle="--", label=f"mean: {mean:.3f} ms")
        ax1.axhline(
            y=lower1,
            color="r",
            linestyle="--",
            label=f"10% {lower1:.3f} ~ {upper1:.3f} ms : {bias_10:.2f} %",
        )
        ax1.axhline(
            y=lower2,
            color="y",
            linestyle="--",
            label=f"  5% {lower2:.3f} ~ {upper2:.3f} ms : {bias_5:.2f} %",
        )
        ax1.legend(loc="upper left")
        ax1.axhline(y=upper1, color="r", linestyle="--")
        ax1.axhline(y=upper2, color="y", linestyle="--")

    figure.suptitle(f"Line Chart of Time Interval {data_name}")
    figure.tight_layout()


# 可视化：绘制各列数据的分布图
def plot_distribution(df, statistic, columns, data_name=""):
    figure = plt.figure(figsize=(14, 8))
    # 90%: 1.645
    # 95%: 2

    axes = figure.subplots(ncols=len(columns))
    for i, column in enumerate(columns):
        ax1 = axes[i]
        ax1.grid(True)
        ax1.set_xlabel("Frame Interval (ms)")
        ax1.set_ylabel("Frequency")
        ax1.set_title("Distribute of Interval")
        ax1.hist(
            df[column],
            bins=50,
            label="ProcessTime",
            density=True,
            color="skyblue",
            edgecolor="k",
            alpha=0.7,
        )

        mean = statistic[column]["mean"]
        ax1.axvline(x=mean, color="g", linestyle="--", label=f"mean: {mean}ms")
        ax1.legend()

    figure.suptitle(f"Distribution of Time Interval {data_name}")
    figure.tight_layout()
    figure.show()


def overview_analysis(data, columns):

    figure = plt.figure(figsize=(14, 8))
    axes = figure.subplots(nrows=5)

    x_data = range(1, len(data) + 1)

    for column in columns:
        mean_intervals = [stat[column]["mean"] for stat in data]
        std_intervals = [stat[column]["std"] for stat in data]
        fps_values = [stat[column]["fps"] for stat in data]
        bias_10 = [stat[column]["bias_10"][0] for stat in data]
        bias_5 = [stat[column]["bias_5"][0] for stat in data]

        axes[0].plot(x_data, mean_intervals, marker="o", linestyle="-", label=column)
        axes[1].plot(x_data, std_intervals, marker="o", linestyle="-", label=column)

        axes[2].plot(x_data, fps_values, marker="o", linestyle="-", label=column)
        axes[3].plot(x_data, bias_5, marker="o", linestyle="-", label=column)
        axes[4].plot(x_data, bias_10, marker="o", linestyle="-", label=column)

    axes[0].set_ylabel("Mean Frame Interval (s)")
    axes[0].set_title("Mean Frame Interval for Each Simulation")
    axes[0].legend()
    axes[0].grid(True)

    axes[1].set_ylabel("Standard Deviation")
    axes[1].set_title("Standard Deviation for Each Simulation")
    axes[1].legend()
    axes[1].grid(True)

    axes[2].set_ylabel("Average FPS")
    axes[2].set_title("Average FPS for Each Simulation")
    axes[2].legend()
    axes[2].grid(True)

    axes[3].set_ylabel("Proportion")
    axes[3].set_title("Proportion within 5% of Each Simulation")
    axes[3].legend()
    axes[3].grid(True)

    axes[4].set_ylabel("Proportion")
    axes[4].set_title("Proportion within 10% of Each Simulation")
    axes[4].legend()
    axes[4].grid(True)

    figure.supxlabel("Sim No")
    figure.suptitle(f"data statistic overview")
    figure.tight_layout()

    figure.show()

    plt.show()


def bias_stat(df_cloumn, mean, bias):
    if bias > 1:
        bias /= 100

    lower_bound = mean * (1 - bias)
    upper_bound = mean * (1 + bias)

    in_range = df_cloumn[(df_cloumn >= lower_bound) & (df_cloumn <= upper_bound)]

    proportion = 100 * len(in_range) / len(df_cloumn)
    return proportion, lower_bound, upper_bound


# 主函数
def main():
    parser = argparse.ArgumentParser("Analyze Sensor log")
    parser.add_argument(
        "input", type=str, default="/tmp/cherry_aisim", help="Sensor log dir"
    )
    parser.add_argument(
        "--output", "-o", type=str, default=None, help="save chart to local path"
    )
    args = parser.parse_args()

    file_dir = args.input
    glob_search = os.path.join(file_dir, "*.csv")
    csv_files = glob.glob(glob_search)

    colums_filter = [
        "hw_time",
        "frame_time",
        "send_time",
    ]

    global_statistic = []

    for csv_file in csv_files:
        df = read_csv(csv_file)
        data_name = os.path.splitext(os.path.basename(csv_file))[0]
        # 去除列名中的空格
        df.columns = df.columns.str.strip()

        # 数据分析
        df_analyze = analyze_data(df, colums_filter, data_name)

        # 可视化图表
        plot_line_chart(df, df_analyze, colums_filter, data_name)
        plot_distribution(df, df_analyze, colums_filter, data_name)

        global_statistic.append(df_analyze)

        # plt.show()

    overview_analysis(global_statistic, colums_filter)


if __name__ == "__main__":
    main()
