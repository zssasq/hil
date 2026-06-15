from typing import Tuple, List, TypeVar
import numpy as np
import carla

CarlaObject = TypeVar("CarlaObject", carla.Vehicle, carla.Walker)


def is_in_roi(roi, loc):
    loc_c = roi.location
    yaw_rad = np.radians(roi.rotation.yaw)

    return is_point_in_rotated_rectangle(
        loc.x, loc.y, loc_c.x, loc_c.y, 100.0, 100.0, 50.0, yaw_rad
    )


def rotate_point(x, y, cx, cy, theta_rad):
    """
    旋转点 (x, y) 围绕中心点 (cx, cy) 旋转角度 theta（弧度）
    """
    # 平移点到原点
    x_shifted = x - cx
    y_shifted = y - cy

    # 旋转公式
    x_rotated = x_shifted * np.cos(theta_rad) - y_shifted * np.sin(theta_rad)
    y_rotated = x_shifted * np.sin(theta_rad) + y_shifted * np.cos(theta_rad)

    # 平移回中心点
    return float(x_rotated), float(y_rotated)


def is_point_in_rotated_rectangle(px, py, cx, cy, width, front, rear, theta):
    """
    判断点 (px, py) 是否在旋转矩形内
    :param px: 点的 x 坐标
    :param py: 点的 y 坐标
    :param cx: 矩形前端点的 x 坐标
    :param cy: 矩形前端点的 y 坐标
    :param width: 矩形的宽度
    :param front: 矩形前端到 cx, cy 的距离
    :param rear: 矩形后端到 cx, cy 的距离
    :param theta: 旋转角度（弧度）
    :return: 如果点在旋转矩形内，返回 True，否则返回 False
    """
    # 将点 (px, py) 绕中心点 (cx, cy) 逆时针旋转 -theta
    # 先转换到 vsc， 然后在 vsc 下判断是否在 矩形框内
    px_rotated, py_rotated = rotate_point(px, py, cx, cy, -theta)

    # 未旋转时，矩形的范围
    min_y = -width / 2
    max_y = width / 2
    min_x = -rear
    max_x = front

    # 判断旋转后的点是否在未旋转的矩形范围内
    return (min_x <= px_rotated <= max_x) and (min_y <= py_rotated <= max_y)


def euler_to_rotation_matrix(roll, pitch, yaw):
    """
    将欧拉角转换为旋转矩阵
    :param roll: 绕x轴旋转角度
    :param pitch: 绕y轴旋转角度
    :param yaw: 绕z轴旋转角度
    :return: 旋转矩阵
    """
    # 绕x轴旋转矩阵 (roll)
    R_x = np.array([[1, 0, 0], [0, np.cos(roll), -np.sin(roll)], [0, np.sin(roll), np.cos(roll)]])

    # 绕y轴旋转矩阵 (pitch)
    R_y = np.array(
        [
            [np.cos(pitch), 0, np.sin(pitch)],
            [0, 1, 0],
            [-np.sin(pitch), 0, np.cos(pitch)],
        ]
    )

    # 绕z轴旋转矩阵 (yaw)
    R_z = np.array([[np.cos(yaw), -np.sin(yaw), 0], [np.sin(yaw), np.cos(yaw), 0], [0, 0, 1]])

    # 组合旋转矩阵
    R = np.dot(R_z, np.dot(R_y, R_x))
    return R


def rotation_matrix_to_euler_angles(R):
    """
    将旋转矩阵转换为欧拉角 (roll, pitch, yaw)
    :param R: 3x3 旋转矩阵
    :return: (roll, pitch, yaw) 以弧度为单位
    """
    sy = np.sqrt(R[0, 0] ** 2 + R[1, 0] ** 2)

    singular = sy < 1e-6  # 判断是否接近奇异情况

    if not singular:
        roll = np.arctan2(R[2, 1], R[2, 2])
        pitch = np.arcsin(-R[2, 0])
        yaw = np.arctan2(R[1, 0], R[0, 0])
    else:
        roll = np.arctan2(-R[1, 2], R[1, 1])
        pitch = np.arcsin(-R[2, 0])
        yaw = 0

    return roll, pitch, yaw


def relative_position_and_orientation_euler(pointA, pointB, euler_A, euler_B):
    """
    计算点B相对于点A的相对位置和方向（欧拉角表示）
    :param pointA: 点A的坐标 (x1, y1, z1)
    :param pointB: 点B的坐标 (x2, y2, z2)
    :param euler_A: 点A的欧拉角 (roll, pitch, yaw)
    :param euler_B: 点B的欧拉角 (roll, pitch, yaw)
    :return: 点B相对于点A的相对位置和方向
    """
    # 将欧拉角转换为旋转矩阵
    R_A = euler_to_rotation_matrix(*euler_A)  # A的旋转矩阵
    R_B = euler_to_rotation_matrix(*euler_B)  # B的旋转矩阵

    # 计算B相对于A的位置向量
    relative_position = np.array(pointB) - np.array(pointA)

    # 将B的全局位置转换为A的局部坐标系
    relative_position_in_A = np.dot(R_A.T, relative_position)

    # 计算相对旋转矩阵
    relative_orientation = rotation_matrix_to_euler_angles(np.dot(R_A.T, R_B))

    return relative_position_in_A, relative_orientation


