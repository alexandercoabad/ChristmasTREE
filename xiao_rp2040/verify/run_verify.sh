#!/usr/bin/env bash
# Proves the XIAO port draws the same picture as the Verilog in ../../src.
# Needs: iverilog (Icarus Verilog) and gcc. Takes about a minute.
set -e
cd "$(dirname "$0")"
command -v iverilog >/dev/null || { echo "Please install iverilog first"; exit 1; }
iverilog -g2012 -o sim tb_dump.v ../../src/project.v ../../src/hvsync_generator.v
vvp sim | tail -1                       # dumps ref_<frame>.bin for 12 frame counters
gcc -O2 -o compare_host compare_host.c ../firmware/scene.c ../firmware/engine.c
./compare_host                          # exits non-zero on any mismatch
