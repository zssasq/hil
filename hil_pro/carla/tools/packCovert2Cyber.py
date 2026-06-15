import os
import av
from tools.v2_pb2 import Frame
from io import BytesIO
from cyber_record.record import Record
import argparse
codec = av.CodecContext.create("hevc", "r")


def PIL2bytes(im):
    '''PIL转二进制

    :param im: PIL图像，PIL.Image
    :return: bytes图像
    '''
    bytesIO = BytesIO()
    im = im.convert("RGB")
    im.save(bytesIO, format='JPEG')
    return bytesIO.getvalue()

def convertH265Inpack(filePath):
    fileSize = os.path.getsize(filePath)
    cyberfilePath = filePath.split('.pack')[0] + '.cyber'
    print('start parsing')
    seekindex = 4
    frameIndex = 0

    convert_msgs = {}
    with open(filePath, "rb") as f:
      with Record(cyberfilePath, mode='w') as wrecord:
            while(seekindex < fileSize):
                f.seek(seekindex)
                if(frameIndex == 0):
                    frameSize = int.from_bytes(f.read(4), "little")
                    f.seek(seekindex + 4)
                    frameBytes =  f.read(frameSize)
                    frame = Frame()
                    frame.ParseFromString(frameBytes)
                    seekindex += 4 + frameSize
                    f.seek(seekindex)
                    dataTatalSize = int.from_bytes(f.read(4), "little")
                    seekindex += 4 + dataTatalSize
                else:
                    lengthBytes = f.read(4)
                    frameSize = int.from_bytes(lengthBytes, "little")
                    seekindex += 4
                    f.seek(seekindex)
                    frame = Frame()
                    frameBytes =  f.read(frameSize)
                    frame.ParseFromString(frameBytes)
                    seekindex += frameSize
                    f.seek(seekindex)
                    totalSizeBytes = f.read(4)
                    dataTatalSize = int.from_bytes(totalSizeBytes, "little")
                    msg_name = frame.data_list.data_descriptor[0].message_name
                    if msg_name in [
                        "enc_front_main",
                        "enc_front_wide",
                        "enc_fish_front",
                        "enc_fish_left",
                        "enc_fish_rear",
                        "enc_fish_right",
                        "enc_rear_main"
                    ]:
                        if msg_name in convert_msgs:
                            convert_msgs[msg_name] += 1
                        else:
                            convert_msgs[msg_name] = 1
                        
                        f.seek(seekindex + 4)
                        dataSize = int.from_bytes(f.read(4), "little")
                        f.seek(seekindex + 8)
                        codec.parse(f.read(dataSize))
                        packets = codec.parse()
                        for packet in packets:
                            frames = codec.decode(packet)
                            for vframe in frames:
                                image = vframe.to_image()
                                imageBytes = PIL2bytes(image)
                                frame.data_list.data_descriptor[0].proto[0].data = imageBytes
                        if(len(packets) == 0):
                            f.seek(seekindex + 4)
                            bytes1 = f.read(dataTatalSize)
                            if(dataTatalSize > 0):
                                frame.data_list.data_descriptor[0].proto[0].data = bytes1
                    else:
                        f.seek(seekindex + 8)
                        if(dataTatalSize > 0):
                            bytes1 = f.read(dataTatalSize -4)
                            frame.data_list.data_descriptor[0].proto[0].data = bytes1
                    wrecord.write(msg_name, frame, frame.time.time_stamp)
                    seekindex += 4 + dataTatalSize
                frameIndex += 1
    f.close()
    print("parse end")
    print('output path is:{}'.format(cyberfilePath))

    print(convert_msgs)

if __name__ == '__main__':

    "pip install cyber_record"
    "pip install av"

    parser = argparse.ArgumentParser(
        description='Process and analyze all modules data')
    parser.add_argument('--pack_file', type=str, help='input pack file path')
    args = parser.parse_args()
    convertH265Inpack(args.pack_file)