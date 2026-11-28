#!/bin/sh
set -eu
cd "$(dirname "$0")"
unset OMPI_PREFIX PMIX_PREFIX PRTE_PREFIX
if [ -x /Users/richard/mpi/stack/openmpi-5.0.10-tailscale/bin/mpic++ ]; then
    compilador=/Users/richard/mpi/stack/openmpi-5.0.10-tailscale/bin/mpic++
elif [ -x /Users/diegosilva12/mpi-stack/openmpi-5.0.10-tailscale/bin/mpic++ ]; then
    compilador=/Users/diegosilva12/mpi-stack/openmpi-5.0.10-tailscale/bin/mpic++
elif [ -x /home/kraata/mpi/stack/openmpi-5.0.10/bin/mpic++ ]; then
    compilador=/home/kraata/mpi/stack/openmpi-5.0.10/bin/mpic++
else
    compilador=mpic++
fi
make CXX="$compilador"
