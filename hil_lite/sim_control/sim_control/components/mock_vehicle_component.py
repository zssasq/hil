import carla
import math

from sim_control.vehicle_dynamic.interface import VehDynamicInterface
from sim_control.components.base_component import TimerComponent


class MockVehicleComponent(VehDynamicInterface, TimerComponent):
    def get_aeb_active(self) -> bool:
        return self._aeb_active

    def get_ipb_brakedeep(self) -> float:
        return self._brake_deep

    def get_fcw_active(self) -> bool:
        return self._fcw_active

    def on_init(self) -> bool:
        self._aeb_active = False
        self._brake_deep = 0
        self._fcw_active = False

        self._last_active_ts = 0
        self.count = 0

        return True

    def on_tick(self, ts: float) -> None:
        world = self._deps["world"]
        ego = self._deps["ego"]

        is_danger = self._reconginition_danger(world, ego)

        if is_danger:
            if not self._aeb_active and ts - self._last_active_ts > 5:
                self._aeb_active = True
                self._brake_deep = 0.95
                self._last_active_ts = ts

            if self._aeb_active:
                self.count += 1

            # relase AEB
            if self.count > 30:
                self.count = 0
                self._aeb_active = False
                self._brake_deep = 0

        else:
            self.count = 0
            self._aeb_active = False
            self._brake_deep = 0

    def _reconginition_danger(self, world, ego):
        distance_field = 20

        ego_pos_x = ego.get_transform().location.x
        ego_pos_y = ego.get_transform().location.y

        actors = world.get_actors()
        for actor in actors:
            if actor.type_id.startswith("vehicle") or actor.type_id.startswith("walker"):
                if actor.attributes["role_name"] != "hero":
                    actor_transform = actor.get_transform()
                    x = actor_transform.location.x
                    y = actor_transform.location.y
                    z = actor_transform.location.z
                    relative_dist = math.hypot(ego_pos_x - x, ego_pos_y - y)
                if relative_dist < distance_field:
                    brake_flag = True
                    break
                else:
                    brake_flag = False
        return brake_flag

    def on_stop(self) -> bool:
        return True
