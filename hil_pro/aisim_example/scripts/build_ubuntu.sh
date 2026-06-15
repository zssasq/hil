#!/bin/bash

set -e

SCRIPT_PATH=`realpath $0`
SCRIPT_DIR=`dirname $SCRIPT_PATH`
PROJECT_DIR=`dirname $SCRIPT_DIR`
BUILD_DIR=$PROJECT_DIR/build
mkdir -p $BUILD_DIR

cmake -B build -S $PROJECT_DIR \
    -DCMAKE_INSTALL_PREFIX:PATH=$BUILD_DIR/output/  \
    -DSDK_URI="file://${PROJECT_DIR}/aisim_sdk/aiSim_sdk-5.8.0-Release-Ubuntu2004.tar.xz" \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo $@


cmake --build build -j 8
