import time
from canlib import canlib, kvadblib
import argparse
import random
import threading

# 定义预设的 CAN FD 位速率
fd_bitrates = {x.name.replace("BITRATE_", ""): x for x in canlib.BitrateFD}

# def parse_args(argv):
#     # 创建命令行参数解析器
#     parser = argparse.ArgumentParser(
#         description="Send CAN FD message based on a database.",
#         formatter_class=argparse.ArgumentDefaultsHelpFormatter,
#     )
#     # 添加命令行参数
#     parser.add_argument(
#         'channel', type=int, default=0, nargs='?', help=("The channel to send messages on.")
#     )
#     parser.add_argument(
#         '--fdbitrate', '-f', default=['500k_80p', '2M_80p'], nargs=2,
#         help=("CAN FD arbitration and data bitrate pair (e.g. -f 500k_80p 1M_80p), two of " + ', '.join(fd_bitrates.keys()))
#     )
#     parser.add_argument(
#         '--db', default="DA.dbc", help=("The database file to base messages on.")
#     )
#     return parser.parse_args()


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
    # message=FLZCU_1
    LHTurnlightSts = 0  # 默认值0: Not active
    RHTurnlightSts = 0  # 默认值0: Not active
    FL_SeatOccupiedSts = 1  # 默认值1: Active
    HoodSts = 0  # 默认值0: Close
    LHFdoorSts = 0  # 默认值0: Close
    LHTurnSW = 0  # 默认值0: Off
    RHTurnSW = 0  # 默认值0: Off
    HazardLightSW = 0  # 默认值0: Off
    LHFSeatBeltSW = 1  # 默认值1: Active
    DirectionIndLeft = 0  # 默认值0: Close
    DirectionIndRight = 0  # 默认值0: Close
    FL_SeatBeltFaultStatus = 0  # 默认值0: No fault

    # message=FLZCU_9
    FLZCU_2_PowerMode = 2  # 默认值2: On

    # message=FLZCU_12
    FLZCU_FrontWiperWipingStatus = 0  # 默认值0: Off

    # message=RZCU_2
    LHRdoorSts = 0  # 默认值0: Close

    # message=FRZCU_1
    RHFdoorSts = 0  # 默认值0: Close
    RHRdoorSts = 0  # 默认值0: Close

    # 这个函数用于设置消息中信号的值
    message = db.get_message_by_name(message_name)
    print("=" * 40)
    print("message_name名称为：", message_name)
    print("message名称为：", message)

    ##########FLZCU_1报文信号赋值##############################################################################
    if message_name == "FLZCU_1":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "FL_SeatOccupiedSts":  # 数据来源:聿栋逻辑赋值
                initial_value = FL_SeatOccupiedSts
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "LHFSeatBeltSW":  # 数据来源:聿栋逻辑赋值
                initial_value = LHFSeatBeltSW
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
            framebox.signal("FLZCU_1_CRC").phys = crc_result_1
            # print('data数据为：',data)

    ##########FLZCU_2报文信号赋值##############################################################################
    if message_name == "FLZCU_2":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "FLZCU_2_PowerMode":  # 数据来源:聿栋逻辑赋值
                initial_value = FLZCU_2_PowerMode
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
            framebox.signal("FLZCU_2_CRC").phys = crc_result_1
            # print('data数据为：',data)
    ##########FLZCU_12报文信号赋值##############################################################################
    if message_name == "FLZCU_12":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "FLZCU_FrontWiperWipingStatus":
                initial_value = FLZCU_FrontWiperWipingStatus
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
            framebox.signal("FLZCU_12_CRC").phys = crc_result_1

    ##########RZCU_2报文信号赋值##############################################################################
    if message_name == "RZCU_2":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "LHRdoorSts":
                initial_value = LHRdoorSts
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
            framebox.signal("RZCU_2_CRC").phys = crc_result_1

    ##########FRZCU_1报文信号赋值##############################################################################
    if message_name == "FRZCU_1":
        for signal in message.signals():
            print("信号名称为：", signal.name)
            ####################################
            if signal.name == "RHFdoorSts":
                initial_value = RHFdoorSts
                framebox.signal(signal.name).phys = initial_value
            if signal.name == "RHRdoorSts":
                initial_value = RHRdoorSts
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
            framebox.signal("FRZCU_1_CRC").phys = crc_result_1

    ######################################################################################
    ch_message_list = ["FLZCU_1", "FLZCU_2", "FLZCU_12", "RZCU_2", "FRZCU_1"]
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

    return framebox


