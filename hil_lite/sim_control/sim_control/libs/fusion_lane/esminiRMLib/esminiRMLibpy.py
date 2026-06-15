import ctypes as ct
from sys import platform

if platform == "linux" or platform == "linux2":
    rm = ct.CDLL("/home/SENSETIME/hujieyi/dzmade_AEB/FunsionLane/esminiRMLib/libesminiRMLib.so")
elif platform == "darwin":
    rm = ct.CDLL("./libesminiRMLib.dylib")
elif platform == "win32":
    rm = ct.CDLL("./esminiRMLib.dll")
else:
    print("Unsupported platform: {}".format(platform))
    quit()


class RM_PositionXYZ(ct.Structure):
    _fields_ = [("x", ct.c_float), ("y", ct.c_float), ("z", ct.c_float)]


class RM_RoadLaneInfo(ct.Structure):
    _fields_ = [
        ("pos", RM_PositionXYZ),
        ("heading", ct.c_float),
        ("pitch", ct.c_float),
        ("roll", ct.c_float),
        ("width", ct.c_float),
        ("curvature", ct.c_float),
        ("speed_limit", ct.c_float),
        ("roadId", ct.c_int),
        ("junctionId", ct.c_int),
        ("laneId", ct.c_int),
        ("laneOffset", ct.c_float),
        ("s", ct.c_float),
        ("t", ct.c_float),
    ]


class RM_RoadProbeInfo(ct.Structure):
    _fields_ = [
        ("road_lane_info", RM_RoadLaneInfo),
        ("relative_pos", RM_PositionXYZ),
        ("relative_h", ct.c_float),
    ]


class RM_GeoReference(ct.Structure):
    _fields_ = [
        ("a", ct.c_float),
        ("axis_", ct.c_float),
        ("b_", ct.c_float),
        ("ellps_", ct.c_char_p),
        ("k_", ct.c_float),
        ("k_0_", ct.c_float),
        ("lat_0_", ct.c_float),
        ("lon_0_", ct.c_float),
        ("lon_wrap_", ct.c_float),
        ("over_", ct.c_float),
        ("pm_", ct.c_char_p),
        ("proj_", ct.c_char_p),
        ("units_", ct.c_char_p),
        ("vunits_", ct.c_char_p),
        ("x_0_", ct.c_float),
        ("y_0_", ct.c_float),
        ("datum_", ct.c_char_p),
        ("geo_id_grids_", ct.c_char_p),
        ("zone_", ct.c_float),
        ("towgs84_", ct.c_int),
    ]


class RM_PositionData(ct.Structure):
    _fields_ = [
        ("x", ct.c_float),
        ("y", ct.c_float),
        ("z", ct.c_float),
        ("h", ct.c_float),
        ("p", ct.c_float),
        ("r", ct.c_float),
        ("hRelative", ct.c_float),
        ("roadId", ct.c_int),
        ("junctionId", ct.c_int),
        ("laneId", ct.c_int),
        ("laneOffset", ct.c_float),
        ("s", ct.c_float),
    ]


rm.RM_SetWorldPosition.argtypes = [
    ct.c_int,
    ct.c_float,
    ct.c_float,
    ct.c_float,
    ct.c_float,
    ct.c_float,
    ct.c_float,
]
rm.RM_SetWorldXYHPosition.argtypes = [
    ct.c_int,
    ct.c_float,
    ct.c_float,
    ct.c_float,
    ct.c_float,
]
rm.RM_SetLanePosition.argtypes = [
    ct.c_int,
    ct.c_int,
    ct.c_int,
    ct.c_float,
    ct.c_float,
    ct.c_bool,
]
rm.RM_GetPositionData.argtypes = [ct.c_int, ct.POINTER(RM_PositionData)]
rm.RM_GetLaneInfo.argtypes = [
    ct.c_int,
    ct.c_float,
    ct.POINTER(RM_RoadLaneInfo),
    ct.c_int,
    ct.c_bool,
]
rm.RM_GetLaneInfo.restype = ct.c_int
rm.RM_SetWorldXYHPosition.argtypes = [ct.c_int, ct.c_float, ct.c_float, ct.c_float]

rm.RM_PositionMoveForward.argtypes = [ct.c_int, ct.c_float, ct.c_float]
