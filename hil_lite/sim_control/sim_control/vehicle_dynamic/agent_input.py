from agents.navigation.behavior_agent import BehaviorAgent  # pylint: disable=import-error
from agents.navigation.basic_agent import BasicAgent  # pylint: disable=import-error
from agents.navigation.constant_velocity_agent import (
    ConstantVelocityAgent,
)  # pylint: disable=import-error
import numpy.random as random


def agent_constant_spd_set(world, tar=[0.0, 0.0, 0.0], target_spd=30):
    # generate a constant speed agent
    agent = ConstantVelocityAgent(world.player, target_spd)
    agent.follow_speed_limits(True)

    random_spawn_point = world.map.get_spawn_points()
    destination = random.choice(random_spawn_point).location
    destination.x = tar[0]
    destination.y = tar[1]
    destination.z = tar[2]

    # set destination for agent
    agent.set_destination(destination)

    return agent
