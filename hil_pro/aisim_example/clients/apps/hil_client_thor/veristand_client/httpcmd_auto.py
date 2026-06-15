import os
import json
import asyncio
import argparse
# import aiohttp
import signal
import sys
from libs.testcase_base import BaseTestCase
# import time
import logging

from rsclDataGet.validate.common.safe_value import SafeValue

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s [%(levelname)s] %(message)s",
    datefmt="%Y-%m-%d %H:%M:%S"
)
logger = logging.getLogger(__name__)  # ### MODIFY

from rsclDataGet.inject_client import InjectClient
CONFIG_SUBSCRIBE = [
    '/mcu/vehicle_processing',
    '/decision_planning/planning_state',
    '/tap/as_display',
    '/tap/as_cmd',
    '/tap/as_debug',
    '/decision_planning/planning_state',
    '/perception/fusion/object',
    '/mcu/control_platform/udp',
]

# 增加全局退出标志
stop_requested = False
def handle_stop(signum, frame):
    global stop_requested
    logger.info(f"收到退出信号 {signum}, 准备优雅退出...")  # ### MODIFY
    stop_requested = True
# 注册 SIGTERM 处理函数
signal.signal(signal.SIGTERM, handle_stop)
signal.signal(signal.SIGINT, handle_stop)   # Ctrl+C 也能优雅退出


