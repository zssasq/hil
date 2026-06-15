import numpy as np


def extract_camera_pose_4x4(transform_matrix):
    # 提取旋转矩阵 R 和平移向量 t
    R = transform_matrix[:3, :3]
    t = transform_matrix[:3, 3]

    # 提取欧拉角（假设旋转顺序为 ZYX）
    sy = np.sqrt(R[0, 0] ** 2 + R[1, 0] ** 2)
    singular = sy < 1e-6

    if not singular:
        x = np.arctan2(R[2, 1], R[2, 2])
        y = np.arctan2(-R[2, 0], sy)
        z = np.arctan2(R[1, 0], R[0, 0])
    else:
        x = np.arctan2(-R[1, 2], R[1, 1])
        y = np.arctan2(-R[2, 0], sy)
        z = 0

    euler_angles = np.array([x, y, z])

    return t, euler_angles


def rotate_vector(vector, axis, angle):
    # 使用 Rodrigues' rotation formula 旋转向量
    axis = np.array(axis)
    axis = axis / np.linalg.norm(axis)
    cos_theta = np.cos(angle)
    sin_theta = np.sin(angle)
    cross_prod = np.cross(axis, vector)
    dot_prod = np.dot(axis, vector)

    rotated_vector = cos_theta * vector + sin_theta * cross_prod + (1 - cos_theta) * dot_prod * axis
    return rotated_vector


extrinsic = np.array(
    [
        [-0.001093628234229982, -0.008167579770088196, 0.999966025352478, 1.9652687311172486],
        [-0.9999994039535523, -0.0001715023972792551, -0.0010950654977932573, 0.03539975360035896],
        [0.00018044060561805964, -0.9999666213989258, -0.00816738698631525, 1.2803094387054444],
        [0.0, 0.0, 0.0, 1.0],
    ],
    dtype=np.float32,
)

translation, euler_angles = extract_camera_pose_4x4(extrinsic)
print("平移向量:", translation)
print("欧拉角（弧度）:", euler_angles)
print("欧拉角（角度）:", euler_angles * 180 / np.pi)
