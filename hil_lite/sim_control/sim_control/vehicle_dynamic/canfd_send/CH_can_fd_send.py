import time
from canlib import canlib, kvadblib
import argparse
import random
import threading

# 定义预设的 CAN FD 位速率
fd_bitrates = {x.name.replace("BITRATE_", ""): x for x in canlib.BitrateFD}


# data数据格式转换，解决打印乱码问题
def print_pdata(pdata):
    for byte in pdata:
        print(f"0x{byte:02x} ", end="")
    print("")


# CRC计算
def crc8_sae_j1850(pdata):
    crc = 0xFF
    poly = 0x1D
    for byte in pdata[1:]:
        crc ^= byte
        for _ in range(8):
            if crc & 0x80:
                crc = (crc << 1) ^ poly
            else:
                crc <<= 1
            crc &= 0xFF
    crc = crc ^ 0xFF
    pdata[0] = crc
    return crc


def set_signal_values(framebox, message_name, db, counter):
    # 定义信号值获取
    # message=SAS_1
    SAM_1_SteeringAngle = 0  # Carla 方向盘转角 deg
    SAM_1_SteeringAngleVD = 0  # 默认有效0: Valid
    SAM_1_SteeringAngleSpeed = 0  # Carla 方向盘转速 deg/Sec
    SAM_1_SteeringAngleSpeedVD = 0  # 默认有效0: Valid

    # message=ONEBOX_3
    AVHSts = 0  # 逻辑赋值
    VehicleStandstill = 0  # 逻辑赋值
    CDDActive = 1  # 默认激活1: Active
    CDDAvailable = 1  # 默认有效1: Available
    SCMActive = 1  # 默认激活1: Active
    SCMAvalable = 1  # 默认有效1: Available
    DTC_Intervention = 0  # 默认0:No active
    DTCAvailable = 1  # 默认有效1: Available
    DTCActive = 0  # 默认0: Not active
    NoBrakeForce = 0  # 逻辑赋值
    IPB_PlungerPressure = 0  # 逻辑赋值
    IPB_PlungerPressureValidData = 0  # 默认有效0: Valid
    IPB_InputRodStroke = 0  ## 逻辑赋值
    IPB_InputRodStrokeStatus = 0  # 默认有效0: Valid

    # message=VCU_COM_10
    VCU_BrakePedalSts = 0  # 默认值0: Released
    VCU_BrakePedalStsValidData = 0  # 默认有效0: Valid
    VCU_ActualGear = 4  # 默认D档4: Gear D
    VCU_ActualGearValidData = 0  # 默认有效0: Valid

    # message=ONEBOX_1
    IPB_SimulatorPressure = 0  # 逻辑赋值
    IPB_SimulatorPressureStatus = 0  # 默认有效0: Valid
    ABS_ESP_1_ABSActive = 0  # 默认值0: Not active
    ABS_ESP_1_VDCActive = 0  # 默认值0: Not active
    ABS_ESP_1_VDCFailSts = 0  # 默认值0: Not present
    ABS_ESP_1_TCSActive = 0  # 默认值0: Not active
    ABS_ESP_1_TCSFailSts = 0  # 默认值0: Not present
    ABS_ESP_1_HHCFailSts = 0  # 默认值0: Not present
    HHCActive = 0  # 默认值 0: Not active
    ABS_ESP_1_HDCCtrlSts = 0  # 默认值0: Off
    ABS_ESP_1_HDCFailSts = 0  # 默认值0: Not present
    ABS_ESP_1_ESPSwitchStatus = 0  # 默认值0: On
    SwitchOffCruiseControl = 0  # 默认值0: Not switch off cruise control
    AEBdecActive = 0  # 逻辑赋值
    AEBdecAvailable = 1  # 默认有效1: Available
    CDPActive = 0  # 默认值：0: Not active未激活
    CDPFailSts = 0  # 默认值0: Not present
    ABS_ESP_1_VehicleSpeedVSOSig = 0  # Carla 车速 (km/h)
    ESP1_VehicleSpeedVSOSigValidData = 0  # 默认有效0: Valid
    ABS_ESP_1_EBDFailSts = 0  # 默认值0：Not present
    ABS_ESP_1_ABSFailSts = 0  # 默认值0：Not present

    # message=VCU_ONEBOX_11
    VCU_AcceleratorPosRaw = (
        0  # Carla    unit: % 真实油门踏板位置，只表示真实油门踏板的位置，若只有智驾请求加速，则该值为0；若Carla不输出，也可根据速度加速度估算值
    )
    VCU_DriveMode = 2  # 默认2: Normal
    VCU_AcceleratorPosRawIVD = 0  # 默认有效0: Valid
    VCU_GasPedalPosition = 0  ##Carla  unit: %
    VCU_GasPedalPositionInvalidData = 0  # 默认有效0: Valid

    # message=VCU_ADCC_12
    VCU_12_DrvrAccrPedlOvrd = 0  # 默认值0: Not override

    # message=ACU_3
    ACU_3_LongitudinalAcceleration = 0  # Carla 车辆纵向加速度 g
    ACU_3_LongitudinalAccelerationVD = 0  # 默认值0: Valid

    # message=ACU_2
    ACU_2_LateralAcceleration = 0  # Carla 车辆横向加速度 g
    ACU_2_LateralAccelerationSigVD = 0  # 默认值0: Valid
    ACU_2_YawRate = 0  # Carla车辆横摆角速度 deg/sec
    ACU_2_YawrateSigValidData = 0  # 默认值0: Valid
    ACU_2_YASCalibrationSts = 1  # 默认值1: Sensor calibrated

    # message=ONEBOX_4
    LHFWheelSpeedRaw = 0  # Carla左前轮轮速m/s
    LHFWheelSpeedRawValidData = 0  # 默认值0: Valid
    RHFWheelSpeedRaw = 0  # Carla右前轮轮速m/s
    RHFWheelSpeedRawValidData = 0  # 默认值0: Valid
    LHRWheelSpeedRaw = 0  # Carla 左后轮轮速m/s
    LHRWheelSpeedRawValidData = 0  # 默认值0: Valid
    RHRWheelSpeedRaw = 0  # Carla 右后轮轮速m/s
    RHRWheelSpeedRawValidData = 0  # 默认值0: Valid
    LHFWheelDriveDirection = 0  # Carla 左前轮驱动方向
    RHFWheelDriveDirection = 0  # Carla 右前轮驱动方向
    LHRWheelDriveDirection = 0  # Carla 左后轮驱动方向
    RHRWheelDriveDirection = 0  # Carla 右后轮驱动方向

    # message=ONEBOX_5  10个
    ONEBOX_5_PilotParkBrkDecActSts = 0  # 逻辑赋值
    ONEBOX_5_SysBrkP = 0  # 驾驶员踏板压力：先给默认值0，若需模拟驾驶员干预在做逻辑赋值
    ONEBOX_5_SysBrkPVld = 1  # 默认值1: Available
    ONEBOX_5_AbpActSts = 0  # 逻辑赋值
    ONEBOX_5_AbpAvlSts = 1  # 默认值1: Available
    ONEBOX_5_AwbActSts = 0  # 逻辑赋值
    ONEBOX_5_AwbAvlSts = 1  # 默认值1: Available
    ONEBOX_5_AbaActSts = 0  # 逻辑赋值
    ONEBOX_5_AbaAvlSts = 1  # 默认值1: Available
    ONEBOX_5_AbaLvlSts = 0  # 逻辑赋值

    # message=EPS_1
    EPSFailSts = 0  # 默认值0: Not present

    # message=EPS_4
    EPS_4_SteerMod = 2  # 默认值2: Driving mode

    # 这个函数用于设置消息中信号的值
    message = db.get_message_by_name(message_name)
    print("=" * 40)
    print("message_name名称为：", message_name)
    print("message名称为：", message)
    ##########SAS_1报文信号赋值##############################################################################
    if message_name == "SAS_1":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "SAM_1_SteeringAngle":  # 数据来源carla
                # initial_value取值来源后续更换成从聿栋调取Carla数据的脚本读取。
                initial_value = SAM_1_SteeringAngle
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "SAM_1_SteeringAngleVD":  # 数据 默认有效0: Valid
                initial_value = SAM_1_SteeringAngleVD
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "SAM_1_SteeringAngleSpeed":  # 数据来源carla
                # initial_value取值来源后续更换成从聿栋调取Carla数据的脚本读取。
                initial_value = SAM_1_SteeringAngleSpeed
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "SAM_1_SteeringAngleSpeedVD":  # 数据 默认有效0: Valid
                initial_value = SAM_1_SteeringAngleSpeedVD
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result = crc8_sae_j1850(data[0:8])
            framebox.signal("SAM_1_CRC").phys = crc_result
            # print('data数据为：',data)

    ##########ONEBOX_3报文信号赋值##############################################################################
    if message_name == "ONEBOX_3":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "AVHSts":  # 数据来源:聿栋逻辑赋值
                initial_value = AVHSts
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "VehicleStandstill":  # 数据来源:聿栋逻辑赋值
                initial_value = VehicleStandstill
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "CDDActive":  # 默认激活1: Active
                initial_value = CDDActive
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "CDDAvailable":  # 数据 默认有效0: Valid
                initial_value = CDDAvailable
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "SCMActive":  # 数据 默认有效0: Valid
                initial_value = SCMActive
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "SCMAvalable":  # 数据 默认有效0: Valid
                initial_value = SCMAvalable
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "DTCAvailable":  # 数据 默认有效0: Valid
                initial_value = DTCAvailable
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "NoBrakeForce":  # 数据 默认有效0: Valid
                initial_value = NoBrakeForce
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "IPB_PlungerPressure":  # 数据 默认有效0: Valid
                initial_value = IPB_PlungerPressure
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "IPB_InputRodStroke":  # 数据 默认有效0: Valid
                initial_value = IPB_InputRodStroke
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("ONEBOX_3_CRC1").phys = crc_result_1
            crc_result_2 = crc8_sae_j1850(data[8:16])
            framebox.signal("ONEBOX_3_CRC2").phys = crc_result_2
            crc_result_3 = crc8_sae_j1850(data[16:24])
            framebox.signal("ONEBOX_3_CRC3").phys = crc_result_3
            crc_result_4 = crc8_sae_j1850(data[24:32])
            framebox.signal("ONEBOX_3_CRC4").phys = crc_result_4
            # print('data数据为：',data)

    ##########VCU_COM_10报文信号赋值##############################################################################
    if message_name == "VCU_COM_10":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "VCU_ActualGear":  # 数据来源:聿栋逻辑赋值
                initial_value = VCU_ActualGear
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value

            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("VCU_10_CRC").phys = crc_result_1
            # print('data数据为：',data)
    ##########ONEBOX_1报文信号赋值##############################################################################
    if message_name == "ONEBOX_1":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "IPB_SimulatorPressure":
                initial_value = IPB_SimulatorPressure
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "AEBdecActive":
                initial_value = AEBdecActive
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "AEBdecAvailable":
                initial_value = AEBdecAvailable
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ABS_ESP_1_VehicleSpeedVSOSig":
                initial_value = ABS_ESP_1_VehicleSpeedVSOSig
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("ONEBOX_1_CRC1").phys = crc_result_1
            crc_result_2 = crc8_sae_j1850(data[8:16])
            framebox.signal("ONEBOX_1_CRC2").phys = crc_result_2

    ##########VCU_ONEBOX_11报文信号赋值##############################################################################
    if message_name == "VCU_ONEBOX_11":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "VCU_AcceleratorPosRaw":
                initial_value = VCU_AcceleratorPosRaw
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "VCU_DriveMode":
                initial_value = VCU_DriveMode
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "VCU_GasPedalPosition":
                initial_value = VCU_GasPedalPosition
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("VCU_11_CRC1").phys = crc_result_1
            crc_result_2 = crc8_sae_j1850(data[8:16])
            framebox.signal("VCU_11_CRC2").phys = crc_result_2
            crc_result_3 = crc8_sae_j1850(data[16:24])
            framebox.signal("VCU_11_CRC3").phys = crc_result_3
            crc_result_4 = crc8_sae_j1850(data[24:32])
            framebox.signal("VCU_11_CRC4").phys = crc_result_4

    ##########VCU_ADCC_12报文信号赋值##############################################################################
    if message_name == "VCU_ADCC_12":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "VCU_12_DrvrAccrPedlOvrd":
                initial_value = VCU_12_DrvrAccrPedlOvrd
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("VCU_12_CRC1").phys = crc_result_1
            crc_result_2 = crc8_sae_j1850(data[8:16])
            framebox.signal("VCU_12_CRC2").phys = crc_result_2
            crc_result_3 = crc8_sae_j1850(data[16:24])
            framebox.signal("VCU_12_CRC3").phys = crc_result_3

    ##########ACU_3报文信号赋值##############################################################################
    if message_name == "ACU_3":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "ACU_3_LongitudinalAcceleration":
                initial_value = ACU_3_LongitudinalAcceleration
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("ACU_3_CRC1").phys = crc_result_1

    ##########ACU_2报文信号赋值##############################################################################
    if message_name == "ACU_2":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            # framebox.signal(signal.name).phys = 1
            ####################################
            if signal.name == "ACU_2_LateralAcceleration":
                initial_value = ACU_2_LateralAcceleration
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ACU_2_YawRate":
                initial_value = ACU_2_YawRate
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ACU_2_YASCalibrationSts":
                initial_value = ACU_2_YASCalibrationSts
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                print("conuter循环技术为：", counter)
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # 给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("ACU_2_CRC1").phys = crc_result_1

    ##########ONEBOX_4报文信号赋值##############################################################################
    if message_name == "ONEBOX_4":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "LHFWheelSpeedRaw":
                initial_value = LHFWheelSpeedRaw
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "RHFWheelSpeedRaw":
                initial_value = RHFWheelSpeedRaw
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "LHRWheelSpeedRaw":
                initial_value = LHRWheelSpeedRaw
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "RHRWheelSpeedRaw":
                initial_value = RHRWheelSpeedRaw
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "LHFWheelDriveDirection":
                initial_value = LHFWheelDriveDirection
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "RHFWheelDriveDirection":
                initial_value = RHFWheelDriveDirection
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "LHRWheelDriveDirection":
                initial_value = LHRWheelDriveDirection
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "RHRWheelDriveDirection":
                initial_value = RHRWheelDriveDirection
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("ONEBOX_4_CRC1").phys = crc_result_1
            crc_result_2 = crc8_sae_j1850(data[8:16])
            framebox.signal("ONEBOX_4_CRC2").phys = crc_result_2
            crc_result_3 = crc8_sae_j1850(data[16:24])
            framebox.signal("ONEBOX_4_CRC3").phys = crc_result_3
            crc_result_4 = crc8_sae_j1850(data[24:32])
            framebox.signal("ONEBOX_4_CRC4").phys = crc_result_4
        #     # print('data数据为：',data)
    ##########ONEBOX_5报文信号赋值##############################################################################
    if message_name == "ONEBOX_5":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "ONEBOX_5_PilotParkBrkDecActSts":
                initial_value = ONEBOX_5_PilotParkBrkDecActSts
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ONEBOX_5_SysBrkP":
                initial_value = ONEBOX_5_SysBrkP
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ONEBOX_5_SysBrkPVld":
                initial_value = ONEBOX_5_SysBrkPVld
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ONEBOX_5_AbpActSts":
                initial_value = ONEBOX_5_AbpActSts
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ONEBOX_5_AbpAvlSts":
                initial_value = ONEBOX_5_AbpAvlSts
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ONEBOX_5_AwbActSts":
                initial_value = ONEBOX_5_AwbActSts
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ONEBOX_5_AwbAvlSts":
                initial_value = ONEBOX_5_AwbAvlSts
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ONEBOX_5_AbaActSts":
                initial_value = ONEBOX_5_AbaActSts
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ONEBOX_5_AbaAvlSts":
                initial_value = ONEBOX_5_AbaAvlSts
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "ONEBOX_5_AbaLvlSts":
                initial_value = ONEBOX_5_AbaLvlSts
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("ONEBOX_5_CRC1").phys = crc_result_1
        #     # print('data数据为：',data)

    ##########EPS_1报文信号赋值##############################################################################
    if message_name == "EPS_1":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "EPSFailSts":
                initial_value = EPSFailSts
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("EPS_1_CRC").phys = crc_result_1

    ##########EPS_4报文信号赋值##############################################################################
    if message_name == "EPS_4":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "EPS_4_SteerMod":
                initial_value = EPS_4_SteerMod
                framebox.signal(signal.name).phys = initial_value
            if "RollgCntr" in signal.name:  # counter计数
                initial_value = counter
                framebox.signal(signal.name).phys = initial_value
            else:
                framebox.signal(signal.name).phys = 0

        # #给CRC信号赋值
        for frame in framebox.frames():
            print("Sending frame", frame)
            data = frame.data
            print_pdata(data)
            crc_result_1 = crc8_sae_j1850(data[0:8])
            framebox.signal("EPS_4_CRC1").phys = crc_result_1
            crc_result_2 = crc8_sae_j1850(data[8:16])
            framebox.signal("EPS_4_CRC2").phys = crc_result_2
            crc_result_3 = crc8_sae_j1850(data[16:24])
            framebox.signal("EPS_4_CRC3").phys = crc_result_3
            crc_result_4 = crc8_sae_j1850(data[24:32])
            framebox.signal("EPS_4_CRC4").phys = crc_result_4
            crc_result_5 = crc8_sae_j1850(data[32:40])
            framebox.signal("EPS_4_CRC5").phys = crc_result_5
    ######################################################################################
    ch_message_list = [
        "SAS_1",
        "ONEBOX_3",
        "VCU_COM_10",
        "ONEBOX_1",
        "VCU_ONEBOX_11",
        "VCU_ADCC_12",
        "ACU_3",
        "ACU_2",
        "ONEBOX_4",
        "ONEBOX_5",
        "EPS_1",
        "EPS_4",
    ]
    if message_name not in ch_message_list:
        print("message_name名称为：", message_name)
        print("message名称为：", message)
        for signal in message.signals():
            initial_value = 0  # random.randint(0, 1)  # 获取 0 到 1 之间的随机数
            # print('随机数值为：', initial_value)
            framebox.signal(signal.name).phys = initial_value  # 为信号设置随机值
        # for frame in framebox.frames():
        #     print('Sending frame', frame)
        #     data = frame.data
        #     print_pdata(data)
        #     crc_result = crc8_sae_j1850(data)
        # framebox.signal('ACU_2_CRC1').phys =  crc_result
        # print('data数据为：',data)

        # data
        # slice1= data[:8]
        # crc8_sae_j1850(slice1)
        # slice2 = data[8:]
        # crc8_sae_j1850(slice2)
        # slice1.append(slice2,inplace=True)
    return framebox


