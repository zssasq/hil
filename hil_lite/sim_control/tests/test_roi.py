from sim_control.libs.object_sensor import utils as u

import carla


def test_is_in_roi():
    ego_pos = carla.Transform(
        location=carla.Location(-23.326372146606445, 137.08590698242188, -0.007629928644746542),
        rotation=carla.Rotation(
            pitch=0.06873218715190887,
            roll=1.3801384739053901e-05,
            yaw=0.34621596336364746,
        ),
    )

    v1 = carla.Location(38.32443618774414, 126.55064392089844, 0.03258264437317848)
    v2 = carla.Location(9.783414840698242, 137.34091186523438, -0.007678832393139601)

    assert u.is_in_roi(ego_pos, v1)
    assert u.is_in_roi(ego_pos, v2)
