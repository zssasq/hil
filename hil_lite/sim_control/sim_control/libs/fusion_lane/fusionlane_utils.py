import math
import numpy as np
import carla
import time


def timeit(func):
    """
    装饰器，用于计算函数的执行时间
    """

    def wrapper(*args, **kwargs):
        start_time = time.time()  # 记录函数开始执行的时间
        result = func(*args, **kwargs)  # 调用原函数
        end_time = time.time()  # 记录函数执行结束的时间
        print(f"Function {func.__name__} took {end_time - start_time:.6f} seconds to execute.")
        return result

    return wrapper


def deg_to_rad(deg):
    return math.radians(deg)


def coordinate_transform_world_to_ego(ego_pos, thetha, obj_point):
    """
    将世界坐标系中的目标坐标，计算其在车辆坐标系下的坐标
    z 默认为0
    """
    x_v = (obj_point[0] - ego_pos[0]) * math.cos(thetha) + (obj_point[1] - ego_pos[1]) * math.sin(
        thetha
    )
    y_v = -(obj_point[0] - ego_pos[0]) * math.sin(thetha) + (obj_point[1] - ego_pos[1]) * math.cos(
        thetha
    )

    return (x_v, y_v, 0)


def convert_transform_from_carla_to_opendrive(transform):
    transform.location.y = -1 * transform.location.y
    transform.rotation.yaw = deg_to_rad(-transform.rotation.yaw)
    transform.rotation.pitch = deg_to_rad(transform.rotation.pitch)
    transform.rotation.roll = deg_to_rad(transform.rotation.roll)
    return transform


def polyfit(data):
    """
    data = {
        'host_left': [(-0.004077982556936751, -1.6877127679899617), (10.334526399048725, -1.3150003777141372),
                    (20.412993560034675, 0.3928698640719489), (30.165864318374265, 3.454498291405175)],
        'host_right': [(-0.004078490617045218, 1.8122858465759282), (9.986142291189774, 2.167618665226342),
                    (19.594563616870595, 3.7958362766940534), (28.89259292384493, 6.714685074193063)]
            }
    # 这些系数可以按照 ax^3 + bx^2 + cx + d 的形式来解读
    # 其中 coefficients[0] 是 a，coefficients[1] 是 b，coefficients[2] 是 c，coefficients[3] 是 d

    """
    coefficients = np.polyfit([x[0] for x in data], [x[1] for x in data], 3)
    return coefficients


def convert_transform_from_opendrive_to_carla(location):
    location.y = -1 * location.y
    return location


def draw_line(world, data):
    for i in range(len(data)):
        location = carla.Location(x=data[i][0], y=data[i][1], z=data[i][2])
        world.debug.draw_string(
            convert_transform_from_opendrive_to_carla(location),
            "O",
            draw_shadow=False,
            color=carla.Color(r=255, g=0, b=0),
            life_time=0.1,
            persistent_lines=True,
        )
