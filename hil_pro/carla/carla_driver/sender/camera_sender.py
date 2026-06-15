import av.packet
import av.video
import zmq
import numpy as np
import av
from typing import List, Optional
from .base_sender import BaseSender
from .sender_config import CameraSenderConfig
from carla_driver.camera_image import RawData, TopicRawData, CameraHeader

from carla_driver.sensors.sensor_config import CameraSensorConfig


class Encoder:
    def __init__(self, config: CameraSensorConfig) -> None:
        self._config = config

        output = av.open("pipe:", "w", format="rawvideo")
        # output = av.open(f"{config.camera_name}.hevc", mode="w")
        stream: av.video.stream.VideoStream = output.add_stream("hevc", rate=25)
        stream.width = config.width
        stream.height = config.height
        stream.pix_fmt = "yuv420p"
        stream.gop_size = 12
        stream.codec_context.options = {
            "level": "123",  # 设置编码器的级别
            "bf": "0",  # 设置 B 帧为 0，即不使用 B 帧
            "color_primaries": "bt709",  # 设置色彩基准
            "color_trc": "bt709",  # 设置色调映射
            "colorspace": "bt709",  # 设置色彩空间,
            "preset": "ultrafast",  # 超快预设
            "tune": "zerolatency",  # 调优为零延迟
        }

        self._container = output
        self._stream = stream

    def encoder(self, data: Optional[bytes]):
        if data is None:
            self._stream.encode()
            return

        frame_np = np.frombuffer(data, np.uint8).reshape(
            (self._config.origin_height, self._config.origin_width, 3)
        )
        av_frame = av.VideoFrame.from_ndarray(frame_np, format="rgb24")
        av_frame.reformat(self._config.width, self._config.height)
        packets: List[av.packet.Packet] = self._stream.encode(av_frame)

        buffer = bytes()
        for pkt in packets:
            buffer += bytes(pkt)
            # self._container.mux(pkt)

        return buffer

    def __del__(self):
        self._container.close()


class CameraSender(BaseSender):
    def __init__(self, config: CameraSenderConfig, sensor_config: CameraSensorConfig) -> None:
        super().__init__(config.name)
        self._zmq_context = zmq.Context(2)

        if config.ip != "0.0.0.0":
            sub_addr = f"tcp://{config.ip}:{config.port}"
            self._zmq_sub = self._zmq_context.socket(zmq.SUB)
            self._zmq_sub.setsockopt(zmq.SUBSCRIBE, b"")
            self._zmq_sub.setsockopt(zmq.IMMEDIATE, 1)
            self._zmq_sub.setsockopt(zmq.LINGER, 0)
            self._zmq_sub.setsockopt(zmq.RCVTIMEO, -1)
            self._zmq_sub.connect(sub_addr)
            print("init zmq sub in " + sub_addr)

        self._zmq_pub = self._zmq_context.socket(zmq.PUB)
        self._zmq_pub.setsockopt(zmq.LINGER, 0)
        self._zmq_pub.setsockopt(zmq.SNDHWM, 1)
        pub_addr = f"tcp://*:{config.port}"
        print(self._topic_name + " bind zmq pub to " + pub_addr)
        self._zmq_pub.bind(pub_addr)

        self.encoder = Encoder(sensor_config)

        self._offset_ns = 0
        self._is_ready = True

    def Send(self, data: Optional[RawData]) -> None:
        if data is None:
            self.encoder.encoder(None)
            return
        dt = data.data
        c_offset = 0
        buffer = bytes()
        header = CameraHeader()
        header.unpack_from(dt, c_offset)
        header.exposure_time_ns += self._offset_ns
        header.send_time_ns += self._offset_ns

        c_offset += header.sizeof()
        img_data = self.encoder.encoder(dt[c_offset:])
        header.data_len = len(img_data)

        if len(img_data) > 0:
            buffer += header.pack()
            buffer += img_data

            self._zmq_pub.send(buffer)
