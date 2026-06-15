import carla
import time
import threading
import traceback
from typing import Dict, Any, Optional, Callable
from pydantic import BaseModel, Field
from canlib.kvadblib.bound_message import BoundMessage
from sim_control.read_input import read_scene_data
from sim_control.configs import scene_config


class VehicleModel:
    def __init__(self, vehicle):
        tar_yawrate, tar_SWC, tar_lat_acc = read_scene_data(scene_config["xosc_path"])
        self._tar_yawrate = tar_yawrate
        self._tar_SWC = tar_SWC
        self._tar_lat_acc = tar_lat_acc
        self.vehicle = vehicle
        self.max_steeringangle = 1080
        self._brake_k: float = 3.2
        self._brake_alpha: float = 1.5

        self._previous_steeringwheelinfo = [time.time(), 0, 0]
        self._preprevious_steeringwheelinfo = [time.time(), 0, 0]
        self._previous_yaw = [time.time(), 0, 0]
        self._previous_acc = [time.time(), 0]
        self._yawrate_ratelimit = 0.3
        self._SWC_ratelimit = 5
        self._SWC_spd_ratelimit = 100
        self._lat_acc_ratelimit = 0.05

    def get_veh_velocity(self):
        # from carla: VehicleSpeed (m/s)
        return self.vehicle.get_velocity().length() * 3.6

    def get_veh_gear(self):
        # from carla: gear (-1/0/1)
        if self.vehicle.get_control().gear != 0:
            return self.vehicle.get_control().gear / abs(self.vehicle.get_control().gear)
        else:
            return 0

    def get_veh_steeringangle(self):
        # from carla: SteeringAngle (deg)
        if abs(self._previous_steeringwheelinfo[1]) < 5:
            angle = 0
        else:
            angle = self._previous_steeringwheelinfo[1]
        return self._previous_steeringwheelinfo[1]
        # return angle

    def update_steering_wheel(self):
        if time.time() - self._previous_steeringwheelinfo[0] > 0.02:
            # cur_angle = (
            #     -0.05 * self.vehicle.get_control().steer
            #     + 0.95 * self._previous_steeringwheelinfo[1]
            # )
            cur_angle_raw = -self.vehicle.get_control().steer * self.max_steeringangle
            # cur_angle=cur_angle_raw
            if abs(cur_angle_raw - self._previous_steeringwheelinfo[1]) > self._SWC_ratelimit:
                if cur_angle_raw - self._previous_steeringwheelinfo[1] > 0:
                    cur_angle = self._previous_steeringwheelinfo[1] + self._SWC_ratelimit
                else:
                    cur_angle = self._previous_steeringwheelinfo[1] - self._SWC_ratelimit
            else:
                cur_angle = 0.05 * cur_angle_raw + 0.95 * self._previous_steeringwheelinfo[1]

            cur_angle_spd = (
                (self._previous_steeringwheelinfo[1] - cur_angle)
                / (self._previous_steeringwheelinfo[0] - time.time())
                * 0.05
            )
            if abs(cur_angle_spd - self._previous_steeringwheelinfo[2]) > self._SWC_spd_ratelimit:
                if (
                    abs(cur_angle_spd - self._previous_steeringwheelinfo[2])
                    == cur_angle_spd - self._previous_steeringwheelinfo[2]
                ):
                    angle_spd_1st_order_filter = (
                        self._previous_steeringwheelinfo[2] + self._SWC_spd_ratelimit
                    )
                else:
                    angle_spd_1st_order_filter = (
                        self._previous_steeringwheelinfo[2] - self._SWC_spd_ratelimit
                    )
            else:
                angle_spd_1st_order_filter = (
                    self._previous_steeringwheelinfo[2] * 0.95
                    + (self._previous_steeringwheelinfo[1] - cur_angle)
                    / (self._previous_steeringwheelinfo[0] - time.time())
                    * 0.05
                )

            self._previous_steeringwheelinfo[2] = angle_spd_1st_order_filter
            self._previous_steeringwheelinfo[0] = time.time()
            self._previous_steeringwheelinfo[1] = cur_angle

    def get_veh_steeringangularspeed(self):

        # from carla: SteeringAngleSpeed (deg/s)
        # delta_time = time.time() - self._previous_steeringwheelinfo[0]
        # delta_angle = self.get_veh_steeringangle() - self._previous_steeringwheelinfo[1]
        # return delta_angle / delta_time
        return abs(self._previous_steeringwheelinfo[2])

    def get_veh_throttle(self):
        # from carla: VehicleAcceleratorPosRaw (0~1)
        # from carla: VCU_GasPedalPosition (0~1)
        return self.vehicle.get_control().throttle

    def get_veh_lonacceleration(self):
        # from carla: LongitudinalAccelerarion (g)
        return self.vehicle.get_acceleration().x / 9.81

    def get_veh_latacceleration(self):
        # from carla: LateralAcceleration (g)
        # return self.vehicle.get_acceleration().y / 9.81

        return self._previous_acc[1]

    def update_acc(self):
        if time.time() - self._previous_acc[0] > 0.02:
            steering = self.vehicle.get_control().steer * self.max_steeringangle
        if abs(steering) > 10:

            lat_acc = self._tar_lat_acc
        else:
            lat_acc = 0
        if abs(lat_acc - self._previous_acc[1]) > self._lat_acc_ratelimit:
            if abs(lat_acc - self._previous_acc[1]) == lat_acc - self._previous_acc[1]:
                lat_acc_1st_order_filter = self._previous_acc[1] + self._lat_acc_ratelimit
            else:
                lat_acc_1st_order_filter = self._previous_acc[1] - self._lat_acc_ratelimit
        else:
            lat_acc_1st_order_filter = 0.05 * lat_acc + lat_acc - self._previous_acc[1]
            self._previous_acc[0] = time.time()
            self._previous_acc[1] = lat_acc_1st_order_filter

    def get_veh_yaw(self):
        # from carla: yawrate (deg)
        return -self.vehicle.get_transform().rotation.yaw

    def update_yaw(self):
        if time.time() - self._previous_yaw[0] > 0.02:
            steering = self.vehicle.get_control().steer * self.max_steeringangle
            # if abs(steering) > 10:
            #     yaw_rate_constant = self._tar_yawrate
            # else:
            #     yaw_rate_constant = 0

            delta_time = time.time() - self._previous_yaw[0]
            delta_yaw = self.get_veh_yaw() - self._previous_yaw[1]

            yawrate_k = delta_yaw / delta_time

            # yawrate_k = yaw_rate_constant
            yawrate_k_1 = self._previous_yaw[2]
            if abs(yawrate_k_1 - yawrate_k) > self._yawrate_ratelimit:
                if abs(yawrate_k_1 - yawrate_k) == yawrate_k_1 - yawrate_k:
                    yawrate_1st_order_filter = yawrate_k_1 - self._yawrate_ratelimit
                else:
                    yawrate_1st_order_filter = yawrate_k_1 + self._yawrate_ratelimit
            else:
                # yawrate_1st_order_filter=0.5*yawrate_k+0.5*yawrate_k_1
                yawrate_1st_order_filter = yawrate_k

            # print("yawrate_K_1:",yawrate_k_1)

            self._previous_yaw[0] = time.time()
            self._previous_yaw[1] = self.get_veh_yaw()
            self._previous_yaw[2] = yawrate_1st_order_filter
            # self._previous_yaw[2] = yawrate_k

    def get_1st_order_veh_yawrate(self):
        return self._previous_yaw[2]

    def get_veh_yawrate(self):
        # from carla: yawrate (deg/s)
        # return delta_yaw / delta_time

        return self._previous_yaw[2]

    def get_veh_wheelspeedraw(self):
        # from carla: RHF/LHF/LHR/RHRWheelSpeedRaw (m/s)
        ## TO DO
        # return [self.vehicle.get_velocity().length() * self.get_carla_ego_gear()] * 4
        return [self.vehicle.get_velocity().length()] * 4

    def get_veh_wheeldrivedirection(self):
        ## TO DO
        if self.get_veh_velocity() > 0.01:
            return [1] * 4
        # elif self.get_carla_ego_velocity() > 0.01:
        #     return [2] * 4
        elif self.get_veh_velocity() <= 0.01:
            return [3] * 4
        else:
            return [4] * 4

    def get_AVHSts(self):
        # AVHSts -> logic
        return 0

    def get_VehicleStandstill(self):
        # VehicleStandstill -> logic (enum)
        if self.get_veh_velocity() < 0.001:
            return 1
        else:
            return 0

    def get_NoBrakeForce(self):
        # NoBrakeForce -> logic
        if self.vehicle.get_control().brake > 0.01:
            return 0
        else:
            return 1

    def get_IPB_InputRodStroke(self):
        # IPB_InputRodStroke -> logic [-5,46.15]
        return self.vehicle.get_control().brake * 51.15 - 5

    def get_IPB_PlungerPresser(self):
        # IPB_PlungerPresser -> logic [0,1022]
        # IPB_SimulatorPressure -> logic [0,1022]
        rod_stroke = self.get_IPB_InputRodStroke()
        if rod_stroke <= 0:
            return 0
        else:
            return self._brake_k * (rod_stroke**self._brake_alpha)


