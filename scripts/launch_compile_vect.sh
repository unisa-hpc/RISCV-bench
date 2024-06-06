../scripts/rvv_gcc.sh 0 0 0 /usr/bin/g++ /home/ubuntu/lcarpent/exe/single-thread/
make install -j 
rm -rf /home/ubuntu/lcarpent/RISCV-bench/build/*

../scripts/rvv_gcc.sh 1 0 0 /usr/bin/g++ /home/ubuntu/lcarpent/exe/auto-vec/
make install -j
rm -rf /home/ubuntu/lcarpent/RISCV-bench/build/*

../scripts/rvv_gcc.sh 0 1 0 /usr/bin/g++ /home/ubuntu/lcarpent/exe/openmp-simd/
make install -j
rm -rf /home/ubuntu/lcarpent/RISCV-bench/build/*

../scripts/build_acpp.sh 1 /home/ubuntu/software-local/adaptivecpp/bin/acpp /home/ubuntu/lcarpent/exe/sycl-vect
make install -j 
rm -rf /home/ubuntu/lcarpent/RISCV-bench/build/*

