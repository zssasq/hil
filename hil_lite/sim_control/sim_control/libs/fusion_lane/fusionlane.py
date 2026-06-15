import carla
from copy import deepcopy
import time

from .config import (
    SHADOW_NAME,
    BASE_HALF_LANE_OFFSET_LIST,
    FusionLaneFrontLen,
    DEFAULT_XODR,
)
from .fusionlane_utils import (
    deg_to_rad,
    coordinate_transform_world_to_ego,
    convert_transform_from_carla_to_opendrive,
    polyfit,
    draw_line,
)
from .esminiRMlib_utils import *
from .fusionlane_msg import lane_position_index


class PointChecker:
    def __init__(
        self,
    ) -> None:
        self.pos = None
        self.rotation = None
        self.delta_heading = None
        self.laneWidth = None
        self.laneId = None
        self.roadId = None
        self.offset = None
        self.s = None
        self.rm_pose = None
        self.rm_lane_info = None
        self.rm_pos_data = None

    def get_cur_lane_info(self):
        rm_pos = rm.RM_CreatePosition()
        rm_lane_info = RM_RoadLaneInfo()
        rm_pos_data = RM_PositionData()
        rm.RM_SetWorldPosition(
            rm_pos,
            self.pos[0],
            self.pos[1],
            self.pos[2],
            self.rotation[0],
            deg_to_rad(self.rotation[1]),
            deg_to_rad(self.rotation[2]),
        )
        rm.RM_GetPositionData(rm_pos, ct.byref(rm_pos_data))
        state = rm.RM_GetLaneInfo(rm_pos, 0, ct.byref(rm_lane_info), 0, False)
        self.rm_pose = rm_pos
        self.rm_pos_data = rm_pos_data
        self.rm_lane_info = rm_lane_info
        if state == -1:
            print("ERROR: rm.RM_GetLaneInfo error.")

    def get_delta_heading(self):
        """
        the delta heading = lane heading - ego yaw
        """
        self.delta_heading = self.rm_lane_info.heading - self.rotation.yaw

    def update(self, transform: carla.Transform = None, pos=None):
        """
        given a position, and update roadid, laneid, s, offset, lanewidth, lanetype, etc.
        """
        if transform:
            # transform = utils.convert_transform_from_carla_to_opendrive(transform)
            self.pos = [
                transform.location.x,
                transform.location.y,
                transform.location.z,
            ]
            self.rotation = [
                transform.rotation.yaw,
                transform.rotation.pitch,
                transform.rotation.roll,
            ]
        if pos:
            self.pos = pos[:3]
            self.rotation = pos[3:]
        self.get_cur_lane_info()
        self.roadId = self.rm_pos_data.roadId
        self.laneId = self.rm_pos_data.laneId
        self.s = self.rm_pos_data.s
        self.offset = self.rm_pos_data.laneOffset
        self.laneWidth = self.__get_lanewidth()
        self.lanetype = rm.RM_GetInLaneType(self.rm_pose)
        # print(f"roadId={self.roadId}, laneid={self.laneId},s={self.s}, offset={self.offset}, lanewidth={self.laneWidth}, lanetype = {self.lanetype}")

    def check_parallel_shadows(self, boundaries, vel_pos, vel_yaw):
        """
        计算当前界面与车道线的交点，并将交点坐标存于字典中
        """
        half = self.laneWidth * -0.5
        # shadow_name = ["host_left", "host_right", "left_neighbor_lane_left", "right_neighbor_lane_right"]
        # offset_list = [half, -half,3*half, -3*half]  # 简单代替左侧车道线，右侧车道线，临道左侧车道线，临道右侧车道线
        offset_list = [x * half for x in BASE_HALF_LANE_OFFSET_LIST]
        boundary = Boundary()
        for i in range(len(offset_list)):
            if boundaries[SHADOW_NAME[i]] == None:
                boundary.laneid = self.laneId
                boundary.lane_position = lane_position_index(SHADOW_NAME[i])
                boundary.lanewidth = self.laneWidth
                boundaries[SHADOW_NAME[i]] = boundary
            pos = self.__make_shadow(offset_list[i])
            boundaries[SHADOW_NAME[i]].lane_line_pts.append(pos)

            # # 将世界坐标系转换为车辆坐标系
            # pos_based_vehicle = coordinate_transform_world_to_ego(vel_pos, vel_yaw, pos)
            # boundaries[SHADOW_NAME[i]].lane_line_pts.append(pos_based_vehicle)
        return boundaries

    def __make_shadow(self, offset):
        """
        计算交点的坐标
        create shadow based on offset.
        offset can be 0.5*widthlane, 1.5*widthlane,...
        """
        shadow_pos = rm.RM_CreatePosition()
        shadow_pos_data = RM_PositionData()
        rm.RM_SetLanePosition(
            shadow_pos,
            self.rm_pos_data.roadId,
            self.rm_pos_data.laneId,
            offset,
            self.rm_pos_data.s,
            True,
        )
        rm.RM_GetPositionData(shadow_pos, ct.byref(shadow_pos_data))
        # print(f"shadow pos: roadid={shadow_pos_data.roadId}, laneId={shadow_pos_data.laneId}, offset={offset:2f}, s={shadow_pos_data.s:.2f} pos=({shadow_pos_data.x:.2f}, {shadow_pos_data.y:.2f}, {shadow_pos_data.z:.2f})")
        return [shadow_pos_data.x, shadow_pos_data.y, shadow_pos_data.z]

    def __get_lanewidth(self):
        # self.laneWidth = rm.RM_GetLaneWidth(rm_pos, self.laneId)
        # self.laneWidth = rm.RM_GetLaneWidthByRoadId(self.roadId,self.laneId,self.s)
        self.laneWidth = rm.RM_GetLaneWidth(self.rm_pose, self.rm_pos_data.laneId)
        # print(f"lane width = {self.laneWidth}")
        return self.laneWidth