class IuputSignal(BaseModel):
    ADAS_enum_AebSts: int = Field(default=2)
    FCM_2_AebReqType: int = Field(default=0)
    FCM_2_AebTarDec: float = Field(default=0.0)
    FCM_2_AebTarDecVld: int = Field(default=0)
    ABS_EPS_1_VDCActive: int = Field(default=0)
    FCM_2_AbaReq: int = Field(default=0)
    FCM_2_AbaLvl: int = Field(default=0)
    FCM_2_AwbReq: int = Field(default=0)
    FCM_2_AwbLvl: int = Field(default=0)
    FCM_2_BrkPreFIllReq: int = Field(default=0)
    ADS_2_AEBStatus: int = Field(default=0)
    ADS_2_FCWStatus: int = Field(default=0)


class OutputCH(BaseModel):
    ABS_ESP_1_VehicleSpeedVSOSig: float = Field(default=0)
    SAM_1_SteeringAngle: float = Field(default=0)
    SAM_1_SteeringAngleSpeed: float = Field(default=0)
    VCU_AcceleratorPosRaw: float = Field(default=0)
    VCU_GasPedalPosition: float = Field(default=0)
    ACU_3_LongitudinalAcceleration: float = Field(default=0)
    ACU_2_LateralAcceleration: float = Field(default=0)
    ACU_2_YawRate: float = Field(default=0)
    RHFWheelSpeedRaw: float = Field(default=0)
    LHFWheelSpeedRaw: float = Field(default=0)
    LHRWheelSpeedRaw: float = Field(default=0)
    RHRWheelSpeedRaw: float = Field(default=0)
    RHFWheelDriveDirection: float = Field(default=0)
    LHFWheelDriveDirection: float = Field(default=0)
    LHRWheelDriveDirection: float = Field(default=0)
    RHRWheelDriveDirection: float = Field(default=0)
    AVHSts: int = Field(default=0)
    VehicleStandstill: int = Field(default=0)
    NoBrakeForce: int = Field(default=0)
    IPB_PlungerPressure: float = Field(default=0)
    IPB_SimulatorPressure: float = Field(default=0)
    IPB_InputRodStroke: float = Field(default=0)
    AEBdecAvailable: int = Field(default=0)
    AEBdecActive: int = Field(default=0)
    ONEBOX_5_AbaAvlSts: int = Field(default=0)
    ONEBOX_5_AbaActSts: int = Field(default=0)
    ONEBOX_5_AwbAvlSts: int = Field(default=0)
    ONEBOX_5_AwbActSts: int = Field(default=0)
    ONEBOX_5_AbpAvlSts: int = Field(default=0)
    ONEBOX_5_AbpActSts: int = Field(default=0)


