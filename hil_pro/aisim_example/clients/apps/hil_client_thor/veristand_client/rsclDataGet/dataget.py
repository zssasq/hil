import time
import logging
from pathlib import Path
import argparse

# from validate.testcase.inject_client import InjectClient
from inject_client import InjectClient

CONFIG_MAPPING = [
    '/canbus/vehicle_report',
]
CONFIG_SUBSCRIBE = [
    '/mcu/vehicle_processing',
    '/decision_planning/planning_state',
    '/tap/as_display',
    '/tap/as_cmd',
    '/mcu/control_platform/udp',
    '/tap/as_debug',
]

def main():

    inject_client = InjectClient([],CONFIG_SUBSCRIBE)
    while True:
        # print("/mcu/vehicle_processing/vehicleSpd: ",inject_client.get_topic_value('/mcu/vehicle_processing', 'vehicleSpd'))
        # print("speed: ", float(inject_client.get_topic_value('/mcu/vehicle_processing', 'vehicleSpd')), 
        #       ", selectedSpeed:", float(inject_client.get_topic_value('/decision_planning/planning_state', 'selectedSpeed')))
        # print("speed: ", float(inject_client.get_topic_value('/mcu/vehicle_processing', 'vehicleSpd')), 
        #       ", dow:", float(inject_client.get_topic_value('/tap/as_display', 'dow.dowLeftWarn')))
        # print("debug: ", float(inject_client.get_topic_value('/mcu/control_platform/udp', 'CA_Data.AES_ESA.AES_ESA_Mode')))
        print("debug: ", inject_client.get_topic_value('/tap/as_debug', 'ctrl.cts.fctb.runState'))

        time.sleep(0.1)

if __name__ == '__main__':
    main()

# source /opt/senseauto_active/senseauto-rscl/resource/scripts/setup.sh 