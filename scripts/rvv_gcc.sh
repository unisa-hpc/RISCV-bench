
# Check if the script received an argument
if [ $# -eq 4 ]; then
  echo "Usage: $0 is_auto_vect:<0|1> omp_simd_enable:<0|1>  omp_parallel_for_enable:<0|1> path_to_gcc_compiler install_dir_path"
  return   
fi

# Store the argument in a variable
is_auto_vect=$1
is_single_core=$2
is_multi_core=$3
cxx_compiler=$4
install_dir=$5
# Initialize the variable to hold the flag
auto_vect_flag=""
# Set the auto-vect flag
if [ "$is_auto_vect" -eq 1 ]; then
  auto_vect_flag="-ftree-vectorize -fopt-info-vec-all"
elif [ "$is_auto_vect" -eq 0 ]; then
  auto_vect_flag="-fno-tree-vectorize -fopt-info-vec-all"
else
  echo "Invalid input. Please enter 0 or 1."
  return
fi
openmp_flag=""
if [ "$is_single_core" -eq 1 ] || [ "$is_multi_core" -eq 1 ]; then
  openmp_flag="-fopenmp"
fi



# 1 to generate vector instruction
cmake \
 -DCMAKE_CXX_COMPILER="${cxx_compiler}" \
 -DCMAKE_CXX_FLAGS="-O3 ${auto_vect_flag} ${openmp_flag} -march=rv64gcv0p7 --save-temps -static" \
 -DCMAKE_CXX_FLAGS_RELEASE="-O3 ${auto_vect_flag} ${openmp_flag} -march=rv64gcv0p7 --save-temps -static" \
 -DENABLE_RISCV_BENCH=OFF \
 -DSINGLE_CORE=${is_single_core} \
 -DMULTI_CORE=${is_multi_core} \
 -DENABLE_FAST_EXP=0 \
 -DCMAKE_BUILD_TYPE="Release" \
 -DCMAKE_INSTALL_PREFIX=${install_dir} \
..