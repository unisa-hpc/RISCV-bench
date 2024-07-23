
# Check if the script received an argument
if [ $# -ne 7 ]; then
  echo "Usage: $0 is_auto_vect:<0|1> omp_simd_enable:<0|1>  omp_parallel_for_enable:<0|1> cxx_compiler gcc_toolchain sysroot install_dir"
  exit   
fi

# Store the argument in a variable
is_auto_vect=$1
omp_simd_enable=$2
omp_enable=$3
cxx_compiler=$4
gcc_toolchain=$5
sysroot=$6
install_dir=$7

# Initialize the variable to hold the flag
auto_vect_flag=""

# Set the auto-vect flag
if [ "$is_auto_vect" -eq 1 ]; then
  auto_vect_flag="-fvectorize"
elif [ "$is_auto_vect" -eq 0 ]; then
  auto_vect_flag="-fno-vectorize"
else
  echo "Invalid input. Please enter 0 or 1."
  return
fi
openmp_flag=""
if [ "$omp_simd_enable" -eq 1 ]; then
  openmp_flag="-fopenmp-simd"
fi
if [ "$omp_enable" -eq 1 ]; then
  openmp_flag="-fopenmp"
fi



# 1 to generate vector instruction
cmake \
 -DCMAKE_CXX_COMPILER="${cxx_compiler}" \
 -DCMAKE_CXX_FLAGS="-O3 ${auto_vect_flag} -march=rv64gcv1p0 --target=riscv64-unknown-linux-gnu  -static --gcc-toolchain=/software-local/riscv-gcc-13/  --sysroot=/software-local/riscv-gcc-13/sysroot/  ${openmp_flag} --save-temps -static" \
 -DRISCV_BENCH=ON \
 -DSINGLE_CORE=${omp_simd_enable} \
 -DMULTI_CORE=${omp_enable} \
 -DENABLE_FAST_EXP=0 \
 -DCMAKE_INSTALL_PREFIX=${install_dir} \
..