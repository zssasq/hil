#!/bin/bash
set -e -u

script_path=$(dirname "${BASH_SOURCE[0]}")

board_ip=192.168.1.56

launch_file="$script_path/offline_j6e_chery_hil.yaml"

DIST_DIR="/opt/senseauto_active/senseauto-config/launcher_resource/modes/j6e"

sudo cp $launch_file $DIST_DIR

scp $launch_file root@$board_ip:$DIST_DIR

pkill -f daemon_server || true

j6e_tool offline \
 -m j6e/offline_j6e_chery_hil \
 -d /data/senseauto_data/chery/2024_07_24_20_29_43_AutoCollect \
 -t /localization/odomstate_info -l error -v CHERY-Z_E03_P33_0003

