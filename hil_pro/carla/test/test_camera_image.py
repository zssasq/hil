import carla_driver.camera_image as im


def test_camera_header():

    camera_header = im.CameraHeader(
        idx=1,
        send_time_ns=12,
        exposure_time_ns=34,
        image_format=im.ImageFormat.RGB8,
        frame_type=im.FrameType.I,
        width=1080,
        height=720,
        data_len=0x9121,
        crc32=0xFFEE,
    )

    assert camera_header.size == 44
    assert camera_header.sizeof() == 44

    print(camera_header.inspect())
    assert (
        camera_header.pack()
        == b'\x00\x00\x01\x00\x00\x00\x00\x00\x00\x00\x0c\x00\x00\x00\x00\x00\x00\x00"\x00\x00\x00\x00\x00\x00\x00\x03\x028\x04\xd0\x02!\x91\x00\x00\x00\x00\x00\x00\xee\xff\x00\x00'
    )

    camera_header.sync.sync0 = 0xAA
    camera_header.sync.sync1 = 0xBB

    print(camera_header.inspect())
    assert (
        camera_header.pack()
        == b'\xaa\xbb\x01\x00\x00\x00\x00\x00\x00\x00\x0c\x00\x00\x00\x00\x00\x00\x00"\x00\x00\x00\x00\x00\x00\x00\x03\x028\x04\xd0\x02!\x91\x00\x00\x00\x00\x00\x00\xee\xff\x00\x00'
    )

    assert camera_header.width == 1080
    assert camera_header.height == 720
