FROM registry.sensetime.com/senseauto-ci-image/adas/common_docker:2.0_20250828

ENV DEBIAN_FRONTEND="noninteractive"

# hadolint ignore=DL3013,DL3008,DL3003
RUN apt-get update && \
    apt-get install -y --no-install-recommends software-properties-common wget curl gnupg gpg-agent && \
    wget -qO - https://packages.lunarg.com/lunarg-signing-key-pub.asc | apt-key add - && \
    echo "deb https://packages.lunarg.com/vulkan/1.3.283 focal main" > /etc/apt/sources.list.d/lunarg-vulkan.list && \
    apt-get update && \
    apt-get install -y libx11-xcb-dev libgtk-3-0 libgomp1 libtiff5 libpng16-16 libwebp6 libquadmath0 libx264-dev libsm6 libc6-dbg python3-pip libegl1-mesa-dev libxkbcommon-dev libxkbcommon-x11-dev libxrandr-dev libwayland-dev mesa-utils xvfb gdb libyajl-dev libyajl2 libicu66 libnss3 libxcomposite-dev libxdamage-dev libxtst6 libxdamage1 iproute2 ngrep curl telnet unzip lsof psmisc pciutils inetutils-ping sysstat net-tools && \
    apt-get install xvfb && \
    apt-get install -y vulkan-sdk libvulkan1 lunarg-vulkan-layers vulkan-validationlayers vulkan-validationlayers-dbgsym vulkan-tools mesa-vulkan-drivers libxcb-cursor0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 libxcb-render-util0 && \
    rm -rf /tmp/lunarg.key && \
    apt-get clean && rm -rf /var/lib/apt/lists/*
# cmake
RUN pip3 install cmake==3.26

# 安装图形界面所需库（如果使用 GUI）
RUN apt-get install -y libxcb-icccm4 libxcb-image0 libxcb-keysyms1 libxcb-render-util0

ENV FILE=aiSim-5.8.0-Release-Ubuntu2004.deb
COPY $FILE /tmp
RUN dpkg -i /tmp/$FILE && rm -rf /tmp/$FILE

ENV NVARCH=x86_64
ENV NVIDIA_DRIVER_CAPABILITIES=compute,graphics,utility,video
ENV NVIDIA_VISIBLE_DEVICES=all

ENV LANG="C.UTF-8"
ENV DISPLAY=:99
