import pyfmi
from pyfmi import load_fmu

import socket
import struct
import platform

g_current_time = 0

#FMU value references
VR_CHASSIS_SPEED = 4
VR_CHASSIS_LONGITUDINAL_ACCELERATION = 5
VR_CHASSIS_LATERAL_ACCELERATION = 6
VR_CHASSIS_ROLL_ANGLE = 7
VR_CHASSIS_PITCH_ANGLE = 8
VR_CHASSIS_YAW_ANGLE = 9
VR_CHASSIS_POSITION_X = 10
VR_CHASSIS_POSITION_Y = 11
VR_CHASSIS_POSITION_Z = 12

VR_WHEEL_ROTATION_SPEED = 13
VR_WHEEL_ANGULAR_POSITION = 14

VR_WHEEL_FRONT_LEFT_X = 15
VR_WHEEL_FRONT_LEFT_Y = 16
VR_WHEEL_FRONT_LEFT_Z = 17

VR_WHEEL_FRONT_RIGHT_X = 18
VR_WHEEL_FRONT_RIGHT_Y = 19
VR_WHEEL_FRONT_RIGHT_Z = 20

VR_WHEEL_REAR_LEFT_X = 21
VR_WHEEL_REAR_LEFT_Y = 22
VR_WHEEL_REAR_LEFT_Z = 23

VR_WHEEL_REAR_RIGHT_X = 24
VR_WHEEL_REAR_RIGHT_Y = 25
VR_WHEEL_REAR_RIGHT_Z = 26

# UDP signals
DO_STEP_SIGNAL = 100
STEP_FINISHED_SIGNAL = 101
FMU_DATA_SIGNAL = 102
SIMULATION_TIME_SIGNAL = 103
RESET_FMU_SIGNAL = 104


def udp_server(host='localhost', port=8895):
    global g_model, g_current_time
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((host, port))
    print(f"Server listening on {host}:{port}")

    while True:
        # Receive data from VDI
        data, addr = sock.recvfrom(1024)
        data_len = len(data)

        if data_len < 12:
             print(f"Unexpected data length: {data_len} bytes from {addr}")
             continue
        try:
            signal_type, received_value = struct.unpack('=Id', data[:12])
            if signal_type == DO_STEP_SIGNAL:
                do_step(received_value, sock, addr)
            elif signal_type == RESET_FMU_SIGNAL:
                g_model.reset()
                g_current_time = 0
            else:
                g_model.set_real(signal_type, received_value)

            print(f"Received signal type: {signal_type}, value: {received_value}")
        except struct.error as e:
            print(f"Struct unpack error: {e}")


def do_step(step_size, socket, address):
    global g_current_time

    # send back simulation time
    simulation_time = struct.pack('=Id', SIMULATION_TIME_SIGNAL, g_current_time)
    socket.sendto(simulation_time, address)
    g_model.do_step(g_current_time, step_size)
    g_current_time = g_current_time + step_size

    # Extract outputs from FMU
    send_fmu_outputs(socket, address)

    # notify VDI that step finished
    step_finished = struct.pack('=I', STEP_FINISHED_SIGNAL)
    socket.sendto(step_finished, address)


def send_fmu_outputs(socket, address):
    global g_model

    # extract FMU data
    values = [
        FMU_DATA_SIGNAL,
        *g_model.get_real(VR_CHASSIS_SPEED),
        *g_model.get_real(VR_CHASSIS_LONGITUDINAL_ACCELERATION),
        *g_model.get_real(VR_CHASSIS_LATERAL_ACCELERATION),
        *g_model.get_real(VR_CHASSIS_YAW_ANGLE),
        *g_model.get_real(VR_CHASSIS_PITCH_ANGLE),
        *g_model.get_real(VR_CHASSIS_ROLL_ANGLE),
        *g_model.get_real(VR_CHASSIS_POSITION_X),
        *g_model.get_real(VR_CHASSIS_POSITION_Y),
        *g_model.get_real(VR_CHASSIS_POSITION_Z),
        *g_model.get_real(VR_WHEEL_ROTATION_SPEED),
        *g_model.get_real(VR_WHEEL_ANGULAR_POSITION),
        *g_model.get_real(VR_WHEEL_FRONT_LEFT_X),
        *g_model.get_real(VR_WHEEL_FRONT_LEFT_Y),
        *g_model.get_real(VR_WHEEL_FRONT_LEFT_Z),
        *g_model.get_real(VR_WHEEL_FRONT_RIGHT_X),
        *g_model.get_real(VR_WHEEL_FRONT_RIGHT_Y),
        *g_model.get_real(VR_WHEEL_FRONT_RIGHT_Z),
        *g_model.get_real(VR_WHEEL_REAR_LEFT_X),
        *g_model.get_real(VR_WHEEL_REAR_LEFT_Y),
        *g_model.get_real(VR_WHEEL_REAR_LEFT_Z),
        *g_model.get_real(VR_WHEEL_REAR_RIGHT_X),
        *g_model.get_real(VR_WHEEL_REAR_RIGHT_Y),
        *g_model.get_real(VR_WHEEL_REAR_RIGHT_Z)
    ]

    # Send it to
    packet = struct.pack('=Iddddddddddddddddddddddd', *values)
    socket.sendto(packet, address)


if __name__ == "__main__":
    fmu_path = ""
    if platform.system() == "Windows":
        fmu_path = "windows/aisim_simple_car_fmu.fmu"
    elif platform.system() == "Linux":
        fmu_path = "Linux/aisim_simple_car_fmu.fmu"
    else:
        print("This system is neither Windows nor Linux.")

    g_model = load_fmu(fmu_path)

    udp_server()