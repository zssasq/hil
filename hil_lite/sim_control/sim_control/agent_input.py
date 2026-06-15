from agents.navigation.behavior_agent import BehaviorAgent  # pylint: disable=import-error
from agents.navigation.basic_agent import BasicAgent  # pylint: disable=import-error
from agents.navigation.constant_velocity_agent import (
    ConstantVelocityAgent,
)  # pylint: disable=import-error
import numpy.random as random
import carla


def agent_constant_spd_set(world, tar=[0.0, 0.0, 0.0], target_spd=30):
    # generate a constant speed agent
    vehicle = world.player
    front_left_wheel = carla.WheelPhysicsControl(
        tire_friction=2.0,
        damping_rate=1.5,
        max_steer_angle=70.0,
        long_stiff_value=1000,
        max_brake_torque=50000,
    )
    front_right_wheel = carla.WheelPhysicsControl(
        tire_friction=2.0,
        damping_rate=1.5,
        max_steer_angle=70.0,
        long_stiff_value=1000,
        max_brake_torque=50000,
    )
    rear_left_wheel = carla.WheelPhysicsControl(
        tire_friction=3.0,
        damping_rate=1.5,
        max_steer_angle=0.0,
        long_stiff_value=1000,
        max_brake_torque=50000,
    )
    rear_right_wheel = carla.WheelPhysicsControl(
        tire_friction=3.0,
        damping_rate=1.5,
        max_steer_angle=0.0,
        long_stiff_value=1000,
        max_brake_torque=50000,
    )
    wheels = [front_left_wheel, front_right_wheel, rear_left_wheel, rear_right_wheel]
    physics_control = vehicle.get_physics_control()
    physics_control.wheels = wheels
    vehicle.apply_physics_control(physics_control)

    # agent = ConstantVelocityAgent(world.player, target_spd)
    agent = ConstantVelocityAgent(vehicle, target_spd)
    agent.follow_speed_limits(True)
    agent.ignore_vehicles(True)
    agent.ignore_traffic_lights(True)
    agent.ignore_stop_signs(True)
    agent._max_brake = 1.0
    # agent._speed_ratio=0.3

    random_spawn_point = world.map.get_spawn_points()
    destination = random.choice(random_spawn_point).location
    destination.x = tar[0]
    destination.y = tar[1]
    destination.z = tar[2]

    # set destination for agent
    agent.set_destination(destination)

    return agent
