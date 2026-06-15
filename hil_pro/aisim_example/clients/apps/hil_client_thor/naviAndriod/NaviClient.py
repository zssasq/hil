import socket
import json

UDP_IP = "0.0.0.0"
UDP_PORT = 52005

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind((UDP_IP, UDP_PORT))

print(f"UDP Client 启动，监听 {UDP_PORT} ...")

while True:
    data, addr = sock.recvfrom(4096)
    msg = data.decode("utf-8")
    print("收到消息：", msg)

    try:
        obj = json.loads(msg)
        payload = obj.get("payload", {})
        destPoi = payload.get("destPoi", {})

        if "lon" in destPoi and "lat" in destPoi:
            response = {"status": 0, "msg": "payload valid"}
        else:
            response = {"status": 1, "msg": "invalid payload"}
    except Exception as e:
        response = {"status": 2, "msg": f"json error: {e}"}

    sock.sendto(json.dumps(response).encode("utf-8"), addr)
    print("已回复：", response)
