#!/bin/bash
SCRIPT_PATH=`realpath $0`
SCRIPT_DIR=`dirname $SCRIPT_PATH`
PROJECT_DIR=`dirname $SCRIPT_DIR`

CLIENT_PID=`pidof hil_client_thor`
echo $CLIENT_PID

SERVER_PID=`pidof aisim-5.8.0.bin`
echo $SERVER_PID

PERF_DATA="${PROJECT_DIR}/logs/perf.data"
PERF_RES="${PROJECT_DIR}/logs/flamegraph.svg"
perf record  -F 99 -a -g -p $CLIENT_PID -p $SERVER_PID -o $PERF_DATA

# git clone https://github.com/brendangregg/Flamegraph.git
perf script -i $PERF_DATA | iconv -f ISO-8859-1 -t UTF-8 |  \
    ./Flamegraph/stackcollapse-perf.pl | \
    ./Flamegraph/flamegraph.pl --width 1800 > $PERF_RES

# perf script -i logs/perf.data | iconv -f ISO-8859-1 -t UTF-8 |  \
#     ./Flamegraph/stackcollapse-perf.pl | \
#     ./Flamegraph/flamegraph.pl --width 2000 > logs/flamegraph.svg    
