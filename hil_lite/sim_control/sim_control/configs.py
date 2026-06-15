import carla

ego_spawn_point = carla.Transform(
    carla.Location(x=109.975, y=-11.633, z=0.60),
    carla.Rotation(pitch=0, yaw=-90.43, roll=0),
)


fusion_object_config = {"fps": 20, "sender": {"type": "zmq", "port": 48190}}

bev_object_config = {"fps": 20, "sender": {"type": "zmq", "port": 48191}}

fusion_lane_config = {"fps": 20, "sender": {"type": "zmq", "port": 48192}}


veh_dynamic_config = {
    "fps": 100,
    "sender": {
        "ch": {
            "type": "can_fd",
            "name": "ch",
            "channel": 0,
            "dbc": "data/dbc/BEV_E0X_OT_Car_ADCC_CH_V4.0_Draft_202402281627.dbc",
            "bitrate": "500k_80p",
            "data_bitrate": "2M_80p",
        },
        "da": {
            "type": "can_fd",
            "name": "da",
            "channel": 1,
            "dbc": "data/dbc/BEV_E0X_OT_Car_ADCC_DA_V4.0_Draft_202402281627.dbc",
            "bitrate": "500k_80p",
            "data_bitrate": "2M_80p",
        },
    },
}

scene_config = {"xosc_path": ""}
