#!/bin/bash

declare -r SCRIPTS_DIR=$(dirname "$(realpath "$0")")

declare -r board_user=nvidia
declare -r board_password=nvidia
declare -r board_ip=172.16.30.42

declare -r pc_ip=172.16.30.56 

declare launch_mode="online_thor_hil"
declare launch_tmp=/tmp/${launch_mode}.yaml

declare force_restart=0
declare record_rosbag=0
declare vehicle_id="epai7-951"


while [[ $# -gt 0 ]]; do
    case "$1" in
        -m)
        launch_mode="$2"
        shift 2
        ;;
        --force_restart)
        force_restart=1
        shift
        ;;
        *)
        echo "Unknown option: $1"
        exit
        ;;
    esac
done

declare launch_yaml=$SCRIPTS_DIR/${launch_mode}.yaml
declare launch_rscl="/opt/senseauto_active/senseauto-config/launcher_resource/modes/thor/${launch_mode}.yaml"

echo_red() {
  echo -e "\033[31m$1\033[0m"
}

echo_green() {
  echo -e "\033[32m$1\033[0m"
}


sudo cp $launch_yaml $launch_rscl

# restart board em
if [[ ${force_restart} == 1 ]]; then
    echo_green "强制重启板端 EM..."
    sshpass -p $board_password ssh -o StrictHostKeyChecking=False -o ConnectTimeout=5 $board_user@$board_ip \
    "sudo su -c 'source \$HOME/.bashrc; /opt/senseauto_active/senselotu_em/scripts/lotu_exec_initd reload-config;/opt/senseauto_active/senselotu_em/scripts/lotu_exec_initd restart no-nodes;'"
else
    em_running=$(sshpass -p $board_password ssh -o StrictHostKeyChecking=False -o ConnectTimeout=5 $board_user@$board_ip \
        "sudo pgrep -x em > /dev/null 2>&1 && echo running || echo stopped")
    if [ "$em_running" != "running" ]; then
        echo_green "板端 EM 未运行，正在重启..."
        sshpass -p $board_password ssh -o StrictHostKeyChecking=False -o ConnectTimeout=5 $board_user@$board_ip \
        "sudo su -c 'source \$HOME/.bashrc; /opt/senseauto_active/senselotu_em/scripts/lotu_exec_initd reload-config;/opt/senseauto_active/senselotu_em/scripts/lotu_exec_initd restart no-nodes;'"
    else
        echo_green "板端 EM 已运行，跳过重启。"
    fi
fi


# copy launch file to board
sshpass -p $board_password ssh -o StrictHostKeyChecking=False -o ConnectTimeout=5 $board_user@$board_ip \
    "sudo mount -o remount,rw /opt; "

sshpass -p $board_password scp -o StrictHostKeyChecking=False -o ConnectTimeout=5 $launch_yaml  $board_user@$board_ip:$launch_tmp
sshpass -p $board_password ssh -o StrictHostKeyChecking=False -o ConnectTimeout=5 $board_user@$board_ip "sudo cp ${launch_tmp} ${launch_rscl}"

sshpass -p $board_password ssh -o StrictHostKeyChecking=False -o ConnectTimeout=5 $board_user@$board_ip "sudo cp /data/user_data/hongtao/rscl_camera.dag /opt/senseauto_active/senseauto-sensors/dag/rscl_camera.dag"


if [[ ${force_restart} == 1 ]]; then
    echo_green "强制重启PC端 EM..."
    /opt/senseauto_active/senselotu_em/scripts/lotu_exec_initd reload-config
    /opt/senseauto_active/senselotu_em/scripts/lotu_exec_initd restart no-nodes
    pkill -ef daemon_server && rm -rf /tmp/daemon_* && daemon_server
else
    ## 检测pc端em是否运行，不存在则重启
    if ! pgrep -x em > /dev/null 2>&1; then
        echo_green "PC端 EM 未运行，正在重启..."
        /opt/senseauto_active/senselotu_em/scripts/lotu_exec_initd reload-config
        /opt/senseauto_active/senselotu_em/scripts/lotu_exec_initd restart no-nodes
    else
        echo_green "PC端 EM 已运行，跳过重启。"
    fi
    ## 检测daemon_server是否运行，不存在则启动
    if ! pgrep -x daemon_server > /dev/null 2>&1; then
        echo_green "daemon_server 未运行，正在启动..."
        daemon_server
    else
        echo_green "daemon_server 已运行，跳过启动。"
    fi
fi

sudo pkill -ef visualizer_server
# sleep 10

export DAEMON_slave_ip=$board_ip
export launcher_rectify_mode=raw_ldc_resize
visualizer_server



# get place info
declare place="TENCENT_ONLINE_MAP"
declare routing_case="随机"

declare env_arguments_cmd="--env_arguments LOG_level:=info lidar_device_model:=atx"

function CleanExit() {
    echo "Stop all nodes"
    if [[ ${record_rosbag} == 1 ]]; then
        . $sim_dir/scripts/utils/rosbag/simulation_rosbag_recorder.sh --source-only
        StopRecordRosbag
    fi

    daemon_cli stop || true
     
    # restore external config
    # https://ones.ainewera.com/wiki/#/team/Ttz6FJha/space/6rBBpiuE/page/Bs2XDDUe
    # sudo python3 $sim_dir/scripts/launcher/modify_external_config.py --mode 1 --config_path $agent_list_path/agent_list.json
}
trap "CleanExit" QUIT EXIT


# . $sim_dir/scripts/utils/rosbag/simulation_rosbag_recorder.sh --source-only

# Set this environment variable to specify the name of the computing node where the monitoring process is located for monitor
env_arguments_cmd="${env_arguments_cmd}"

function check_deamon() {
    status=false
    for i in `seq 10`; do
        nc -zv 127.0.0.1 50051
        result=$?
        if [ ${result} != 0 ]; then
            echo "daemon_server is not connected, try wait 10 times, times: $i"
            sleep 3
        else
            status=true
            break
        fi
    done

    if [ $status == "false" ]; then
        echo "daemon_server error"
        exit 1
    else
        echo "daemon_server running"
    fi
}

check_deamon

daemon_cli set_env --env_map slave_password=$board_password slave_username=$board_user DAEMON_slave_ip=$board_ip
sleep 3
echo "start running"
# start simulation
daemon_cli stop && daemon_cli start --mode thor/${launch_mode} \
    --vehicle ${vehicle_id} --place ${place} --routing_case ${routing_case} \
    --board_ip $board_ip --data_path . \
    ${env_arguments_cmd} 

pidof rscl-maplesslm_wrapper | xargs -r kill -9 

# bash $SCRIPTS_DIR/mpl_run_cnop.sh

if [[ ${record_rosbag} == 1 ]]; then
    StartRecordRosbag ${simulator_log_dir} &
fi

echo " running : "

while true; do
    daemon_cli status

done