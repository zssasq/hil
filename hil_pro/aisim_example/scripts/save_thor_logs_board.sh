#!/bin/bash

set -o errexit
set -o pipefail

# =========================
# 参数检查
# =========================
if [ "$#" -lt 1 ]; then
    echo "参数不足"
    echo "Usage: $0 <logs_dir>"
    exit 1
fi

LOGS_DIR="$1"
LOCAL_LOGS_DIR="${LOGS_DIR}/algo_logs"
LOCAL_VEHICLE_BASE_DIR="${LOGS_DIR}/config_logs"

# =========================
# 远端配置
# =========================
REMOTE_USER="nvidia"
REMOTE_HOST="172.16.30.42"
SSH_PORT=22

REMOTE_LOGS_DIR="/tmp/logs"
REMOTE_VEHICLE_DIR="/opt/senseauto_active/senseauto-vehicle-config/vehicle/epai7-951"

# =========================
# SSH 密码（⚠️ 明文，仅限内网）
# =========================
SSH_PASSWORD="nvidia"

# =========================
# 检查 sshpass
# =========================
if ! command -v sshpass >/dev/null 2>&1; then
    echo "sshpass 未安装，请执行: sudo apt install sshpass"
    exit 1
fi

# =========================
# 开始执行
# =========================
mkdir -p "${LOCAL_LOGS_DIR}"
mkdir -p "${LOCAL_VEHICLE_BASE_DIR}/epai7-951"

daemon_cli stop

# =========================
# 同步 logs（scp）
# =========================
sshpass -p "${SSH_PASSWORD}" \
    ssh -o StrictHostKeyChecking=no -p ${SSH_PORT} \
    "${REMOTE_USER}@${REMOTE_HOST}" \
    "sudo chmod -R 777 /tmp/logs/*"
sshpass -p "${SSH_PASSWORD}" \
scp -r -p -q \
    -o StrictHostKeyChecking=no \
    -P ${SSH_PORT} \
    "${REMOTE_USER}@${REMOTE_HOST}:${REMOTE_LOGS_DIR}" \
    "${LOCAL_LOGS_DIR}/"

sudo chmod -R 777 "${LOCAL_LOGS_DIR}"

# =========================
# 同步 vehicle config（scp）
# =========================
sshpass -p "${SSH_PASSWORD}" \
scp -r -p -q \
    -o StrictHostKeyChecking=no \
    -P ${SSH_PORT} \
    "${REMOTE_USER}@${REMOTE_HOST}:${REMOTE_VEHICLE_DIR}" \
    "${LOCAL_VEHICLE_BASE_DIR}/epai7-951/"


# =========================
# 拷贝本机文件到 logs 文件夹
# =========================

# 计算 clients.log 文件的相对路径
SCRIPT_DIR=$(dirname "$(realpath "${BASH_SOURCE[0]}")")  # 获取脚本的绝对路径
CLIENTS_LOG_PATH="${SCRIPT_DIR}/../logs/client.log"  # 相对于脚本的路径
# echo "计算出的 clients.log 文件路径：${CLIENTS_LOG_PATH}"

if [ -f "${CLIENTS_LOG_PATH}" ]; then
    cp "${CLIENTS_LOG_PATH}" "${LOGS_DIR}/"
    # echo "已将文件 ${CLIENTS_LOG_PATH} 拷贝到 ${LOGS_DIR}/"
# else
    # echo "文件 ${CLIENTS_LOG_PATH} 不存在，跳过拷贝操作"
fi

# =========================
# 打包拷贝完成的文件夹
# =========================
# TIMESTAMP=$(date +"%Y%m%d_%H%M%S")
# ARCHIVE_NAME="logs_${TIMESTAMP}.tar.gz"
ARCHIVE_NAME="logs_board.tar.gz"

tar -czf "${LOGS_DIR}/${ARCHIVE_NAME}" --directory="${LOGS_DIR}" \
    "$(basename "${LOCAL_LOGS_DIR}")" \
    "$(basename "${LOCAL_VEHICLE_BASE_DIR}")"

echo "打包完成: ${LOGS_DIR}/${ARCHIVE_NAME}"

rm -rf "${LOCAL_LOGS_DIR}" "${LOCAL_VEHICLE_BASE_DIR}"

echo "操作完成"
