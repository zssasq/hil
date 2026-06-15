import threading
import time
import heapq
import uuid
from typing import Callable


class TaskScheduler:
    def __init__(self):
        self.tasks = []  # 任务堆，元素：(执行时间, task_id, func, args, kwargs)
        self.cv = threading.Condition()
        self.task_map = {}  # task_id -> 任务是否取消的标记
        self.running = True
        self.thread = threading.Thread(target=self._run, daemon=True)
        self.thread.start()

    def set_timeout(self, func: Callable, delay: float, *args, **kwargs) -> str:
        """
        添加延迟任务，delay秒后执行func(*args, **kwargs)
        返回task_id
        """
        run_at = time.time() + delay
        task_id = str(uuid.uuid4())

        with self.cv:
            heapq.heappush(self.tasks, (run_at, task_id, func, args, kwargs))
            self.task_map[task_id] = False
            self.cv.notify()

        return task_id

    def clear_timeout(self, task_id: str):
        """
        取消任务
        """
        with self.cv:
            if task_id in self.task_map:
                self.task_map[task_id] = True
                self.cv.notify()

    def _run(self):
        while self.running:
            with self.cv:
                if not self.tasks:
                    # 没任务就等
                    self.cv.wait()
                    continue

                run_at, task_id, func, args, kwargs = self.tasks[0]
                now = time.time()
                wait_time = run_at - now
                if wait_time > 0:
                    # 等待最近任务的时间或新任务通知
                    self.cv.wait(timeout=wait_time)
                    continue

                # 时间到了，弹出任务执行
                heapq.heappop(self.tasks)

                # 检查是否取消
                if self.task_map.pop(task_id, True):
                    # 任务被取消，跳过执行
                    continue

            # 执行任务（不在锁内，避免阻塞调度线程）
            try:
                func(*args, **kwargs)
            except Exception as e:
                print(f"任务执行异常: {e}")

    def stop(self):
        """
        停止调度器线程，清理资源
        """
        self.running = False
        with self.cv:
            self.cv.notify()
        self.thread.join()
