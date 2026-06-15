import numpy as np
from sympy import symbols, series
import yaml
import json
import os
import math
from dataclasses import dataclass, asdict
from typing import List, Any, Dict
import argparse


@dataclass
class PinholeDistortionParameters:
    principal_point: List[float]
    focal_length: List[float]
    distortion_coefficients: List[float]
    rational_model_coefficients: List[float]


@dataclass
class OcamFishEyeDistortionParameters:
    principal_point: List[float]
    polynomial_coefficients: List[float]
    inv_polynomial_coefficients: List[float]


@dataclass
class OpenCVFishEyeDistortionParameters:
    principal_point: List[float]
    focal_length: List[float]
    distortion_coefficients: List[float]
    k0: float = 1.0


class OcamModel:
    def world2cam(self, world_points, center, inv_polynomial_coefficients, affine=None):
        # point 为列向量
        theta = np.arccos(world_points[2, :] / np.linalg.norm(world_points, axis=0))
        rho = np.polyval(inv_polynomial_coefficients[::-1], theta)

        perspective_radius = np.linalg.norm(world_points[:2, :], axis=0)
        ind = np.where(perspective_radius == 0)[0]
        perspective_radius[ind] = np.finfo(float).eps

        image_points = world_points[:2, :] / perspective_radius * rho

        if affine is not None:
            image_points = affine * image_points

        image_points += np.array(center).reshape((-1, 1))
        return image_points

    def cam2world(self, uv_points, center, polynomial_coefficients, affine=None):
        """
        从图像坐标 (u, v) 转换到相机坐标系的归一化方向向量 (X_d, Y_d, Z_d)

        :param u: 图像坐标 u
        :param v: 图像坐标 v
        :param u0: 主点 u 坐标
        :param v0: 主点 v 坐标
        :param inv_polynomial_coefficients: 逆多项式系数列表
        :return: (X_d, Y_d, Z_d) 归一化方向向量
        """

        if affine is not None:
            affine_inv = np.linalg.inv(affine)
            uv_points = np.dot(affine_inv, uv_points)

        # Step 1: 计算径向距离 rho
        center = np.array(center).reshape((2, 1))
        rho = np.linalg.norm(uv_points - center, axis=0)

        # Step 2: 通过逆多项式计算入射角 theta
        theta = np.polyval(polynomial_coefficients[::-1], rho)

        # Step 3: 计算归一化方向向量
        ind = np.where(rho == 0)[0]
        rho[ind] = np.finfo(float).eps

        world_points = (uv_points - center) / rho
        Z_d = np.cos(theta)

        # 返回归一化方向向量
        return np.vstack([world_points, Z_d])

    def convert_polynomial(self, sensor_size, center, polynomial_coefficients, affine):
        cx, cy = np.meshgrid(np.arange(sensor_size[0]), np.arange(sensor_size[1]))

        uv_points = np.vstack((cx.flatten(), cy.flatten()))
        center = np.array(center).reshape((-1, 1))
        # 含仿射变换
        affine_inv = np.linalg.inv(affine)
        nv_points_1 = np.dot(affine_inv, uv_points)
        rho_1 = np.linalg.norm(nv_points_1 - center, axis=0)
        theta_1 = np.polyval(polynomial_coefficients[::-1], rho_1)

        # print(rho_1)
        # print(theta_1)

        # 不含仿射变换
        nv_points_2 = uv_points
        rho_2 = np.linalg.norm(nv_points_2 - center, axis=0)
        # theta_2 = np.polyval(polynomial_coefficients_new, rho_2)
        # theta_1 == theta_2
        deg = len(polynomial_coefficients) - 1
        polynomial_coefficients_new = np.polyfit(rho_2, theta_1, deg)

        return list(polynomial_coefficients_new[::-1])

    def test(self, sensor_size, center, polynomial_coefficients, affine):
        cx, cy = np.meshgrid(np.arange(sensor_size[0]), np.arange(sensor_size[1]))

        uv_points = np.vstack((cx.flatten(), cy.flatten()))
        center = np.array(center).reshape((-1, 1))
        # 含仿射变换
        affine_inv = np.linalg.inv(affine)
        nv_points_1 = np.dot(affine_inv, uv_points)
        rho_1 = np.linalg.norm(nv_points_1 - center, axis=0)
        theta_1 = np.polyval(polynomial_coefficients[::-1], rho_1)

        # rho -> theta

        # theta => rho

        # 不含仿射变换
        nv_points_2 = uv_points
        rho_2 = np.linalg.norm(nv_points_2 - center, axis=0)
        # theta_2 = np.polyval(polynomial_coefficients_new, rho_2)
        # theta_1 == theta_2
        deg = len(polynomial_coefficients) - 1
        polynomial_coefficients_new = np.polyfit(rho_2, theta_1, deg)

        polynomial = np.polyfit(theta_1, rho_2, deg=12)
        polynomial = list(polynomial[::-1]) + [0] * 7

        print(polynomial)

        return polynomial

    def convert_inv_polynomial(
        self, sensor_size, center, inv_polynomial_coefficients, affine=None
    ):
        # 相同的3d世界，不同的投影方式，生成的图需要相等
        world_points = self.generate_world_points(sensor_size)

        theta = np.arccos(world_points[2, :])

        norm_t = np.linalg.norm(world_points[:2, :], axis=0)
        ind = np.where(norm_t == 0.0)[0]
        norm_t[ind] = np.finfo(float).eps
        theta_ocam = np.arctan(-world_points[2, :] / norm_t)

        print("theta", theta)
        print("theta_ocam", theta_ocam)

        theta = theta_ocam

        rho = np.polyval(inv_polynomial_coefficients[::-1], theta)
        print("rho", rho)

        perspective_radius = np.linalg.norm(world_points[:2, :], axis=0)
        ind = np.where(perspective_radius == 0)[0]
        perspective_radius[ind] = np.finfo(float).eps

        perspective_radius = world_points[:2, :] / perspective_radius
        print("perspective_radius", perspective_radius)

        image_points = perspective_radius * rho
        image_points = np.dot(affine, image_points)
        image_points += np.array(center).reshape((-1, 1))

        print("image center", center)

        # rho_2 = np.polyval(inv_polynomial_coefficients_new, theta)
        # image_points_2 = world_points[:2, :] / perspective_radius * rho_2
        # image_points == image_points_2

        # affine * (world_points[:2, :] / perspective_radius * rho) + center == (world_points[:2, :] / perspective_radius * rho_2) + center
        # x: affine[0, 0] * (world[0, :] / radius * rho) + affine[0, 1] * (world[1, :] / radius * rho) + cx = (world[0,:] / radius * rho_2) + cx
        # y: affine[1, 0] * (world[0, :] / radius * rho) + affine[1, 1] * (world[1, :] / radius * rho) + cy = (world[1,:] / radius * rho_2) + cy
        #  rho_2 = (affine[0, 0] * (world[0, :]  * rho) + affine[0, 1] * (world[1, :]  * rho))  / world[0, :]
        #  rho_2 = (affine[1, 0] * (world[0, :]  * rho) + affine[1, 1] * (world[1, :]  * rho))  / world[0, :]

        # matrix: affine * (world_points[:2, :] * rho)  == world_points[:2, :] * rho_2 , ??

        x = world_points[0, :]
        y = world_points[1, :]

        x[x == 0] = np.finfo(float).eps
        y[y == 0] = np.finfo(float).eps

        rho_2_1 = (affine[0, 0] * (x * rho) + affine[0, 1] * (y * rho)) / x
        rho_2_2 = (affine[1, 0] * (x * rho) + affine[1, 1] * (y * rho)) / y

        print("rho_2_1", rho_2_1)
        print("rho_2_2", rho_2_2, rho_2_2.shape)

        deg = 12
        inv_polynomial_coefficients_new = np.polyfit(theta, rho_2_1, deg=deg)

        res = list(inv_polynomial_coefficients_new[::-1])
        print("inv_polynomial_new", json.dumps(res))
        print("image point", image_points)

        return inv_polynomial_coefficients_new

    def generate_world_points(self, sensor_size):
        fov = 160
        u_points_undistort, v_points_undistort = np.meshgrid(
            np.arange(sensor_size[0]), np.arange(sensor_size[1])
        )
        nb_points = v_points_undistort.flatten().shape[0]

        uv_points_undistort = np.vstack(
            (u_points_undistort.flatten(), v_points_undistort.flatten())
        )
        f = np.max(sensor_size) / (2 * np.tan(np.deg2rad(fov / 2)))
        undis_center_x = sensor_size[1] / 2
        undis_center_y = sensor_size[0] / 2

        X = uv_points_undistort[1, :] - undis_center_x
        Y = uv_points_undistort[0, :] - undis_center_y
        Z = [f] * nb_points
        world_points = np.vstack((X, Y, Z))
        world_points = world_points / np.linalg.norm(world_points, axis=0)
        return world_points


