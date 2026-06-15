from typing import Any
from collections import deque

import numpy as np


class LowPassFilter:
    def __init__(self, alpha: float = 0.1) -> None:
        self.alpha = alpha
        self._last = None

    def update(self, measurement) -> Any:
        if self._last is None:
            self._last = measurement
        else:
            self._last = measurement * self.alpha + (1 - self.alpha) * self._last
        return self._last

    def batch(self, data):
        alpha = self.alpha
        filtered_data = np.zeros_like(data)
        filtered_data[0] = data[0]
        for i in range(1, len(data)):
            filtered_data[i] = alpha * data[i] + (1 - alpha) * filtered_data[i - 1]
        return filtered_data


class MovingAverage:
    def __init__(self, window_size: int = 5) -> None:
        self.window_size = window_size

        self._window = deque(maxlen=window_size)
        self._current_sum = 0

    def update(self, measurement):
        # 需要支持四则运算
        self._window.append(measurement)
        self._current_sum += measurement

        if len(self._window) > self.window_size:
            self._current_sum -= self._window[0]
            self._window.popleft()
        return self._current_sum / len(self._window)

    def batch(self, data):
        window_size = self.window_size
        return np.convolve(data, np.ones(window_size) / window_size, mode="same")
