# aiSim example toolchain:

### Building with the SDK (with CMake):

```bash
./scripts/build_ubuntu.sh
```

Step 1: Creating the structure

You need to provide the URI (Uniform Resource Identifier) of the aiSim SDK in the command. One example for Windows in Git-Bash would be:
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DSDK_URI="file://C:/Users/x.y/Downloads/aiSim-5.x/aiSim_sdk-5.x.y-Release-Windows.tar.xz"
```
Alternatively, you can specify the URI in the relevant section of the CMakeLists.txt file:
```
if (NOT INTERNAL_BUILD)
  include(FetchContent)
  set(SDK_URI "" CACHE STRING "Location of the aiSim SDK package.")
  if(SDK_URI STREQUAL "")
      message(FATAL_ERROR "Please, set up the aiSim SDK location. This is an URI, a compressed file that started by http:// or file://. e.g.: cmake -DSDK_URI=file://xyz-sdk.tar.xz...")
  endif()
  FetchContent_Populate(aisim_sdk
    URL ${SDK_URI}
    QUIET)
```
Hint: Pay attention to the differences in slash conventions between Windows and Ubuntu.

The -G parameter is not mandatory, but it can be useful. This flag allows you to explicitly specify the build system generator CMake should use, such as Ninja, Unix Makefiles or Visual Studio. If the default generator meets your needs or only one generator is installed on your platform, you don’t need to specify it. Example commands:

Configure single-config project:
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -G "<chosen single-config generator>" -DSDK_URI=<uri of tar archive>
```
Configure multi-config project:
```
cmake -S . -B build -G "<chosen multi-config generator>" -DSDK_URI=<uri of tar archive>
```

Step 2: Building the project

After creating the structure, you can import the generated project from the build folder into an IDE such as Visual Studio Code or Visual Studio. You can then write your code and build the project or you can simply use the following example commands:

In case of single-config generator:
```
cmake --build build -j8
```
In case of multi-config generator:
```
cmake --build build -j8 --config "<build configuration type>"
```

The -j switch (number of jobs) allows the build system to run multiple build tasks simultaneously, significantly speeding up the build process on systems with multiple CPU cores.

Hint: On Windows systems with more than 32 GB of RAM, you can use the -j option without specifying the number of jobs. However, on Windows systems with 32 GB of RAM or less, the build may fail due to running out of memory during the process. In such cases, you can empirically adjust the number of jobs, typically specifying 1, 2, or more, until you find a value that avoids out-of-memory issues.

For **packaging and installation**, there are some additional steps that need to be taken.

For building on Ubuntu systems, please make sure to have more than 32GB physical memory.
* Otherwise, please see the "Troubleshooting guide" below, on the ""g++-9: fatal error: Killed signal terminated program cc1plus" topic.

## Build with Bazel

### Prerequisites and supported platforms

* Ubuntu 20.04
* Bazel 6.3.2 or Bazel 7.0.0

Follow the guide to install Bazel from the official website: https://bazel.build/install/ubuntu.

Currently the toolchain supports building plugins and clients natively with Bazel.

### Structure

The example toolchain has been extended with the following files to enable native Bazel build. (Unimportant files are omitted.)
```sh
.
├── variables.bzl
└── **WORKSPACE**
```

1. `variables.bzl`

One needs to define the `TOOLCHAIN_VERSION`, e.g. `"1.0.0"` in this file. This is the same as `toolchain_example VERSION` in the root `CMakeLists.txt` file.

2. `WORKSPACE`

Adds the aisim SDK and other third-party client side libraries. These third-parties can be modified if a different version is needed. Repo mapping must be used for client-side third-parties.

3. other

Further `BUILD` files have been added to the `my_configurator` and `minimal_driving` packages that build the `my_configurator` executable and `minimal_driving` shared object.

### Building

For plugins, build with
```sh
# replace version with toolchain version
bazel build //plugins/minimal_driving:libminimal_driving.so.<version>
```
add `--subcommands` for verbose build output.

For building the `my_configurator` client, use the following command:
```sh
bazel build //clients/apps/my_configurator:my_configurator
```

## Running

### Running the server
First, install a compatible aisim server on your computer. You can validate the status of your server with `systemctl status aisim-<version>.service`:
```bash
● aisim-4.14.0.service - AiSim-4.14.0 service
     Loaded: loaded (/etc/systemd/system/aisim-4.14.0.service; disabled; vendor preset: enabled)
     Active: inactive (dead)
```

Before you start the server you have to configure it. Since asset directory is not shipped with the server you have to download and extract the asset
library on the target machine and after you have to set up that directory into aiSim config file: `/opt/aiMotive/aisim-<version>/config/aisim_config.json`.

After asset directory settings happened one can start the server with the following command:
```bash
sudo systemctl start aisim-<version>.service
```

### Testing toolchain under development

