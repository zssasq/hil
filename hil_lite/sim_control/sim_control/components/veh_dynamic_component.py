from sim_control.components.base_component import TimerComponent

from sim_control.vehicle_dynamic.actuator_model import ActuatorModel
from sim_control.vehicle_dynamic.interface import VehDynamicInterface

from sim_control.senders.can_sender import CanSender, CanSernderConfig


class VehDynamicComponent(TimerComponent, VehDynamicInterface):
    def on_init(self) -> bool:
        self._time_ms = 0
        self._step_ms = 1000 // self._fps
        self._actuator_model = ActuatorModel(self._deps)

        self._ch_client = CanSender(CanSernderConfig(**self.config.get("sender")["ch"]))
        self._da_client = CanSender(CanSernderConfig(**self.config.get("sender")["da"]))
        self._da_client.set_recv_callback(self.on_recv_da)

        self._ch_client.open()
        self._da_client.open()

        return True

    def on_tick(self, ts: float) -> None:
        self._time_ms += self._step_ms

        res = self._actuator_model.get_actuator_info()
        self._ch_client.send(res["CH"])
        self._da_client.send(res["DA"])

        self._ch_client.tick(self._time_ms)
        self._da_client.tick(self._time_ms)

    def on_recv_da(self, frame):
        if frame.id == 0x145 or frame.id == 0x314:
            bmsg = self._da_client.interpret_frame(frame)
            self._actuator_model.tick(bmsg)

    def get_aeb_active(self) -> bool:
        return self._actuator_model.get_aeb_active()

    def get_fcw_active(self) -> bool:
        return self._actuator_model.get_fcw_active()

    def get_ipb_brakedeep(self) -> float:
        return self._actuator_model.get_IPB_Brakedeep()

    def on_stop(self) -> bool:
        self._da_client.close()
        self._ch_client.close()
        return True
