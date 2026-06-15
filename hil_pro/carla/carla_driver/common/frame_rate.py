import time


class FrameRate:
    def __init__(self):
        self.frame_count = 0
        self.start_time = None
        self.last_time = None

    def start(self):
        """开始计算 FPS"""
        self.start_time = time.time()
        self.last_time = self.start_time
        self.frame_count = 0

    def update(self):
        """在每帧更新时调用"""
        self.frame_count += 1

    def calculate_fps(self):
        """计算并返回当前 FPS"""
        current_time = time.time()
        elapsed_time = current_time - self.start_time
        if elapsed_time > 0:
            return self.frame_count / elapsed_time
        return 0.0

    def get_last_frame_time(self):
        """返回上一帧的持续时间（以秒为单位）"""
        current_time = time.time()
        frame_time = current_time - self.last_time
        self.last_time = current_time
        return frame_time
