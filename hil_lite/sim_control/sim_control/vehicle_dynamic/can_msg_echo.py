"""canfd_sample.py -- Send a few frames using CAN FD

This script uses canlib.canlib to send some frames using the CAN FD standard
with different bitrates.

It requires two connected CANlib channels capable of CAN FD.

"""
import argparse
import os
from canlib import Frame, canlib, kvadblib


def main(channel: int):
    dbc_root = os.path.join(
        os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "data", "dbc"
    )

    print(dbc_root)

    db_CH = kvadblib.Dbc(
        filename=os.path.join(dbc_root, "BEV_E0X_OT_Car_ADCC_CH_V4.0_Draft_202402281627.dbc")
    )
    db_DA = kvadblib.Dbc(
        filename=os.path.join(dbc_root, "BEV_E0X_OT_Car_ADCC_DA_V4.0_Draft_202402281627.dbc")
    )

    # Get clock frequency of device(s).
    clk_freq = canlib.ChannelData(channel).clock_info.frequency()

    devic_bitrate = canlib.busparams.calc_busparamstq(
        target_bitrate=500000,
        target_sample_point=80,
        target_sync_jump_width=20,
        clk_freq=clk_freq,
        prescaler=2,
    )

    data_bitrate = canlib.busparams.calc_busparamstq(
        target_bitrate=2000000,
        target_sample_point=80,
        target_sync_jump_width=20,
        clk_freq=clk_freq,
        target_prop_tq=0,
        prescaler=2,
    )

    # Reopen the two channels as CAN FD, this time with bitrate 500K 80P and
    # data bitrate 2M 80P.
    ch0 = canlib.openChannel(
        channel,
        flags=canlib.Open.CAN_FD,
        bitrate=devic_bitrate,
        data_bitrate=data_bitrate,
    )
    ch0.setBusOutputControl()
    ch0.busOn()

    while True:
        frame = ch0.read(timeout=-1)
        try:
            bmsg = db_DA.interpret(frame)
        except kvadblib.KvdNoMessage:
            print(f"<<< No message found for frame with id {frame.id} >>>")

        if not bmsg._message.dlc == bmsg._frame.dlc:
            print(
                "<<< Could not interpret message because DLC does not match for"
                f" frame with id {frame.id} >>>"
            )
            print(f"\t- DLC (database): {bmsg._message.dlc}")
            print(f"\t- DLC (received frame): {bmsg._frame.dlc}")

        msg = bmsg._message

        if frame.id == 325:
            print("┏", msg.name)

            if msg.comment:
                print("┃", f'"{msg.comment}"')

            for bsig in bmsg:
                print("┃", bsig.name + ":", bsig.value, bsig.unit)

            print("┗")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Receive some messages using CAN FD and echo to stdout."
    )
    parser.add_argument(
        "channel",
        type=int,
        default=0,
        nargs="?",
        help="The channel to receive messages.",
    )
    args = parser.parse_args()

    main(args.channel)