def quaternion_to_euler(w, x, y, z):
    """
    将四元数转换为欧拉角 (roll, pitch, yaw)
    :param w: 四元数实部
    :param x: 四元数虚部 x
    :param y: 四元数虚部 y
    :param z: 四元数虚部 z
    :return: (roll, pitch, yaw)
    """
    # Roll (x-axis rotation)
    sinr_cosp = 2 * (w * x + y * z)
    cosr_cosp = 1 - 2 * (x * x + y * y)
    roll = math.atan2(sinr_cosp, cosr_cosp)

    # Pitch (y-axis rotation)
    sinp = 2 * (w * y - z * x)
    if abs(sinp) >= 1:
        pitch = math.copysign(math.pi / 2, sinp)  # 防止超出范围
    else:
        pitch = math.asin(sinp)

    # Yaw (z-axis rotation)
    siny_cosp = 2 * (w * z + x * y)
    cosy_cosp = 1 - 2 * (y * y + z * z)
    yaw = math.atan2(siny_cosp, cosy_cosp)

    return roll, pitch, yaw


def euler_to_rotation_matrix(roll, pitch, yaw):
    """
    将欧拉角转换为旋转矩阵
    :param roll: 绕x轴旋转角度
    :param pitch: 绕y轴旋转角度
    :param yaw: 绕z轴旋转角度
    :return: 旋转矩阵
    """
    R_x = np.array(
        [[1, 0, 0], [0, np.cos(roll), -np.sin(roll)], [0, np.sin(roll), np.cos(roll)]]
    )

    R_y = np.array(
        [
            [np.cos(pitch), 0, np.sin(pitch)],
            [0, 1, 0],
            [-np.sin(pitch), 0, np.cos(pitch)],
        ]
    )

    R_z = np.array(
        [[np.cos(yaw), -np.sin(yaw), 0], [np.sin(yaw), np.cos(yaw), 0], [0, 0, 1]]
    )

    R = np.dot(R_z, np.dot(R_y, R_x))
    return R


