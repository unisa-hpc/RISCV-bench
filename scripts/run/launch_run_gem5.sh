#!/bin/bash
if [ $# -ne 5 ]; then
  echo "Usage: $0 <path_to_exe_folder> <path_to_src_folder> <results_folder> <path_to_gem5.opt> <size: t|s|m|l>"
  exit 1
fi
python3 scripts/run/run_gem5_bench.py "$1/bin/benchmarks/" "$2" "$3" "$4" scripts/gem5/bpi_f3.py "$5"
