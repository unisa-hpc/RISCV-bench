if [ $# -ne 3 ]; then
  echo "Usage: $0 cxx_compiler:<path_to_cxx_compiler> install_dir:<path_to_install_dir> build_path:<path_to_build_dir>"
  exit   
fi
cxx_compiler=$1
install_dir=$2
build_dir=$3
../scripts/rvv1_llvm.sh 0 0 0 ${cxx_compiler} "/software-local/riscv-gcc-8/riscv64-unknown-linux-gnu/" "/software-local/riscv-gcc-8/sysroot/" ${install_dir}/single-thread/
make install -j 
rm -rf ${build_dir}/build/*

../scripts/rvv1_llvm.sh 1 0 0 ${cxx_compiler} "/software-local/riscv-gcc-8/riscv64-unknown-linux-gnu/" "/software-local/riscv-gcc-8/sysroot/" ${install_dir}/auto-vec/
make install -j
rm -rf ${build_dir}/build/*

../scripts/rvv1_llvm.sh 0 1 0 ${cxx_compiler} /software-local/riscv-gcc-8/riscv64-unknown-linux-gnu/ /software-local/riscv-gcc-8/sysroot/ ${install_dir}/openmp-simd/
make install -j
rm -rf ${build_dir}/build/*

# ../scripts/build_acpp.sh 1 /home/ubuntu/software-local/adaptivecpp/bin/acpp /home/ubuntu/lcarpent/exe/sycl-vect
# make install -j 
# rm -rf /home/ubuntu/lcarpent/RISCV-bench/build/*

