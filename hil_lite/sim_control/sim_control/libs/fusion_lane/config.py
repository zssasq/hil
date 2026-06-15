import os

####################################################################################################
# FusionLane Size

FusionLaneFrontLen = 120
FusionLaneRearLen = 120
FusionLaneWidthLeft = 25
FusionLaneWidthRight = 25

####################################################################################################


####################################################################################################
# testing map
DEFAULT_XODR = os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "carlaMap", "Town10HD_Opt.xodr"
)

####################################################################################################


####################################################################################################
# fusionlane position index

SHADOW_NAME = ["HOST_LEFT", "HOST_RIGHT"]
BASE_HALF_LANE_OFFSET_LIST = [-1, 1]  # 简单代替左侧车道线，右侧车道线，临道左侧车道线，临道右侧车道线
# SHADOW_NAME = ["host_left", "host_right", "left_neighbor_lane_left", "right_neighbor_lane_right"]
# BASE_HALF_LANE_OFFSET_LIST = [1, -1, 3, -3]  # 简单代替左侧车道线，右侧车道线，临道左侧车道线，临道右侧车道线

####################################################################################################