class Mover:
    def __init__(self, cur_pos: PointChecker) -> None:
        self.rm_pos = cur_pos.rm_pose
        self.rm_pos_data = RM_PositionData()

    def move_forward(self, step):
        """
        向前移动step长度, 返回移动后的坐标(x,y,z,H,P,R)。
        """
        # RM_PositionMoveForward
        rm.RM_PositionMoveForward(self.rm_pos, step, -1)
        #  RM_DLL_API int RM_PositionMoveForward(int handle, float dist, float junctionSelectorAngle);
        rm.RM_GetPositionData(self.rm_pos, ct.byref(self.rm_pos_data))
        # print(f'move pts:   road_id={self.rm_pos_data.roadId} lane_id={self.rm_pos_data.laneId} lane_offset={self.rm_pos_data.laneOffset:2f} s={self.rm_pos_data.s:2f}  ,x={self.rm_pos_data.x:2f}, y={self.rm_pos_data.y:2f}, z={self.rm_pos_data.z:2f}  h={self.rm_pos_data.h:2f}, p={self.rm_pos_data.p:2f}, r={self.rm_pos_data.r:2f}')
        return [
            self.rm_pos_data.x,
            self.rm_pos_data.y,
            self.rm_pos_data.z,
            self.rm_pos_data.h,
            self.rm_pos_data.p,
            self.rm_pos_data.r,
        ]


class Boundary:
    def __init__(self) -> None:
        self.laneid = None
        self.lane_position = None
        self.coef = None
        self.lanewidth = None
        self.lane_line_pts = []


class LaneBoundaryLine:
    def __init__(self, length) -> None:
        self.length = length
        self.mark_pts = []
        self.laneboundaries = {}

    def move_shadows(self, vehicle_pose: PointChecker, step):
        """
        向前移动step米, 并采样车道线.
        返回：{key:LaneBoundary()}
        """
        boundaries = {key: None for key in SHADOW_NAME}
        mover = Mover(vehicle_pose)
        rest_len = deepcopy(self.length)
        _new_point_checker = PointChecker()
        while rest_len > 0:
            step = step if step < rest_len else rest_len
            # 向前移动一步
            _new_pos = mover.move_forward(step)
            _new_point_checker.update(pos=_new_pos)
            boundaries = _new_point_checker.check_parallel_shadows(
                boundaries, vehicle_pose.pos, vehicle_pose.rotation[0]
            )
            # boundaries['host_left'].append(shadow_pos["host_left"])
            # boundaries['host_right'].append(shadow_pos["host_right"])

            # print("--------------------------")
            rest_len -= step
            # print(boundaries)
        return boundaries


class FusionLaneBuilder:
    def __init__(self, xodr=DEFAULT_XODR) -> None:
        if rm.RM_Init(xodr.encode()) == -1:  # encode() converts string to pure byte array
            print("Failed to load OpenDRIVE file ")
            sys.exit(-1)

    def calculate_fusion_lane(self, ego_transform: carla.Transform):
        """

        calculate the fusionlane info.

        parameters:
            ego_transform:carla.Transform

        return:
            FusionLane, list of  LaneBoundary

        """

        lane_boundary = LaneBoundaryLine(FusionLaneFrontLen)

        ego_transform = convert_transform_from_carla_to_opendrive(ego_transform)

        # 计算ego当前点的信息
        pts_checker = PointChecker()
        pts_checker.update(transform=ego_transform)

        # 计算车道线采样点坐标
        boundaries = lane_boundary.move_shadows(pts_checker, 10)

        # 拟合车道线
        for key, boundary in boundaries.items():
            coefficients = polyfit(boundary.lane_line_pts)
            boundary.coef = coefficients
            # print(f"{key}: {coefficients}")

        return boundaries


def draw_fusion_lane(world, ego):
    builder = FusionLaneBuilder()
    while True:
        try:
            ego_transform = ego.get_transform()

            boundaries = builder.calculate_fusion_lane(ego_transform)

            # 在UE中绘制车道线
            for _, boundary in boundaries.items():
                data = boundary.lane_line_pts
                draw_line(world, data)

            # time.sleep(0.01)

        except Exception as e:
            print("error in fusion lane drawing.", e)
