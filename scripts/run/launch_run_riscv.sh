if [ $# -ne 4 ]; then
  echo "Usage: $0 exe_folder:<path_to_exe_folder> src_dir:<path_to_src_folder> results:<path_to_results> runs:<num_runs>"
  exit   
fi
exe=$1
src=$2
results=$3
num_runs=$4
python3 scripts/run/run_riscv_bench.py ${exe}/bin/benchmarks/ ${src}  ${results} ${num_runs}

