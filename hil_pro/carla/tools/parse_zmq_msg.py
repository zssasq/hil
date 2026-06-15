import os
import av
from tools.v2_pb2 import Frame

codec = av.CodecContext.create("hevc", "r")


def data_save_to_file(data:bytearray, save_path):
    codec.parse(data)
    packets = codec.parse()
    for packet in packets:
        frames = codec.decode(packet)
        for vframe in frames:
            image = vframe.to_image()

            image.save(save_path)

   

def main(data_file: str, meta_file:str)->None:

    metas = []
    with open(meta_file, 'r+') as f:
        lines = [ l.strip().split(',')  for l in f.readlines()]

        for l in lines:
            metas.append([int(x) for x in l])

    f_index = 0
    with open(data_file, 'rb') as f, open("tmp/frame.txt", 'w+') as f_frame, open("tmp/frame.dat", 'wb') as f_frame_d:
        i = 0
        for meta in metas:
            l_t, l_f, l_d = meta

            frame = Frame()

            topic_b = f.read(l_t)
            frame_b = f.read(l_f)
            data_b = f.read(l_d)

            print(l_t, l_f, l_d, topic_b.decode())

            f_frame.write(frame_b.hex(sep=' ') + '\n')
            f_frame_d.write(frame_b)

            # data_save_to_file(data_b, f"tmp/{i}.jpg")
            i += 1



if __name__ == '__main__':
    main("tmp/test.dat", "tmp/test.meta")