def ping_loop(ch, db):
    # 定义while 周期计数值
    counter = 0
    # 定义周期10ms周期计数值
    counter_10ms = 0
    # 定义周期20ms周期计数值
    counter_20ms = 0
    # 定义周期50ms周期计数值
    counter_50ms = 0
    # 定义周期100ms周期计数值
    counter_100ms = 0
    # 定义周期500ms周期计数值
    counter_500ms = 0
    # 定义周期1000ms周期计数值
    counter_1000ms = 0
    # 定义周期5000ms周期计数值
    counter_5000ms = 0
    # 定义周期30000ms周期计数值
    counter_30000ms = 0

    # 定义要发送的消息及其周期
    period_to_messages = {
        0.01: ["CSA_1"],
        0.02: ["CSA_2", "FLZCU_1", "FLZCU_2", "FRZCU_1", "PDC_1", "RZCU_2"],
        0.05: ["ASU_2", "BNCM_4", "FLZCU_10", "MFS_2"],
        0.1: [
            "ASU_1",
            "CDU_2",
            "FLCR_1",
            "FLCR_2",
            "FLZCU_12",
            "FLZCU_9",
            "FRCR_1",
            "FRCR_2",
            "ICC_COM_1",
            "ICC_COM_16",
            "ICC_DA_15",
            "PPMID_1",
            "RLCR_1",
            "RLCR_2",
            "RRCR_1",
            "RRCR_2",
            "RZCU_7",
            "TMS_1",
            "VCC_1",
        ],
        0.5: ["BMS_2_G", "BMS_3_G", "ICC_COM_8"],
        1: ["PDC_2"],
        5: ["PDC_3"],
        30: ["FCM_FVSync"],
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

        # 周期为50ms的在这里循环发送
        if counter % 5 == 0:
            counter_50ms += 1  # 用于计算周期为20ms报文的counter信号值
            if counter_50ms > 14:
                counter_50ms = 0

            message_list = period_to_messages[0.05]
            # 遍历键值内容
            for message_name in message_list:
                framebox = kvadblib.FrameBox(db)  # 为每个消息创建新的 FrameBox 对象
                framebox.add_message(message_name)  # 添加消息到 FrameBox
                set_signal_values(framebox, message_name, db, counter_50ms)  # 调用设置信号值的函数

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

        # 周期为500ms的在这里循环发送
        if counter % 50 == 0:
            counter_500ms += 1  # 用于计算周期为500ms报文的counter信号值
            if counter_500ms > 14:
                counter_500ms = 0

            message_list = period_to_messages[0.5]
            # 遍历键值内容
            for message_name in message_list:
                framebox = kvadblib.FrameBox(db)  # 为每个消息创建新的 FrameBox 对象
                framebox.add_message(message_name)  # 添加消息到 FrameBox
                set_signal_values(framebox, message_name, db, counter_500ms)  # 调用设置信号值的函数

                for frame in framebox.frames():
                    print("Sending frame", frame)
                    # ch.writeWait(frame, timeout=5000)
                    ch.write(frame)

        # 周期为1000ms的在这里循环发送
        if counter % 100 == 0:
            counter_1000ms += 1  # 用于计算周期为1000ms报文的counter信号值
            if counter_1000ms > 14:
                counter_1000ms = 0

            message_list = period_to_messages[1]
            # 遍历键值内容
            for message_name in message_list:
                framebox = kvadblib.FrameBox(db)  # 为每个消息创建新的 FrameBox 对象
                framebox.add_message(message_name)  # 添加消息到 FrameBox
                set_signal_values(framebox, message_name, db, counter_1000ms)  # 调用设置信号值的函数

                for frame in framebox.frames():
                    print("Sending frame", frame)
                    # ch.writeWait(frame, timeout=5000)
                    ch.write(frame)

        # 周期为5000ms的在这里循环发送
        if counter % 500 == 0:
            counter_5000ms += 1  # 用于计算周期为5000ms报文的counter信号值
            if counter_5000ms > 14:
                counter_5000ms = 0

            message_list = period_to_messages[5]
            # 遍历键值内容
            for message_name in message_list:
                framebox = kvadblib.FrameBox(db)  # 为每个消息创建新的 FrameBox 对象
                framebox.add_message(message_name)  # 添加消息到 FrameBox
                set_signal_values(framebox, message_name, db, counter_5000ms)  # 调用设置信号值的函数

                for frame in framebox.frames():
                    print("Sending frame", frame)
                    # ch.writeWait(frame, timeout=5000)
                    ch.write(frame)

        # 周期为30000ms的在这里循环发送
        if counter % 3000 == 0:
            counter_30000ms += 1  # 用于计算周期为30000ms报文的counter信号值
            if counter_30000ms > 14:
                counter_30000ms = 0

            message_list = period_to_messages[5]
            # 遍历键值内容
            for message_name in message_list:
                framebox = kvadblib.FrameBox(db)  # 为每个消息创建新的 FrameBox 对象
                framebox.add_message(message_name)  # 添加消息到 FrameBox
                set_signal_values(framebox, message_name, db, counter_30000ms)  # 调用设置信号值的函数

                for frame in framebox.frames():
                    print("Sending frame", frame)
                    # ch.writeWait(frame, timeout=5000)
                    ch.write(frame)

        time.sleep(0.006)


def main(argv=None):
    # 主函数
    # args = parse_args(argv)
    db_DA = kvadblib.Dbc(filename="DA.dbc")  # 使用 kvadblib.Dbc 类创建一个数据库对象 db，它将加载并解析指定的 .dbc 文件
    print("DBC数据：")

    # # 打开 CAN FD 通道0
    # ch = canlib.openChannel(
    #     args.channel,
    #     flags=canlib.Open.CAN_FD,
    #     bitrate=fd_bitrates[args.fdbitrate[0].upper()],
    #     data_bitrate=fd_bitrates[args.fdbitrate[1].upper()],
    # )
    # ch.setBusOutputControl(canlib.canDRIVER_NORMAL) #设置通道输出控制：
    # ch.busOn() #激活 CAN 总线：

    # 打开 CAN FD 通道0
    ch0 = canlib.openChannel(
        0,
        flags=canlib.Open.CAN_FD,
        bitrate=fd_bitrates["500k_80p".upper()],
        data_bitrate=fd_bitrates["2M_80p".upper()],
    )
    ch0.setBusOutputControl(canlib.canDRIVER_NORMAL)  # 设置通道输出控制：
    ch0.busOn()  # 激活 CAN 总线：

    ping_loop(ch=ch0, db=db_DA)


if __name__ == "__main__":
    # 脚本入口点
    main()
