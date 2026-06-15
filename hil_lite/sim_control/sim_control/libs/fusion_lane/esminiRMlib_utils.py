import ctypes as ct
import sys
import os

rmlib_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "esminiRMLib")
if sys.platform == "linux" or sys.platform == "linux2":
    rm = ct.CDLL(os.path.join(rmlib_path, "libesminiRMLib.so"))
elif sys.platform == "darwin":
    rm = ct.CDLL(os.path.join(rmlib_path, "libesminiRMLib.dylib"))
elif sys.platform == "win32":
    rm = ct.CDLL(os.path.join(rmlib_path, "esminiRMLib.dll"))
else:
    print("Unsupported sys.platform: {}".format(sys.platform))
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

#  Set position from road coordinates, world coordinates being calculated
rm.RM_SetLanePosition.argtypes = [
    ct.c_int,
    ct.c_int,
    ct.c_int,
    ct.c_float,
    ct.c_float,
    ct.c_bool,
]
rm.RM_SetLanePosition.restype = ct.c_int

# Get the fields of the position of specified index
rm.RM_GetPositionData.argtypes = [ct.c_int, ct.POINTER(RM_PositionData)]
rm.RM_GetPositionData.restype = ct.c_int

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

# Get the number of drivable lanes of specified road
rm.RM_GetRoadNumberOfLanes.argtypes = [ct.c_int, ct.c_float]
rm.RM_GetRoadNumberOfLanes.restype = ct.c_int
#  Get width of lane with specified lane id, at current longitudinal position
rm.RM_GetLaneWidth.argtypes = [ct.c_int, ct.c_int]
rm.RM_GetLaneWidth.restype = ct.c_float

rm.RM_GetLaneWidthByRoadId.argtypes = [ct.c_int, ct.c_int, ct.c_float]
rm.RM_GetLaneWidthByRoadId.restype = ct.c_float

rm.RM_GetProbeInfo.argtypes = [
    ct.c_int,
    ct.c_float,
    ct.POINTER(RM_RoadProbeInfo),
    ct.c_int,
    ct.c_bool,
]


rm.RM_PositionMoveForward.argtypes = [ct.c_int, ct.c_float, ct.c_float]

rm.RM_GetLaneTypeByRoadId.argtypes = [ct.c_int, ct.c_int, ct.c_float]
rm.RM_GetLaneTypeByRoadId.restype = ct.c_int
rm.RM_GetInLaneType.argtypes = [ct.c_int]
rm.RM_GetInLaneType.restype = ct.c_int