def rotation_matrix_to_euler_xyz(R):
    """
    从旋转矩阵提取欧拉角 (XYZ 顺序)
    :param R: 旋转矩阵
    :return: 欧拉角 (roll, pitch, yaw) in radians
    """
    pitch = np.arcsin(R[0, 2])
    if abs(R[0, 2]) < 1:  # 非奇异情况
        roll = np.arctan2(-R[1, 2], R[2, 2])
        yaw = np.arctan2(-R[0, 1], R[0, 0])
    else:  # 奇异情况
        roll = np.arctan2(R[2, 1], R[1, 1])
        yaw = 0
    return roll, pitch, yaw


def rotation_matrix_to_euler_zyx(R):
    """
    从旋转矩阵提取欧拉角 (ZYX 顺序)
    :param R: 旋转矩阵
    :return: 欧拉角 (roll, pitch, yaw) in radians
    """
    pitch = -np.arcsin(R[2, 0])
    if abs(R[2, 0]) < 1:  # 非奇异情况
        roll = np.arctan2(R[2, 1], R[2, 2])
        yaw = np.arctan2(R[1, 0], R[0, 0])
    else:  # 奇异情况
        roll = 0
        yaw = np.arctan2(-R[0, 1], R[1, 1])
    return roll, pitch, yaw


def load_intrinsics(file: str):
    with open(file, "r") as fp:
        data = yaml.safe_load(fp)

    return data


def load_extrinsics(file: str):
    with open(file, "r") as fp:
        data = yaml.safe_load(fp)

    return data


def load_aisim_sensor_config(file: str):
    with open(file, "r") as fp:
        config = json.load(fp)

    return config["sensors"]


