import time

import numpy as np
import yaml


class Camera:
    def __init__(
        self,
        taylor_coefficient=None,
        distortion_center=None,
        stretch_matrix: np.array = np.eye(2),
        name: str = "myCamera",
        inverse_poly=None,
        focal=None,
    ):
        self.taylor_coefficient = taylor_coefficient
        self.stretch_matrix = stretch_matrix
        self.name = name
        self.distortion_center = distortion_center
        self.inverse_poly = inverse_poly
        self.focal = -self.taylor_coefficient[0]
        self.error_mean_result = 100
        self.error_max_result = 100
        self.k_kb = np.eye(3)
        self.d = np.array([0.0, 0.0, 0.0, 0.0])

    @classmethod
    def load_parameters_yaml(cls, parameters_path: str):
        with open(parameters_path, "r") as f:
            calib = yaml.safe_load(f)
        cx = calib["cx_ocam"]
        cy = calib["cy_ocam"]
        stretch_matrix = np.array(calib["K_ocam"]).reshape((2, 2))
        focal = calib["facol_ocam"]
        taylor_coefficient = np.array(calib["D_ocam"])
        inverse_poly = np.array(calib["D_inv_ocam"])
        distortion_center = (cx, cy)
        try:
            name = calib["sn"]
        except KeyError:
            name = None
        return cls(
            distortion_center=distortion_center,
            stretch_matrix=stretch_matrix,
            taylor_coefficient=taylor_coefficient,
            inverse_poly=inverse_poly,
            name=name,
            focal=focal,
        )

    def ocam2kb(self):
        self.world_points = self.generate_3D()
        self.theta_ocam_opt, self.theta_kb_opt = self.get_incident_angle(
            self.world_points
        )
        self.image_ocam = self.world2cam(self.world_points, self.theta_ocam_opt)

        print(self.image_ocam)
        return

        start = self.focal - 50
        end = self.focal + 50
        self.golden_section_optimal_focal(start, end)

    def golden_section_optimal_focal(self, a, b, tol=0.001):
        phi = (1 + 5**0.5) / 2
        c = b - (b - a) / phi
        d = a + (b - a) / phi
        while abs(b - a) > tol:
            if self.loss_function(c)[0] < self.loss_function(d)[0]:
                b = d
            else:
                a = c
            c = b - (b - a) / phi
            d = a + (b - a) / phi
        best_focal = (b + a) / 2
        error_mean, k_kb, d = self.loss_function(best_focal)
        self.error_mean_result = error_mean
        self.k_kb = k_kb
        self.d = d
        print(f"error_mean = {error_mean}, focal ={best_focal}")

    def fit_distortion(self, theta, theta_d):
        X = np.zeros((len(theta), 4))
        X[:, 0] = theta**3
        X[:, 1] = theta**5
        X[:, 2] = theta**7
        X[:, 3] = theta**9
        theta_d = theta_d - theta
        coefficients = np.linalg.lstsq(X, theta_d, rcond=None)[0]
        k1, k2, k3, k4 = coefficients
        theta_predicted = X @ coefficients
        error = np.linalg.norm((theta - theta_predicted))
        d = np.array([k1, k2, k3, k4])
        return d, error

    def generate_3D(self):
        sensor_size = [1920, 1536]
        fov = 160
        u_points_undistort, v_points_undistort = np.meshgrid(
            np.arange(sensor_size[0]), np.arange(sensor_size[1])
        )
        nb_points = v_points_undistort.flatten().shape[0]
        uv_points_undistort = np.vstack(
            (u_points_undistort.flatten(), v_points_undistort.flatten())
        ).T
        f = np.max(sensor_size) / (2 * np.tan(np.deg2rad(fov / 2)))
        undis_center_x = sensor_size[1] / 2
        undis_center_y = sensor_size[0] / 2
        X = uv_points_undistort[:, 1] - undis_center_x
        Y = uv_points_undistort[:, 0] - undis_center_y
        Z = [f] * nb_points
        world_points = np.vstack((X, Y, Z)).T
        return world_points

    def get_incident_angle(self, world_points: np.array):
        norm_t = np.linalg.norm(world_points[:, :2], axis=1)
        ind = np.where(norm_t == 0.0)[0]
        norm_t[ind] = np.finfo(float).eps
        theta_ocam = np.arctan(-world_points[:, 2] / norm_t)
        theta_kb = np.arctan(norm_t / world_points[:, 2])
        return theta_ocam, theta_kb

    def world2cam(self, world_points, theta, k=None, d=None):
        k_matrix = np.eye(3)
        if (k is None) and (d is None):
            rho = np.polyval(self.inverse_poly[::-1], theta)
            k_matrix[0, 0] = self.stretch_matrix[0, 0]
            k_matrix[0, 1] = self.stretch_matrix[0, 1]
            k_matrix[0, 2] = self.distortion_center[0]
            k_matrix[1, 0] = self.stretch_matrix[1, 0]
            k_matrix[1, 1] = self.stretch_matrix[1, 1]
            k_matrix[1, 2] = self.distortion_center[1]
        else:
            rho = (
                theta
                + d[0] * theta**3
                + d[1] * theta**5
                + d[2] * theta**7
                + d[3] * theta**9
            )
            k_matrix = k
        perspective_radius = np.sqrt(world_points[:, 0] ** 2 + world_points[:, 1] ** 2)
        ind = np.where(perspective_radius == 0)[0]
        perspective_radius[ind] = np.finfo(float).eps
        image_points_x = (world_points[:, 0] / perspective_radius) * rho
        image_points_y = (world_points[:, 1] / perspective_radius) * rho
        image_points_x = (
            image_points_x * k_matrix[0, 0] + image_points_y * k_matrix[0, 1]
        )
        image_points_y = (
            image_points_x * k_matrix[1, 0] + image_points_y * k_matrix[1, 1]
        )
        image_points_x += k_matrix[0, 2]
        image_points_y += k_matrix[1, 2]
        image_points = np.vstack((image_points_x, image_points_y)).T
        return image_points

    def loss_function(self, focal):
        k_kb = np.eye(3)
        k_kb[0, 0] = k_kb[1, 1] = focal
        k_kb[0, 2] = self.distortion_center[0]
        k_kb[1, 2] = self.distortion_center[1]
        theta = np.arange(-90, 0, 0.001) / 180 * np.pi
        theta_ocam = np.polyval(self.inverse_poly[::-1], theta)
        theta_kb = theta + (np.pi * 0.5)
        theta_d = theta_ocam / focal
        d, _ = self.fit_distortion(theta_kb, theta_d)
        image_points_kb = self.world2cam(
            self.world_points, self.theta_kb_opt, k=k_kb, d=d
        )
        pixels_error = self.image_ocam - image_points_kb
        pixels_error_dis = np.linalg.norm(pixels_error, axis=1)
        error_mean = np.mean(pixels_error_dis)
        return error_mean, k_kb, d

    def save_kb_params(self, params_yaml):
        with open(params_yaml, "r") as f:
            params_info = yaml.safe_load(f)
            params_info["K"] = (self.k_kb).reshape((9,)).tolist()
            params_info["D"] = (self.d).tolist()
        with open(params_yaml, "w") as outfile:
            outfile.write(
                yaml.dump(params_info, default_flow_style=None, width=2147483647)
            )

    def __repr__(self):
        attributes = [
            f"name: '{self.name}'",
            f"taylor_coefficient: {self.taylor_coefficient}",
            f"stretch_matrix: {self.stretch_matrix}",
            f"distortion_center: {self.distortion_center}",
            f"inverse_poly: '{self.inverse_poly}'",
            f"focal: {self.focal}",
        ]
        return "Camera(\n " + ",\n ".join(attributes) + "\n)"


if __name__ == "__main__":
    camera_list = ["front"]
    for camera_name in camera_list:
        params_yaml = f"/home/stit21/ws/hil/hil_pro/aisim_example/clients/data/vehicle_calib/e03/camera_fisheye_front/camera_fisheye_{camera_name}_intrinsics.yaml"
        ocam = Camera.load_parameters_yaml(params_yaml)
        start_time = time.time()
        ocam.ocam2kb()
        end_time = time.time()
        # ocam.save_kb_params(params_yaml)
        print(f"cost = {end_time - start_time}")
