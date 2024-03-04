
#CC=gcc -std=c99
ARCH=-march=rv64imafdcv0p7
CC=/home/mohammad/Downloads/Xuantie-riscv64-linux-x86_64-20210618/riscv64-linux-x86_64/bin/riscv64-unknown-linux-gnu-gcc-8.4.0 -std=c99 $(ARCH)
CXX=g++ $(ARCH)
FC=gfortran $(ARCH)
flags = -O3 -fstrict-aliasing -fivopts
vecflags = -ftree-vectorize 
novecflags = -fno-tree-vectorize
omp_flags=-fopenmp

ifdef VEC_REPORT
vecflags+=-ftree-vectorizer-verbose=1 -fopt-info-vec=gcc.vect -fopt-info-vec-missed=gcc.miss -fno-inline
endif

ieee_math_flags=
fast_math_flags=-ffast-math

ifdef PRECISE_MATH
$(warning No 'precise' math flags for GNU!)
endif

