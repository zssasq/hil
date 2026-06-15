find_package(aisim ${AISIM_VERSION} EXACT COMPONENTS sdk REQUIRED)
find_package(tc_core ${AISIM_VERSION} EXACT COMPONENTS sdk REQUIRED)

add_subdirectory(resources)
add_subdirectory(minimal_driving)
add_subdirectory(sensors)
add_subdirectory(simple_car_fmu)
add_subdirectory(minimal_arbitration)
