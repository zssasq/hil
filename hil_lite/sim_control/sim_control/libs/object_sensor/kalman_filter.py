from typing import Dict, List
import numpy as np

# kalman filter 需要提供 过程方差 和 测量方差
class KalmanFilter:
    def __init__(self, process_variance, measurement_variance):
        self.process_variance = process_variance  # 过程噪声
        self.measurement_variance = measurement_variance  # 测量噪声

        # 初始状态 [位置x, 位置y, 位置z, 速度x, 速度y, 速度z, 加速度x, 加速度y, 加速度z]
        self.x = np.zeros((9, 1))
        self.P = np.eye(9)  # 状态协方差

        # 状态转移矩阵
        dt = 1  # 时间间隔
        self.F = np.array(
            [
                [1, 0, 0, dt, 0, 0, 0.5 * dt**2, 0, 0],
                [0, 1, 0, 0, dt, 0, 0, 0.5 * dt**2, 0],
                [0, 0, 1, 0, 0, dt, 0, 0, 0.5 * dt**2],
                [0, 0, 0, 1, 0, 0, dt, 0, 0],
                [0, 0, 0, 0, 1, 0, 0, dt, 0],
                [0, 0, 0, 0, 0, 1, 0, 0, dt],
                [0, 0, 0, 0, 0, 0, 1, 0, 0],
                [0, 0, 0, 0, 0, 0, 0, 1, 0],
                [0, 0, 0, 0, 0, 0, 0, 0, 1],
            ]
        )

        # 观测矩阵，同时观测位置、速度和加速度
        self.H = np.array(
            [
                [1, 0, 0, 0, 0, 0, 0, 0, 0],  # 观测位置x
                [0, 1, 0, 0, 0, 0, 0, 0, 0],  # 观测位置y
                [0, 0, 1, 0, 0, 0, 0, 0, 0],  # 观测位置z
                [0, 0, 0, 1, 0, 0, 0, 0, 0],  # 观测速度x
                [0, 0, 0, 0, 1, 0, 0, 0, 0],  # 观测速度y
                [0, 0, 0, 0, 0, 1, 0, 0, 0],  # 观测速度z
                [0, 0, 0, 0, 0, 0, 1, 0, 0],  # 观测加速度x
                [0, 0, 0, 0, 0, 0, 0, 1, 0],  # 观测加速度y
                [0, 0, 0, 0, 0, 0, 0, 0, 1],
            ]
        )  # 观测加速度z

    def predict(self):
        # 状态预测
        self.x = self.F @ self.x
        self.P = self.F @ self.P @ self.F.T + np.eye(9) * self.process_variance

    def update(self, measurement):
        # 卡尔曼增益
        y = measurement.reshape(-1, 1) - self.H @ self.x
        S = self.H @ self.P @ self.H.T + self.measurement_variance * np.eye(measurement.size)
        K = self.P @ self.H.T @ np.linalg.inv(S)

        # 更新状态
        self.x = self.x + K @ y
        I = np.eye(9)
        self.P = (I - K @ self.H) @ self.P


def test():
    # 模拟数据
    n = 100  # 测量次数
    true_position = np.array([0, 0, 0])  # 真实位置
    true_velocity = np.array([1, 1, 1])  # 真实速度
    true_acceleration = np.array([0.1, 0.1, 0.1])  # 真实加速度

    measurements = []
    for _ in range(n):
        true_velocity += true_acceleration  # 更新真实速度
        true_position += true_velocity  # 更新真实位置
        measurements.append(
            np.concatenate(
                (
                    true_position + np.random.normal(0, 0.1, 3),
                    true_velocity + np.random.normal(0, 0.1, 3),
                    true_acceleration + np.random.normal(0, 0.1, 3),
                )
            )
        )  # 带有噪声的测量

    measurements = np.array(measurements)

    kf = KalmanFilter(process_variance=1e-2, measurement_variance=1)

    filtered_states = []

    for measurement in measurements:
        kf.predict()
        kf.update(measurement)
        filtered_states.append(kf.x.flatten())  # 保存滤波后的状态

    # 绘图
    filtered_states = np.array(filtered_states)
    plt.figure(figsize=(10, 6))
    plt.plot(measurements[:, 0], label="Measured Position X", alpha=0.5)
    plt.plot(filtered_states[:, 0], label="Filtered Position X", linewidth=2)
    plt.title("Kalman Filter for Position")
    plt.xlabel("Time Step")
    plt.ylabel("Position X")
    plt.legend()
    plt.grid()
    plt.show()
