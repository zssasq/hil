import zmq

'''
"protocol": "zmq_tcp",
      "link_info": "0.0.0.0:38871",
      "link_type": "bind",
      "link_options": {
        "ZMQ_SNDHWM": 50,
        "ZMQ_RCVHWM": 50,
        "ZMQ_HEARTBEAT_IVL": 1000,
        "ZMQ_HEARTBEAT_TIMEOUT": 2000
      },
'''
def main():

    f_data = open("tmp/test.dat", 'wb')
    f_meta = open("tmp/test.meta", 'w+')

    context = zmq.Context()
    socket = context.socket(zmq.SUB)

    socket.setsockopt(zmq.SUBSCRIBE, b"")
    socket.setsockopt(zmq.SNDHWM, 50)
    socket.setsockopt(zmq.RCVHWM, 50)
    socket.setsockopt(zmq.HEARTBEAT_IVL, 1000)
    socket.setsockopt(zmq.HEARTBEAT_TIMEOUT, 2000)
    socket.bind("tcp://*:38873")

    i , total = 0, 100
    topic_l, frame_l, data_l = 0, 0, 0
    ii = 0
    while i < total:
        # 接收消息
        message = socket.recv()        
        f_data.write(message)
        
        if topic_l == 0:
            topic_l = len(message)
            print(message)
        elif frame_l == 0:
            frame_l = len(message)
        else:
            data_l = len(message)
            meta_line = f"{topic_l},{frame_l},{data_l}"
            print(meta_line, file=f_meta)
            # print(meta_line)
            topic_l, frame_l, data_l = 0, 0, 0
            ii += 1

        print(len(message))

        i += 1

    f_data.close()
    f_meta.close()

if __name__ == "__main__":
    main()
