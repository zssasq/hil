# AISIM Usage for CAN and UI
## Requirement
* Kvaser Driver installed **Kvaser Linux Drivers and SDK** *https://kvaser.com/single-download/?download_id=47147*
* ImGui & ImPlot installed

## Configuration
Before CMAKE
* Add scenario files (.json from scenario editor) to `/hil/hil_pro/aisim_example/clients/data/scenarios/`
* Add 'vehicle_sensor.json' to `/hil/hil_pro/aisim_example/clients/data/sensor_configurations/`
* Add birdeye view camera configs to `/hil/hil_pro/aisim_example/clients/data/viewports/driver_viewport.json`

After CMAKE
* Add DBC file(CH.dbc & DA.dbc) to `/hil/hil_pro/aisim_example/clients/data`

## Running the clients

* Run the the configurator with vehicle type and map/scenario assigned : 
```bash
/hil/hil_pro/aisim_example/clients$ ./bin/my_configurator --stepped --simulation_config=./data/simulation_config.json --start_timeout=120 --vehicle_name="ToyotaPrius2010" --sensor_configuration=./data/sensor_configurations/j6e_config_tmp.json --map="Highway_US-CA_SR85Sunnywale" --aimscenario_file=./data/scenarios/lane_change_aeb.json --viewport_camera_config=./data/viewports/driver_viewport.json --segmentation_settings_path=./data/segmentation_settings/default_segmentation.json && sleep 1s && ./bin/my_subscriber --stepped=40000 --camera_update_interval=40000

# chery sensor
./my_configurator --stepped --simulation_config=../data/simulation_config.json --start_timeout=120 --vehicle_name="ToyotaPrius2010" --sensor_configuration=../data/sensor_configurations/j6e_config_tmp.json --map="High
way_US-CA_SR85Sunnywale" --aimscenario_file=../data/scenarios/lane_change_aeb.json --viewport_camera_config=../data/viewports/driver_viewport.json

./my_configurator --stepped --simulation_config=../data/simulation_config.json --start_timeout=120 --vehicle_name="ToyotaPrius2010" --sensor_configuration=../data/sensor_configurations/j6e_config_tmp.json --map="Highway_US-CA_SR85Sunnywale" --aimscenario_file=../data/scenarios/lane_change_aeb.json --viewport_camera_config=../data/viewports/driver_viewport.json 

# clients dir 
bin/my_subscriber --stepped=40000 --camera_update_interval=40000
```

## Runn in real-time mode
```bash
./my_configurator --simulation_config=../data/simulation_config.json --start_timeout=120 --vehicle_name="ToyotaPrius2010" --sensor_configuration=../data/sensor_configurations/j6e_test_sensors.json --map="Highway_US-CA_SR85Sunnywale" --aimscenario_file=../data/scenarios/lane_change_aeb.json --viewport_camera_config=../data/viewports/driver_viewport.json

bin/my_subscriber --latency=10000
```


* Launch my_driver client: `/hil/hil_pro/aisim_example/clients/bin$ ./my_subscriber --stepped=40000 --camera_update_interval=40000`


### Log 分析

```bash
python clients/tools/analyze_client_log.py build/toolchains/toolchain_example-1.0.0/clients/run.log -p "GPS Msg" "IMU Msg" "Vehicle Msg" "enc_front_wide," "enc_front_main," "enc_rear_main," "Radar Msg" -o /path/to/save/image
```
