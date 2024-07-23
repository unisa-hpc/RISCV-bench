
# Check if the script received an argument
if [ $# -ne 5 ]; then
  echo "Usage: $0 is_auto_vect:<0|1> omp_simd_enable:<0|1>  omp_parallel_for_enable:<0|1> path_to_gcc_compiler install_dir_path"
  exit   
fi

# Store the argument in a variable
is_auto_vect=$1
is_omp_simd_enable=$2
is_omp_enable=$3
cxx_compiler=$4
install_dir=$5
# Initialize the variable to hold the flag
auto_vect_flag=""
arch=""
# Set the auto-vect flag
if [ "$is_auto_vect" -eq 1 ]; then
  auto_vect_flag="-ftree-vectorize -fopt-info-vec"     #full description: -fopt-info-vec-all 
  arch="-march=rv64gcv0p7"
elif [ "$is_auto_vect" -eq 0 ]; then
  auto_vect_flag="-fno-tree-vectorize -fopt-info-vec"  #full description: -fopt-info-vec-all
  arch="-march=rv64gc"
else
  echo "Invalid input. Please enter 0 or 1."
  exit
fi
openmp_flag=""
if [ "$is_omp_simd_enable" -eq 1 ]; then
  openmp_flag="-fopenmp-simd"
  arch="-march=rv64gcv0p7"
fi
if [ "$is_omp_enable" -eq 1 ]; then
  openmp_flag="-fopenmp"
  arch="-march=rv64gc"
else
  openmp_flag=""
  arch="-march=rv64gc"
fi





# 1 to generate vector instruction
cmake \
 -DCMAKE_CXX_COMPILER="${cxx_compiler}" \
 -DCMAKE_CXX_FLAGS="-O3 ${auto_vect_flag} ${openmp_flag} ${arch} --save-temps -static" \
 -DCMAKE_CXX_FLAGS_RELEASE="-O3 ${auto_vect_flag} ${openmp_flag} ${arch} --save-temps -static" \
 -DENABLE_RISCV_BENCH=OFF \
 -DSINGLE_CORE=${is_omp_simd_enable} \
 -DMULTI_CORE=${is_omp_enable} \
 -DENABLE_FAST_EXP=0 \
 -DCMAKE_BUILD_TYPE="Release" \
 -DCMAKE_INSTALL_PREFIX=${install_dir} \
..