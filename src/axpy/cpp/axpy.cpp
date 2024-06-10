#include <iostream>
#include <vector>
#include <cassert>
#include <cmath>
#include "utils.h"
#include <stdlib.h>
#ifdef RISCV_BENCH
#include "riscv_util.h"
#endif
#include "timer.hpp"
#define ALIGNMENT 32
// Ref version
void axpy_ref(float a,  float *__restrict__ __attribute__ ((aligned (ALIGNMENT))) dx, float *__restrict__  __attribute__ ((aligned (ALIGNMENT)))dy, int size)
{
  
    int N = size;

    // #pragma omp simd aligned(dx_ptr,dy_ptr:ALIGNMENT)

    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for
    #endif
    for (int i = 0; i < N; i++)
    {
        dy[i] += a * dx[i];
    }
}

void init_vector(float* __restrict__ __attribute__ ((aligned (ALIGNMENT))) pv, float value, int size)
{
    for (int i = 0; i < size;i++){
        pv[i]=value;
    }
}

int main(int argc, char *argv[])
{
    float a = 1;
    size_t n;
    if (argc == 2)
        n = 1024 * std::atol(argv[1]); // input argument: vector size in Ks
    else
        n = (30 * 1024);

    float* dx= (float *) aligned_alloc(ALIGNMENT,n *sizeof(float));
    float* dy= (float *) aligned_alloc(ALIGNMENT,n *sizeof(float));
    float* dy_ref= (float *) aligned_alloc(ALIGNMENT,n * sizeof(float));

    auto start = get_time();

    init_vector(dx, 1, n);
    init_vector(dy, 2, n);

    auto end = get_time();
    // init vec time
    float init_vec_time = elapsed_time(start, end);

    // Start instruction and cycles count of the region of interest
    unsigned long cycles1, cycles2, instr2, instr1;
    start = get_time();
#ifdef RISCV_BENCH
    instr1 = get_inst_count();
    cycles1 = get_cycles_count();
#endif
    axpy_ref(a, dx, dy, n);
#ifdef RISCV_BENCH
    // End instruction and cycles count of the region of interest
    instr2 = get_inst_count();
    cycles2 = get_cycles_count();
#endif
    // Instruction and cycles count of the region of interest
    end = get_time();

    float ref_time = elapsed_time(start, end);
#ifdef RISCV_BENCH
    std::cout << "NUMBER OF EXEC CYCLES :" << cycles2 - cycles1 << std::endl;
    std::cout << "NUMBER OF INSTRUCTIONS EXECUTED :" << instr2 - instr1 << std::endl;
#endif
    std::cout << "init_time [µ]: " << init_vec_time << std::endl;
    std::cout << "ref_time [µ]: " << ref_time << std::endl;
    std::cout << "total_time [µ]: " << init_vec_time + ref_time << std::endl;
    free(dx);
    free(dy);
    free(dy_ref);

    return 0;
}
