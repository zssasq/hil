#!/bin/bash


SCRIPT_PATH=`realpath $0`
SCRIPT_DIR=`dirname $SCRIPT_PATH`
PROJECT_DIR=`dirname $SCRIPT_DIR`


log_info() {
    echo -e "$(date +%Y-%m-%d-%H:%M:%S.%N) \033[32m[I]\033[0m" $@
}

aisim_server_log="${PROJECT_DIR}/logs/aisim-5.3.0.log"
aisim_client_log="${PROJECT_DIR}/logs/client.log"
sensor_log=/tmp/cherry_aisim

log_info "Stop aisim-service ..."
sudo rm -rf ${aisim_server_log}
sudo systemctl stop aisim-5.3.0.service
pkill -9 aisim
sleep 3s

# Cherry config
log_info "Setup cherry config ..."
cherry_config_link="/opt/aiMotive/toolchains/data"
cherry_config_target="$PROJECT_DIR/clients/data"
if [ ! -L "$cherry_config_link" ]; then
    sudo ln -sf "$cherry_config_target" "$cherry_config_link"
    echo "Created config link: $cherry_config_link -> $cherry_config_target"
else
    echo "Config link: $cherry_config_link -> $cherry_config_target"
fi

mkdir -p $sensor_log

# Setup env
log_info "Setup env path ..."
FFMPEG_PATH="${PROJECT_DIR}/dependencies/linux_default/third_party/ffmpeg-with-qsv-cuda/lib"
if [[ ":$LD_LIBRARY_PATH:" != *":$FFMPEG_PATH:"* ]]; then
    export LD_LIBRARY_PATH="$FFMPEG_PATH:$LD_LIBRARY_PATH"
fi

# export LD_LIBRARY_PATH="/home/stit21/ws/hil/hil_pro/aisim_example/dependencies/linux_default/third_party/ffmpeg-with-qsv-cuda/lib:$LD_LIBRARY_PATH"
# /opt/aiMotive/aisim-5.3.0/bin/aisim-5.3.0 --output_dir /var/run/aisim-5.3.0/output --redirect_out /var/log/aisim-5.3.0.log --append

pushd /opt/aiMotive/aisim-5.3.0/bin

log_info "Starting aisim server ..."
sudo LD_LIBRARY_PATH="$FFMPEG_PATH:$LD_LIBRARY_PATH" \
    /opt/aiMotive/aisim-5.3.0/bin/aisim-5.3.0 \
    --output_dir /var/run/aisim-5.3.0/output \
    --redirect_out $aisim_server_log --append 2>&1 >/dev/null & 

sudo echo ${LD_LIBRARY_PATH}

sleep 5s
pushd ${PROJECT_DIR}/build/toolchains/toolchain_example-1.0.0/clients/bin
./my_configurator \
--stepped \
--simulation_config=../data/simulation_config.json \
--start_timeout=120 \
--vehicle_name="ToyotaPrius2010" \
--sensor_configuration=../data/sensor_configurations/j6e_test_sensors_all_resize_plugin.json \
--map="Highway_US-CA_SR85Sunnywale" \
--aimscenario_file=../data/scenarios/lane_change_aeb.json \
--viewport_camera_config=../data/viewports/driver_viewport.json \
--performance_data_collecting


sleep 1s

pushd ${PROJECT_DIR}/build/toolchains/toolchain_example-1.0.0/clients

bin/my_runner --stepped=20000 2>&1 | tee $aisim_client_log

popd
popd
popd
