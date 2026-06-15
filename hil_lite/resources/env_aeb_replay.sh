#!/bin/bash

set -x -e -u
DAEMON_slave_ip=${1:-192.168.1.56}

# 仿真模式，在ci安装完成后执行：
# /app/zark/bin/exec-managed -c /app/zark/cheryos/ap_services/em/config &


# 回灌模式，需要停止 tros相关的 service
ssh -o StrictHostKeyChecking=no root@${DAEMON_slave_ip} "killall -9 exec-managed" || true
ssh -o StrictHostKeyChecking=no root@${DAEMON_slave_ip} "killall -9 phc2sys" || true
ssh -o StrictHostKeyChecking=no root@${DAEMON_slave_ip} "killall -9 udptros_service" || true
ssh -o StrictHostKeyChecking=no root@${DAEMON_slave_ip} "killall -9 someip_service" || true
