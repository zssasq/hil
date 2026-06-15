from typing import Any
import capnp
import time
from sim_control.ad_msg_idl.ad_gac import fusionlane_capnp
from sim_control.components.base_component import TimerComponent

from carla import Transform
from sim_control.libs.fusion_lane.fusionlane import FusionLaneBuilder
from sim_control.senders.sender_factory import SenderFactory


class FusionLaneComponent(TimerComponent):
    def on_init(self) -> bool:
        self.sender = SenderFactory.create_sender(self.config.get("sender"))
        self.sender.open()
        self.builder = FusionLaneBuilder()

        return True

    def on_tick(self, ts: float) -> None:
        """
        根据 ego 的位置生成车道线
        """
        ego_transform = self._deps.get_transform()

        boundaries = self.builder.calculate_fusion_lane(ego_transform)
        lane_position = list(boundaries.keys())
        num = len(lane_position)

        fusion_lane = fusionlane_capnp.FusionLane.new_message()

        fusion_lane.coordinate.index = 0  # WGS84
        fusion_lane.sensorid.index = 0  # 待查

        lane_boundary_vector = fusion_lane.init("laneboundaryvector", num)

        for i in range(num):
            lane_boundary: fusionlane_capnp.LaneBoundaryBuilder = lane_boundary_vector[i]

            histinfos = lane_boundary.init("histinfo", 1)
            histinfo: fusionlane_capnp.HistInfoBuilder = histinfos[0]
            histinfo.sensorid.index = 0  # 待查
            # histinfo.obstacleid = -1  # 待查

            time_ns = time.time_ns()
            time_ns -= 6000000
            histinfo.rawsensorcapturetimestamp.isvalid = True
            histinfo.rawsensorcapturetimestamp.sec = int(time_ns / 1e9)
            histinfo.rawsensorcapturetimestamp.nsec = time_ns % 1e9

            time_ns += 2000000  # 添加1毫秒
            histinfo.sensorperceptioncapturetimestamp.isvalid = True
            histinfo.sensorperceptioncapturetimestamp.sec = int(time_ns / 1e9)
            histinfo.sensorperceptioncapturetimestamp.nsec = time_ns % 1e9

            time_ns += 2000000  # 添加4毫秒
            histinfo.sensorperceptionoutputtimestamp.isvalid = True
            histinfo.sensorperceptionoutputtimestamp.sec = int(time_ns / 1e9)
            histinfo.sensorperceptionoutputtimestamp.nsec = time_ns % 1e9

            time_ns += 1000000  # 添加1毫秒
            histinfo.fusioncapturetimestamp.isvalid = True
            histinfo.fusioncapturetimestamp.sec = int(time_ns / 1e9)
            histinfo.fusioncapturetimestamp.nsec = time_ns % 1e9

            time_ns += 1000000  # 添加1毫秒
            histinfo.fusionoutputtimestamp.isvalid = True
            histinfo.fusionoutputtimestamp.sec = int(time_ns / 1e9)
            histinfo.fusionoutputtimestamp.nsec = time_ns % 1e9

            lane_boundary.laneid = abs(boundaries[lane_position[i]].laneid)
            lane_boundary.lanepositionindex = boundaries[lane_position[i]].lane_position
            lane_boundary.confidence = 1
            lane_boundary.availability = 1
            lane_boundary.c0 = float(boundaries[lane_position[i]].coef[0])
            lane_boundary.c1 = float(boundaries[lane_position[i]].coef[1])
            lane_boundary.c2 = float(boundaries[lane_position[i]].coef[2])
            lane_boundary.c3 = float(boundaries[lane_position[i]].coef[3])
            lane_boundary.rangestart = 0
            lane_boundary.rangeend = 120

            # cutpoint
            cutpoint = boundaries[lane_position[i]].lane_line_pts[0]

            lane_type_vector = lane_boundary.init("lanetypevector", 1)
            lane_type: fusionlane_capnp.LaneTypeBuilder = lane_type_vector[0]
            lane_type.cutpoint.x = cutpoint[0]
            lane_type.cutpoint.y = cutpoint[1]
            lane_type.cutpoint.z = cutpoint[2]
            lane_type.type = 2  # solid line

            lane_color_vector = lane_boundary.init("lanecolorvector", 1)
            lane_color: fusionlane_capnp.LaneColorBuilder = lane_color_vector[0]
            lane_color.cutpoint.x = cutpoint[0]
            lane_color.cutpoint.y = cutpoint[1]
            lane_color.cutpoint.z = cutpoint[2]
            lane_color.color = 1  # white

            lane_width_vector = lane_boundary.init("lanewidthvector", 1)
            lane_width: fusionlane_capnp.LaneWidthBuilder = lane_width_vector[0]
            lane_width.cutpoint.x = cutpoint[0]
            lane_width.cutpoint.y = cutpoint[1]
            lane_width.cutpoint.z = cutpoint[2]
            # lane_width.width = int(boundaries[lane_position[i]].lanewidth *100)
            # lane_width.widthleft = 0   # 待定
            # lane_width.widthright = 0  # 待定

        fusion_lane.timestamp.isvalid = True
        fusion_lane.timestamp.sec = int(time.time())
        fusion_lane.timestamp.nsec = time.time_ns() % 1e9
        res = self.sender.send(fusion_lane.to_bytes())
        print(f"fusion lane send res: {res}")

    def on_stop(self) -> bool:
        return True
