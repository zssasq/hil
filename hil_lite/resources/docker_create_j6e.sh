#!/bin/bash

docker rm -rf j6e_x86

docker run \
--runtime=nvidia \
--gpus all \
--privileged=true \
--net=host  \
--restart=always \
--env="DISPLAY=${DISPLAY}" \
-v /tmp/.X11-unix:/tmp/.X11-unix:rw \
--volume /usr/lib/x86_64-linux-gnu/libGL.so:/usr/lib/x86_64-linux-gnu/libGL.so \
--volume /usr/lib/x86_64-linux-gnu/libGL.so.1:/usr/lib/x86_64-linux-gnu/libGL.so.1 \
--volume /usr/lib/x86_64-linux-gnu/libGL.so.1.7.0:/usr/lib/x86_64-linux-gnu/libGL.so.1.7.0 \
--volume /usr/lib/x86_64-linux-gnu/libGLX.so:/usr/lib/x86_64-linux-gnu/libGLX.so \
--volume /usr/lib/x86_64-linux-gnu/libGLX.so.0:/usr/lib/x86_64-linux-gnu/libGLX.so.0 \
--volume /usr/lib/x86_64-linux-gnu/libGLdispatch.so.0:/usr/lib/x86_64-linux-gnu/libGLdispatch.so.0 \
-v ${HOME}/ws:/home/sensetime/ws \
-v ${HOME}/.aws:/home/sensetime/.aws:ro \
-v /data/senseauto_data:/data/senseauto_data \
-v /opt/senseauto_j6e/:/opt/senseauto \
--name j6e_x86 \
-itd \
registry.sensetime.com/senseauto-ci-image/adas/develop_x86_image:v1.1
