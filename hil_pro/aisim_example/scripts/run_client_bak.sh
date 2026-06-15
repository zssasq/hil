#!/bin/bash


SCRIPT_PATH=`realpath $0`
SCRIPT_DIR=`dirname $SCRIPT_PATH`
PROJECT_DIR=`dirname $SCRIPT_DIR`

aisim_server_log="${PROJECT_DIR}/logs/aisim-server.log"
aisim_client_log="${PROJECT_DIR}/logs/client.log"
sensor_log=/tmp/cherry_aisim

DURATION_TIME=60
VIEW_CAMERA=""
MP4_DIR=""


# declare -r AISIM_SERVER=/opt/aiMotive/aisim-5.7.0/bin/aisim
declare -r AISIM_SERVER=/opt/aiMotive/aisim-5.8.0/bin/aisim

# MAP_NAME=${MAP_NAME:-"L29_map_251029"}
# SCENARIO_XOSC_PATH=${SCENARIO_XOSC_PATH:-"../data/scenarios/xosc/CNOP_Cutin01/CNOP_Cutin01_.xosc"}
# SCENARIO_JSON_PATH=${SCENARIO_JSON_PATH:-"../../../data/scenarios/xosc/AEB/scene_AEB_empty.json"}

# MAP_NAME=${MAP_NAME:-"junction_s_map"}
# SCENARIO_XOSC_PATH=${SCENARIO_XOSC_PATH:-"../data/scenarios/xosc/ACC_073_80kph/ACC_073_80kph_.xosc"}


MAP_NAME=${MAP_NAME:-"changqingToll"}
SCENARIO_XOSC_PATH=${SCENARIO_XOSC_PATH:-"../data/scenarios/scenarios_dev_bk/TEST_Standstill/TEST_Standstill.xosc"}  
SCENARIO_JSON_PATH=${SCENARIO_JSON_PATH:-"../../../data/scenarios_dev_bk/TEST_Standstill/scene_TEST_Standstill.json"}

# MAP_NAME=${MAP_NAME:-"changqingToll"}
# SCENARIO_XOSC_PATH=${SCENARIO_XOSC_PATH:-"../data/scenarios/xosc/ACC/ACC_108/ACC_108_.xosc"}
# SCENARIO_JSON_PATH=${SCENARIO_JSON_PATH:-"../../../data/scenarios/xosc/AEB/scene_AEB_empty.json"}

# MAP_NAME=${MAP_NAME:-"changqingToll"} 
# SCENARIO_XOSC_PATH=${SCENARIO_XOSC_PATH:-"../data/scenarios/xosc/LFP_057/LFP_057_.xosc"}
# SCENARIO_JSON_PATH=${SCENARIO_JSON_PATH:-"../../../data/scenarios/xosc/AEB/scene_AEB_empty.json"}

# MAP_NAME="junction_s_with_turn"
# SCENARIO_XOSC_PATH="../data/scenarios/scenarios_dev/AEB_CSTA_LN_003/AEB_CSTA_LN_003.xosc"
# SCENARIO_JSON_PATH="../data/scenarios/scenarios_dev/AEB_CSTA_LN_003/AEB_CSTA_LN_003.json"

# MAP_NAME="changqingToll_acc"
# SCENARIO_XOSC_PATH="../data/scenarios/xosc/LFP_087/LFP_087.xosc"
# SCENARIO_JSON_PATH="../../../data/scenarios/xosc/LFP_087/scene_LFP_087.json"

# MAP_NAME="changqingToll_LOCP"
# SCENARIO_XOSC_PATH="../data/scenarios/scenarios_dev/LOCP_01/LOCP_01_.xosc"
# SCENARIO_JSON_PATH="../data/scenarios/scenarios_dev/LOCP_01/scene_LOCP_01.json".

# MAP_NAME="changqingToll_GAEB"
# SCENARIO_XOSC_PATH="../data/scenarios/0916gaeb.xosc"

usage() {

    echo ""
}

args_parse () {
    while [[ $# -gt 0 ]]; do
    case "$1" in
        -v)
        VIEW_CAMERA="--camera_update_interval=40000"
        shift
        ;;
        -r)
        if [[ -n "$2" && ! "$2" =~ ^- ]]; then
            MP4_DIR=$2
            shift
        else
            MP4_DIR="${HOME}/Videos"
        fi
        shift
        ;;
        *)
        echo "Unknown option: $1"
        shift
        ;;
    esac
    done
}


