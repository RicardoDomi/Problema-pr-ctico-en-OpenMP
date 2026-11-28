#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
local_dir=$PWD
diego='/Users/diegosilva12/mpi-stack/proyecto-final/MPI'
kraata='/home/kraata/mpi/proyecto-final/MPI'
datos="$local_dir/10_millones_numeros.txt"
if [ ! -f "$datos" ]; then echo "Falta $datos" >&2; exit 1; fi
hash=$(shasum -a 256 "$datos" | awk '{print $1}')
if [ "$hash" != d196c862346c11f190424798e3dbad52144a60c4e2e92663fd884e343de3cc8d ]; then
    echo 'El archivo no coincide con el SHA-256 oficial del PDF.' >&2; exit 1
fi
sesion=$(date +%Y%m%d-%H%M%S)
evidencia="$local_dir/evidencias/red-$sesion"
opts=(-o BatchMode=yes -o ConnectTimeout=8)
mkdir -p "$evidencia"
printf 'SHA-256 oficial: %s\n' "$hash" > "$evidencia/datos.txt"
sh hardware.sh > "$evidencia/hardware-ricardo.txt" 2>&1
ssh "${opts[@]}" diegosilva12@100.126.167.109 "sh '$diego/hardware.sh'" > "$evidencia/hardware-diego.txt" 2>&1
ssh "${opts[@]}" kraata "sh '$kraata/hardware.sh'" > "$evidencia/hardware-kraata.txt" 2>&1
# Datos solo en el maestro. Cada equipo conserva su log local de MPI.
/Users/richard/mpi/bin/mpirun-tailscale \
    --timeout 600 --bind-to none --output tag \
    --mca btl_tcp_if_include 100.64.0.0/10 \
    -np 1 --host localhost "$local_dir/percentiles_mpi" \
    --datos "$datos" --logs "$evidencia/logs" "$@" \
    : -np 1 --host 100.126.167.109 "$diego/percentiles_mpi" \
    --logs "$diego/evidencias/$sesion" "$@" \
    : -np 1 --host kraata "$kraata/percentiles_mpi" \
    --logs "$kraata/evidencias/$sesion" "$@" \
    2>&1 | tee "$evidencia/ejecucion.log"
scp "${opts[@]}" "diegosilva12@100.126.167.109:$diego/evidencias/$sesion/log_*.txt" "$evidencia/"
scp "${opts[@]}" "kraata:$kraata/evidencias/$sesion/log_*.txt" "$evidencia/"
echo "Evidencia guardada en $evidencia"
