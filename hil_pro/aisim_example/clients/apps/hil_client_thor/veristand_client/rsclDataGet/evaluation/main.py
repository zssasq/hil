import argparse
import logging
from typing import List, Optional, Union
from pathlib import Path

from evaluation.runtime import init_runtime, RUNTIME_CONFIG
from evaluation.common.fs_process import FsProcessor, AsyncType
from evaluation.core.evaluation_processor import EvaluationProcessor


class BatchEvaluation:
    """批量评估系统 - 使用组合而非继承"""

    def __init__(
        self,
        input_dir: Union[str, Path],
        output_dir: Union[str, Path],
        metrics: Optional[List[str]] = None,
        workers: int = 4,
        recursive: int = 0,
        keep_fs_tree: bool = True,
        filters: List[str] = None,
        excludes: List[str] = None,
        f_type: str = "dir",
        pool_type: AsyncType = AsyncType.PROCESS,
        show_progress: bool = True,
    ):
        self._input_dir = Path(input_dir)
        self._output_dir = Path(output_dir)
        self._config = RUNTIME_CONFIG

        # 创建评估处理器
        self._processor = EvaluationProcessor(metrics=metrics)

        # 创建文件系统处理器
        self._fs_processor = FsProcessor(
            input_dir=input_dir,
            output_dir=output_dir,
            processor=self._processor,
            recursive=recursive,
            keep_fs_tree=keep_fs_tree,
            filters=filters or [],
            excludes=excludes or [],
            f_type=f_type,
            pool_type=pool_type,
            workers=workers,
            show_progress=show_progress,
        )

    def run(self) -> None:
        """运行批量评估"""
        logging.info(f"Starting batch evaluation from {self._input_dir} to {self._output_dir}")
        self._fs_processor.run()
        # 导出汇总结果
        if self._config.export_summary is not None:
            summary_file = f"summary.{self._config.export_summary}"
            self._fs_processor.export(summary_file)

        logging.info("Batch evaluation completed")

    def print_summary(self) -> None:
        """打印统计信息"""
        self._fs_processor.print_summary()

    @property
    def results(self):
        """获取处理结果"""
        return self._fs_processor.results

    @property
    def summary(self):
        """获取处理统计"""
        return self._fs_processor.summary


def main():
    """主函数"""
    # 获取可用的 metrics
    from evaluation.common.class_loader import load_classes
    from evaluation.metrics import BaseMetric, METRICS_ROOT

    metric_classes = {s_name: cls for (_, s_name), cls in load_classes(BaseMetric, METRICS_ROOT).items()}
    available_metrics = list(metric_classes.keys())
    available_metrics_description = {metric: metric_classes[metric].DESC for metric in available_metrics}

    # 创建帮助信息
    description = f"""Batch evaluation system for metrics

Available metrics:
{chr(10).join(f'  - {metric:<30} : {desc}' for metric, desc in available_metrics_description.items()    )}

Total: {len(available_metrics)} metrics available
"""

    parser = argparse.ArgumentParser(description=description, formatter_class=argparse.RawDescriptionHelpFormatter)

    # 基础参数
    parser.add_argument("-d", "--data", type=Path, required=True, help="要评估的数据路径")
    parser.add_argument(
        "-o", "--output", type=Path, default=Path("./output"), help="保存生成文件的目录（默认: ./output）"
    )

    # 评估参数
    parser.add_argument(
        "-m",
        "--metric",
        nargs="+",
        choices=available_metrics,
        metavar="METRIC",
        help=f"指定要运行的 metrics。可用选项: {', '.join(available_metrics)}",
    )
    parser.add_argument("-w", "--workers", type=int, default=4, help="并行处理的进程数（默认: 4）")

    # 文件处理参数
    parser.add_argument("-r", "--recursive", type=int, default=0, help="递归深度（-1 表示无限制，默认: 0）")
    parser.add_argument("--no-keep-tree", action="store_true", help="不保持目录结构")
    parser.add_argument("--filters", nargs="+", default=[], help="文件过滤模式")
    parser.add_argument("--excludes", nargs="+", default=[], help="排除文件模式")
    parser.add_argument(
        "--pool-type", choices=["thread", "process"], default="process", help="并发类型（默认: process）"
    )
    parser.add_argument("--no-progress", action="store_true", help="不显示进度条")

    args = init_runtime(parser)

    output_dir = args.output.resolve()
    pool_type = AsyncType.THREAD if args.pool_type == "thread" else AsyncType.PROCESS

    try:
        # 创建批量评估实例
        batch = BatchEvaluation(
            input_dir=args.data,
            output_dir=output_dir,
            metrics=args.metric,
            workers=args.workers,
            recursive=args.recursive,
            keep_fs_tree=not args.no_keep_tree,
            filters=args.filters,
            excludes=args.excludes,
            f_type="dir",
            pool_type=pool_type,
            show_progress=not args.no_progress,
        )

        # 运行评估
        batch.run()

        # 打印统计信息
        batch.print_summary()
        logging.info(f"Evaluation finished, results saved to: {output_dir}")

    except Exception as e:
        logging.error(f"Evaluation failed: {e}")
        raise


if __name__ == "__main__":
    main()
