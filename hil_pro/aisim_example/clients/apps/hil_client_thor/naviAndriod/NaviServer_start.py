import socket
import yaml
from payload_struct import *
import sys
import json
import subprocess
import time

ANDROID_IP = "172.16.30.139"   # ⚠️ Android 局域网 IP
ANDROID_PORT = 52005
SERVER_PORT = 52006        # Server 监听端口

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(("0.0.0.0", SERVER_PORT))

def load_config(path: str) -> dict:
    with open(path, "r", encoding="utf-8") as f:
        config = yaml.safe_load(f)

    return config

def build_route_message(config: dict, route_name: str) -> str:
    if "routes" not in config or route_name not in config["routes"]:
        raise ValueError(f"未找到路线 '{route_name}'")

    route = config["routes"][route_name]

    # 提取注释
    description = route.get("comment", "")

    dest = Poi(**route["destPoi"])
    via = [Poi(**poi) for poi in route.get("viaPois", [])]

    payload = {
        "pathName": route_name,     # 用 key 作为 Path 名称
        "description": description, # 注释带入 payload
        "destPoi": asdict(dest),
        "viaPois": [asdict(p) for p in via]
    }

    msg = Message(
        command="route",
        timestamp=int(time.time()),
        payload=payload
    )
    return msg.to_json()

def build_navigation_from_Gaode(route_name):
    path_config = "navi_path.yaml"
    msg_json = build_route_message(load_config(path_config),route_name)
    sock.sendto(msg_json.encode("utf-8"), (ANDROID_IP, ANDROID_PORT))
    data, addr = sock.recvfrom(4096)
    return  ResponseMsg.is_success(data)

def load_route_name_from_json(json_path, default_route="changqingToll_hancai"):
    try:
        with open(json_path, 'r') as file:
            data = json.load(file)
            # 从 map_config 获取 navi_route，如果没有该字段则返回默认值
            route_get = data.get("map_config", {}).get("navi_route", default_route)
            print(f"get route name from json: {route_get}")
            return route_get
    except Exception as e:
        print(f"读取 JSON 文件失败: {e}")
        sys.exit(1)

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("用法: python3 NaviServer_start.py <json_path>")
        sys.exit(1)

    subprocess.run([
        "/home/sensetime/ws/tools/platform-tools/adb",
        "-s", "172.16.30.139:42647",
        "shell", "monkey", "-p",
        "com.pateonavi.naviapp",
        "-c", "android.intent.category.LAUNCHER", "1"
    ])
    # monkey -p com.pateonavi.naviapp -c android.intent.category.LAUNCHER 1
    time.sleep(0.5)

    json_path = sys.argv[1]
    route_name = load_route_name_from_json(json_path, default_route="changqingToll_hancai")
    
    print(f"使用 route_name: {route_name}")

    navigation_status = build_navigation_from_Gaode(route_name)

    if navigation_status:
        print("客户端响应成功 ✅")
    else:
        print("客户端响应失败 ❌")