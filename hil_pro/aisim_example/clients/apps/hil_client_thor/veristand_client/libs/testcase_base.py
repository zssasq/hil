import requests
import unittest
import time
import aiohttp
import asyncio

class BaseTestCase(unittest.TestCase):
    def __init__(self):
        # self.base_url = "http://localhost:8000"
        self.base_url = "http://192.168.1.101:8000"
        self.fault_url = "http://172.16.30.42:8765"
        self.looptime = 0.05
        self.session = None

    async def start_session(self):
        self.session = aiohttp.ClientSession()
    
    async def connect(self):
        async with aiohttp.ClientSession() as session:
            response = await session.get("http://192.168.1.101:8000/connect")
            print(await response.json())

    async def disconnect(self):
        async with aiohttp.ClientSession() as session:
            response = await session.get("http://192.168.1.101:8000/disconnect")
            print(await response.json())

    async def get_vs_value(self, endpoint, params=None):
        """
        异步请求GET接口 获取响应数据
        :param endpoint: 接口的路径
        :param params: 请求的参数
        :return: 返回的 JSON 数据
        """
        url = f"{self.base_url}/{endpoint}"
        async with self.session.get(url, params=params) as response:
            response.raise_for_status()  # 如果请求失败则抛出异常
            result = await response.json()
            # print("get response value: ", result)
            return result
        
    async def set_vs_value(self, endpoint, data):
        """
        异步请求POST接口 提交数据
        :param endpoint: 接口路径
        :param data: 要发送的数据
        :return: 返回的 JSON 数据
        """
        url = f"{self.base_url}/{endpoint}"
        async with self.session.post(url, json=data) as response:
            response.raise_for_status()  # 如果请求失败则抛出异常
            result = await response.json()
            return result
        
    async def set_fault_value(self, endpoint, data):
        url = f"{self.fault_url}/{endpoint}"
        async with self.session.post(url, json=data) as response:
            response.raise_for_status()  # 如果请求失败则抛出异常
            result = await response.json()
            return result
        
    async def close_session(self):
        # 确保在测试完成后关闭会话
        if self.session:
            await self.session.close()