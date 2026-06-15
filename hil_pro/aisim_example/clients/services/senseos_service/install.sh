#!/usr/bin/env bash
# SenseOS HTTP 服务安装：依赖、生成 systemd 单元并启用。
set -euo pipefail

SERVICE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SERVICE_DIR"

REQ="$SERVICE_DIR/requirements.txt"
UNIT_SRC="$SERVICE_DIR/senseos-http.service"
UNIT_NAME="senseos-http.service"
UNIT_DST="/etc/systemd/system/${UNIT_NAME}"
TMP_UNIT="$(mktemp)"
trap 'rm -f "$TMP_UNIT"' EXIT

if [[ ! -f "$REQ" ]]; then
  echo "error: 未找到 $REQ" >&2
  exit 1
fi
if [[ ! -f "$UNIT_SRC" ]]; then
  echo "error: 未找到 $UNIT_SRC" >&2
  exit 1
fi
if [[ ! -f "$SERVICE_DIR/senseos_service.py" ]]; then
  echo "error: 未找到 $SERVICE_DIR/senseos_service.py" >&2
  exit 1
fi

sudo apt-get install -y python3-pip

pip3 install -r "$REQ" --break-system-packages

# 运行服务的用户：sudo ./install.sh 时用 SUDO_USER，否则为当前登录用户
SERVICE_USER="${SUDO_USER:-${USER:-root}}"
# 将单元文件中的 @SERVICE_DIR@、@USER@ 替换后写入系统目录
sed -e "s|@SERVICE_DIR@|${SERVICE_DIR}|g" -e "s|@USER@|${SERVICE_USER}|g" "$UNIT_SRC" >"$TMP_UNIT"
sudo cp "$TMP_UNIT" "$UNIT_DST"

sudo systemctl daemon-reload
sudo systemctl enable --now "${UNIT_NAME}"
sudo systemctl status "${UNIT_NAME}" --no-pager || true

echo "安装完成：SERVICE_DIR=${SERVICE_DIR}，User=${SERVICE_USER}，单元 ${UNIT_DST} 已启用。"