def ping_loop(ch, db):
    # 定义while 周期计数值
    counter = 0
    # 定义周期10ms周期计数值
    counter_10ms = 0
    # 定义周期20ms周期计数值
    counter_20ms = 0
    # 定义周期100ms周期计数值
    counter_100ms = 0

    # 定义要发送的消息及其周期
    period_to_messages = {
        0.01: [
            "ACU_2",
            "ACU_3",
            "EPS_1",
            "EPS_4",
            "ONEBOX_1",
            "ONEBOX_5",
            "SAS_1",
            "VCU_ADCC_12",
            "VCU_COM_10",
            "VCU_ONEBOX_11",
        ],
        0.02: ["EPB_R_1", "EPS_3", "ONEBOX_3", "ONEBOX_4"],
        0.1: ["ONEBOX_2_G", "VCU_1_G", "VCU_2_G", "VCU_3_G", "VCU_4_G"],
    }
    while True:  # 无限循环发送消息：
        counter = counter + 1  # 统计while循环执行次数

        # 周期为10ms的在这里循环发送
        if counter % 1 == 0:
            counter_10ms += 1  # 用于计算周期为10ms报文的counter信号值
            if counter_10ms > 14:
                counter_10ms = 0

            message_list = period_to_messages[0.01]
            # 遍历键值内容
            for message_name in message_list:
                framebox = kvadblib.FrameBox(db)  # 为每个消息创建新的 FrameBox 对象
                framebox.add_message(message_name)  # 添加消息到 FrameBox
                set_signal_values(framebox, message_name, db, counter_10ms)  # 调用设置信号值的函数

                for frame in framebox.frames():
                    print("Sending frame", frame)
                    data = frame.data
                    print_pdata(data)
                    # ch.writeWait(frame, timeout=5000)
                    ch.write(frame)

        # 周期为20ms的在这里循环发送
        if counter % 2 == 0:
            counter_20ms += 1  # 用于计算周期为20ms报文的counter信号值
            if counter_20ms > 14:
                counter_20ms = 0

            message_list = period_to_messages[0.02]
            # 遍历键值内容
            for message_name in message_list:
                framebox = kvadblib.FrameBox(db)  # 为每个消息创建新的 FrameBox 对象
                framebox.add_message(message_name)  # 添加消息到 FrameBox
                set_signal_values(framebox, message_name, db, counter_20ms)  # 调用设置信号值的函数

                for frame in framebox.frames():
                    print("Sending frame", frame)
                    # ch.writeWait(frame, timeout=5000)
                    ch.write(frame)

        # 周期为100ms的在这里循环发送
        if counter % 10 == 0:
            counter_100ms += 1  # 用于计算周期为100ms报文的counter信号值
            if counter_100ms > 14:
                counter_100ms = 0

            message_list = period_to_messages[0.1]
            # 遍历键值内容
            for message_name in message_list:
                framebox = kvadblib.FrameBox(db)  # 为每个消息创建新的 FrameBox 对象
                framebox.add_message(message_name)  # 添加消息到 FrameBox
                set_signal_values(framebox, message_name, db, counter_100ms)  # 调用设置信号值的函数

                for frame in framebox.frames():
                    print("Sending frame", frame)
                    # ch.writeWait(frame, timeout=5000)
                    ch.write(frame)

        time.sleep(0.005)


