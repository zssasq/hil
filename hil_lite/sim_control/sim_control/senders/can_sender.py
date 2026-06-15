import os
from typing import Any, Callable, Dict
from canlib import canlib, kvadblib
from threading import Thread

from sim_control.senders.base_sender import BaseSender, SenderConfig
from sim_control.vehicle_dynamic.CANMatirx import (
    DataID_dict,
    crc8_lut,
    chanle_config,
)

from sim_control.vehicle_dynamic import CANMatirx


class CanSernderConfig(SenderConfig):
    name: str
    channel: int
    dbc: str
    bitrate: str
    data_bitrate: str


class CanSender(BaseSender):
    FD_BITRATES = {x.name.replace("BITRATE_", ""): x for x in canlib.BitrateFD}

    def __init__(self, config: CanSernderConfig) -> None:
        super().__init__(config)
        project_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        self.dbc = kvadblib.Dbc(filename=os.path.join(project_root, config.dbc))
        self.channel: canlib.Channel = None

        self.counter = {10: 0, 20: 0, 100: 0, 500: 0, 1000: 0, 5000: 0, 30000: 0}
        self.period_config = chanle_config.get("period_" + config.name)
        self.fixed_data_config = chanle_config.get("fixeddata_" + config.name)

        self.framebox = self.framebox_init(self.dbc, self.fixed_data_config)

        self._recv_callback: Callable = None
        self._running = False
        self._work_thread: Thread = None

        self._is_open = False

    def set_recv_callback(self, callback: Callable) -> None:
        self._recv_callback = callback

    def framebox_init(self, dbc: kvadblib.Dbc, fixedvalue):
        framebox = kvadblib.FrameBox(dbc)
        for msg in dbc.messages():
            framebox.add_message(msg.name)
            for signal in msg:
                framebox.signal(signal.name).phys = 0

        for msg in fixedvalue:
            for sig in fixedvalue[msg]:
                framebox.signal(sig).phys = fixedvalue[msg][sig]
        return framebox

    def open(self) -> bool:
        config: CanSernderConfig = self.config
        self.channel = canlib.openChannel(
            config.channel,
            flags=canlib.Open.CAN_FD,
            bitrate=CanSender.FD_BITRATES[config.bitrate.upper()],
            data_bitrate=CanSender.FD_BITRATES[config.data_bitrate.upper()],
        )
        self.channel.setBusOutputControl(canlib.canDRIVER_NORMAL)
        self.channel.busOn()

        if self._recv_callback and not self._running:
            self._work_thread = Thread(name=f"CAN Recv {config.name}", target=self.recv_data)
            self._work_thread.start()

        self._is_open
        return True

    def close(self) -> bool:
        if self._work_thread and self._work_thread.is_alive():
            self._running = False
            self._work_thread.join()

        if self._is_open:
            self.channel.close()
            self.dbc.close()

        return True

    def interpret_frame(self, frame):
        return self.dbc.interpret(frame)

    def recv_data(self):
        self._running = True
        while self._running:
            try:
                frame = self.channel.read(timeout=1)
                self._recv_callback(frame)
            except canlib.CanNoMsg:
                # timeout, thread exit
                pass
            except kvadblib.KvdNoMessage:
                print(f"<<< No message found for frame with id {frame.id} >>>")

    def crc8_sae_j1850(self, data: bytes, message_name: str, i: int):
        crc = 0x00

        data_id = DataID_dict[message_name][i]
        data_id_l = (data_id >> 8) & 0xFF
        data_id_h = data_id & 0xFF

        crc = crc8_lut[crc ^ data_id_h]
        crc = crc8_lut[crc ^ data_id_l]

        pdata = data[8 * i : 8 * i + 8]
        for byte in pdata[1:]:
            crc = crc8_lut[crc ^ byte]

        crc = crc ^ 0x00
        data[8 * i] = crc
        return crc

    def send(self, data: Dict[str, Any]) -> bool:
        # 将 data 更新到 frame box 中
        for signame in data:
            self.framebox.signal(signame).phys = data[signame]

    def tick(self, t_ms: int) -> None:
        self._send_work(t_ms)
        self._updatecounter(t_ms)

    def _updatecounter(self, t_ms):
        for per in self.counter:
            if t_ms % per == 0:
                self.counter[per] += 1
                if self.counter[per] > 14:
                    self.counter[per] = 0

    def _send_work(self, t_ms):
        period_dict = self.period_config
        for t in period_dict:
            if t_ms % t == 0:
                for msg in period_dict[t]:
                    ## add counter
                    for sig_name in period_dict[t][msg]:
                        self.framebox.signal(sig_name).phys = self.counter[t]
                    ## add crc
                    for i in range(len(period_dict[t][msg])):
                        self.crc8_sae_j1850(self.framebox.message(msg)._frame.data, msg, i)

                    self.channel.write(self.framebox.message(msg)._frame)

    def __del__(self):
        self.close()
