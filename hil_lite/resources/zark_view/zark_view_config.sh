#!/bin/bash

set -e -u -x

board_ip="10.151.187.52"

script_path=$(dirname "${BASH_SOURCE[0]}")

docker cp $script_path/communication.json zark_server:/map/zark/tools/foxgloveserver/config/communication_j6.json
docker cp $script_path/runtime_context.json   zark_server:/map/zark/tools/foxgloveserver/config/transferprocess/runtime_context_j6.json

scp $script_path/communication.json root@$board_ip:/opt/senseauto_active/senseauto-config/resource_cfg/rscl_config/horizon_comm_conf_online
scp $script_path/runtime_context.json root@$board_ip:/opt/senseauto_active/senseauto-config/resource_cfg/rscl_config/horizon_comm_conf_online

scp $script_path/communication.json root@$board_ip:/opt/senseauto_active/senseauto-config/resource_cfg/rscl_config/horizon_comm_conf
scp $script_path/runtime_context.json root@$board_ip:/opt/senseauto_active/senseauto-config/resource_cfg/rscl_config/horizon_comm_conf

