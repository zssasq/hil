from enum import Enum

Coorinate_WGS84 = 0
SensorId_INDEX = 0


class LaneLineColor(Enum):
    UNKNOWN_COLOR = (0,)
    WHITE = (1,)
    YELLOW = (2,)
    ORANGE = (3,)
    BLUE = 3


class LanePositionIndex(Enum):
    HOST_LEFT = (0,)
    HOST_RIGHT = (1,)
    LEFT_NEIGHBOR_LANE_LEFT = (2,)
    LEFT_NEIGHBOR_LANE_RIGHT = (3,)
    RIGHT_NEIGHBOR_LANE_LEFT = (4,)
    RIGHT_NEIGHBOR_LANE_RIGHT = (5,)
    REAR_RIGHT = (6,)
    REAR_LEFT = (7,)
    ROAD_EDGE_LEFT = (8,)
    ROAD_EDGE_RIGHT = (9,)
    INVALID = 255


class LaneLineType(Enum):
    LANE_LINE_UNKNOWN_TYPE = (0,)
    SINGLE_DASHED = (1,)
    SINGLE_SOLID = (2,)
    DOUBLE_DASHED = (3,)
    DOUBLE_SOLID = (4,)
    LEFT_DASHED_RIGHT_SOLID = (5,)
    LEFT_SOLID_RIGHT_DASHED = (6,)
    ROAD_EDGE = (7,)
    FISHBONE_DASHED = (33,)
    FISHBONE_SOLID = 34


def lane_position_index(laneposition: str):
    if laneposition == "HOST_LEFT":
        lanepositionindex = LanePositionIndex.HOST_LEFT
    elif laneposition == "HOST_RIGHT":
        lanepositionindex = LanePositionIndex.HOST_RIGHT
    elif laneposition == "LEFT_NEIGHBOR_LANE_LEFT":
        lanepositionindex = LanePositionIndex.LEFT_NEIGHBOR_LANE_LEFT
    elif laneposition == "LEFT_NEIGHBOR_LANE_RIGHT":
        lanepositionindex = LanePositionIndex.LEFT_NEIGHBOR_LANE_RIGHT
    elif laneposition == "RIGHT_NEIGHBOR_LANE_LEFT":
        lanepositionindex = LanePositionIndex.RIGHT_NEIGHBOR_LANE_LEFT
    elif laneposition == "RIGHT_NEIGHBOR_LANE_RIGHT":
        lanepositionindex = LanePositionIndex.RIGHT_NEIGHBOR_LANE_RIGHT
    elif laneposition == "REAR_RIGHT":
        lanepositionindex = LanePositionIndex.REAR_RIGHT
    elif laneposition == "REAR_LEFT":
        lanepositionindex = LanePositionIndex.REAR_LEFT
    elif laneposition == "ROAD_EDGE_LEFT":
        lanepositionindex = LanePositionIndex.ROAD_EDGE_LEFT
    elif laneposition == "ROAD_EDGE_RIGHT":
        lanepositionindex = LanePositionIndex.ROAD_EDGE_RIGHT
    else:
        lanepositionindex = LanePositionIndex.INVALID
    return lanepositionindex.value[0]
