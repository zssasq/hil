#!/bin/bash

docker rm -f thor_x86

docker run \
--runtime=nvidia \
--gpus all \
--privileged=true \
--net=host  \
--restart=always \
--env="DISPLAY=${DISPLAY}" \
-v /tmp/.X11-unix:/tmp/.X11-unix:rw \
-v ${HOME}/ws:/home/sensetime/ws \
-v ${HOME}/.aws:/home/sensetime/.aws:ro \
-v /data/senseauto_data:/data/senseauto_data \
-v /data/dev/thor/senseauto/:/opt/senseauto \
-v /data/dev/thor/senseauto_active/:/opt/senseauto_active \
-v /data/AISIM/:/data/AISIM/ \
--name thor_x86 \
-itd \
registry.sensetime.com/senseauto-ci-image/adas/common_docker:1.9_20250916 