class JsonTestCase(BaseTestCase):
    def __init__(self,file_path, adas_st="null", adas_actions_path="adas_actions.json"):
        super().__init__()
        self.start_time = None
        self.test_steps = []
        self.target_selecttedSpeed_kph = 0
        self.iterate = 0
        self.adas_st = adas_st
        self.adas_actions_path = adas_actions_path
        self.read_case(file_path, adas_st)
        self.inject_client = InjectClient([],CONFIG_SUBSCRIBE)
        logger.info("JsonTestCase init done")

    def _compare(self, current, target, rule):
        # 获取 target 的实际值
        target_value = target._val() if isinstance(target, SafeValue) else target

        if rule in ("equalTo", "equal", "=="):
            return current == target_value
        elif rule == "greaterThan":
            return current > target_value
        elif rule == "lessThan":
            return current < target_value
        elif rule == "greaterOrEqual":
            return current >= target_value
        elif rule == "lessOrEqual":
            return current <= target_value
        else:
            logger.warning(f"Unknown rule: {rule}")
            return False

    # def _compare(self, current, target, rule):
    #     if rule in ("equalTo", "equal", "=="):
    #         return current == target
    #     elif rule == "greaterThan":
    #         return current > target
    #     elif rule == "lessThan":
    #         return current < target
    #     elif rule == "greaterOrEqual":
    #         return current >= target
    #     elif rule == "lessOrEqual":
    #         return current <= target
    #     else:
    #         logger.warning(f"Unknown rule: {rule}")
    #         return False
        
    def read_case(self, file_path, adas_st):
        logger.info(f"func read_case, file path: {file_path}")
        with open(file_path, 'r', encoding='utf-8') as file:
            self.data = json.load(file)

        # 读取基础动作
        self.action_table = self.data.get('action_table', [])
        # self.action_table = self.data['action_table']

        # 如果 adas_st 不是 manual，尝试加载额外动作
        if adas_st and adas_st.upper() in ["HNOP", "CNOP", "ACC", "LFP"]:
            try:
                with open(self.adas_actions_path, "r", encoding="utf-8") as f:
                    adas_actions = json.load(f)

                extra_actions = adas_actions.get(adas_st.upper(), [])
                if extra_actions:
                    logger.info(f"✨ 加载 {adas_st} 的额外动作 {len(extra_actions)} 个")
                    self.action_table.extend(extra_actions)
            except Exception as e:
                logger.info(f"⚠️ 加载 adas_actions.json 出错: {e}")


        # 🚗 如果是 HNOP，读取测试目标巡航速度
        # ------------------------------
        if adas_st.upper() == "HNOP" or adas_st.upper() == "LFP" or adas_st.upper() == "ACC" or adas_st.upper() == "CNOP":
            logger.info(f"function {adas_st.upper()}, now to get selected speed value from json")
            ego = None
            for ent in self.data.get("entities", []):
                logger.info(f"get entity {ent}")
                if ent.get("name") == "ego":
                    ego = ent
                    break
            if ego:
                self.target_selecttedSpeed_kph = ego.get("cruise_speed_mps", 0.0) * 3.6  # 默认 0m/s
                logger.info(f"get target_selecttedSpeed_kph:  {self.target_selecttedSpeed_kph}")

        for idx, action in enumerate(self.action_table):
            logger.info(action.get("owner", ""))
            if action.get("owner", "") != "ego":
                logger.info("not ego action, skip")
                continue

            logger.info(f"动作 {idx + 1} ")
            
            trigger_details = action['trigger_details']
            logger.info(f"  触发器类型: {trigger_details['trigger_type']}")

            if trigger_details['trigger_type'] == 'SimulationTime':
                logger.info(f"  start_time: {trigger_details['parameters']['start_time']}")
                logger.info(f"  rule: {trigger_details['parameters']['rule']}")
            elif trigger_details['trigger_type'] == "DefinitionTrigger":
                # signals_group 是一个列表
                for signal in trigger_details['parameters']['signals_group']:
                    logger.info(f"  触发器信号名称: {signal['signal_name']}")
                    logger.info(f"  触发器信号值: {signal['signal_value']}")
                    logger.info(f"  触发规则: {signal['rule']}")
                    logger.info(f"  延迟: {signal['delay']}")
            elif trigger_details['trigger_type'] == "RSCLTrigger":  # MODIFIED
                for signal in trigger_details['parameters']['signals_group']:
                    logger.info(f"  RSCL触发器 topic名称: {signal.get('topic_name', '')}")
                    logger.info(f"  RSCL触发器信号名称: {signal['signal_name']}")
                    logger.info(f"  RSCL触发器信号值: {signal['signal_value']}")
                    logger.info(f"  触发规则: {signal['rule']}")
                    logger.info(f"  延迟: {signal['delay']}")
            else:
                logger.info("未知触发器类型，跳过")

            action_details = action['action_details']
            logger.info(f"  动作类型: {action_details['action_type']}")
            
            if action_details['action_type'] == "FaultInjectionAction":
                logger.info(f"  故障ID: {action_details['parameters']['Alarm_Id']}")
                logger.info(f"  故障对象: {action_details['parameters']['Alarm_Object']}")
                logger.info(f"  故障状态: {action_details['parameters']['Alarm_Status']}")
            elif action_details['action_type'] == "DefinitionAction":
                logger.info(f"  动作信号名称: {action_details['parameters']['signal_name']}")
                logger.info(f"  动作信号值: {action_details['parameters']['signal_value']}")
                logger.info(f"  持续时间: {action_details['parameters']['duration']}")
            else:
                logger.info(f"  未知 action_type")
            
            logger.info("\n" + "-"*30)

            self.test_steps.append({
                "trigger_details": trigger_details,
                "action_details": action_details,
                "is_triggered": False
            })
    
    async def execute_action(self, action_details, mode):
        # logger.info("func execute_action")
        
        if mode == "FaultInjectionAction":
            # 处理故障注入动作
            alarm_id = action_details['parameters']['Alarm_Id']
            alarm_object = action_details['parameters']['Alarm_Object']
            alarm_status = action_details['parameters']['Alarm_Status']
            
            logger.info(f"  执行故障注入动作：Alarm_Id={alarm_id}, Alarm_Object={alarm_object}, Alarm_Status={alarm_status}")
            
            # 构建故障注入JSON
            fault_injection_data = {
                "id": alarm_id,
                "obj": alarm_object,
                "status": alarm_status
            }
            
            # 通过HTTP发送故障注入数据
            fault_rsp = await self.set_fault_value("fm", fault_injection_data)
            logger.info(fault_rsp)
        else:
            # 处理普通动作
            signal_name = action_details['parameters']['signal_name']
            signal_value = float(action_details['parameters']['signal_value'])
            duration = float(action_details['parameters']['duration'])
            
            logger.info(f"  执行动作：{signal_name} = {signal_value} 持续 {duration} 秒")
            cmd_action = {
                "caseName": "set signal_value", 
                "value": signal_value
            }
            
            # 定义复原值映射表（可扩展）
            reset_values = {
                "CWB_GearPosSt": 1,
                "gear":3,
                "IBC_ESCoffSt":1,
                # "OtherSignalName": some_value,
            }

            # 如果信号不在映射表里，默认复原到 0
            reset_value = reset_values.get(signal_name, 0)

            cmd_reset = {
                "caseName": "set reset value", 
                "value": reset_value
            }
            
            # 模拟设置信号值
            await self.set_vs_value(f"set_value/{signal_name}", cmd_action)
            if duration >= 0:
                await asyncio.sleep(duration)  # 等待持续时间
                await self.set_vs_value(f"set_value/{signal_name}", cmd_reset)  # 将信号复位

    
    async def trigger_condition_met(self, trigger_details):
        """根据触发器类型判断是否满足触发条件"""
        trigger_type = trigger_details['trigger_type']
        
        if trigger_type == "SimulationTime":
            trigger_time = trigger_details['parameters']['start_time']
            rule = trigger_details['parameters']['rule']
            current_time = await self.get_simulation_time()
            if self.start_time is None or current_time is None:
                return False
            elapsed_time = (current_time - self.start_time) / 1e9
            logger.info(f"start_time: {self.start_time}, current_time: {current_time}, elapsed_time: {elapsed_time}")

            if rule == "greaterThan" and elapsed_time > trigger_time:
                return True
            elif rule == "lessThan" and elapsed_time < trigger_time:
                return True
            return False

        elif trigger_type == "DefinitionTrigger":
            # 遍历 signals_group
            for signal in trigger_details['parameters']['signals_group']:
                signal_name = signal['signal_name']
                expected_value = signal['signal_value']
                current_value = await self.get_vs_value(f"get_value/{signal_name}")
                
                logger.info(f"检查信号 {signal_name}, 期望值: {expected_value}, 当前值: {current_value}")
                if float(current_value) == float(expected_value):
                    return True
            return False

        # elif trigger_type == "RSCLTrigger":
        #     for signal in trigger_details['parameters']['signals_group']:
        #         topic_name = signal.get('topic_name')
        #         signal_name = signal['signal_name']
        #         expected_value = signal['signal_value']
        #         rule = signal.get('rule', 'equalTo')

        #         # current_value = float(self.inject_client.get_topic_value('/tap/as_display', 'dow.dowLeftWarn'))
        #         current_value = float(self.inject_client.get_topic_value(topic_name, signal_name))
        #         logger.info(f"RSCL检查信号 {signal_name} 在话题 {topic_name}, 期望值: {expected_value}, 当前值: {current_value}")

        #         if rule == "equalTo":
        #             if current_value == float(expected_value):
        #                 return True
        #         elif rule == "greaterThan":
        #             if current_value > float(expected_value):
        #                 return True
        #         elif rule == "lessThan":
        #             if current_value < float(expected_value):
        #                 return True
                    
        #             return False
        #     return False

        elif trigger_type == "RSCLTrigger":
            signal_group = trigger_details['parameters']['signals_group']

            for itx, signal in enumerate(signal_group):
                # logger.info(f"itx: {itx}")
                topic_name = signal.get('topic_name')
                signal_name = signal['signal_name']
                expected_value = signal['signal_value']
                rule = signal['rule']

                # logger.info(f"    topic_name:{topic_name}, rule: {rule}, logic_to_next: {signal['logic_to_next']}")
                current_value = self.inject_client.get_topic_value(topic_name, signal_name)
                logger.info(f"     RSCL SIG{itx}: {signal_name}|expect: {expected_value}|current: {current_value}")

                condition_met = self._compare(current_value, expected_value, rule)

                if not condition_met:
                    # AND 语义：一个不满足，整体失败
                    logger.info(f"          RSCL Trigger failed on signal: {signal_name}")
                    return False
                # else:
                #     logger.info("continur")
                # 如果没有 logic_to_next，说明是最后一个条件
                if signal['logic_to_next'] is None:
                    logger.info("end")
                    break

            # 所有条件都满足
            logger.info("RSCL Trigger satisfied (ALL conditions met)")
            return True

        return False
    
    async def get_simulation_time(self):
        simulation_time = await self.get_vs_value("get_value/TimeStamp")  
        if simulation_time is None:
            logger.info("Error: Failed to get simulation time")
            return None  # 或者抛出异常
        return simulation_time
    
    async def get_sim_running(self):
        simulation_time = await self.get_vs_value("get_value/sim_running")  
        return simulation_time
    
    async def get_sim_internal_statemachine(self):
        simulation_statemachine = await self.get_vs_value("get_value/VehicleCmd_selfdefine_softecuSt")  
        return simulation_statemachine

    async def test_exec(self):
        sim_running = 0
        global stop_requested

        while self.iterate < 400000:
            if stop_requested:   # 主进程发退出信号时跳出循环
                logger.info("检测到 stop_requested=True, 退出 test_exec 循环")
                break

            if sim_running == 0:
                sim_running = await self.get_sim_running()
                logger.info("sim not running")
                if sim_running == 1:
                    self.start_time = await self.get_simulation_time()
                else:
                    await asyncio.sleep(0.1)
                    continue
            elif sim_running == 1:
                vs_internal_statemachine = await self.get_sim_internal_statemachine()
                logger.info(f"[ current statemachine ] {vs_internal_statemachine}")
                for action in self.test_steps:
                    if not action['is_triggered']:
                        # 判断触发条件
                        if await self.trigger_condition_met(action['trigger_details']):
                            # 默认 delay = 0
                            delay = 0
                            if action['trigger_details']['trigger_type'] == "DefinitionTrigger":
                                signal = action['trigger_details']['parameters']['signals_group'][0]
                                delay = signal.get('delay', 0)
                            elif action['trigger_details']['trigger_type'] == "SimulationTime":
                                delay = action['trigger_details']['parameters'].get('delay', 0)

                            logger.info(f"  ACTION延迟要求: {delay} 秒，等待中...")
                            await asyncio.sleep(delay)
                            
                            # 设置已触发
                            action['is_triggered'] = True
                            # 执行动作
                            await self.execute_action(action['action_details'], action['action_details']['action_type'])
                            # break
                if self.target_selecttedSpeed_kph and (vs_internal_statemachine == 7 or vs_internal_statemachine == 3 or vs_internal_statemachine == 2 or vs_internal_statemachine == 9):
                    current_selectedSpeed_kph = float(self.inject_client.get_topic_value('/decision_planning/planning_state', 'selectedSpeed'))
                    logger.info(f"current_selectedSpeed_kph(before action): {current_selectedSpeed_kph}")
                    if self.target_selecttedSpeed_kph > current_selectedSpeed_kph + 1.0:
                        acceleration_step = {
                            "action_type": "SetSignal acceleration_step",
                            "parameters": {
                                "signal_name": "SCC_LeftSteerWheelSwReq",
                                "signal_value": 9,
                                "duration": 0.2,
                            }
                        }
                        await self.execute_action(acceleration_step, 'DefinitionAction')
                        await asyncio.sleep(0.5)
                    elif self.target_selecttedSpeed_kph < current_selectedSpeed_kph - 1.0:
                        deceleration_step = {
                            "action_type": "SetSignal deceleration_step",
                            "parameters": {
                                "signal_name": "SCC_LeftSteerWheelSwReq",
                                "signal_value": 10,
                                "duration": 0.2,
                            }
                        }
                        await self.execute_action(deceleration_step, 'DefinitionAction')
                        await asyncio.sleep(0.5)

            await asyncio.sleep(self.looptime)
            self.iterate += 1

    async def run_tests(self):
        logger.info("===> run_tests start")

        await self.start_session()
        logger.info("===> start_session done")
        try:
            await self.connect()
            logger.info("===> connect done")
            await self.test_exec()
            logger.info("===> test_exec done")
        finally:
            await self.disconnect()
            logger.info("===> disconnect done")
            await self.close_session()
            logger.info("===> close_session done")

# \v_env\venv\Scripts\python.exe \vs_auto_test\sthil_vs_client\httpcmd_auto.py
if __name__ == "__main__":
    logger.info("debug test case")
    parser = argparse.ArgumentParser()
    parser.add_argument("--s", required=True, help="scenario file path")
    parser.add_argument("--a", required=True, help="init adas state")
    args = parser.parse_args()

    scenrio_file = args.s
    adas_st = args.a

    logger.info(f"使用场景文件{scenrio_file}, adas功能类型{adas_st}")
    
    tc = JsonTestCase(scenrio_file, adas_st)
    # asyncio.run(tc.run_tests())

    try:
        asyncio.run(tc.run_tests())
    except KeyboardInterrupt:   # Ctrl+C 也能优雅退出
        logger.info("KeyboardInterrupt -> 正常退出")
        sys.exit(0)