By default aiSim server will look for toolchains under directory `/opt/aiMotive/toolchains`. But this default search path can be
extended with new paths.  If you build your toolchain project, in the build directory you will find a directory called
`toolchains`. That directory should contain a subdirectory with your project specific plugin binaries
(`<project_name>-<project_version>`). To add this directory to aiSim search path you have to add the path of `toolchain` directory to `aisim_config.json`::`plugin_directory_path` array.

`plugin_directory_path` array:

- In the defined folder, the server will parse the found toolchains in the following format: <name of your toolchain>-x.y.z where x, y and z are the version of your toolchain.

After configuration, you have to restart the server (`sudo systemctl restart aisim-<version>.service`).

If the server is up and running after the plugin directory addition you can use your clients to test your plugins.

### Troubleshooting

aiSim will write its log into file `/var/log/aisim-<version>.log` file. The systemd service will stop trying to start the server after three unsuccessful attempts, so you can find the reason of error at the end of log file.
During simulation running you can also follow the logs with command
```bash
tail -f /var/log/aisim-<version>.log
```

During plugin development you can write logs into the log. By default the log levels `INFO` and above (`WARNING`, `ERROR`, `SYSTEM`) will be printed into the log.

### Packaging

After development you may want to deploy your brand new toolchain to server where aiSim run. For this you will be able to create debian packages from the toolchain with the next command.
First go to the build directory and run command:
```bash
cpack --config CPackConfig_plugins.cmake
```

After installing this package to the host where aiSim is already installed you don't have to setup the plugin dir in the config file, since your plugins will be installed in `/opt/aiMotive/toolchains` directory.

For the clients you will be able to generate also a debian package, with the next command:
```bash
cpack --config CPackConfig_clients.cmake
```

### Running the clients

Once the package has been installed in the `/opt/aiMotive/toolchains` location and the server is up and running (with no simulations created yet) we can run the example configurator as follows:

`/opt/aiMotive/toolchains/toolchain_example-1.0.0/clients/bin$ ./my_configurator --simulation_config ../data/simulation_config.json --start_timeout 120 --step_timeout 0 --stepped --sensor_configuration ../data/sensor_configurations/osi_ground_truth.json --aimscenario_file ../data/scenarios/Highway_Synth_Loop.json`

Then we can launch the example runner to start and run a simulation:

`/opt/aiMotive/toolchains/toolchain_example-1.0.0/clients/bin$ ./my_runner -s 0 --stepped=40000 --camera_update_interval=40000`

Also, we can run the subscriber which demonstrates how you can process sensor messages on the client-side:

`/opt/aiMotive/toolchains/toolchain_example-1.0.0/clients/bin$ ./my_subscriber -s 0 --stepped=40000 --camera_update_interval=40000`

Similar to the runner, we can launch the driver which runs a simulation with our example driving algorithm implemented in my_driver:

* Run the the configurator first with the correct arguments: `/opt/aiMotive/toolchains/toolchain_example-1.0.0/clients/bin$ ./my_configurator --stepped --simulation_config=../data/simulation_config.json --start_timeout=120 --sensor_configuration=../data/sensor_configurations/osi_ground_truth.json --aimscenario_file=../data/scenarios/Highway_Synth_Loop.json --viewport_camera_config=../data/viewports/driver_viewport.json`
* After that launch my_driver client (Possible "algorithm_type_longitudinal" and "algorithm_type_lateral" values listed in "example_toolchain/clients/apps/my_driver/algorithms" folder): `/opt/aiMotive/toolchains/toolchain_example-1.0.0/clients/bin$ ./my_driver --algorithm_args="--algorithm_type_longitudinal=cruise_control --target_speed=15 --algorithm_type_lateral=pd_lane_keeping" --driver_args="--stepped=40000"`

In addition, there's an example exporter client which runs a simulation and exports sensor data:

`/opt/aiMotive/toolchains/toolchain_example-1.0.0/clients/bin$ ./my_exporter --configurator_args="--aimscenario_file=../data/scenarios/Highway_Synth_Loop.json --sensor_configuration=../data/sensor_configurations/radar_with_camera.json  --start_timeout=200 --simulation_config=../data/simulation_config.json --stepped --map=Highway_Synth_Loop" --exporter_args="--config_path=../data/exporter_application_config.json"`

There's also an external scenario player application which enables users to develop and use an application that can control the actors of a scenario:

* First we need to run the configurator: `/opt/aiMotive/toolchains/toolchain_example-1.0.0/clients/bin$ ./my_configurator --stepped --simulation_config=../data/simulation_config.json --start_timeout=120 --external_scenario --sensor_configuration=../data/sensor_configurations/osi_ground_truth.json --map=Editor_Country`
* Then run the external scenario player (Possible "callback_type" values listed in "toolchain_example_src-<version>/clients/apps/my_external_scenario_player/callbacks"): `/opt/aiMotive/toolchains/toolchain_example-1.0.0/clients/bin$ ./my_external_scenario_player --callback_type replay_scenario`
* After that launch the runner in another terminal: `/opt/aiMotive/toolchains/toolchain_example-1.0.0/clients/bin$ ./my_runner -s 0 --stepped=40000 --camera_update_interval=40000`

