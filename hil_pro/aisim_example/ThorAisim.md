# Thor Aisim 使用

Sim Client 依赖 Thor X86 容器环境，使用前请先配置docker环境。


创建并运行开发环境（thor_x86）
```bash
scripts/docker_create_thor_x86.sh

# 进入到容器 进入容器前确保已经安装ci e.g senseauto-pkm install --module xxxxx [这里复制ci页面上pilotmdc-rscl-x86 下面的包链接] 
# 确认cmake版本cmake --version，不满足的话升级pip3 install cmake==3.26

docker exec -it thor_x86 bash

```
## ci

<!-- http://jenkins.hs.senseauto.com/view/thor/job/senseauto-pilotrscl-thor-dev-hs/3863/ -->
<!--http://jenkins.hs.senseauto.com/view/thor/job/senseauto-pilotrscl-thor-dev-hs/4240/ -->
<!-- http://jenkins.hs.senseauto.com/job/senseauto-pilotrscl-thor-dev-hs/4820/ -->
<!-- http://jenkins.hs.senseauto.com/job/senseauto-pilotrscl-thor-dev-hs/5182/ -->
<!-- http://jenkins.hs.senseauto.com/job/senseauto-pilotrscl-thor-dev-hs/5277/ -->
http://jenkins.hs.senseauto.com/view/cnop/job/senseauto-pilotrscl-thor-demo-hs/298/
<!-- http://jenkins.hs.senseauto.com/job/senseauto-pilotrscl-thor-dev-hs/5250/ -->
<!-- http://jenkins.hs.senseauto.com/view/thor/job/senseauto-pilotrscl-thor-dev-hs/5138/ -->
<!-- http://jenkins.hs.senseauto.com/view/thor/job/senseauto-pilotrscl-thor-dev-hs/5441/ -->

### 安装后需要修改配置，以连接PAD

登录到板端，修改 `/opt/senseauto_active/senseauto-config/resource_cfg/rscl_config/mdc/rscl.pb.txt`

```bash

ssh nvidia@172.16.30.42

sudo vim /opt/senseauto_active/senseauto-config/resource_cfg/rscl_config/mdc/rscl.pb.txt

# 找到以下部分，修改ip为pad的ip（172.16.30.136）

# env_group {
#   env {
#     key: "launcher_android_pad"
#     value: "172.16.30.136"
#   }
# }

```


## 编译

```bash
 # docker环境
./scripts/build_ubuntu.sh
```


## 运行

### 开发环境
```bash
./scripts/run_client.sh
```

如果遇到SDL无法打开的报错，
```bash
xhost +local:docker
docker restart thor_x86 
```

### 添加 topic

1. 确定 topic 的数据结构，包含头文件
capnp
/opt/senseauto_active/senseauto-msgs/ad_msg_idl/

cpp 头文件
/opt/senseauto_active/senseauto-msgs/include/

lib
/opt/senseauto_active/senseauto-msgs/lib/

2. 在 cmake 中添加依赖名称

例如： ad_sensor_capnp


### 台架

1. 运行仿真

```bash
./scripts/run_client.sh
```

 
## log 分析

### Server side 分析

1. async camera 会在 `/tmp/cherry_aisim` 目录生成 `.csv` 的log文件，用于分析帧率和帧间隔的稳定性。

```bash
python3 clients/tools/analyze_sensor_log.py /tmp/cherry_aisim/
```

2. 查看各 camera 消息的发送时间和同步关系

```bash
python clients/tools/analyze_send.py /tmp/cherry_aisim/
```


### Client side 分析
```bash
python clients/tools/view_log.py build/toolchains/toolchain_example-1.0.0/clients/run.log -p "GPS Msg" "IMU Msg" "Vehicle Msg" "enc_front_wide," "enc_front_main," "enc_rear_main," "Radar Msg" -o /path/to/save/image
```

### Ads 日志分析

ad 系统的日志位于域控内的 `/tmp/logs` 目录 

```bash
ssh thor
cd /tmp/logs

```


## 其他

```bash
# 录屏, docker 内
ffmpeg -y -video_size 1920x1080 -framerate 25 -f x11grab -s 1920x1080 -i :0.0+0,0 -c:v libx264 -preset ultrafast ~/ws/record/camera_aisim.mp4 >/dev/null


```