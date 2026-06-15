# /opt/senseauto_active/senseauto-rscl/ad_rscl/idl/global_config.proto
import os
import subprocess
from typing import Collection, Tuple, Optional
from google.protobuf import text_format
import ad_rscl.proto.global_config_pb2 as gc


def can_write(path: str) -> bool:
    if os.path.isfile(path):
        return os.access(path, os.W_OK)

    dir_path = os.path.dirname(path)
    return os.access(dir_path, os.W_OK)


def write_file_safety(path: str, content: str) -> None:
    dir_path = os.path.dirname(path)
    if not os.path.isdir(dir_path):
        os.makedirs(dir_path, exist_ok=True)

    if can_write(path):
        with open(path, "w") as f:
            f.write(content)
    else:
        try:
            cmd = f"echo '{content}' | sudo tee {path} > /dev/null"
            subprocess.run(cmd, shell=True, check=True)
        except subprocess.CalledProcessError as e:
            raise e


def update_rscl_mapping(
    conf_file: str, save_as: Optional[str], topics: Collection[Tuple[str, str]], exclude_nodes: Collection[str]
) -> bool:
    """
    更新 rscl 全局配置的 topic mapping
    """
    if not topics or not exclude_nodes:
        return False

    with open(conf_file, "r") as f:
        content = f.read()

    config = gc.GlobalConfig()
    text_format.Parse(content, config)

    config.ClearField("topic_mappings")

    for topic in topics:
        mapping = config.topic_mappings.mapping.add()
        mapping.source = topic[0]
        mapping.target = topic[1]

    config.topic_mappings.blacklist[:] = exclude_nodes

    if save_as is None:
        save_as = conf_file

    write_file_safety(save_as, text_format.MessageToString(config))

    return True
