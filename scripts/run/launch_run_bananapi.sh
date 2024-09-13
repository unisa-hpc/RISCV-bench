#!/bin/bash

if [ $# -ne 5 ]; then
  echo "Usage: $0 <path_to_exe_folder> <path_to_src_folder> <output_file_folder> <size_of_bench> <num_runs>"
  exit 1
fi

exe_folder=$1
src_folder=$2
out_folder=$3
size_benchmarks=$4
num_runs=$5

#python3 run_bananapi_bench.py "$exe_folder" "$src_folder" "$out_folder" "$size_benchmarks" "$num_runs"


python3 scripts/run/run_bananapi_bench.py ${exe_folder}/bin/benchmarks/ ${src_folder}  ${out_folder} ${size_benchmarks} ${num_runs}
