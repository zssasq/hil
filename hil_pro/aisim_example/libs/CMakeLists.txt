cmake_minimum_required(VERSION 3.10)

find_package(aisim ${AISIM_VERSION} CONFIG COMPONENTS sdk REQUIRED)

set(AISIM_EXPORT_NAME toolchain_example-sdk-targets)

# add_subdirectory(zark_proto)
# add_subdirectory(hil_common)
add_subdirectory(hil_common_rscl)