def main(argv=None):
    # 主函数
    db_CH = kvadblib.Dbc(filename="CH.dbc")  # 使用 kvadblib.Dbc 类创建一个数据库对象 db，它将加载并解析指定的 .dbc 文件
    print("DBC数据：")

    # # 打开 CAN FD 通道0
    # ch0 = canlib.openChannel(
    #     0,
    #     flags=canlib.Open.CAN_FD,
    #     bitrate=fd_bitrates['500k_80p'.upper()],
    #     data_bitrate=fd_bitrates['2M_80p'.upper()],
    # )
    # ch0.setBusOutputControl(canlib.canDRIVER_NORMAL) #设置通道输出控制：
    # ch0.busOn() #激活 CAN 总线：

    # 打开 CAN FD 通道1
    ch1 = canlib.openChannel(
        1,
        flags=canlib.Open.CAN_FD,
        bitrate=fd_bitrates["500k_80p".upper()],
        data_bitrate=fd_bitrates["2M_80p".upper()],
    )
    ch1.setBusOutputControl(canlib.canDRIVER_NORMAL)  # 设置通道输出控制：
    ch1.busOn()  # 激活 CAN 总线：

    ping_loop(ch=ch1, db=db_CH)


if __name__ == "__main__":
    # 脚本入口点
    main()
