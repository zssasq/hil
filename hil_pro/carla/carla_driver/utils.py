from typing import List
import os


def hash_string(s: str) -> int:
    p, m = 31, 65521
    pow_of_p = 1
    hash_val = 0

    for c in s:
        hash_val = (hash_val + (ord(c) - ord("a") + 1) * pow_of_p) % m
        pow_of_p = (pow_of_p * p) % m

    return (hash_val % m + m) % m


def get_ip_list() -> List[str]:
    ip_str = os.environ.get("DAEMON_slave_ip")
    if ip_str:
        return ip_str.split(",")
    else:
        return ["0.0.0.0"]


CRC32_POLYNOMIAL = 0xEDB88320


def calc_crc32_value(value: int) -> int:
    ulCRC = value
    for _ in range(8):
        if ulCRC & 1:
            ulCRC = (ulCRC >> 1) ^ CRC32_POLYNOMIAL
        else:
            ulCRC >>= 1
    return ulCRC


def calc_block_crc32(data_block: bytes) -> int:
    ulCRC = 0
    ulCount = len(data_block)
    for byte in data_block:
        ulTmp1 = (ulCRC >> 8) & 0x00FFFFFF
        ulTmp2 = calc_crc32_value((ulCRC ^ byte) & 0xFF)
        ulCRC = ulTmp1 ^ ulTmp2
        ulCount -= 1

    return ulCRC