def save_aisim_sensor_config(file: str, config):
    with open(file, "r") as fp:
        data = json.load(fp)

    with open(file, "w") as fp:
        data["sensors"] = config
        json.dump(data, fp=fp, indent=4)


def find_sensor_config(sensors_config: Dict[str, Any], camera_name: str):
    if sensors_config is None:
        return None, None

    camera_name = camera_name.replace("fisheye", "fish")
    name_parts = camera_name.split("_")
    sensor_names = sensors_config.keys()

    for sensor_name in sensor_names:
        if all([v in sensor_name or v == "camera" for v in name_parts]):
            return sensors_config[sensor_name]["camera_config"], sensor_name
    return None, None


def build_roation_matrix():
    R_A = euler_to_rotation_matrix(np.radians(-90), 0, np.radians(-90))
    R_T = R_A.T
    return R_T


def calib_intrinsics(intrinsics, sensor_config=None):
    if intrinsics["distortion_model"] == "pinhole":
        model, parameeters = calib_pinhole_camera(intrinsics, sensor_config)
    elif intrinsics["distortion_model"] == "ocam":
        # model, parameeters = calib_ocam_fisheye(intrinsics, sensor_config)
        model, parameeters = calib_opencv_fisheye_camera(intrinsics, sensor_config)
    else:
        print(f"Not supportted distortion_model: {intrinsics['distortion_model']}")
        return

    resize = ""
    if sensor_config:
        resize = f"image size: {intrinsics['width']}x{intrinsics['height']} --> {sensor_config['width']}x{sensor_config['height']}"
        sensor_config["model"] = model
        sensor_config["distortion_parameters"] = asdict(parameeters)

    print(f"model: {model}, {resize}")
    print(parameeters)


def calib_pinhole_camera(intrinsics, sensor_config=None):
    K, D = intrinsics["K"], intrinsics["D"]
    principal_point = [K[2], K[5]]
    focal_length = [K[0], K[4]]
    distortion_coefficients = D[0:5]
    rational_model_coefficients = D[5:]

    if sensor_config:
        w_r = sensor_config["width"] / intrinsics["width"]
        h_r = sensor_config["height"] / intrinsics["height"]

        principal_point = [principal_point[0] * w_r, principal_point[1] * h_r]
        focal_length = [focal_length[0] * w_r, focal_length[1] * h_r]

    distortion_parameters = PinholeDistortionParameters(
        principal_point,
        focal_length,
        distortion_coefficients,
        rational_model_coefficients,
    )

    return "OpenCVPinhole", distortion_parameters


def calib_opencv_fisheye_camera(intrinsics, sensor_config=None):
    K, D = intrinsics["K"], intrinsics["D"]
    principal_point = [K[2], K[5]]
    focal_length = [K[0], K[4]]
    distortion_coefficients = D

    if sensor_config:
        w_r = sensor_config["width"] / intrinsics["width"]
        h_r = sensor_config["height"] / intrinsics["height"]

        principal_point = [principal_point[0] * w_r, principal_point[1] * h_r]
        focal_length = [focal_length[0] * w_r, focal_length[1] * h_r]

    distortion_parameters = OpenCVFishEyeDistortionParameters(
        principal_point, focal_length, distortion_coefficients
    )

    return "OpenCVFisheye", distortion_parameters


def calib_ocam_fisheye(intrinsics, sensor_config=None):
    principal_point = [intrinsics["cx_ocam"], intrinsics["cy_ocam"]]
    polynomial_coefficients = intrinsics["D_ocam"]
    inv_polynomial_coefficients = intrinsics["D_inv_ocam"]

    affine = np.array(intrinsics["K_ocam"]).reshape((2, 2))

    ocam_model = OcamModel()
    sensor_size = (intrinsics["width"], intrinsics["height"])
    polynomial_new = ocam_model.convert_polynomial(
        sensor_size, principal_point, polynomial_coefficients, affine
    )
    inv_polynomial_new = ocam_model.convert_inv_polynomial(
        sensor_size, principal_point, inv_polynomial_coefficients, affine
    )
    # inv_polynomial_new = ocam_model.test(sensor_size, principal_point, polynomial_coefficients, affine)

    print(inv_polynomial_coefficients)
    print(polynomial_new)
    print("size:", len(inv_polynomial_coefficients), len(inv_polynomial_new))

    # polynomial_coefficients = polynomial_new
    # inv_polynomial_coefficients = inv_polynomial_new

    if sensor_config:
        w_r = sensor_config["width"] / intrinsics["width"]
        h_r = sensor_config["height"] / intrinsics["height"]

        principal_point = [principal_point[0] * w_r, principal_point[1] * h_r]
        # polynomial_coefficients = [v / (w_r ** i) for i, v in enumerate(polynomial_coefficients)]
        # inv_polynomial_coefficients = [v * w_r for v in inv_polynomial_coefficients]

    distortion_parameters = OcamFishEyeDistortionParameters(
        principal_point, polynomial_coefficients, inv_polynomial_coefficients
    )
    return "OcamFisheye", distortion_parameters


