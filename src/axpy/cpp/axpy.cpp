#include <iostream>
#include <vector>
#include <cassert>
#include <cmath>
#include "utils.h"
#ifdef RISCV_BENCH
#include "riscv_util.h"
#endif
#include "timer.hpp"

// Ref version
void axpy_ref(float a, std::vector<float> &dx, std::vector<float> &dy)
{
  
    assert(dx.size() == dy.size());

    // convert to pointer instead of using std::vector to able unsing openmp simd 

    float*  dx_ptr = dx.data();
    float*  dy_ptr = dy.data();

    int N =  dy.size();

    // Define pragma omp simd or pragma omp parallel for 
    // #pragma omp simd aligned(dx_ptr,dy_ptr:32)

    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for
    #endif
    for (size_t i = 0; i < N; i++)
    {
        dy_ptr[i] += a * dx_ptr[i];
    }
}

void init_vector(std::vector<float> &pv, float value)
{
    std::fill(pv.begin(), pv.end(), value);
}

int main(int argc, char *argv[])
{
    float a = 1;
    size_t n;
    if (argc == 2)
        n = 1024 * std::atol(argv[1]); // input argument: vector size in Ks
    else
        n = (30 * 1024);

    std::vector<float> dx(n, 0);
    std::vector<float> dy(n, 0);
    std::vector<float> dy_ref(n, 0);

    auto start = get_time();

    init_vector(dx, 1);
    init_vector(dy, 2);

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
    axpy_ref(a, dx, dy);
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

    return 0;
}