log_info() {
    echo -e "$(date +%Y-%m-%d-%H:%M:%S.%N) \033[32m[I]\033[0m" $@
}


stop_process() {
    log_info "stop"
    pkill -9 hil_client_thor
    if [ "$MP4_DIR" != "" ]; then
        log_info "Stopping recording..."
        tmux send-keys -t ffmpeg_session C-c
        sleep 1
    fi

    # 杀掉 hil_client_thor
    if [ -n "$HIL_CLIENT_PID" ] && ps -p $HIL_CLIENT_PID > /dev/null 2>&1; then
        log_info "Stopping hil_client_thor (PID=$HIL_CLIENT_PID)..."
        kill $HIL_CLIENT_PID
        wait $HIL_CLIENT_PID 2>/dev/null
    fi
    exit 0
}

args_parse $@
  
mkdir -p ${PROJECT_DIR}/logs
mkdir -p $sensor_log

# Setup env
log_info "Setup env path ..."
# FFMPEG_PATH="${PROJECT_DIR}/dependencies/linux_default/third_party/ffmpeg-with-qsv-cuda/lib"
SENSEAUTO_LIB_PATH="/opt/senseauto/senseauto-3rdparty/active/3rdparty/lib:/opt/senseauto/senseauto-rscl/active/lib"
export LD_LIBRARY_PATH="$SENSEAUTO_LIB_PATH:$FFMPEG_PATH:$LD_LIBRARY_PATH"

mkdir -p ${PROJECT_DIR}/logs/aisim
# $AISIM_SERVER --license_key=H2F6-2B2X-C6NJ-ZLAI \
# numactl --cpunodebind=0 --physcpubind=8-15 --membind=0 $AISIM_SERVER --license_key=H2F6-2B2X-C6NJ-ZLAI \
#     --asset_dirs=/simu/aisim-asset-base-5.8.0/asset \
#     --plugin_dir_path=${PROJECT_DIR}/build/toolchains --number_of_workers=4 \
#     --output_dir ${PROJECT_DIR}/logs/aisim \
#     --redirect_out $aisim_server_log 2>&1 &

# /opt/aiMotive/aisim-5.3.0/bin/aisim-5.3.0 --output_dir /var/run/aisim-5.3.0/output --redirect_out /var/log/aisim-5.3.0.log --append
trap stop_process SIGINT SIGTERM


pushd ${PROJECT_DIR}/build/toolchains/toolchain_example-1.0.0/clients/bin
    sleep 5s
    
    ./my_configurator \
    --simulation_config=../data/simulation_config.json \
    --start_timeout=120 \
    --vehicle_name="Toyota Yaris" \
    --sensor_configuration=../data/sensor_configurations/thor_test_sensors.json \
    --map="$MAP_NAME" \
    --open_scenario --open_scenario_file=$SCENARIO_XOSC_PATH \
    --scenario_update_interval=40000 \
    --viewport_camera_config=../data/viewports/runner_viewport.json \
    --performance_data_collecting

    # Toyota Camry, ToyotaPrius2010, Citroen C4， AudiA4
popd

if [ "$MP4_DIR" != "" ]; then
    session_name=ffmpeg_session
    tmux kill-session -t $session_name
    filename="$MP4_DIR/aisim_reocrd_$(date +%Y%m%d_%H%M%S).mp4"
    tmux new-session -d -s $session_name ffmpeg -y -video_size 1920x1080 -framerate 25 -f x11grab -s 1920x1080 -i :0.0+0,0 -c:v libx264  $filename >/dev/null 2>&1
    log_info "Record video to ${filename}"
fi

pushd ${PROJECT_DIR}/build/toolchains/toolchain_example-1.0.0/clients
    sleep 2s
    # timeout -k 1s ${DURATION_TIME}s 
    LOG_level=info LOG_tostderr=1 bin/hil_client_thor --latency=10000 $VIEW_CAMERA >$aisim_client_log 2>&1 &
    HIL_CLIENT_PID=$!  # 保存后台进程 PID
    log_info "Sim client stop"
popd

while true; do
    sleep 1
    # echo "sleep"
done

# stop_process