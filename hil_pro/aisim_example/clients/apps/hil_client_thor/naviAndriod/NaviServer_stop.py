import socket
import yaml
from payload_struct import *
import subprocess

ANDROID_IP = "172.16.30.139"   # ⚠️ Android 局域网 IP
ANDROID_PORT = 52005
SERVER_PORT = 52006        # Server 监听端口

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(("0.0.0.0", SERVER_PORT))
# sock.bind(("172.16.30.146", SERVER_PORT))

def build_stop_navi_message():
    msg = Message(
        command="stopNavi",
        timestamp = int(time.time()),
        payload=None
    )
    return msg.to_json()

def stop_navi() -> str:
    msg_json = build_stop_navi_message()
    sock.sendto(msg_json.encode("utf-8"), (ANDROID_IP, ANDROID_PORT))
    data, addr = sock.recvfrom(4096)
    return  ResponseMsg.is_success(data)

# def stop_navi() -> bool:
#     """
#     发送停止导航请求
#     """
#     msg_json = build_stop_navi_message()

#     with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
#         sock.bind(("172.16.30.146", SERVER_PORT))
#         sock.sendto(msg_json.encode("utf-8"), (ANDROID_IP, ANDROID_PORT))
#         data, addr = sock.recvfrom(4096)
#         return ResponseMsg.is_success(data)
    

if __name__ == "__main__":
    print("ready to 导航停止")

    subprocess.run([
        "/home/sensetime/ws/tools/platform-tools/adb",
        "-s", "172.16.30.139:45805",
        "shell", "am", "force-stop",
        "com.pateonavi.naviapp"
    ])

    navi_stop_flag = stop_navi()
    if navi_stop_flag:
        print("导航停止")
    else:
        print("导航未停止成功")