#!/bin/bash
set -e -u

script_path=$(dirname "${BASH_SOURCE[0]}")

launch_file="$script_path/offline_j6e_x86_sim.yaml"

DIST_DIR="/opt/senseauto_active/senseauto-config/launcher_resource/modes/j6e"

sudo cp $launch_file $DIST_DIR

pkill -f daemon_server || true

daemon_cli start \
    --data_path /data/senseauto_data/chery/2024_07_24_20_29_43_AutoCollect \
    --mode j6e/offline_j6e_x86_sim \
    --vehicle CHERY-Z_E03_P33_0003 \
    --env_arguments rec_pause:=false modify_time:=false LOG_level:=info LOG_tostderr:=1 \
    --rsclbag dmppcl.00000.rsclbag \
    --topic /localization/odomstate_info
