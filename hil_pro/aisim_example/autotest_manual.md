1. 运行软件配置：
    - window电脑运行hil_vs.py， 命令行滚动HTTP log
    - Linux电脑打开docker环境
2. 场景文件配置：
    - 在/home/dell/ws/hil/hil_pro/aisim_example/clients/data/scenarios/scenarios_dev文件夹
    - 建立一个文件夹，例：AEB_CCRS_001或者TEST_0903
    - 文件夹中包含xosc和json文件
3. 运行：
    - 在docker的/home/sensetime/ws/hil/hil_pro/aisim_example目录下
    - 运行python3 ./scripts/autotest_dev.py
    - 等待滚屏log完成，“ ALL Cases Done“
4. LOG
    - LOG文件位置：/home/dell/ws/logs/20250903