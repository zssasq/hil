#!/bin/bash
declare PID=`pidof aisim-5.8.0.bin`

if [ -z "$1" ]; then
  echo "Use default PID($PID) for aisim"
else
  PID=$1
fi
DUR=${2:-20}
OUTDIR=perf_collect_$(date +%Y%m%d_%H%M%S)
mkdir -p $OUTDIR
echo "Collecting for PID=$PID DUR=$DUR -> $OUTDIR"

# nvidia-smi snapshot loop
nvidia-smi --query-gpu=index,name,pstate,utilization.gpu,utilization.encoder,encoder.stats.sessionCount,encoder.stats.averageLatency,utilization.memory,memory.used,power.draw,temperature.gpu --format=csv -l 1 > $OUTDIR/nvidia_smi.csv &
SMIPID=$!

# top threads snapshot
top -H -b -n 1 -p $PID > $OUTDIR/top_threads.txt

# perf stat
sudo perf stat -p $PID -e cycles,instructions,cache-references,cache-misses,branch-misses,context-switches,cpu-migrations -o $OUTDIR/perf_stat.txt sleep $DUR &

# perf record
sudo perf record -F 99 -p $PID -g -o $OUTDIR/perf.data -- sleep $DUR

# stop nvidia sampling
kill $SMIPID 2>/dev/null || true

# perf script for flamegraph
sudo perf script -i $OUTDIR/perf.data | iconv -f ISO-8859-1 -t UTF-8 |  \
    ./Flamegraph/stackcollapse-perf.pl | \
    ./Flamegraph/flamegraph.pl --width 1800 > $OUTDIR/flamegraph.svg
echo "Collected. Outputs in $OUTDIR"