class OutputDA(BaseModel):
    pass


class StateMachine(BaseModel):

    aeb_handshakests: int = Field(default=0)
    aeb_available: int = Field(default=1)
    aeb_active: int = Field(default=0)

    aba_available: int = Field(default=1)
    aba_active: int = Field(default=0)

    awb_available: int = Field(default=1)
    awb_active: int = Field(default=0)

    abp_available: int = Field(default=1)
    abp_active: int = Field(default=0)


class ActuatorModel:
    def __init__(self, vehicle) -> None:
        self._vehicle: VehicleModel = VehicleModel(vehicle)
        self._ecu_state: StateMachine = StateMachine()
        self._lock = threading.RLock()

        # inputs
        self._inputs: IuputSignal = IuputSignal()

        # outputs
        self._output_da: Optional[OutputDA] = OutputDA()
        self._output_ch: Optional[OutputCH] = OutputCH()

    @property
    def inputs(self):
        with self._lock:
            return self._inputs

    @property
    def output_da(self):
        with self._lock:
            return self._output_da

    @property
    def output_ch(self):
        with self._lock:
            return self._output_ch

    def get_actuator_info(self) -> Dict[str, Any]:
        res = {}
        with self._lock:
            res["CH"] = self._output_ch.model_dump()
            res["DA"] = self._output_da.model_dump()
        return res

    def get_aeb_active(self):
        # return self._ecu_state.aeb_active
        return abs(self.inputs.FCM_2_AebTarDec) > 0.1

    def get_fcw_active(self):
        return self.inputs.ADS_2_FCWStatus

    def get_IPB_Brakedeep(self):
        tar_dev = self.inputs.FCM_2_AebTarDec
        return tar_dev / -10

    def tick(self, data: BoundMessage):
        data_dict = {}
        for bsig in data:
            if bsig.name == "FCM_2_AebTarDec":
                data_dict[bsig.name] = bsig.phys
            elif bsig.is_enum:
                data_dict[bsig.name] = bsig.raw
            else:
                data_dict[bsig.name] = bsig.phys

        with self._lock:
            self._inputs = IuputSignal(**data_dict)

        # carla tick, update vehicle status
        self.vehicle_update()

        # can recv: read CAN & update ecu status
        self.can_msg_update()

        # 计算输出
        self.update()

    def vehicle_update(self):
        self._vehicle.update_steering_wheel()
        self._vehicle.update_yaw()

    def can_msg_update(self):
        self.update_aeb_status()
        self.update_aba_status()
        self.udpate_awb_status()
        self.update_apb_status()

    def update_aeb_status(self):
        # In:Aeb_info
        # ADAS_enum_AebSts (0:off,1:on,2:failure,3:inhibited)/FCM_2_AebReqType/FCM_2_AebTarDec/FCM_2_AebTarDecVld/ABS_EPS_1_VDCActive (0:notactive,1:active)
        # Out:
        # AEBdecAvailable (0:notavail,1:avail)/AEBdecActive (0:notactive,1:active)
        signals = self._inputs
        ecu_state = self._ecu_state

        if signals.ABS_EPS_1_VDCActive == 1:
            ecu_state.aeb_available = 0

        if ecu_state.aeb_available != 1:
            return

        if ecu_state.aeb_handshakests == 0 and signals.ADAS_enum_AebSts != 2:
            ecu_state.aeb_handshakests = 1

        elif (
            ecu_state.aeb_handshakests == 1
            and ecu_state.aeb_active == 0
            and (
                signals.FCM_2_AebReqType == 1
                and signals.FCM_2_AebTarDec > 0
                and signals.FCM_2_AebTarDecVld == 1
            )
        ):
            ecu_state.aeb_active = 1
            # init_speed = self._vehicle.get_carla_ego_velocity()

            # 延时处理： todo
            # while self.aeb_active == 1:
            #     if init_speed - self.get_carla_ego_velocity >= 16.67:
            #         self.aeb_active = 0
            #         break
            #     if self.get_carla_ego_velocity == 0:
            #         self.set_IPB_Brake(t=2)
            #         self.aeb_active = 0
            #         break
            #     if (
            #         Aeb_info["FCM_2_AebReqType"] == 0
            #         and Aeb_info["FCM_2_AebTarDec"] == 0
            #         and Aeb_info["FCM_2_AebTarDecVld"] == 0
            #     ):
            #         self.aeb_active = 0
            #         self.aeb_handshakests = 0
            #     self.set_IPB_Brake(t=0.1)

    def update_aba_status(self):
        # In:Aba_info
        # FCM_2_AbaReq (0:noreq,1:req)/FCM_2_AbaLvl (0-4)
        # Out:
        # AbaAvlSts (0:notavail,1:avail)/AbaActSts (0:notactive,1:active)
        signals = self.inputs
        if (
            self._ecu_state.aba_available == 1
            and signals.FCM_2_AbaReq == 1
            and signals.FCM_2_AbaLvl != 0
        ):
            self._ecu_state.aba_active = 1
            # todo

    def udpate_awb_status(self):
        # In:Awb_info
        # FCM_2_AwbReq (0:noreq,1:req)/FCM_2_AwbLvl (0-4)
        # Out:
        # AwbAvlSts (0:notavail,1:avail)/AwbActSts (0:notactive,1:active)

        def reset_awb_state():
            self._ecu_state.awb_active = 0
            self._ecu_state.awb_available = 1

        signals = self.inputs
        if (
            self._ecu_state.awb_available == 1
            and signals.FCM_2_AwbReq == 1
            and signals.FCM_2_AwbLvl != 0
        ):
            self._ecu_state.awb_active = 1
            self._ecu_state.awb_available = 0

            # if signals["FCM_2_AwbLvl"] == 1:
            #     self.set_IPB_Brake(t=0.2)
            # elif signals["FCM_2_AwbLvl"] == 2:
            #     self.set_IPB_Brake(t=0.4)
            # elif signals["FCM_2_AwbLvl"] == 3:
            #     self.set_IPB_Brake(t=0.555)

            self.delay(10, reset_awb_state)

    def update_apb_status(self):
        # In:Abp_info
        # FCM_2_BrkPreFIllReq (0:noreq,1:req)
        # Out:
        # AbpAvlSts (0:notavail,1:avail)/AbpActSts (0:notactive,1:active)

        def reset_abp_state():
            self._ecu_state.abp_active = 0

        signals = self.inputs
        if self._ecu_state.abp_available == 1 and signals.FCM_2_BrkPreFIllReq == 1:
            self._ecu_state.abp_active = 1

            self.delay(5, reset_abp_state)

    def delay(self, timeout_s: float, callback: Callable):
        if timeout_s <= 0:
            raise ValueError(f"timeout ({timeout_s}) <= 0")
        if callback is None:
            raise ValueError("callback is None")

        timer = threading.Timer(timeout_s, callback)
        timer.start()

    def update(self):
        with self._lock:
            output_ch = self._output_ch

            output_ch.ABS_ESP_1_VehicleSpeedVSOSig = self._vehicle.get_veh_velocity()
            output_ch.SAM_1_SteeringAngle = self._vehicle.get_veh_steeringangle()
            output_ch.SAM_1_SteeringAngleSpeed = self._vehicle.get_veh_steeringangularspeed()
            output_ch.VCU_AcceleratorPosRaw = self._vehicle.get_veh_throttle()
            output_ch.VCU_GasPedalPosition = self._vehicle.get_veh_throttle()
            output_ch.ACU_3_LongitudinalAcceleration = self._vehicle.get_veh_lonacceleration()
            output_ch.ACU_2_LateralAcceleration = self._vehicle.get_veh_latacceleration()
            output_ch.ACU_2_YawRate = self._vehicle.get_veh_yawrate()
            output_ch.RHFWheelSpeedRaw = self._vehicle.get_veh_wheelspeedraw()[0]
            output_ch.LHFWheelSpeedRaw = self._vehicle.get_veh_wheelspeedraw()[1]
            output_ch.LHRWheelSpeedRaw = self._vehicle.get_veh_wheelspeedraw()[2]
            output_ch.RHRWheelSpeedRaw = self._vehicle.get_veh_wheelspeedraw()[3]
            output_ch.RHFWheelDriveDirection = self._vehicle.get_veh_wheeldrivedirection()[0]
            output_ch.LHFWheelDriveDirection = self._vehicle.get_veh_wheeldrivedirection()[1]
            output_ch.LHRWheelDriveDirection = self._vehicle.get_veh_wheeldrivedirection()[2]
            output_ch.RHRWheelDriveDirection = self._vehicle.get_veh_wheeldrivedirection()[3]

            output_ch.AVHSts = self._vehicle.get_AVHSts()
            output_ch.VehicleStandstill = self._vehicle.get_VehicleStandstill()
            output_ch.NoBrakeForce = self._vehicle.get_NoBrakeForce()

            output_ch.IPB_PlungerPressure = self._vehicle.get_IPB_PlungerPresser()
            output_ch.IPB_SimulatorPressure = self._vehicle.get_IPB_PlungerPresser()
            output_ch.IPB_InputRodStroke = self._vehicle.get_IPB_InputRodStroke()

            output_ch.AEBdecAvailable = self._ecu_state.aeb_available
            output_ch.AEBdecActive = self._ecu_state.aeb_active
            output_ch.ONEBOX_5_AbaAvlSts = self._ecu_state.aba_available
            output_ch.ONEBOX_5_AbaActSts = self._ecu_state.aba_active
            output_ch.ONEBOX_5_AwbAvlSts = self._ecu_state.awb_available
            output_ch.ONEBOX_5_AwbActSts = self._ecu_state.awb_active
            output_ch.ONEBOX_5_AbpAvlSts = self._ecu_state.abp_available
            output_ch.ONEBOX_5_AbpActSts = self._ecu_state.abp_active
