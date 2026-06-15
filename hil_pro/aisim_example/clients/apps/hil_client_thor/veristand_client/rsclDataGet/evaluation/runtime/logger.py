import logging
import os

# ANSI 颜色表
COLORS = {
    "DEBUG": "\033[36m",  # 青色
    "INFO": "\033[32m",  # 绿色
    "WARNING": "\033[33m",  # 黄色
    "ERROR": "\033[31m",  # 红色
    "CRITICAL": "\033[1;31m",  # 粗红
}
RESET = "\033[0m"


class ColorFormatter(logging.Formatter):
    """彩色日志输出到控制台"""

    def format(self, record):
        log_color = COLORS.get(record.levelname, RESET)
        message = super().format(record)
        return f"{log_color}{message}{RESET}"


def init_logger(level_name="INFO", log_file=None):
    """
    初始化日志
    :param level_name: 日志级别字符串（DEBUG, INFO, WARNING, ERROR, CRITICAL）
    :param log_file: 可选，日志文件路径
    """
    level = logging._nameToLevel.get(level_name.upper(), logging.INFO)

    logger = logging.getLogger()
    logger.setLevel(level)

    logger.handlers.clear()

    format_s = "%(asctime)s [%(levelname)s] %(filename)s:%(lineno)d - %(message)s"
    date_fmt = None

    console_handler = logging.StreamHandler()
    console_handler.setLevel(level)
    console_formatter = ColorFormatter(format_s, datefmt=date_fmt)
    console_handler.setFormatter(console_formatter)
    logger.addHandler(console_handler)

    if log_file:
        os.makedirs(os.path.dirname(log_file), exist_ok=True)
        file_handler = logging.FileHandler(log_file, encoding="utf-8")
        file_handler.setLevel(level)
        file_formatter = logging.Formatter(format_s, datefmt=date_fmt)
        file_handler.setFormatter(file_formatter)
        logger.addHandler(file_handler)

    return logger
