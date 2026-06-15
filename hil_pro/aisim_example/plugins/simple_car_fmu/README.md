## Project Overview
This project aims to develop an example FMU (Functional Mock-up Unit) representing a simple car model, suitable for integration as a Vehicle Dynamics Model within aiSim.

## Description
The project includes the following components:
- Source files for creating the shared library:
  - `fmi2_simple_car.cpp`: Implements the simple car model following the FMI 2.0 standard.
  - `simple_car.h` and `simple_car.cpp`: Header and implementation files for the simple car model.
  - `value_reference_ids.h`: Header file defining value reference IDs.
- `modelDescription.xml`: Root-level schema file defining the FMU structure.

These components are compiled and packaged into a single .fmu file.

Additionally, the project includes an `aimvehicledynamics_simple_car_fmu.json` file, serving as a [vehicle dynamics descriptor file](https://confluence.aimotive.com/display/AISIMPD/.Example+vehicle+dynamics+parameters+vaiSim_v4.14.0) within aiSim.

## Usage
After building the project, you will find the FMU file generated in the build directory. This is an example implementation intended to demonstrate how to implement an FMU and use it in aiSim as a Vehicle Dynamics Model.

1. Copy the `aimvehicledynamics_simple_car_fmu.json` into your `/asset/vehicle_dynamics` directory.
   - This file contains a mapping between the [aiSim FMU importer model signals](https://confluence.aimotive.com/display/AISIMPD/.FMU+importer+model+components+vaiSim_v5.0.1) and the signal names defined in the `modelDescriptor.xml`.
   - Inside the `aimvehicledynamics_simple_car_fmu.json` file, there's a section called `fmu_file_name`, which points to the file name of the FMU built by this project. The destination for the project's build is within the toolchain plugin binary folder. On Linux, it's located at `toolchains\<<your_toolchain>-<version>>\lib`, while on Windows, it's at` toolchains\<<your_toolchain>-<version>>\bin`. The aiSim server will search for the referenced FMU file within these toolchain plugin binary folders.
2. Modify the `/asset/VehicleDB.json` file.
   - This example FMU model was configured for the "ToyotaPrius2010" vehicle.
   - Create a new entry or modify an already existing "ToyotaPrius2010" entry so that the "vehicle_dynamics_descriptor" entry points to the previously copied `aimvehicledynamics_simple_car_fmu.json` file.
3. Run a simulation with the previously created or modified vehicle as the ego vehicle.