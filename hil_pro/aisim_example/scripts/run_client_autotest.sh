#!/bin/bash


SCRIPT_PATH=`realpath $0`
SCRIPT_DIR=`dirname $SCRIPT_PATH`
PROJECT_DIR=`dirname $SCRIPT_DIR`

aisim_server_log="${PROJECT_DIR}/logs/aisim-server.log"
aisim_client_log="${PROJECT_DIR}/logs/client.log"
sensor_log=/tmp/cherry_aisim
python_log="${PROJECT_DIR}/logs/client_python.log"

DURATION_TIME=60
VIEW_CAMERA=""
MP4_DIR=""


declare -r AISIM_SERVER=/opt/aiMotive/aisim-5.7.0/bin/aisim


# ==== 修改点：支持外部环境变量覆盖 ====
MAP_NAME=${MAP_NAME:-"junction_1016"}
SCENARIO_XOSC_PATH=${SCENARIO_XOSC_PATH:-"../data/scenarios/xosc/AEB/AEB_CCRS_001.xosc"}
SCENARIO_JSON_PATH=${SCENARIO_JSON_PATH:-"../../../data/scenarios/xosc/AEB/scene_AEB_empty.json"}
# ====================================

# MAP_NAME="junction_1016"
# SCENARIO_XOSC_PATH="../data/scenarios/xosc/AEB/AEB_CCRS_001.xosc"
# SCENARIO_JSON_PATH="../../../data/scenarios/xosc/AEB/scene_AEB_empty.json"
# MAP_NAME="changqingToll"
# SCENARIO_XOSC_PATH="../data/scenarios/scenarios_dev/CNOP_087/CNOP_087_.xosc"
# SCENARIO_JSON_PATH="../../../data/scenarios/scenarios_dev/CNOP_087/scene_CNOP_087.json"

usage() {
    echo "Usage: $0 [-v] [-r output_dir]"
    # echo ""
}

args_parse () {
    while [[ $# -gt 0 ]]; do
    case "$1" in
        -v)
        VIEW_CAMERA="--camera_update_interval=33334"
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
    
    if [[ -n "$PY_PID" ]] && ps -p $PY_PID > /dev/null 2>&1; then
        log_info "Killing Python process $PY_PID..."
        kill $PY_PID 2>/dev/null
        wait $PY_PID 2>/dev/null
    fi

    if [ "$MP4_DIR" != "" ]; then
        log_info "Stopping recording..."
        tmux send-keys -t ffmpeg_session C-c
        sleep 1
    fi

    kill $(jobs -p) 2>/dev/null
}

trap stop_process SIGINT SIGTERM

args_parse $@
  
mkdir -p ${PROJECT_DIR}/logs
mkdir -p $sensor_log

# Setup env
log_info "Setup env path ..."
# FFMPEG_PATH="${PROJECT_DIR}/dependencies/linux_default/third_party/ffmpeg-with-qsv-cuda/lib"

# export LD_LIBRARY_PATH="/home/stit21/ws/hil/hil_pro/aisim_example/dependencies/linux_default/third_party/ffmpeg-with-qsv-cuda/lib:$LD_LIBRARY_PATH"
# /opt/aiMotive/aisim-5.3.0/bin/aisim-5.3.0 --output_dir /var/run/aisim-5.3.0/output --redirect_out /var/log/aisim-5.3.0.log --append

pushd  ${PROJECT_DIR}/clients/apps/hil_client_thor/veristand_client
    sleep 5s
    python3 -u httpcmd_auto.py --s "$SCENARIO_JSON_PATH" >"$python_log" 2>&1 &
    PY_PID=$!   # 记录后台进程 PID
popd

pushd ${PROJECT_DIR}/build/toolchains/toolchain_example-1.0.0/clients/bin
    sleep 5s
    SENSEAUTO_LIB_PATH="/opt/senseauto/senseauto-3rdparty/active/3rdparty/lib:/opt/senseauto/senseauto-rscl/active/lib"
    export LD_LIBRARY_PATH="$SENSEAUTO_LIB_PATH:$FFMPEG_PATH:$LD_LIBRARY_PATH"

    ./my_configurator \
    --simulation_config=../data/simulation_config.json \
    --start_timeout=120 \
    --vehicle_name="AudiA4" \
    --sensor_configuration=../data/sensor_configurations/thor_test_sensors.json \
    --map="$MAP_NAME" \
    --open_scenario --open_scenario_file=$SCENARIO_XOSC_PATH \
    --scenario_update_interval=40000 \
    --viewport_camera_config=../data/viewports/runner_viewport.json \
    --performance_data_collecting

    # Toyota Camry, ToyotaPrius2010, Citroen C4
popd

if [ "$MP4_DIR" != "" ]; then
    session_name=ffmpeg_session
    tmux kill-session -t $session_name
    filename="$MP4_DIR/aisim_reocrd_$(date +%Y%m%d_%H%M%S).mp4"
    tmux new-session -d -s $session_name ffmpeg -y -video_size 1920x1080 -framerate 25 -f x11grab -s 1920x1080 -i :0.0+0,0 -c:v libx264  $filename >/dev/null 2>&1
    log_info "Record video to ${filename}"
fi


pushd ${PROJECT_DIR}/build/toolchains/toolchain_example-1.0.0/clients
    sleep 1s
    # timeout -k 1s ${DURATION_TIME}s 
    LOG_level=info LOG_tostderr=1 bin/hil_client_thor --latency=10000 $VIEW_CAMERA >$aisim_client_log 2>&1
    log_info "Sim client stop"
popd


stop_process