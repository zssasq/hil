#!/bin/bash

set -e

SCRIPT_PATH=`realpath $0`
SCRIPT_DIR=`dirname $SCRIPT_PATH`

PROJECT_DIR=`dirname $SCRIPT_DIR`

find tros_examples/image_msg_example -not -path '*/build/*' \( -name '*.cpp' -o -name '*.h' -o -name '*.cc' \) | xargs clang-format -i
find clients/apps/my_subscriber -not -path '*/imgui_extension/*' \( -name '*.cpp' -o -name '*.h' -o -name '*.cc' \) | xargs clang-format -i
find libs/hil_common_rscl -not -path '*/build/*' \( -name '*.cpp' -o -name '*.h' -o -name '*.cc' \) | xargs clang-format -i
find plugins/sensors/async_camera -not -path '*/build/*' \( -name '*.cpp' -o -name '*.h' -o -name '*.cc' \) | xargs clang-format -i


find libs/hil_common_rscl -not -path '*/build/*' \( -name '*.cpp' -o -name '*.h' -o -name '*.cc' \) | xargs clang-format -i
find plugins/sensors/async_camera_rscl -not -path '*/build/*' \( -name '*.cpp' -o -name '*.h' -o -name '*.cc' \) | xargs clang-format -i
find clients/apps/camera_view_zmq -not -path '*/build/*' \( -name '*.cpp' -o -name '*.h' -o -name '*.cc' \) | xargs clang-format -i
find clients/apps/hil_client_thor -not -path '*/build/*' \( -name '*.cpp' -o -name '*.h' -o -name '*.cc' \) | xargs clang-format -i
find clients/apps/my_subscriber_lidar -not -path '*/imgui_extension/*' \( -name '*.cpp' -o -name '*.h' -o -name '*.cc' \) | xargs clang-format -i
