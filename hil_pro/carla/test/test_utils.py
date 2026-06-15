import carla_driver.utils as u


def test_hash_string():
    cases = [
        "center_camera_fov30",
        "center_camera_fov120",
        "rear_camera",
        "left_front_camera",
        "left_rear_camera",
    ]

    for s in cases:
        hash_val = u.hash_string(s)
        print(hash_val)


def test_crc32():
    data = bytes([0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0])

    crc = u.calc_block_crc32(data)
    assert crc == 0xCD78EBCA

    print(f"crc32 = {crc:08X}")


test_hash_string()

test_crc32()
