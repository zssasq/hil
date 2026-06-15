#!/bin/bash

docker rm -f aisim_mp

NVIDIA_GPUCOMP=`ls /usr/lib/x86_64-linux-gnu/libnvidia-gpucomp*`

echo "mount file: $NVIDIA_GPUCOMP"

docker run \
--runtime=nvidia \
--gpus all \
--privileged=true \
--net=host  \
--ipc=host \
--restart=always \
--env="DISPLAY=${DISPLAY}" \
--env="XDG_RUNTIME_DIR=/tmp" \
--env="VK_ICD_FILENAMES=/etc/vulkan/icd.d/nvidia_icd.json" \
--env="VK_LAYER_PATH=/etc/vulkan/implicit_layer.d" \
--env NVIDIA_VISIBLE_DEVICES=all \
--env NVIDIA_DRIVER_CAPABILITIES=all \
-v /tmp/.X11-unix:/tmp/.X11-unix:rw \
-v ${HOME}/ws:/home/sensetime/ws \
-v ${HOME}/.aws:/home/sensetime/.aws:ro \
-v /data/senseauto_data:/data/senseauto_data \
-v /data/dev/thor/senseauto/:/opt/senseauto \
-v /data/dev/thor/senseauto_active/:/opt/senseauto_active \
-v /data/AISIM5.8_docker/aisim-asset-base-5.8.0:/simu/aisim-asset-base-5.8.0 \
-v $NVIDIA_GPUCOMP:$NVIDIA_GPUCOMP:ro \
-v /etc/vulkan/:/etc/vulkan/:ro \
--name aisim_mp \
-itd \
aimotive/simulator:sim_5.8_ad_2.0
