import argparse
import os
from typing import List, Dict, Tuple
from urllib.parse import urlparse, parse_qs
from concurrent.futures import ThreadPoolExecutor, as_completed
from tqdm import tqdm
from pathlib import Path
import logging


def parse_data_url(url: str) -> Tuple[str, str]:
    # Parse the URL, link this
    # http://datapro.senseauto.com/data/space/FAW-8/dataPreview?bucketName=sdc3-dazhuo-data&pathName=%E6%A0%B9%E7%9B%AE%E5%BD%95%2FDazhuo%2FOther%2FAEB%2F2025-04%2F04-11%2FT28-29%2Fauto_triggers%2F2025-04-11-10-25-59
    parsed = urlparse(url)
    # Parse the query string
    url_params = parse_qs(parsed.query)

    return url_params["bucketName"][0], url_params["pathName"][0][3:]


def build_oss_url(params: Tuple[str, str]) -> str:
    bucket, data_path = params
    return f"s3://{bucket}.auto-oss.iagproxy.senseauto.com{data_path}"


def build_loacl_path(params: Tuple[str, str], output_dir: str) -> str:
    _, data_path = params
    data_name = Path(data_path).name
    return str(Path(output_dir, data_name))


def download_data(url: str, output: str, use_remote_name: bool = False) -> str:
    params = parse_data_url(url)
    oss_path = build_oss_url(params)

    local_path = build_loacl_path(params, output) if use_remote_name else output

    download_cmd = f'ads-cli.sh --profile ad_system_common cp "{oss_path}" "{local_path}"'
    logging.info(f"Download data: {download_cmd}")
    os.system(download_cmd)

    return local_path


def read_dataset(filename: str) -> List[str]:
    with open(filename, mode="r") as fp:
        lines = fp.readlines()

        data_links = [line.strip() for line in lines if line.strip()]

    return data_links


def main(dataset_file: str, output: str) -> None:
    dataset = read_dataset(dataset_file)

    with ThreadPoolExecutor(max_workers=3) as executor:
        futures = [executor.submit(download_data, data_url, output) for data_url in dataset]
        for future in tqdm(as_completed(futures), total=len(futures), desc="Downloading Data"):
            target_dir = future.result()
            print(f"{target_dir} download finished.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Download files from datapro.senseauto.com")
    parser.add_argument(
        "-d",
        "--dataset_file",
        type=str,
        required=True,
        help="Path to the dataset file(url list)",
    )

    parser.add_argument(
        "-o",
        "--output_dir",
        type=str,
        default="/data/senseauto_data",
        help="Root directory to download files",
    )

    args = parser.parse_args()
    main(args.dataset_file, args.output_dir)
