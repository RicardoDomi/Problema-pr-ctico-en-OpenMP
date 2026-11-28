#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
diego='/Users/diegosilva12/mpi-stack/proyecto-final/MPI'
kraata='/home/kraata/mpi/proyecto-final/MPI'
opts=(-o BatchMode=yes -o ConnectTimeout=8)
# No se publica en GitHub. Se copian fuentes y se compila un binario por sistema.
ssh "${opts[@]}" diegosilva12@100.126.167.109 hostname
ssh "${opts[@]}" kraata hostname
for equipo in diegosilva12@100.126.167.109 kraata; do
    if [ "$equipo" = kraata ]; then destino=$kraata; else destino=$diego; fi
    ssh "${opts[@]}" "$equipo" /bin/sh -s -- "$destino" <<'REMOTO'
set -eu
destino=$1
if [ -d "$destino" ]; then
    copia="$destino.respaldo-$(date +%Y%m%d-%H%M%S)"
    cp -R "$destino" "$copia"
fi
mkdir -p "$destino"
REMOTO
    scp "${opts[@]}" 'Calculo de percentiles.cpp' Makefile compilar.sh hardware.sh "$equipo:$destino/"
    ssh "${opts[@]}" "$equipo" "sh '$destino/compilar.sh'"
done
sh compilar.sh
echo 'Fuentes compiladas en las tres computadoras.'
