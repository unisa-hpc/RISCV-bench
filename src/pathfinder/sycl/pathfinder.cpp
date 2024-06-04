#include <assert.h>
#include <fstream>
#include <iostream>
#include <string.h>
#include <string>
#include <sys/time.h>
#include <time.h>
#ifdef RISCV_BENCH
#include "riscv_util.h"
#endif
#include "timer.hpp"
#include <sycl/sycl.hpp>
using namespace std;

/*************************************************************************
 * RISC-V Vectorized Version
 * Author: Cristóbal Ramírez Lazo
 * email: cristobal.ramirez@bsc.es
 * Barcelona Supercomputing Center (2020)
 *************************************************************************/

// #ifdef USE_RISCV_VECTOR
// #include "../../common/vector_defines.h"
// #endif

/************************************************************************/

// Enable RESULT_PRINT in order to see the result vector, for instruction count
// it should be disable
#define RESULT_PRINT
//#define INPUT_PRINT
#define MAXNAMESIZE 1024 // max filename length
#define M_SEED 9
#define MAX_WEIGHT 10
#define NUM_RUNS 1

int rows, cols;
int *wall;
int *result;
float init_vec_time;
string inputfilename;
string outfilename;
//#include "timer.h"

void init(int argc, char **argv);
void run();
void run_vector();
void output_printfile(int *dst, string &filename);

/*************************************************************************/

void init(int argc, char **argv) {
  if (argc != 4) {
    printf("Usage: pathfinder cols, rows, output_file_name\n");
    exit(0);
  }

  cols = atoi(argv[1]);
  rows = atoi(argv[2]);
  outfilename = argv[3];

  printf("cols: %d rows: %d \n", cols, rows);

  wall = new int[rows * cols];
  result = new int[cols];

  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < cols; j++) {
      wall[i * cols + j] = rand() % 10;
    }
  }

#ifdef INPUT_PRINT
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < cols; j++) {
      printf("%d ", wall[i * cols + j]);
    }
    printf("\n");
  }
#endif
}

void fatal(char *s) { fprintf(stderr, "error: %s\n", s); }

#define IN_RANGE(x, min, max) ((x) >= (min) && (x) <= (max))
#define CLAMP_RANGE(x, min, max) x = (x < (min)) ? min : ((x > (max)) ? max : x)
#define MIN(a, b) ((a) <= (b) ? (a) : (b))

int main(int argc, char **argv) {

  auto start_init = get_time();

#ifdef RISCV_BENCH
  instr1 = get_inst_count();
  cycles1 = get_cycles_count();
#endif

  // init function
  init(argc, argv);

#ifdef RISCV_BENCH
  // End instruction and cycles count of the region of interest
  instr2 = get_inst_count();
  cycles2 = get_cycles_count();
#endif

  auto end_init = get_time();
  init_vec_time = elapsed_time(start_init, end_init);
  std::cout << "init_time [µ]: " << init_vec_time << std::endl;

  run();

#ifdef RISCV_BENCH
  std::cout << "NUMBER OF EXEC CYCLES :" << cycles2 - cycles1 << std::endl;
  std::cout << "NUMBER OF INSTRUCTIONS EXECUTED :" << instr2 - instr1
            << std::endl;
#endif
  return EXIT_SUCCESS;
}

void run() {
  int *src, *dst, *temp;
  const int columns = cols;
  sycl::queue q{};
  std::cout << "Device name: "
            << q.get_device().get_info<sycl::info::device::name>() << std::endl;
  auto start = get_time();

  for (int j = 0; j < NUM_RUNS; j++) {
      src = new int[cols];
      auto dst_dev = sycl::malloc_device<int>(static_cast<size_t>(cols), q);
      auto wall_dev = sycl::malloc_device<int>(static_cast<size_t>(rows*cols), q);
      q.copy(wall, wall_dev, static_cast<size_t>(rows*cols));
      // sycl::buffer<int, 1> result_buf{
      //     result, sycl::range<1>{static_cast<size_t>(cols)}};
      // sycl::buffer<int, 1> wall_buf{
      //     wall, sycl::range<1>{static_cast<size_t>(rows * cols)}};
      q.submit([&](sycl::handler &cgh) {
        // sycl::accessor result_acc{result_buf, cgh, sycl::write_only};
        // sycl::accessor wall_acc{wall_buf, cgh, sycl::read_only};
        cgh.parallel_for(
            sycl ::range<1>{static_cast<size_t>(cols)},
            [dst_dev, wall_dev](sycl::id<1> idx) { dst_dev[idx] = wall_dev[idx]; });
      }).wait(); // end submit
    // for (int x = 0; x < cols; x++){
    //     result[x] = wall[x];
    // }

    // dst = result;
    auto src_dev = sycl::malloc_device<int>(static_cast<size_t>(cols), q);
   
    // sycl::buffer<int, cat /1> src_buf{src,
    //                                  sycl::range<1>{static_cast<size_t>(cols)}};
    // sycl::buffer<int, 1> dst_buf{dst,
    //                               sycl::range<1>{static_cast<size_t>(cols)}};
    // sycl::buffer<int, 1> wall_buf{
    //     wall, sycl::range<1>{static_cast<size_t>(rows * cols)}};
    for (int t = 0; t < rows - 1; t++) {
      // temp = src_dev;
      // src_dev = dst_dev;
      // dst_dev = temp;
      std::swap(src_dev, dst_dev);
      //TODO: usare USM 
        q.submit([&](sycl::handler &cgh) {
          // sycl::accessor src_acc{src_buf, cgh, sycl::read_only};
          // sycl::accessor dst_acc{dst_buf, cgh, sycl::write_only};

          // sycl::accessor wall_acc{wall_buf, cgh, sycl::read_only};
          cgh.parallel_for(
              sycl ::range<1>{static_cast<size_t>(cols)}, [src_dev, dst_dev, columns, wall_dev, t](sycl::id<1> idx) {
                int min = src_dev[idx];
                if (idx > 0)
                  min = MIN(min, src_dev[idx - 1]);
                if (idx < columns - 1)
                  min = MIN(min, src_dev[idx + 1]);
                dst_dev[idx] = wall_dev[(t + 1) * columns + idx] + min;
              });
        }).wait(); // end submit
    }
    q.copy(dst_dev, dst, static_cast<size_t>(cols));
  }

  auto end = get_time();
  float single_run_time = elapsed_time(start, end) / NUM_RUNS;
  std::cout << "ref_time [µ]: " << elapsed_time(start, end) / NUM_RUNS
            << std::endl;
  std::cout << "total_time [µ]: " << init_vec_time + single_run_time
            << std::endl;

#ifdef RESULT_PRINT

  output_printfile(dst, outfilename);

#endif // RESULT_PRINT
  free(dst);
  free(wall);
  free(src);
}

void output_printfile(int *dst, string &outfile) {
  ofstream myfile;
  myfile.open(outfile);
  assert(myfile.is_open());

  for (int j = 0; j < cols; j++) {
    myfile << dst[j] << " ";
  }
  myfile.close();
}