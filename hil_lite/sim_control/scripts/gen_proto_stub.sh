#!/bin/bash

set -e

ROOT_PATH="$(cd "$(dirname "$(dirname "${BASH_SOURCE[0]}")")" && pwd)"

IDL_PATH="$ROOT_PATH/sim_control"


if [ "$1" != "clean" ]; then
    INCLUDE_FILES="
    ad_msg_idl/std_msgs/*.capnp
    ad_msg_idl/ad_gac/fusionlane.capnp
    ad_msg_idl/perception/*.capnp
    "

    EXCLUDE_FILES=""

    echo $INCLUDE_FILES
    # capnp-stub-generator -d $IDL_PATH -r -p $INCLUDE_FILES -e $EXCLUDE_FILES
    capnp-stub-generator -d $IDL_PATH -r -p $INCLUDE_FILES 

    echo -e "\nGenerate capnp stub file successful."

else

    find $IDL_PATH/ad_msg_idl \( -name "*.py" -o -name "*.pyi" \) -type f -exec rm -f {} + 
    echo -e "\nClean stub file successful."

fi

