#/bin/bash
set -x -e -u

DAEMON_slave_ip=${1:-192.168.2.56}

master_date=$(date +"%Y-%m-%d %H:%M:%S")

ssh -o StrictHostKeyChecking=no root@${DAEMON_slave_ip} "killall -9 phc2sys" || true
ssh -o StrictHostKeyChecking=no root@${DAEMON_slave_ip} "killall -9 exec-managed" || true

ssh -o StrictHostKeyChecking=no root@${DAEMON_slave_ip} "date -s '$master_date'"