def transform_ccs_to_vcs(carla_loc, ego_loc) -> Tuple[Tuple, Tuple]:
    """
    将点从 carla 坐标系 转为 ego 坐标系

    return (x, y, z) , (roll, pitch, yaw) rad
    """

    round3 = lambda v: round(v, 3)
    round2 = lambda v: round(v, 2)

    A = tuple(map(round3, (ego_loc.location.x, -ego_loc.location.y, ego_loc.location.z)))
    B = tuple(map(round3, (carla_loc.location.x, -carla_loc.location.y, carla_loc.location.z)))

    # 点A的欧拉角 (roll, pitch, yaw)
    euler_A = (
        round2(np.radians(ego_loc.rotation.roll)),
        round2(np.radians(ego_loc.rotation.pitch)),
        round2(np.radians(-ego_loc.rotation.yaw)),
    )

    # 点B的欧拉角 (roll, pitch, yaw)
    euler_B = (
        round2(np.radians(carla_loc.rotation.roll)),
        round2(np.radians(carla_loc.rotation.pitch)),
        round2(np.radians(-carla_loc.rotation.yaw)),
    )

    rp, ro = relative_position_and_orientation_euler(A, B, euler_A, euler_B)

    return tuple(map(float, rp)), tuple(map(float, ro))


def velocity_ccs_to_vcs(ego_euler, velocity_ccs):
    R_A = euler_to_rotation_matrix(
        roll=np.radians(ego_euler.roll),
        pitch=np.radians(ego_euler.pitch),
        yaw=np.radians(-ego_euler.yaw),
    )
    velocity_vcs = np.dot(R_A.T, np.array([velocity_ccs.x, -velocity_ccs.y, velocity_ccs.z]))

    return tuple(map(float, velocity_vcs))


def accl_ccs_to_vcs(ego_euler, accl_ccs):
    R_A = euler_to_rotation_matrix(
        roll=np.radians(ego_euler.roll),
        pitch=np.radians(ego_euler.pitch),
        yaw=np.radians(-ego_euler.yaw),
    )
    accl_vcs = np.dot(R_A.T, np.array([accl_ccs.x, -accl_ccs.y, accl_ccs.z]))

    return tuple(map(float, accl_vcs))


def vector_direction(v, default=0):
    """
    计算向量的方向（弧度表示）
    :param v: 向量 [vx, vy, vz]
    :return: 向量的方向（弧度表示的 yaw 和 pitch 角）
    """
    # 计算单位向量
    mag = np.linalg.norm(v)
    if mag == 0:
        return default
    u = v / mag

    # yaw 角（绕 z 轴的角度）
    yaw = np.arctan2(u[1], u[0])
    return float(yaw)


def is_point_inside_bounding_box(target, point):
    """
    给定点point,判断该点是否存在于目标的boundingbox中。
    retur : bool
    """
    # 获取车辆的 BoundingBox 信息
    bounding_box = target.bounding_box
    extent = bounding_box.extent

    # boundingbox center as locol coord system center
    location = carla.Location(
        bounding_box.location.x, bounding_box.location.y, bounding_box.location.z
    )
    target.get_transform().transform(location)

    # 获取车辆的朝向
    rotation = target.get_transform().rotation
    forward_vector = rotation.get_forward_vector()
    right_vector = rotation.get_right_vector()
    up_vector = rotation.get_up_vector()

    # 计算车辆到点的向量
    point_vector = point - location

    # 将点从世界坐标系转换到车辆坐标系
    x = point_vector.dot(forward_vector)
    y = point_vector.dot(right_vector)
    z = point_vector.dot(up_vector)

    # 检查点是否在 BoundingBox 内部
    return (
        (-extent.x <= x <= extent.x)
        and (-extent.y <= y <= extent.y)
        and (-extent.z <= z <= extent.z)
    )


def calculate_bbox_corners(actor, coef=1.0):
    transform = actor.get_transform()
    bounding_box = actor.bounding_box
    extent = bounding_box.extent
    rotation = transform.rotation
    corners = []

    bbox_center = carla.Location(
        bounding_box.location.x, bounding_box.location.y, bounding_box.location.z
    )
    transform.transform(bbox_center)

    coef_z = 0.85
    if actor.type_id.startswith("walker"):
        coef_z = 0.8
        coef = 0.8 * coef

    forward_vec = extent.x * rotation.get_forward_vector() * coef
    right_vec = extent.y * rotation.get_right_vector() * coef
    up_vec = extent.z * rotation.get_up_vector() * coef_z
    # 计算车辆的八个角点（世界坐标系）
    for i in [-1, 1]:
        for j in [-1, 1]:
            for k in [-1, 1]:
                corner = bbox_center + i * forward_vec + j * right_vec + k * up_vec
                corners.append(corner)

    return corners


