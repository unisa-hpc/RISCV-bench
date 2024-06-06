# Check if the script received an argument
if [ $# -ne 3 ]; then
  echo "Usage: $0 auto_vect:<0|1> cxx_compiler:<path_to_sycl_compiler> install_dir:<path_to_install_dir>"
  exit   
fi

enable_vect= $1
auto_vect_flag="-ftree-vectorize"
if [ "$enable_vect" -eq 0 ]; then
  enable_vect="-fno-tree-vectorize"
fi

auto_vect_flag=
cxx_compiler=$2
install_dir=$3
cmake \
 -DCMAKE_CXX_COMPILER="${cxx_compiler}" \
 -DCMAKE_CXX_FLAGS="-O3 ${auto_vect_flag} --acpp-targets=omp.accelerated" \
 -DRISCV_BENCH=OFF \
 -DENABLE_SYCL=ON \
 -DSYCL_IMPL="AdaptiveCpp" \
 -DCMAKE_INSTALL_PREFIX=${install_dir} \
..
