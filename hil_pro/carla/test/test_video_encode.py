import av
import av.packet
import av.video
import cv2
import os


from typing import List


def test_encode(filename):
    cap = cv2.VideoCapture(filename)
    fps = cap.get(cv2.CAP_PROP_FPS)
    width = int(cap.get(cv2.CAP_PROP_FRAME_WIDTH))
    height = int(cap.get(cv2.CAP_PROP_FRAME_HEIGHT))

    # output
    out_file = os.path.join(os.path.dirname(os.path.dirname(__file__)), "output", "o1.hevc")
    output = av.open(out_file, mode="w")
    stream: av.video.stream.VideoStream = output.add_stream("hevc", rate=25)
    stream.width = width
    stream.height = height
    stream.pix_fmt = "yuv420p"
    default_gop = stream.gop_size
    stream.gop_size = 12
    stream.codec_context.options = {
        "level": "123",  # 设置编码器的级别
        "bf": "0",  # 设置 B 帧为 0，即不使用 B 帧，B帧 decode 需要依赖后帧
        "color_primaries": "bt709",  # 设置色彩基准
        "color_trc": "bt709",  # 设置色调映射
        "colorspace": "bt709",  # # 设置色彩空间
    }

    i = 0
    while cap.isOpened():
        ret, frame = cap.read()
        if not ret:
            break

        frame = cv2.resize(frame, (1152, 720))

        av_frame = av.VideoFrame.from_ndarray(frame, format="rgb24")
        av_frame.reformat(width, height)
        packets: List[av.packet.Packet] = stream.encode(av_frame)

        buffer = bytes()
        for pkt in packets:
            buffer += bytes(pkt)
            output.mux(pkt)

        print(f"frame {i}: {frame.nbytes} -> {len(buffer)}")

        i += 1

    i = 0
    for pkt in stream.encode():
        data = bytes(pkt)
        print(f"last pkt {i}: {len(data)}")
        i += 1

    output.close()
    cap.release()

    print(f"default_gop: {default_gop}")


if __name__ == "__main__":
    file = "input/front_camera_fov195.hevc"
    test_encode(file)
