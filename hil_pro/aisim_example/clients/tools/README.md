

### 生成 lidar_params.csv

```bash
python3 clients/tools/analyze_lidar_pcap.py -f logs/lidar_pcap.csv -o clients/data/extra_config/lidar_params.csv

```


### 生成 scan pattern

```bash
python3 clients/tools/lidar_pattern_gen.py -f clients/data/extra_config/lidar_params.csv -o ~/AISIM/toolchain_example_src-1.0.0/clients/data/sensor_configurations/scanning_pattern

```