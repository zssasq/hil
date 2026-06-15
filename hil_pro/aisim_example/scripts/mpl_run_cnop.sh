#!/bin/bash

export LOG_level=error
export LOG_tostderr=1

#source /tmp/launcher_cache/cache/launch_env.bash

source /tmp/launcher_cache/cache/launch_env.bash 

source /opt/senseauto_active/senseauto-config/launcher_resource/env/env.bash

# export LD_PRELOAD=/usr/lib/gcc/x86_64-linux-gnu/5/libasan.so
# export ASAN_OPTIONS=detect_container_overflow=0:halt_on_error=0:detect_leaks=1:malloc_context_size=15:log_path=/home/sensetime/mapless/asan/asan
unset DAEMON_slave_ip

export LD_LIBRARY_PATH=/opt/senseauto_active/senseauto-3rdparty/3rdparty/opencv/lib/:\
/opt/senseauto/senseauto-3rdparty/active/3rdparty/lib:\
/opt/senseauto/senseauto-framework-sdk/active/lib:\
/opt/senseauto/senseauto-3rdparty/active/3rdparty/pcl-1.9/lib64:\
/opt/senseauto_active/senseauto-3rdparty/3rdparty/flann-1.9.1/lib64:\
/opt/senseauto/senseauto-3rdparty/active/3rdparty/cyber/lib:\
/opt/senseauto/senseauto-framework-sdk//active/3rdparty/cyber/lib:\
/opt/senseauto/senseauto-framework-sdk//active/3rdparty/fastrtps/lib:\
/opt/senseauto_active/senseauto-msgs/lib:\
/opt/senseauto_active/senseauto-3rdparty/3rdparty/opencv4/lib64/:\
/opt/senseauto_active/senseauto-3rdparty/3rdparty/boost-1.66.0/lib64:\
/opt/senseauto_active/senseauto-maplesslm/components/rscl_pilotmdc_maplesslm/lib:\
/opt/senseauto_active/senseauto-maplesslm/lib:$LD_LIABRY_PATH

export SENSEAUTO_RSCL_CONF_DIR=/opt/senseauto_active/senseauto-config/resource_cfg/rscl_config/mdc-x86/
# export LD_PRELOAD=/usr/lib/gcc/x86_64-linux-gnu/5/libasan.so
# export ASAN_OPTIONS=detect_container_overflow=0:halt_on_error=0:detect_leaks=1:malloc_context_size=15:log_path=/home/sensetime/ws/asan

mainboard -d /opt/senseauto_active/senseauto-maplesslm/dag/rscl_maplesslm_nop_sdmap.dag -p maplesslm_wrapper 2>&1 >/dev/null &

