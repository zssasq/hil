"""generate traffic in the simulation"""

import time
import carla

import logging
from numpy import random
from typing import List
from pydantic import BaseModel, Field


from sim_control.carla_components.utils import get_actor_blueprints


class TrafficConfig(BaseModel):
    tm_port: int = Field(default=8000)
    sync_mode: bool = Field(default=True)
    hybrid_physics_mode: bool = Field(default=True)
    safe: bool = Field(default=False)

    filter_vehicle: str = Field(default="vehicle.*")
    filter_walker: str = Field(default="walker.pedestrian.*")

    number_of_vehicles: int = Field(default=0)
    number_of_walkers: int = Field(default=0)


class TrafficManager:
    def __init__(self, carla_client, sim_world, config: TrafficConfig = TrafficConfig()) -> None:
        self._config = config
        self._client = carla_client
        self._world = sim_world

        self._vehicles: List = []

        self._walkers: List = []
        self._walker_controllers = []

        self.initialize()

    def _init_vehicles(self):
        pass

    def _init_walkers(self):
        pass

    def _init_tm(self):
        pass

    def initialize(self):
        try:
            client = self._client
            world = self._world
            config = self._config

            traffic_manager = client.get_trafficmanager(config.tm_port)
            traffic_manager.global_percentage_speed_difference(30.0)

            traffic_manager.set_global_distance_to_leading_vehicle(2.5)
            traffic_manager.set_respawn_dormant_vehicles(True)
            traffic_manager.set_hybrid_physics_mode(config.hybrid_physics_mode)
            traffic_manager.set_hybrid_physics_radius(70.0)
            traffic_manager.set_random_device_seed(int(time.time()))
            traffic_manager.set_synchronous_mode(config.sync_mode)

            blueprints = get_actor_blueprints(world, config.filter_vehicle, "All")
            if not blueprints:
                raise ValueError("Couldn't find any vehicles with the specified filters")
            blueprintsWalkers = get_actor_blueprints(world, config.filter_walker, "All")
            if not blueprintsWalkers:
                raise ValueError("Couldn't find any walkers with the specified filters")

            if config.safe:
                blueprints = [x for x in blueprints if x.get_attribute("base_type") == "car"]

            blueprints = sorted(blueprints, key=lambda bp: bp.id)

            spawn_points = world.get_map().get_spawn_points()
            number_of_spawn_points = len(spawn_points)

            if config.number_of_vehicles < number_of_spawn_points:
                random.shuffle(spawn_points)
            elif config.number_of_vehicles > number_of_spawn_points:
                msg = "requested %d vehicles, but could only find %d spawn points"
                logging.warning(msg, config.number_of_vehicles, number_of_spawn_points)
                print(msg)

            # @todo cannot import these directly.
            SpawnActor = carla.command.SpawnActor
            SetAutopilot = carla.command.SetAutopilot
            FutureActor = carla.command.FutureActor

            # --------------
            # Spawn vehicles
            # --------------
            batch = []
            for n, transform in enumerate(spawn_points):
                if n >= config.number_of_vehicles:
                    break
                blueprint = random.choice(blueprints)
                if blueprint.has_attribute("color"):
                    color = random.choice(blueprint.get_attribute("color").recommended_values)
                    blueprint.set_attribute("color", color)
                if blueprint.has_attribute("driver_id"):
                    driver_id = random.choice(
                        blueprint.get_attribute("driver_id").recommended_values
                    )
                    blueprint.set_attribute("driver_id", driver_id)
                else:
                    blueprint.set_attribute("role_name", "autopilot")

                # spawn the cars and set their autopilot and light state all together
                batch.append(
                    SpawnActor(blueprint, transform).then(
                        SetAutopilot(FutureActor, True, traffic_manager.get_port())
                    )
                )

            for response in client.apply_batch_sync(batch, config.sync_mode):
                if response.error:
                    logging.error(response.error)
                else:
                    self._vehicles.append(response.actor_id)

            # Set automatic vehicle lights update if specified
            all_vehicle_actors = world.get_actors(self._vehicles)
            for actor in all_vehicle_actors:
                traffic_manager.update_vehicle_lights(actor, True)

            # -------------
            # Spawn Walkers
            # -------------
            # some settings
            percentagePedestriansRunning = 0.0  # how many pedestrians will run
            percentagePedestriansCrossing = 0.0  # how many pedestrians will walk through the road
            walker_seed = int(time.time())
            world.set_pedestrians_seed(walker_seed)
            world.set_pedestrians_cross_factor(percentagePedestriansCrossing)

            random.seed(walker_seed)
            # 1. take all the random locations to spawn
            spawn_points = []
            for i in range(config.number_of_walkers):
                spawn_point = carla.Transform()
                loc = world.get_random_location_from_navigation()
                if loc != None:
                    spawn_point.location = loc
                    spawn_points.append(spawn_point)
            # 2. we spawn the walker object
            batch = []
            walker_speed = []
            for spawn_point in spawn_points:
                walker_bp = random.choice(blueprintsWalkers)
                # set as not invincible
                if walker_bp.has_attribute("is_invincible"):
                    walker_bp.set_attribute("is_invincible", "false")
                # set the max speed
                if walker_bp.has_attribute("speed"):
                    if random.random() > percentagePedestriansRunning:
                        # walking
                        walker_speed.append(walker_bp.get_attribute("speed").recommended_values[1])
                    else:
                        # running
                        walker_speed.append(walker_bp.get_attribute("speed").recommended_values[2])
                else:
                    print("Walker has no speed")
                    walker_speed.append(0.0)
                batch.append(SpawnActor(walker_bp, spawn_point))

            results = client.apply_batch_sync(batch, True)
            for i in range(len(results)):
                if results[i].error:
                    logging.error(results[i].error)
                else:
                    self._walkers.append({"id": results[i].actor_id, "speed": walker_speed[i]})

            # 3. we spawn the walker controller
            # todo:
            # SpawnActor(blueprint, transform)
            #        .then(ApplyWalkerControl(FutureActor, carla.WalkerAIController()))
            batch = []
            walker_controller_bp = world.get_blueprint_library().find("controller.ai.walker")
            for i in range(len(self._walkers)):
                batch.append(
                    SpawnActor(walker_controller_bp, carla.Transform(), self._walkers[i]["id"])
                )
            results = client.apply_batch_sync(batch, True)
            for i in range(len(results)):
                if results[i].error:
                    logging.error(results[i].error)
                else:
                    self._walkers[i]["con"] = results[i].actor_id
            # 4. we put together the walkers and controllers id to get the objects from their id
            walker_controller_ids = []
            for i in range(len(self._walkers)):
                walker_controller_ids.append(self._walkers[i]["con"])
            self._walker_controllers = world.get_actors(walker_controller_ids)

            print(
                "spawned %d vehicles and %d walkers, press Ctrl+C to exit."
                % (len(self._vehicles), len(self._walkers))
            )

            # Example of how to use Traffic Manager parameters

            return True
        except Exception as e:
            return False

    def start(self):
        world = self._world
        for i, walk_controller in enumerate(self._walker_controllers):
            # start walker
            walk_controller.start()
            # set walk to random point
            walk_controller.go_to_location(world.get_random_location_from_navigation())
            # max speed
            walk_controller.set_max_speed(float(self._walkers[i].get("speed", 1.4)))

    def destory(self):
        client = self._client

        print("\ndestroying %d vehicles" % len(self._vehicles))
        client.apply_batch([carla.command.DestroyActor(x) for x in self._vehicles])

        # stop walker controllers (list is [controller, actor, controller, actor ...])
        for walk_controller in self._walker_controllers:
            walk_controller.stop()

        print("\ndestroying %d walkers" % len(self._walkers))
        all_walker_id = []
        for walker in self._walkers:
            all_walker_id.append(walker["id"])
            all_walker_id.append(walker["con"])
        client.apply_batch([carla.command.DestroyActor(x) for x in all_walker_id])

    def get_all_actors_id(self) -> List[int]:
        """获取初始化的所有的 vehicle and walker"""
        return self._vehicles + [w["id"] for w in self._walkers]
