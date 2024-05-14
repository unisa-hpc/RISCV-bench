# Check if the script received an argument
if [ $# -eq 0 ]; then
  echo "Usage: $0 is_auto_vect:<0|1> omp_simd_enable:<0|1>  omp_parallel_for_enable:<0|1>"
  return   
fi

cxx_compiler=$1
cmake \
 -DCMAKE_CXX_COMPILER="${cxx_compiler}" \
 -DCMAKE_CXX_FLAGS="-O3 ${auto_vect_flag} --acpp-targets=omp.accelerated" \
 -DRISCV_BENCH=OFF \
 -DENABLE_SYCL=ON \
 -DSYCL_IMPL="AdaptiveCpp" \
..
