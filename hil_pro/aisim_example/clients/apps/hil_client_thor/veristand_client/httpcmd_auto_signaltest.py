import requests

# url = "http://192.168.1.101:8000/set_value/VIUL_LFDoorSwSt/"
# url = "http://192.168.1.101:8000/set_value/IBC_VDCActiveSt/"
url = "http://192.168.1.101:8000/set_value/PDCU_DriveReadySt/"
# url = "http://192.168.1.101:8000/set_value/IBC_ESCoffSt/"

cmd_reset = {
    "caseName": "set reset value", 
    "value": 2
}

response = requests.post(url, json=cmd_reset)
print(response)