def calculate_edge_midpoints(corners):
    """
    计算 BoundingBox 每条边的中点坐标。

    :param corners: BoundingBox 的 8 个角点（列表）
    :return: 边的中点坐标（列表）
    """
    # 定义边的连接点对
    edges = [
        (0, 1),
        (1, 3),
        (3, 2),
        (2, 0),  # 底面四条边
        (4, 5),
        (5, 7),
        (7, 6),
        (6, 4),  # 顶面四条边
        (0, 4),
        (1, 5),
        (2, 6),
        (3, 7),  # 垂直四条边
    ]

    midpoints = []
    for edge in edges:
        start, end = edge
        midpoint = (corners[start] + corners[end]) / 2
        midpoints.append(midpoint)

    return midpoints


def draw_bounding_box_lines(debugger, actor):
    """
    绘制车辆的boundingbox。
    """
    corners = calculate_bbox_corners(actor, coef=0.75)
    # 定义边界框的边
    edges = [
        (0, 1),
        (1, 3),
        (3, 2),
        (2, 0),  # 底面
        (4, 5),
        (5, 7),
        (7, 6),
        (6, 4),  # 顶面
        (0, 4),
        (1, 5),
        (2, 6),
        (3, 7),  # 连接底面和顶面的边
    ]
    # 绘制边界框的边
    for edge in edges:
        start = corners[edge[0]]
        end = corners[edge[1]]
        debugger.draw_line(
            start,
            end,
            thickness=0.03,
            color=carla.Color(r=255, g=0, b=0),
            life_time=0.1,
        )


def object_check_model(actor):
    """
    构建目标的检测模型,检测点共计20个,分为为boundingbox的顶点(8个)，以及各边缘的中点(12个)。

    在carla中,ray作用在object的表面,而非boundingbox上面。boundingbox的范围比实际的object尺寸要大一圈。

    因此,在构建检测模型时,故意将boundingbox的尺寸进行缩小,缩小的系数时coef。

    返回: 目标模型的检测点。
    """
    corners = calculate_bbox_corners(actor, coef=0.75)
    midpoints = calculate_edge_midpoints(corners)
    recongnition_points = corners + midpoints
    return recongnition_points


def is_occluded(world, ego, ray_start, target, debug: bool = False) -> bool:
    """
    检查目标车辆是否被遮挡， TODO:计算遮挡系数
    """
    hit_directly = False

    recongnition_points = object_check_model(target)

    # 目标物体的检测点有很多，逐个遍历，根据以下条件来结束检测，二选一：
    #   1. 有一个检测点判断，目标物体被光线击中了
    #   2. 所有的检测点都检测了一次
    for n in range(len(recongnition_points)):
        recognition = recongnition_points[n]
        recognition_location = carla.Location(x=recognition.x, y=recognition.y, z=recognition.z)

        if debug:
            # 画出当前的检测点(检测模型)
            world.debug.draw_string(
                recognition,
                str(n),
                color=carla.Color(r=0, g=0, b=255),
                life_time=0.025,
                persistent_lines=True,
            )

        # 从camera位置发出光线，指向目标物体的检测点，获取返回值。
        hit_results = world.cast_ray(ray_start, recognition_location)

        for i in range(len(hit_results)):
            hit_point = hit_results[i].location
            # 判断返回点的label是不是None
            if hit_results[i].label != carla.libcarla.CityObjectLabel.NONE:
                # ego is not occluded
                if is_point_inside_bounding_box(ego, hit_point):
                    continue

                # 判断光线是否直接击中目标，退出当前循环，不再继续确认碰撞点。
                hit_directly = is_point_inside_bounding_box(target, hit_point)
                break

        # 如果确认有效击中目标，则退出当前循环。
        if hit_directly == True:
            if debug:
                # debug，在画面中标出检测模型中的检测点
                world.debug.draw_string(
                    hit_point,
                    str(n),
                    color=carla.Color(r=0, g=255, b=0),
                    life_time=0.025,
                    persistent_lines=False,
                )

                # debug，在画面中绘制出检测光线（从相机到检测点）。
                world.debug.draw_line(
                    ray_start,
                    recognition_location,
                    thickness=0.03,
                    color=carla.Color(r=0, g=255, b=0),  # 绿色连线表示可见
                    life_time=0.2,  # 线条存在时间
                )
            break

    return not hit_directly


def get_visible_objects(
    world: carla.World, ego: carla.Vehicle, objects: List[CarlaObject], debug: bool = False
) -> List[CarlaObject]:
    """
    获取主车一定范围内所有可见的车辆并绘制连线
    """
    visible_objects = []

    offset_location = carla.Location(x=1.2, z=1.5)
    ray_start = ego.get_transform().transform(offset_location)

    # sensor location visualize
    if debug:
        ray_end = carla.Location(ray_start.x, ray_start.y, ray_start.z + 3)
        world.debug.draw_arrow(ray_start, ray_end, life_time=0.05)

    for obj in objects:
        check_occluded = is_occluded(world, ego, ray_start, obj, debug)
        # 如果没有遮挡，则加入可见列表
        if not check_occluded:
            visible_objects.append(obj)
            if debug:
                draw_bounding_box_lines(world.debug, obj)

    return visible_objects
