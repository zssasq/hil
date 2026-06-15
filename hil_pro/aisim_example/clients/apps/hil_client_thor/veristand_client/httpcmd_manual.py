import requests
import time

# response = requests.get("http://localhost:8000/")
# print(response.json())

# time.sleep(1)

response = requests.get("http://localhost:8000/connect")
print(response.json())

time.sleep(1)


response = requests.get("http://localhost:8000/set_value/")
print(response.json())

# while True:
#     response = requests.get("http://localhost:8000/get_value/TimeStamp")
#     print(response.json())
#     time.sleep(0.01)


# url_post = "http://127.0.0.1:8000/posttest"
# test_cases = [
#     {
#         "caseName": "Test Case 1",  # 对应后端的 `caseName`
#         "description": "Locking mechanism",  # 对应后端的 `description`
#         "time": "2025-08-05 10:00:00"  # 对应后端的 `time`，确保是正确的时间格式
#     },
#     {
#         "caseName": "Test Case 2",  # 对应后端的 `caseName`
#         "step1":{
#             time=
#             sig=
#             value=
#         },
#         "step2":{
#             time=
#             sig=
#             value=
#         },
#         "description": "Locking mechanism",  # 对应后端的 `description`
#         "time": "2025-08-05 10:00:00"  # 对应后端的 `time`，确保是正确的时间格式
#     },
# ]
# for case in test_cases:
#     # 发送 POST 请求
#     response = requests.post(url_post, json=case)
#     # 输出响应的状态码和响应体
#     print(f"Sending case: {case['caseName']}")
#     print("Response Status Code:", response.status_code)
#     if response.status_code == 200:
#         print("Response JSON:", response.json())
#     else:
#         print(f"Failed to send {case['caseName']}")


response = requests.get("http://localhost:8000/disconnect")
print(response.json())
