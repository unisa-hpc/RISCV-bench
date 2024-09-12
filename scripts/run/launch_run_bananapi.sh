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


for subfolder in $(ls -d ${exe_folder}/*/); do
 
  subfolder_name=$(basename ${subfolder})
  
  echo "Running benchmarks in subfolder: ${subfolder_name}"

  python3 scripts/run/run_bananapi_bench.py "${subfolder}" "${src_folder}" "${out_folder}/${subfolder_name}" "${size_benchmarks}" "${num_runs}"
done
