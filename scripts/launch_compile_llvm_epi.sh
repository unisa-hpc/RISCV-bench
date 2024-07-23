if [ $# -ne 4 ]; then
  echo "Usage: $0 vec_extentions:<0.7|1.0> cxx_compiler:<path_to_cxx_compiler> install_dir:<path_to_install_dir> build_path:<path_to_build_dir>"
  exit  /
fi
vec_ext=$1
cxx_compiler=$2
install_dir=$3
build_dir=$4
../scripts/llvm_epi.sh ${vec_ext} 0 0  ${cxx_compiler} ${install_dir}/single-thread/
make install -j 
rm -rf ${build_dir}/build/*

../scripts/llvm_epi.sh ${vec_ext} 1 0  ${cxx_compiler} ${install_dir}/auto-vec/
make install -j
rm -rf ${build_dir}/build/*

../scripts/llvm_epi.sh ${vec_ext} 0 1 ${cxx_compiler} ${install_dir}/openmp-simd/
make install -j
rm -rf ${build_dir}/build/*

# ../scripts/build_acpp.sh 1 /home/ubuntu/software-local/adaptivecpp/bin/acpp /home/ubuntu/lcarpent/exe/sycl-vect
# make install -j 
# rm -rf /home/ubuntu/lcarpent/RISCV-bench/build/*

