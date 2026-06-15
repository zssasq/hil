import numpy as np
from pytest import approx
import carla

from sim_control.libs.object_sensor import utils as u


def test_transform():
    A = (4.485952854156494, -138.14505004882812, -0.007629775907844305)  # 点A的坐标
    B = (9.783414840698242, -137.34091186523438, -0.007678832393139601)  # 点B的坐标

    # 点A的欧拉角 (roll, pitch, yaw)
    euler_A = (
        np.radians(8.337638912614409e-10),
        np.radians(0.06872536242008209),
        np.radians(-17.862380981445312),
    )

    # 点B的欧拉角 (roll, pitch, yaw)
    euler_B = (
        np.radians(5.211023626494615e-11),
        np.radians(0.06352075934410095),
        np.radians(-1.1775850057601929),
    )

    relative_position, ro = u.relative_position_and_orientation_euler(A, B, euler_A, euler_B)

    # B 在 A 的左前方
    assert relative_position[0] > 0
    assert relative_position[1] > 0

    print("点 B 相对于 A 的相对坐标: ", relative_position)
    print("点 B 相对于 A 的相对方向 (rad):\n", ro)
    print("点 B 相对于 A 的相对方向 (deg):\n", np.rad2deg(ro))


def test_ccs_to_vcs():
    ego_pos = carla.Transform(
        carla.Location(4.485952854156494, 138.14505004882812, -0.007629775907844305),
        carla.Rotation(
            pitch=0.06872536242008209,
            roll=8.337638912614409e-10,
            yaw=17.862380981445312,
        ),
    )

    carla_pos = carla.Transform(
        carla.Location(9.783414840698242, 137.34091186523438, -0.007678832393139601),
        carla.Rotation(
            pitch=0.06352075934410095,
            roll=5.211023626494615e-11,
            yaw=1.1775850057601929,
        ),
    )

    rp, ro = u.transform_ccs_to_vcs(carla_pos, ego_pos)

    # B 在 A 的左前方
    assert rp[0] > 0
    assert rp[1] > 0

    print("object 相对于 ego 的相对坐标: ", rp)
    print("object 相对于 ego 的相对方向 (rad):\n", ro)
    print("object 相对于 ego 的相对方向 (deg):\n", np.rad2deg(ro))


def test_velocity_direction():
    v = [1, 0, 0]
    yaw = u.vector_direction(v)
    assert approx(yaw, rel=1e-6) == 0.0
    print(f"vel: {v},  yaw: {yaw}, {np.degrees(yaw)}")

    v = (0, 1, 0)
    yaw = u.vector_direction(v)
    assert approx(yaw, rel=1e-6) == np.pi / 2
    print(f"vel: {v},  yaw: {yaw}, {np.degrees(yaw)}")

    v = (0, 0, 1)
    yaw = u.vector_direction(v)
    assert approx(yaw, rel=1e-6) == 0.0
    print(f"vel: {v},  yaw: {yaw}, {np.degrees(yaw)}")

    v = (0, 0, 0)
    yaw = u.vector_direction(v, 0.1)
    assert approx(yaw, rel=1e-6) == 0.1
    print(f"vel: {v},  yaw: {yaw}, {np.degrees(yaw)}")

    v = (1, 1, 1)
    yaw = u.vector_direction(v)
    assert approx(yaw, rel=1e-6) == np.pi / 4
    print(f"vel: {v},  yaw: {yaw}, {np.degrees(yaw)}")
