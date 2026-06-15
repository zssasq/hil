from pathlib import Path, PurePath
from typing import Dict, Iterable, Union, List, Literal, Tuple
from dataclasses import dataclass, field

import matplotlib

matplotlib.use("Agg")
matplotlib.set_loglevel("error")
import matplotlib.pyplot as plt

import plotly.express as px
from plotly.subplots import make_subplots
import plotly.graph_objects as go
import pandas as pd
import logging


@dataclass
class PlotItem:
    name: str
    x: str
    y: List[str]
    dataset: pd.DataFrame
    mode: Literal["line", "scatter"] = field(default="line")


class PlotService:
    def __init__(self):
        self.plots_define: Dict[str, List[PlotItem]] = {}

    def add_chart(
        self, data: pd.DataFrame, name: str, x: str, y: Iterable[str], mode: Literal["line", "scatter"] = "line"
    ):
        self.plots_define[name] = [PlotItem(name, x, y, data, mode)] + self.plots_define.get(name, [])

    def export(self, filename: str):
        export_type = PurePath(filename).suffix
        if ".png" == export_type:
            return self.export_png(filename)
        elif ".html" == export_type:
            return self.export_html(filename)
        else:
            raise NotImplemented(f"Not supported export type: {export_type}")

    def export_html(self, image_file: str):
        chart_num = len(self.plots_define)
        if chart_num == 0:
            logging.warning("charts define is empty")
            return

        save_root = Path(image_file).parent
        save_root.mkdir(parents=True, exist_ok=True)
        logging.debug(f"image name: {image_file}")

        col_num, row_num = self._calc_chart_size()
        plot_titles = list(self.plots_define.keys())
        if col_num * row_num > chart_num:
            plot_titles = plot_titles + ["empty"] * (col_num * row_num - chart_num)

        figure = make_subplots(rows=row_num, cols=col_num, subplot_titles=plot_titles, shared_xaxes=True)

        for chart_idx, (name, grouped_series_list) in enumerate(self.plots_define.items()):
            row = chart_idx // col_num + 1
            col = chart_idx % col_num + 1

            for plot_item in grouped_series_list:
                mode = "lines" if plot_item.mode == "line" else "markers"
                for series in plot_item.y:
                    figure.add_trace(
                        go.Scatter(
                            x=plot_item.dataset[plot_item.x],
                            y=plot_item.dataset[series],
                            mode=mode,
                            name=f"{name}-{series}",
                        ),
                        row=row,
                        col=col,
                    )

            figure.update_xaxes(title_text="time (s)", row=row, col=col)

        for i in range(chart_num, col_num * row_num):
            figure.add_trace(go.Scatter(x=[], y=[]), row=i // col_num + 1, col=i % col_num + 1)
            figure.update_xaxes(title_text="time (s)", row=i // col_num + 1, col=i % col_num + 1)

        figure.update_layout(width=1848)
        figure.write_html(image_file)

    def export_png(self, image_file: str):
        chart_num = len(self.plots_define)
        if chart_num == 0:
            logging.warning("charts define is empty")
            return

        save_root = Path(image_file).parent
        save_root.mkdir(parents=True, exist_ok=True)
        logging.debug(f"image name: {image_file}")

        # 创建子图
        col_num, row_num = self._calc_chart_size()

        fig, axes = plt.subplots(row_num, col_num, figsize=(18, 2.5 * row_num), sharex=True, dpi=400)
        axes = [axes] if chart_num == 1 else axes.flatten().tolist()

        for ax, (name, grouped_series_list) in zip(axes, self.plots_define.items()):
            for plot_item in grouped_series_list:
                if plot_item.mode == "line":
                    for series in plot_item.y:
                        ax.plot(plot_item.dataset[plot_item.x], plot_item.dataset[series], label=series)
                elif plot_item.mode == "scatter":
                    for series in plot_item.y:
                        ax.scatter(plot_item.dataset[plot_item.x], plot_item.dataset[series], label=series)
                else:
                    raise NotImplemented(f"Not supported plot type: {plot_item.mode}")

            ax.legend()
            ax.grid(alpha=0.3)
            ax.set_title(name)
            # ax.xaxis.set_major_locator(MultipleLocator(5))
            # ax.xaxis.set_major_formatter("{x:.0f}")
            ax.set_xlabel("time (s)")

        plt.tight_layout()
        # fig.supxlabel("time (s)")
        fig.savefig(image_file, dpi=400, bbox_inches="tight")
        plt.close(fig)

    def _calc_chart_size(self) -> Tuple[int, int]:
        chart_num = len(self.plots_define)
        if chart_num > 4:
            return 2, (chart_num + 1) // 2
        else:
            return 1, chart_num
