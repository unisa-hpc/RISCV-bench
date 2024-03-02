#include <assert.h>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string.h>
#include <string>
#include <sycl/sycl.hpp>
#include <timer.hpp>
// #ifdef USE_RISCV_VECTOR
// #include "../../common/vector_defines.h"
// #endif

#ifdef RISCV_BENCH
#include "riscv_util.h"
#endif

using namespace std;
#define DATA_TYPE float
#define RESULT_PRINT
string outfilename;

/* Array initialization. */
static void init_array(int n, DATA_TYPE **A, DATA_TYPE **B) {
  int i, j;

  for (i = 0; i < n; i++)
    for (j = 0; j < n; j++) {
      A[i][j] = ((DATA_TYPE)i * (j + 2) + 2) / n;
      B[i][j] = ((DATA_TYPE)i * (j + 3) + 3) / n;
    }
}

/* Main computational kernel. The whole function will be timed,
   including the call and return. */
static void kernel_jacobi_2d(int tsteps, int n, DATA_TYPE **__restrict__ A,
                             DATA_TYPE **__restrict__ B) {
  int t, i, j;
  sycl::queue q{sycl::gpu_selector_v};
  std::cout << "Device name: "
            << q.get_device().get_info<sycl::info::device::name>() << std::endl;
  {
    sycl::range<2> rng{static_cast<size_t>(n), static_cast<size_t>(n)};
    sycl::buffer<DATA_TYPE, 2> A_buf{*A, rng};
    sycl::buffer<DATA_TYPE, 2> B_buf{*B, rng};
    for (t = 0; t < tsteps; t++) {

      q.submit([&](sycl::handler &cgh) {
        sycl::accessor A_acc{A_buf, cgh, sycl::read_only};
        sycl::accessor B_acc{B_buf, cgh, sycl::write_only};
        cgh.parallel_for(sycl::range<2>{static_cast<size_t>(n-2), static_cast<size_t>(n-2)}, [=](sycl::id<2> id) {
          auto i = id[0] + 1;
          auto j = id[1] + 1;
          B_acc[i][j] =
              (0.2f) * (A_acc[i][j] + A_acc[i][j - 1] + A_acc[i][1 + j] +
                        A_acc[1 + i][j] + A_acc[i - 1][j]);
        });
      });

      q.submit([&](sycl::handler &cgh) {
        sycl::accessor A_acc{A_buf, cgh, sycl::write_only};
        sycl::accessor B_acc{B_buf, cgh, sycl::read_only};
        cgh.parallel_for(sycl::range<2>{static_cast<size_t>(n-2), static_cast<size_t>(n-2)}, [=](sycl::id<2> id) {
          auto i = id[0] + 1 ;
          auto j = id[1] + 1 ;
          A_acc[i][j] =
              (0.2f) * (B_acc[i][j] + B_acc[i][j - 1] + B_acc[i][1 + j] +
                        B_acc[1 + i][j] + B_acc[i - 1][j]);
        });
      });
    }
  }
  // #ifndef USE_RISCV_VECTOR
  // for (t = 0; t < tsteps; t++)
  // {
  //   for (i = 1; i < n - 1; i++)
  //     for (j = 1; j < n - 1; j++)
  //       B[i][j] = (0.2f) * (A[i][j] + A[i][j - 1] + A[i][1 + j] + A[1 + i][j]
  //       + A[i - 1][j]);

  //   for (i = 1; i < n - 1; i++)
  //     for (j = 1; j < n - 1; j++)
  //       A[i][j] = (0.2f) * (B[i][j] + B[i][j - 1] + B[i][1 + j] + B[1 + i][j]
  //       + B[i - 1][j]);
  // }
}

void output_printfile(int n, DATA_TYPE **A, string &outfile) {
  ofstream myfile;
  myfile.open(outfile);
  assert(myfile.is_open());

  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++) {
      myfile << std::fixed << std::setprecision(4) << A[i][j] << " ";
      if (j == n - 1)
        myfile << A[i][j] << "\n";
    }

  myfile.close();
}

int main(int argc, char **argv) {
  if (argc != 4) {
    printf("Usage: jacobi-2D width N TSTEPS output_file\n");
    exit(0);
  }

  int N = atoi(argv[1]);
  int TSTEPS = atoi(argv[2]);
  outfilename = argv[3];
  /* Retrieve problem size. */
  int n = N;
  int tsteps = TSTEPS;

  DATA_TYPE **A;
  DATA_TYPE **B;
  /* Variable declaration/allocation. */
  A = (DATA_TYPE **)malloc(n * sizeof(DATA_TYPE *));
  B = (DATA_TYPE **)malloc(n * sizeof(DATA_TYPE *));
  for (int i = 0; i < n; i++) {
    A[i] = (DATA_TYPE *)malloc(n * sizeof(DATA_TYPE));
    B[i] = (DATA_TYPE *)malloc(n * sizeof(DATA_TYPE));
  }

  auto start = get_time();
#ifdef RISCV_BENCH
  auto instr1 = get_inst_count();
  auto cycles1 = get_cycles_count();
#endif
  /* Initialize array(s). */
  init_array(n, A, B);

  /* Start timer. */
  auto end = get_time();

  auto init_time = elapsed_time(start, end);

  start = get_time();
  /* Run kernel. */
  kernel_jacobi_2d(tsteps, n, A, B);
#ifdef RISCV_BENCH
  // End instruction and cycles count of the region of interest
  auto instr2 = get_inst_count();
  auto cycles2 = get_cycles_count();
#endif
  // stopping time
  end = get_time();

  auto ref_time = elapsed_time(start, end);

#ifdef RISCV_BENCH
  std::cout << "NUMBER OF EXEC CYCLES :" << cycles2 - cycles1 << std::endl;
  std::cout << "NUMBER OF INSTRUCTIONS EXECUTED :" << instr2 - instr1
            << std::endl;
#endif
  std::cout << "init_time [µ]: " << init_time << std::endl;
  std::cout << "ref_time [µ]: " << ref_time << std::endl;
  std::cout << "total_time [µ]: " << init_time + ref_time << std::endl;

#ifdef RESULT_PRINT
  output_printfile(n, A, outfilename);
#endif // RESULT_PRINT



  return 0;
}