def calib_extrinsics(extrinsics, R_T, sensor_config=None):
    quat = extrinsics["transform"]["rotation"]
    roll, pitch, yaw = quaternion_to_euler(quat["w"], quat["x"], quat["y"], quat["z"])
    # 旋转顺序: x 轴为 pitch, y 轴为 roll， z 为 yaw， XYZ
    # 从相机坐标系转sensor: 也按照xyz, (90, 0, 90)
    roll_v, pitch_v, yaw_v = np.degrees((roll, pitch, yaw))
    loc = extrinsics["transform"]["translation"]
    print(f"translation: {loc['x']}, {loc['y']}, {loc['z']}")
    print(f'vehicle：      "yaw": {yaw_v}, "pitch": {pitch_v}, "roll": {roll_v}')

    R_A = euler_to_rotation_matrix(roll, pitch, yaw)
    R_T2 = np.dot(R_A, R_T)
    roll_s, pitch_s, yaw_s = np.degrees(rotation_matrix_to_euler_xyz(R_T2))
    print(f'fixed axis:    "yaw": {yaw_s}, "pitch": {pitch_s}, "roll": {roll_s}')

    roll_s, pitch_s, yaw_s = np.degrees(rotation_matrix_to_euler_zyx(R_T2))
    print(f'aisim(dynamic) "yaw": {yaw_s}, "pitch": {pitch_s}, "roll": {roll_s}')

    if sensor_config:
        sensor_config["position"] = [loc["x"], loc["y"], loc["z"]]
        sensor_config["rotation"] = {"roll": roll_s, "pitch": pitch_s, "yaw": yaw_s}


def convert_camera_calib_for_aisim(calib_path, sensor_config_file=None):
    R_T = build_roation_matrix()

    aisim_sensor_config = (
        load_aisim_sensor_config(sensor_config_file) if sensor_config_file else None
    )

    for camera_name in os.listdir(calib_path):
        sensor_config, sensor_name = find_sensor_config(
            aisim_sensor_config, camera_name
        )

        if sensor_config is None and aisim_sensor_config is not None:
            continue

        print("*" * 80)
        print(f"{camera_name} >> {sensor_name}")

        camera_path = os.path.join(calib_path, camera_name)

        intrinsics_file = os.path.join(camera_path, f"{camera_name}_intrinsics.yaml")
        intrinsics = load_intrinsics(intrinsics_file)
        calib_intrinsics(intrinsics, sensor_config)

        extrinsics_file = os.path.join(camera_path, f"{camera_name}_extrinsics.yaml")
        extrinsics = load_extrinsics(extrinsics_file)
        calib_extrinsics(extrinsics, R_T, sensor_config)

    if sensor_config_file:
        save_aisim_sensor_config(sensor_config_file, aisim_sensor_config)


def main():
    ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    DEFAULT_CALIB = os.path.join(ROOT, "data/vehicle_calib/e03")

    parser = argparse.ArgumentParser("Convert vehicle calib to aisim sensor config")
    parser.add_argument(
        "--calib_dir", type=str, default=DEFAULT_CALIB, help="vehicle calib dir"
    )
    parser.add_argument(
        "--sensor_config",
        "-s",
        type=str,
        default=None,
        help="aisim sensor config (json file)",
    )
    args = parser.parse_args()

    convert_camera_calib_for_aisim(args.calib_dir, args.sensor_config)


if __name__ == "__main__":
    main()
