from sim_control.libs.object_sensor.data_types import ObjectItem, Vector3D
from sim_control.libs.object_sensor.record_writer import RecordWriter
from sim_control.libs.object_sensor.record_reader import RecordReader

import time

record = RecordWriter()


def test_sensor_record():
    for i in range(3):
        data = ObjectItem(id=i, timestamp_ns=time.time_ns())
        print(data.timestamp_ns, data.id)
        record.record(data)

        vec = Vector3D(x=1.0 * i, y=1.1 * i)
        record.record(vec)

    print(record.filename)


def test_load_data():
    rec_reader = RecordReader(record.filename)
    rec_reader.open()
    for d in rec_reader:
        d_type = type(d)
        print(d_type)
    rec_reader.close()


def test_load_data1():
    rec_reader = RecordReader(record.filename)
    for d in rec_reader:
        d_type = type(d)
        print(d_type)
    rec_reader.close()


def test_load_data2():
    with RecordReader(record.filename) as rec_reader:
        for d in rec_reader:
            d_type = type(d)
            print(d_type)
