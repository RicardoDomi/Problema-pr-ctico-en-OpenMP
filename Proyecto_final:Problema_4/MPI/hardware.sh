#!/bin/sh
set -eu
date
hostname
uname -sm
if [ "$(uname -s)" = Darwin ]; then
    sw_vers
    /usr/sbin/system_profiler SPHardwareDataType |
        awk '/Model Name:|Model Identifier:|Chip:|Processor Name:|Processor Speed:|Number of Processors:|Total Number of Cores:|Memory:/ {print}'
    /usr/sbin/sysctl hw.physicalcpu hw.logicalcpu hw.memsize || true
    /usr/bin/clang++ --version
else
    lscpu
    free -b
    c++ --version
fi
for candidato in /Users/richard/mpi/stack/openmpi-5.0.10-tailscale/bin/mpic++ /Users/diegosilva12/mpi-stack/openmpi-5.0.10-tailscale/bin/mpic++ /home/kraata/mpi/stack/openmpi-5.0.10/bin/mpic++; do
    if [ -x "$candidato" ]; then
        "$candidato" --showme:version
        "$candidato" --showme:compile
        break
    fi
done
