# aiSIM Python API Examples

This repository contains example Python scripts demonstrating how to use aiSIM's Python API for configuring and running simulations.

### **aiSim Library**

To use aiSim from Python, you need to import a pre-compiled library that is part of the aiSim release. The library is accessible in the following locations:

- **Windows**: `\toolchains\tc_core-<version>\clients\bin\python_aisim.<build>.pyd`
- **Ubuntu**: `toolchains/tc_core-<version>/clients/lib/python_aisim.<build>.so`

To use this library:

1. Set the folder containing the library as a PYTHONPATH environment variable.
2. Reference it as an import statement.

## **Files**

### **`configurator.py`**

This script configures a simulation using command-line arguments. It provides flexibility in setting various parameters related to the simulation, world, engine, ego vehicle, and scenarios. To view parameter descriptions, use `-h` when running the script. All the mandatory parameters have default values, the script can be called without parameters.

### **`runner.py`**

This script runs the previously configured stepped simulation and, if a viewport was added, renders it out using SDL2. To view parameter descriptions, use `-h` when running the script. All the mandatory parameters have default values, the script can be called without parameters.

### **`subscriber.py`**

This script utilizes `runner.py` to run the simulation and subscribes to all of the sensors that were previously configured by the configurator.py and prints out sensor messages. The script does not render the viewport camera. The parameters are the same as for the runner.py parameters.

### **`driver.py`**

This script utilizes `runner.py` to run the simulation and uses HighLevelDrivingProxy to control the ego vehicle. 2 control modes are implemented:
- lateral engagement: the ego vehicle is steered in a sine pattern
- longitudinal engagement: information from OSIGroundTruth sensor is used to implement a dummy Autonomous Emergency Braking (AEB) function.

### **`smoke_test.py`**

This script can be used as a quick smoke test to check if aiSim works. The script can start an aiSIm server, uses built-in scenario, sensor configuration and simulation configuration files to configure, run and check whether the simulation succeeded. To view parameter descriptions, use `-h`. All the mandatory parameters have default values, the script can be called without parameters.

### **`sdl_render_camera.py`**

This script defines a `camera_image_callback` function for Runner class, that renders the received image using SDL2. `runner.py` and `driver.py` uses it.

## **Usage**

1. Configure your simulation using `configurator.py`.
2. Run the configured simulation using `runner.py`, `subscriber.py` or `driver.py`
3. Optionally, utilize `smoke_test.py` to run a quick smoke test, `configurator.py` is **not** needed.

## **Dependencies**

Make sure you have the necessary non-default dependencies installed to run these scripts:

- `sdl2`: For rendering graphics using SDL2.

Ensure that these packages are installed and accessible in your Python environment before running the scripts.
