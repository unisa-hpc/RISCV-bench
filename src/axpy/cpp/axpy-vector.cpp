#include <iostream>
#include <vector>
#include <cassert>
#include <cmath>
#include <time.h>
#include <sys/time.h>
#include "utils.h" 
#include "../../../global/riscv_util.h" 


long long get_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000000) + tv.tv_usec;
}

// Returns the number of seconds elapsed between the two specified times
float elapsed_time(long long start_time, long long end_time) {
    return static_cast<float>(end_time - start_time) / (1000 * 1000);
}

// Ref version
void axpy_ref(float a, std::vector<float>& dx, std::vector<float>& dy) {
    assert(dx.size() == dy.size());
    //pragma omp simd
    for (size_t i = 0; i < dx.size(); i++) {
        dy[i] += a * dx[i];
    }
}

void init_vector(std::vector<float>& pv, float value) {
    std::fill(pv.begin(), pv.end(), value);
}

int main(int argc, char *argv[]) {
    long long start, end;
    start = get_time();
    float a = 1;
    size_t n;
    if (argc == 2)
        n = 1024 * std::atol(argv[1]); // input argument: vector size in Ks
    else
        n = (30 * 1024);
   

    std::vector<float> dx(n, 0);
    std::vector<float> dy(n, 0);
    std::vector<float> dy_ref(n, 0);


    init_vector(dx, 1);
    init_vector(dy, 2);

    end = get_time();
    std::cout << "init_vector time: " << elapsed_time(start, end) << std::endl;
    std::cout << "doing reference axpy , vector size " << n << std::endl;
    start = get_time();

    // Start instruction and cycles count of the region of interest
    unsigned long cycles1, cycles2, instr2, instr1;
    instr1 = get_inst_count();
    cycles1 = get_cycles_count();
    axpy_ref(a, dx, dy);

    // End instruction and cycles count of the region of interest
    instr2 = get_inst_count();
    cycles2 = get_cycles_count();
    // Instruction and cycles count of the region of interest

    std::cout << "-CSR   NUMBER OF EXEC CYCLES :" << cycles2 - cycles1 << std::endl;
    std::cout << "-CSR   NUMBER OF INSTRUCTIONS EXECUTED :" << instr2 - instr1 << std::endl;
    end = get_time();
    std::cout << "axpy_reference time: " << elapsed_time(start, end) << std::endl;
    return 0;
}


