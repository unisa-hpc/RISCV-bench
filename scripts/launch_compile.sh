../scripts/rvv_gcc.sh 0 0 1 /usr/bin/g++ /home/ubuntu/lcarpent/exe/multi-thread/
make install -j 
rm -rf /home/ubuntu/lcarpent/RISCV-bench/build/*
../scripts/rvv_gcc.sh 0 0 0 /usr/bin/g++ /home/ubuntu/lcarpent/exe/single-thread/
make install -j 
rm -rf /home/ubuntu/lcarpent/RISCV-bench/build/*
../scripts/build_acpp.sh /home/ubuntu/software-local/adaptivecpp/bin/acpp /home/ubuntu/lcarpent/exe/sycl
make install -j 
rm -rf /home/ubuntu/lcarpent/RISCV-bench/build/*

