#!/bin/bash
set -e -u

script_path=$(dirname "${BASH_SOURCE[0]}")

board_ip=192.168.1.56

launch_file="$script_path/online_j6e_chery_hil.yaml"

DIST_DIR="/opt/senseauto_active/senseauto-config/launcher_resource/modes/j6e"

sudo cp $launch_file $DIST_DIR

scp $launch_file root@$board_ip:$DIST_DIR

pkill -f daemon_server || true

j6e_tool online_tros \
 -m j6e/online_j6e_chery_hil \
 -p SH-LG -l error -v CHERY-Z_E03_P33_0003
