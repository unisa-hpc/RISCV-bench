#include <iostream>
#include <vector>
#include <cassert>
#include <cmath>
#include "utils.h"
#ifdef RISCV_BENCH
#include "riscv_util.h"
#endif
#include "timer.hpp"
#include "sycl/sycl.hpp"

// Ref version
void axpy_ref(sycl::queue &q, const float a, std::vector<float> &dx, std::vector<float> &dy)
{
    assert(dx.size() == dy.size());
    sycl::buffer<float, 1> dx_buf{dx};
    sycl::buffer<float, 1> dy_buf{dy};
    q.submit([&](sycl::handler &cgh)
             {
                 // accessor
                 sycl::accessor dx_acc{dx_buf, cgh, sycl::read_only};
                 sycl::accessor dy_acc{dy_buf, cgh, sycl::read_write};
                 cgh.parallel_for(sycl::range<1>{dx.size()}, [=](sycl::id<1> idx)
                                  { dy_acc[idx] += a * dx_acc[idx]; });
                 // parallel:for
             });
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
#ifdef RISCV_BENCH
    instr1 = get_inst_count();
    cycles1 = get_cycles_count();
#endif

    sycl::queue q(sycl::cpu_selector_v);
    sycl::device dev = q.get_device();

    std::cout << "Devide name: " << dev.get_info<sycl::info::device::name>() << std::endl;
    start = get_time();
    axpy_ref(q, a, dx, dy);
    q.wait();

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

    // for (size_t i = 0; i < dx.size(); i++)
    // {
    //     assert(dy[i] == 3);
    // }

    return 0;
}
