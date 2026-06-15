import zmq


def main():

    context = zmq.Context()
    socket = context.socket(zmq.SUB)

    # 连接到发布者
    socket.connect("tcp://localhost:48190")
    socket.setsockopt(zmq.LINGER, 100)
    socket.setsockopt_string(zmq.SUBSCRIBE, "")

    while True:
        # 接收消息
        message = socket.recv_string()
        print(f"Received: {message}")


if __name__ == "__main__":
    main()
