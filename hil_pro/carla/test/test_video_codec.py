import av
import sys

import av.video


def print_frame_info(video_path):
    # 打开视频文件
    container = av.open(video_path)

    stream = container.streams.video[0]

    # 遍历视频流的每一帧
    for frame in container.decode(video=0):  # 假设第一个流是视频流
        print(f"Frame {frame.index}:")
        print(f"  PTS: {frame.pts}, DTS: {frame.dts}")
        print(f"  Width: {frame.width}, Height: {frame.height}")
        print(f"  Format: {frame.format.name}")
        print(f"  Time: {frame.time:.4f}s")
        print(f"  Key frame: {frame.is_key_frame}")
        print(f"  Interlaced: {frame.is_interlaced}\n")


def test_codec(file_name):
    # 打开视频文件
    container = av.open(file_name)

    # 遍历视频流
    for stream in container.streams.video:
        codec_context = stream.codec_context

        # 获取编码信息
        codec_name = codec_context.name
        width = codec_context.width
        height = codec_context.height
        frame_rate = codec_context.framerate
        bit_rate = codec_context.bit_rate
        pix_fmt = codec_context.pix_fmt
        gop_size = codec_context.gop_size

        fps = stream.average_rate.numerator / stream.average_rate.denominator

        print(f"Codec Name: {codec_name}")
        print(f"Resolution: {width}x{height}")
        print(f"Frame Rate: {frame_rate}")
        print(f"FPS: {fps}")
        print(f"Bit Rate: {bit_rate}")
        print(f"Pixel Format: {pix_fmt}")
        print(f"Gop Size: {gop_size}")

        print(codec_context)


if __name__ == "__main__":
    if len(sys.argv) > 1:
        filename = sys.argv[1]
        test_codec(filename)
    else:
        print("No set file to args")