> **Note:**
> When using the External Scenario API, you may need to pass the `--exporter_start_timeout` parameter to *my_exporter*. This allows you to have enough time to start *my_external_scenario_player* between the configuration and exporting phases.

## Naming toolchain plugins

The global library name of a toolchain sensor plugin should follow the following syntax: `g_library_name = <toolchain_name>/<plugin_name>@<version>`.

Where
* `<toolchain_name>` == CMake Project name
* `<plugin_name>` == name of `add_toolchain_plugin` function
* `<version>` == project version from CMake

The `g_library_name` or global library name of the sensor should be propagated to the proxy class and will be used by the server to find and load the appropriate dynamic library.

- The descriptor's format is the following: toolchain_name/sensor_name[@toolchain_version] where the things between [] brackets are optional
- If we have a toolchain named xxx_toolchain and a plugin named xxx_perspective, then we have to define the g_library_name as xxx_toolchain/xxx_perspective@1.0.0, or any other version of that specific plugin.
- If you omit the version number, the server will use the greatest number which can found in the list of plugin directory paths
- If we omit the toolchain name, it will only look in the tc_core toolchain.

The dynamic library name is created from the `<plugin_name>` (given as the first parameter of the `add_toolchain_plugin` function in the sensor's `CMakeLists.txt` file) and the `<version>`:

> `<plugin_name>.so.<version>`.

> _Notes:_
> * _In case the `@<version>` tag is omitted, the latest version of the dynamic library will be loaded._
> * _In case the `<toolchain_name>/` prefix is not added, the assumed toolchain name will be `tc_core`._
> * _Do not use any `/` or `@` characters in the `toolchain_name`, `plugin_name` or `version`._

### Plugin loading via factory functions

The plugin shared object must contain a function symbol with the global library name of the following syntax: `g_library_name` + `_factory`

This symbol must be of the type `aim::sim::SensorFactory` and must be created as an `extern C` function to match C-calling conventions and make it possible later on to find in the shared object.

## Creating and running plugin tests

To create plugin test executables, you can use:
> `add_toolchain_plugin` function, listing the test sources under the `TESTS` variable and the dependent libraries under `TEST_LINK_LIBRARIES`
> `add_extra_plugin_test` function, where the first parameter will be the executable's name, then you should define the plugin which will be tested under the `PLUGIN` variable, the sources under the `SOURCES`, and the link libraries under `LINK_LIBRARIES`

The executables will be generated to "`<example_toolchain_path>`\out\build\x64-Debug\plugins\sensors\\`<plugin_name>`\\`<plugin_test_name>`". On Linux, it should run from an IDE.
On Windows, to be able to run your test executables, you should add to the PATH the followings:
> route to the tested plugin's dll "`<example_toolchain_path>`\out\build\x64-Debug\plugins\sensors\\`<plugin_name>`\")
> route to the installed aisim server's bin dir(e.g. "C:\Users\\`<username>`\AppData\Local\aiMotive\aisim-`<version>`\bin)
> route to the aisim sdk thirdparties("`<example_toolchain_path>`\build\_deps\aisim_sdk-src\aisim-`<version>`\sdk\thirdparties\windows_runtime\bin)


## Troubleshooting guide

1. The following error may appear on Windows:
    ```
    CMake Error at build/_deps/aisim_sdk-src/aisim-4.14.0/lib/cmake/aisim/client_sdk_targets.cmake:14 (file):
    file failed to create symbolic link
    'C:/<example_toolchain_path>/build/toolchains/toolchain_example-1.0.0/clients/data':
    A required privilege is not held by the client.
    ```

    **Solution:**

    Run git bash as administrator.

2. "my_configurator" or "my_exporter" reporting some of those error lines while testing toolchain under development:
   ```
   what():  filesystem error: cannot create directories: Invalid argument []
   Internal error: Internal error
   Segmentation fault (core dumped)
   ```

   **Solution:**

   Update the aiSim server "aisim-<version>/config/aisim_config.json" file / "plugin_directory_path" array with the path of the toolchain under test.

   Example on Ubuntu:
   ```
   "plugin_directory_path": ["/home/username/aisim/toolchain_example_src-1.0.0/build/toolchains"]
   ```

3. "g++-9: fatal error: Killed signal terminated program cc1plus"

    On Ubuntu systems, this has been seen when the system ran out of memory during the building process.

    **Solution:**

    On Ubuntu systems, make sure to have more than 32GB physical memory installed.

    * If not possible, we suggest limiting the number of parallel jobs allowed during the building phase of the "toolchain_example" (command `cmake --build build -j`, use `-j n`, with n>=1, and adjust `n` to prevent freezes or out-of-memory issues by monitoring the physical memory usage during the builds).
