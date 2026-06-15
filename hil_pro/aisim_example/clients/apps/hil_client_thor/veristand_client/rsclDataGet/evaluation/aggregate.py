"""
聚合命令行工具
用于从 JSON 文件中聚合 MetricResult
"""

import argparse
import logging
import json
from typing import List, Optional
from pathlib import Path

from evaluation.core.aggregation_service import AggregationService, AggregationReport
from evaluation.core.serialization import BatchResultSerializer
from evaluation.runtime import init_runtime, RUNTIME_CONFIG


def main():
    """主函数"""
    parser = argparse.ArgumentParser(
        description="聚合评估结果工具",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
示例用法:
  # 聚合指定目录中的所有 JSON 结果
  python -m evaluation.aggregate -i ./output/json_results -o ./aggregated_results

  # 只聚合特定的 metric
  python -m evaluation.aggregate -i ./output/json_results -o ./aggregated_results -m SsrHandsOffMetric

  # 生成汇总报告
  python -m evaluation.aggregate -i ./output/json_results -o ./aggregated_results --summary-report

  # 从单个 JSON 文件聚合
  python -m evaluation.aggregate -f result1.json result2.json -o ./aggregated_results

  # 从 FsProcess 导出的 JSON 文件聚合
  python -m evaluation.aggregate --fs-process-json ./output/summary.json -o ./aggregated_results
        """,
    )

    # 输入参数
    input_group = parser.add_mutually_exclusive_group(required=True)
    input_group.add_argument("-i", "--input-dir", type=Path, help="包含 JSON 结果文件的输入目录")
    input_group.add_argument("-f", "--files", nargs="+", type=Path, help="要聚合的 JSON 文件列表")
    input_group.add_argument("--fs-process-json", type=Path, help="从 FsProcess 导出的 JSON 文件进行聚合")

    # 输出参数
    parser.add_argument("-o", "--output-dir", type=Path, required=True, help="聚合结果的输出目录")

    # 过滤参数
    parser.add_argument("-m", "--metric", help="只聚合指定的 metric 名称")

    # 报告参数
    parser.add_argument("--summary-report", action="store_true", help="生成汇总报告")

    parser.add_argument(
        "--export-format", choices=["json", "csv", "both"], default="json", help="导出格式 (默认: json)"
    )

    # 日志参数
    parser.add_argument("-v", "--verbose", action="store_true", help="详细输出")

    args = init_runtime(parser)

    # 创建聚合服务
    aggregation_service = AggregationService()
    report_generator = AggregationReport(aggregation_service)

    try:
        # 执行聚合
        if args.input_dir:
            aggregated_results = aggregate_from_directory(aggregation_service, args.input_dir, args.metric)
        elif args.fs_process_json:
            aggregated_results = aggregate_from_fs_process_json(aggregation_service, args.fs_process_json, args.metric)
        else:
            aggregated_results = aggregate_from_files(aggregation_service, args.files, args.metric)

        if not aggregated_results:
            print("No results to aggregate")
            return

        # 创建输出目录
        args.output_dir.mkdir(parents=True, exist_ok=True)

        # 导出聚合结果
        if args.export_format in ["json", "both"]:
            exported_files = report_generator.export_aggregated_results(aggregated_results, args.output_dir)
            print(f"Exported {len(exported_files)} aggregated results to {args.output_dir}")

        # 生成汇总报告
        if args.summary_report:
            summary_file = args.output_dir / "aggregation_summary.json"
            report = report_generator.generate_summary_report(aggregated_results, summary_file)
            print(f"Generated summary report: {summary_file}")

            # 打印简要统计
            print_summary_stats(report)

        # 导出 CSV 格式
        if args.export_format in ["csv", "both"]:
            export_to_csv(aggregated_results, args.output_dir)

    except Exception as e:
        logging.error(f"Aggregation failed: {e}")
        raise


def aggregate_from_directory(
    aggregation_service: AggregationService, input_dir: Path, metric_name: Optional[str] = None
) -> dict:
    """从目录聚合结果"""
    print(f"Loading results from directory: {input_dir}")

    if not input_dir.exists():
        raise FileNotFoundError(f"Input directory not found: {input_dir}")

    aggregated_results = aggregation_service.aggregate_from_directory(input_dir, metric_name)

    print(f"Found {len(aggregated_results)} metrics to aggregate")
    return aggregated_results


def aggregate_from_files(
    aggregation_service: AggregationService, json_files: List[Path], metric_name: Optional[str] = None
) -> dict:
    """从文件列表聚合结果"""
    print(f"Loading results from {len(json_files)} files")

    # 验证文件存在
    valid_files = []
    for file_path in json_files:
        if file_path.exists():
            valid_files.append(file_path)
        else:
            print(f"Warning: File not found: {file_path}")

    if not valid_files:
        raise FileNotFoundError("No valid JSON files found")

    aggregated_results = aggregation_service.aggregate_from_json_files(valid_files, metric_name)

    print(f"Aggregated {len(aggregated_results)} metrics")
    return aggregated_results


def aggregate_from_fs_process_json(
    aggregation_service: AggregationService, json_file: Path, metric_name: Optional[str] = None
) -> dict:
    """从 FsProcess 导出的 JSON 文件聚合结果"""
    print(f"Loading results from FsProcess JSON: {json_file}")

    if not json_file.exists():
        raise FileNotFoundError(f"JSON file not found: {json_file}")

    try:
        # 使用 BatchResultSerializer 加载 FsProcess 格式的 JSON
        eval_results = BatchResultSerializer.load_from_fs_process_json(json_file)

        if not eval_results:
            raise ValueError("No valid evaluation results loaded from FsProcess JSON")

        print(f"Loaded {len(eval_results)} evaluation results")

        # 聚合结果
        aggregated_results = aggregation_service.aggregate_evaluation_results(eval_results, metric_name)

        print(f"Aggregated {len(aggregated_results)} metrics")
        return aggregated_results

    except Exception as e:
        print(f"Error loading FsProcess JSON: {e}")
        raise


def print_summary_stats(report: dict) -> None:
    """打印汇总统计信息"""
    summary = report.get("summary", {})
    metrics = report.get("metrics", {})

    print("\n=== 聚合汇总统计 ===")
    print(f"总 Metrics 数量: {summary.get('total_metrics', 0)}")
    print(f"聚合时间: {summary.get('timestamp', 'N/A')}")

    print("\n=== 各 Metric 状态 ===")
    for metric_name, metric_data in metrics.items():
        passed = metric_data.get("passed")
        status = "✓ 通过" if passed else "✗ 失败" if passed is False else "? 未知"
        exec_time = metric_data.get("execution_time", 0)
        error_count = metric_data.get("error_count", 0)
        warning_count = metric_data.get("warning_count", 0)

        print(
            f"  {metric_name}: {status} "
            f"(执行时间: {exec_time:.2f}s, "
            f"错误: {error_count}, "
            f"警告: {warning_count})"
        )


def export_to_csv(aggregated_results: dict, output_dir: Path) -> None:
    """导出聚合结果为 CSV 格式"""
    try:
        import pandas as pd

        # 准备数据
        csv_data = []
        for metric_name, result in aggregated_results.items():
            row = {
                "metric_name": metric_name,
                "passed": result.passed,
                "execution_time": result.execution_time,
                "error_count": len(result.error_messages),
                "warning_count": len(result.warning_messages),
            }

            # 添加其他字段
            result_dict = result.to_dict()
            for key, value in result_dict.items():
                if key not in row:
                    row[key] = value

            csv_data.append(row)

        # 创建 DataFrame 并保存
        df = pd.DataFrame(csv_data)
        csv_file = output_dir / "aggregated_results.csv"
        df.to_csv(csv_file, index=False)

        print(f"Exported CSV results to: {csv_file}")

    except ImportError:
        print("Warning: pandas not available, skipping CSV export")
    except Exception as e:
        print(f"Warning: Failed to export CSV: {e}")


if __name__ == "__main__":
    main()
