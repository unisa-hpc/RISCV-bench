# Check if the script received an argument
if [ $# -ne 2 ]; then
  echo "Usage: $0 cxx_compiler:<path_to_sycl_compiler> install_dir:<path_to_install_dir>"
  return   
fi

cxx_compiler=$1
install_dir=$2
cmake \
 -DCMAKE_CXX_COMPILER="${cxx_compiler}" \
 -DCMAKE_CXX_FLAGS="-O3 ${auto_vect_flag} --acpp-targets=omp.accelerated" \
 -DRISCV_BENCH=OFF \
 -DENABLE_SYCL=ON \
 -DSYCL_IMPL="AdaptiveCpp" \
 -DCMAKE_INSTALL_PREFIX=${install_dir} \
..
