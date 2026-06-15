#!/bin/bash

data_path=/home/sensetime/ws/bag_data/$1

mode=mdc/offline_cnop_vd
# mode=mdc/offline_st_maplesslm_mem_map

start_time=0

if [ -n "$2" ]; then
    if grep -q '-' <<< "$2"; then
        start_time=$(data_time_diff $data_path $2)
    else
        start_time=$2
    fi
fi
echo "start from $start_time second."


cmd="daemon_cli stop && daemon_cli start --mode $mode --vehicle epai7-951 --place SH-LG --routing_case lg-limit1  --data_path $data_path  --env_arguments rec_start:=0 enable_loop:=false modify_time:=false rec_pause:=true LOG_level:=debug LOG_tostderr:=1
"
echo -e "\n${cmd}"
eval ${cmd}

# rsclbag play $data_path/dmppcl.00000.rsclbag $data_path/sensor.00000.rsclbag --included /sensor/camera/center_camera_fov120/encode /sensor/camera/center_camera_fov30/encode /sensor/camera/left_front_camera/encode /sensor/camera/left_rear_camera/encode /sensor/camera/rear_camera/encode /sensor/camera/right_front_camera/encode /sensor/camera/right_rear_camera/encode /sensor/camera/center_camera_fov20/encode /sensor/camera/center_camera_fov60/encode /canbus/vehicle_report /sensor/gnss /sensor/imu /sensor/ins /perception/center_camera_fov120/road_geometry /perception/center_camera_fov30/road_geometry /perception/nv_cameras/road_geometry /perception/center_camera_fov120/road_semantics /perception/center_camera_fov30/road_semantics /ehr/sdmap /ehr/road_structure /ehr/ldmap /amap/nav_realtime/info /amap/nav_route/info --relative_start_sec $start_time

# rsclbag play $data_path/dmppcl.00000.rsclbag --included /sensor/camera/center_camera_fov120/encode /sensor/camera/center_camera_fov30/encode /sensor/camera/left_front_camera/encode /sensor/camera/left_rear_camera/encode /sensor/camera/rear_camera/encode /sensor/camera/right_front_camera/encode /sensor/camera/right_rear_camera/encode /sensor/camera/center_camera_fov20/encode /sensor/camera/center_camera_fov60/encode /canbus/vehicle_report /sensor/gnss /sensor/imu /sensor/ins /perception/center_camera_fov120/road_geometry /perception/center_camera_fov30/road_geometry /perception/nv_cameras/road_geometry /perception/center_camera_fov120/road_semantics /perception/center_camera_fov30/road_semantics /ehr/sdmap /ehr/road_structure /ehr/ldmap /amap/nav_realtime/info /amap/nav_route/info --relative_start_sec $start_time

# rsclbag play /data/user_data/replay/dmppcl.00000.rsclbag --included /sensor/camera/center_camera_fov120/encode /sensor/camera/center_camera_fov30/encode /sensor/camera/left_front_camera/encode /sensor/camera/left_rear_camera/encode /sensor/camera/rear_camera/encode /sensor/camera/right_front_camera/encode /sensor/camera/right_rear_camera/encode /sensor/camera/center_camera_fov20/encode /sensor/camera/center_camera_fov60/encode /canbus/vehicle_report /sensor/gnss /sensor/imu /sensor/ins /perception/center_camera_fov120/road_geometry /perception/center_camera_fov30/road_geometry /perception/nv_cameras/road_geometry /perception/center_camera_fov120/road_semantics /perception/center_camera_fov30/road_semantics /ehr/sdmap /ehr/road_structure /ehr/ldmap /amap/nav_realtime/info /amap/nav_route/info --relative_start_sec 0