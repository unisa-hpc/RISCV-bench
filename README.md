# RISCV-bench


**RISC-V Benchmark Suite**
</br> This repository contains a set of benchmarks for RISC-V and RVV. 
</br> The benchmarks are written in C/C++ and are compiled using gcc/g++. 
</br> *The benchmarks can be compiled using the following command line arguments.*

- `gcc-8.4.0`
    - Specifies the GCC compiler version 8.4.0 

- `-march=<arch>`  
    - Sets the RISC-V target architecture for the compilation.
    - Replace `<arch>` with the specific architecture and vector version (e.g., `rv64imafdcv0p7`).

- `-O3 -ftree-vectorize`  
    - Enables auto vectorization. 

- `-O3 -fno-tree-vectorize`  
    - Disables auto vectorization.

- `-fopt-info-vec`  
    - Outputs detailed vectorization optimization information, helpful for analyzing how the compiler optimizes loops.

- `-O2 -fopenmp`  
    - Enables OpenMP

- `-c -S` 
    - `-c`: Compiles and assembles the source file but does not link it.
    - `-S`: Stops the process after the compilation stage, producing an assembly code output instead of a binary.

- `-o <output_file>` 
    - Specifies the name of the output file.
    - Replace `output_file` with your desired output file name (e.g., `main.exe`).



## Some useful commands to compile manually 

**Using Auto Vectorization** 

- Generates binary with info flag (-fopt-info-vec)
```
$ gcc-8.4.0 -march=<arch> <source.c> -O3 -ftree-vectorize -fopt-info-vec -o <output_file.exe>

$ gcc-8.4.0 -march=rv64imafdcv0p7 main.c -O3 -ftree-vectorize -fopt-info-vec -o main.exe
```

- Generates assembly with info flag (-fopt-info-vec)
```
$ gcc-8.4.0 -march=<arch> <source.c> -O3 -ftree-vectorize -fopt-info-vec -c -S -o <output_file.asm>

$ gcc-8.4.0 -march=rv64imafdcv0p7 main.c -O3 -ftree-vectorize -fopt-info-vec -c -S -o main.exe
```

**No Auto Vectorization** 

- Generates binary with info flag (-fopt-info-vec)
```
$ gcc-8.4.0 -march=<arch> <source.c> -O3 -ftree-vectorize -fopt-info-vec -o <output_file.exe>

$ gcc-8.4.0 -march=rv64imafdcv0p7 main.c -O3 -fno-tree-vectorize -fopt-info-vec -o main.exe
```

- Generates assembly with info flag (-fopt-info-vec)
```
$ gcc-8.4.0 -march=<arch> <source.c> -O3 -fno-tree-vectorize -fopt-info-vec -c -S -o <output_file.asm>

$ gcc-8.4.0 -march=rv64imafdcv0p7 main.c -O3 -fno-tree-vectorize -fopt-info-vec -c -S -o main.asm
```

**Using Pragma openMP**

Using this pragma before loops in the code\
#pragma omp simd\
#pragma omp simd aligned(a,b,....:32)

- Generates binary
```
$ gcc-8.4.0 -march=<arch> "C File".c -O2 -fopenmp -o <output_file.exe>

$ gcc-8.4.0 -march=rv64imafdcv0p7 main.c -O2 -fopenmp -o main.exe
```

- Generates assembly
```
$ gcc-8.4.0 -march=<arch> "C File".c -O2 -fopenmp -c -S -o <output_file.asm>

$ gcc-8.4.0 -march=rv64imafdcv0p7 main.c -O2 -fopenmp -c -S -o main.asm
```
## Using Cmake File 

If you want to compile the benchmarks using the CMake file, you can use the following commands.

Clone RISCV-bench repository

``` $ clone https://github.com/unisa-hpc/RISCV-bench/ ```

Navigate into repo and create a build directory

``` 
$ cd RISCV-bench
$ mkdir build && cd build 
```

Example cross compiling with CMake for RISCV architecture by using g++ compiler

```
cmake -DCMAKE_CXX_COMPILER=riscv64-unknown-linux-gnu-g++ 
-DCMAKE_CXX_FLAGS="-march=rv64imafdcv0p7 -O3 -ftree-vectorize -static" 
-DRISCV_BENCH=ON
-DMULTI_CORE=OFF
-DSINGLE_CORE=ON ..
```




## Running applications

There are provided 5 different simulation sizes (arguments to run the application). 
</br> When you are executing an application, you must write the following arguments to run a predefined simsize.

#### simtiny 
```
blackscholes_args   = "1 input/in_512.input output_prices.txt"
canneal_args        = "1 100 300 input/100.nets 8"
streamcluster_args  = "3 10 128 128 128 10 none output.txt 1"
swaptions_args      = "-ns 8 -sm 512 -nt 1"
particlefilter_args = "-x 128 -y 128 -z 2 -np 256"
pathfinder_args     = "32 32 output.txt"
axpy_args           = "256"
lavaMD_args         = "-cores 1 -boxes1d 1 -outputFile result.txt"
somier_args         = "2 64"
jacobi_2d_args      = "256 1 output.txt"
```

#### simsmall 
```
blackscholes_args   = "1 input/in_4K.input output_prices.txt"
canneal_args        = "1 10000 2000 input/100000.nets 32"
streamcluster_args  = "10 20 128 4096 4096 1000 none output.txt 1"
swaptions_args      = "-ns 8 -sm 4096 -nt 1"
particlefilter_args = "-x 128 -y 128 -z 8 -np 1024"
pathfinder_args     = "1024 128 output.txt"
axpy_args           = "512"
lavaMD_args         = "-cores 1 -boxes1d 4 -outputFile result.txt"
somier_args         = "4 64"
jacobi_2d_args      = "128 10 output.txt"
```  

#### simmedium
```
blackscholes_args   = "1 input/in_16K.input prices.txt"
canneal_args        = "1 15000 2000 input/200000.nets 64"
streamcluster_args  = "10 20 128 8192 8192 1000 none output.txt 1"
swaptions_args      = "-ns 32 -sm 8192 -nt 1"
particlefilter_args = "-x 128 -y 128 -z 16 -np 4096"
pathfinder_args     = "2048 256 output.txt"
axpy_args           = "1024"
lavaMD_args         = "-cores 1 -boxes1d 6 -outputFile result.txt"
somier_args         = "2 128"
jacobi_2d_args      = "256 100 output.txt"
```  

#### simlarge
```
blackscholes_args   = "1 input/in_64K.input prices.txt"
canneal_args        = "1 15000 2000 input/400000.nets 128"
streamcluster_args  = "10 20 128 8192 8192 1000 none output.txt 1"
swaptions_args      = "-ns 64 -sm 16384 -nt 1"
particlefilter_args = "-x 128 -y 128 -z 24 -np 8192"
pathfinder_args     = "2048 1024 output.txt"
axpy_args           = "2048"
lavaMD_args         = "-cores 1 -boxes1d 10 -outputFile result.txt"
somier_args         = "4 128"
jacobi_2d_args      = "256 2000 output.txt"
```