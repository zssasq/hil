#!/bin/bash

sudo apt install -y libx11-dev

if ! command -v cmake &> /dev/null; then
    sudo pip install cmake==3.26.4
else
    version=$(cmake --version | head -n 1 | awk '{print $3}')

    if [ "$version" = "3.26.4" ]; then
        echo "cmake  has installed "
    else
        sudo pip uninstall cmake -y
        sudo apt remove cmake -y
        sudo pip install cmake==3.26.4
    fi
fi
