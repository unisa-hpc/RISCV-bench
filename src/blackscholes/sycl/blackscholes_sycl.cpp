#include <iostream>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef RISCV_BENCH
#include "riscv_util.h"
#endif

#include "timer.hpp"

#ifdef ENABLE_OPENMP
#include <omp.h>
#endif
#include "sycl/sycl.hpp"
// Precision to use for calculations
#define fptype float

#define NUM_RUNS 100

#ifdef AX_EXP
#include <fastexp.h>
#define EXP(x) fastexp::exp<fptype>(x)
#else
#define EXP(x) sycl::exp(x)
#endif

typedef struct OptionData_ {
  fptype s;        // spot price
  fptype strike;   // strike price
  fptype r;        // risk-free interest rate
  fptype divq;     // dividend rate
  fptype v;        // volatility
  fptype t;        // time to maturity or option expiration in years
                   //     (1yr = 1.0, 6mos = 0.5, 3mos = 0.25, ..., etc)
  char OptionType; // Option type.  "P"=PUT, "C"=CALL
  fptype divs;     // dividend vals (not used in this test)
  fptype DGrefval; // DerivaGem Reference Value
} OptionData;

OptionData *data;
fptype *prices;
int numOptions;

int *otype;
fptype *sptprice;
fptype *strike;
fptype *rate;
fptype *volatility;
fptype *otime;
int numError = 0;
int nThreads;

////////////////////////////////////////////////////////////////////////////////
// Cumulative Normal Distribution Function
// See Hull, Section 11.8, P.243-244
#define inv_sqrt_2xPI 0.39894228040143270286f

fptype CNDF(fptype InputX) {
  int sign;

  fptype OutputX;
  fptype xInput;
  fptype xNPrimeofX;
  fptype expValues;
  fptype xK2;
  fptype xK2_2, xK2_3;
  fptype xK2_4, xK2_5;
  fptype xLocal, xLocal_1;
  fptype xLocal_2, xLocal_3;

  // Check for negative value of InputX
  if (InputX < 0.0) {
    InputX = -InputX;
    sign = 1;
  } else
    sign = 0;

  xInput = InputX;

  // Compute NPrimeX term common to both four & six decimal accuracy calcs
  expValues = EXP(-0.5f * InputX * InputX);
  xNPrimeofX = expValues;
  xNPrimeofX = xNPrimeofX * inv_sqrt_2xPI;

  xK2 = 0.2316419 * xInput;
  xK2 = 1.0 + xK2;
  xK2 = 1.0 / xK2;
  xK2_2 = xK2 * xK2;
  xK2_3 = xK2_2 * xK2;
  xK2_4 = xK2_3 * xK2;
  xK2_5 = xK2_4 * xK2;

  xLocal_1 = xK2 * 0.319381530;
  xLocal_2 = xK2_2 * (-0.356563782);
  xLocal_3 = xK2_3 * 1.781477937;
  xLocal_2 = xLocal_2 + xLocal_3;
  xLocal_3 = xK2_4 * (-1.821255978);
  xLocal_2 = xLocal_2 + xLocal_3;
  xLocal_3 = xK2_5 * 1.330274429;
  xLocal_2 = xLocal_2 + xLocal_3;

  xLocal_1 = xLocal_2 + xLocal_1;
  xLocal = xLocal_1 * xNPrimeofX;
  xLocal = 1.0 - xLocal;

  OutputX = xLocal;

  if (sign) {
    OutputX = 1.0 - OutputX;
  }

  return OutputX;
}


__always_inline int bs_thread(void *__restrict__ tid_ptr) {
  int i, j;
  fptype price;
  fptype priceDelta;
  int tid = *(int *)tid_ptr;
  int start = tid * (numOptions / nThreads);
  int end = start + (numOptions / nThreads);

  sycl::queue q{sycl::gpu_selector_v};
  std::cout << "Device name: "
            << q.get_device().get_info<sycl::info::device::name>() << std::endl;

  {
    sycl::buffer<fptype, 1> sptprice_buf{sptprice, sycl::range<1>{static_cast<size_t>(numOptions)}};
    sycl::buffer<fptype, 1> strike_buf{strike, sycl::range<1>{static_cast<size_t>(numOptions)}};
    sycl::buffer<fptype, 1> rate_buf{rate, sycl::range<1>{static_cast<size_t>(numOptions)}};
    sycl::buffer<fptype, 1> volatility_buf{volatility,
                                           sycl::range<1>{static_cast<size_t>(numOptions)}};
    sycl::buffer<fptype, 1> otime_buf{otime, sycl::range<1>{static_cast<size_t>(numOptions)}};
    sycl::buffer<int, 1> otype_buf{otype, sycl::range<1>{static_cast<size_t>(numOptions)}};
    sycl::buffer<fptype, 1> prices_buf{prices, sycl::range<1>{static_cast<size_t>(numOptions)}};
    for (j=0; j<NUM_RUNS; j++){
      q.submit([&](sycl::handler &cgh) {
        sycl::accessor sptprice_acc{sptprice_buf, cgh, sycl::read_only};
        sycl::accessor strike_acc{strike_buf, cgh, sycl::read_only};
        sycl::accessor rate_acc{rate_buf, cgh, sycl::read_only};
        sycl::accessor volatility_acc{volatility_buf, cgh, sycl::read_only};
        sycl::accessor otime_acc{otime_buf, cgh, sycl::read_only};
        sycl::accessor otype_acc{otype_buf, cgh, sycl::read_only};
        sycl::accessor prices_acc{prices_buf, cgh, sycl::read_write};

        cgh.parallel_for(sycl::range<1>{static_cast<size_t>(numOptions)}, [=](sycl::id<1> idx) {
          fptype OptionPrice;

          // local private working variables for the calculation
          fptype xStockPrice;
          fptype xStrikePrice;
          fptype xRiskFreeRate;
          fptype xVolatility;
          fptype xTime;
          fptype xSqrtTime;

          fptype logValues;
          fptype xLogTerm;
          fptype xD1;
          fptype xD2;
          fptype xPowerTerm;
          fptype xDen;
          fptype d1;
          fptype d2;
          fptype FutureValueX;
          fptype NofXd1;
          fptype NofXd2;
          fptype NegNofXd1;
          fptype NegNofXd2;

          xStockPrice = sptprice_acc[idx];
          xStrikePrice = strike_acc[idx];
          xRiskFreeRate = rate_acc[idx];
          xVolatility = volatility_acc[idx];

          xTime = otime_acc[idx];
          xSqrtTime = sycl::sqrt(xTime);

          logValues = sycl::log(xStockPrice / xStrikePrice);

          xLogTerm = logValues;

          xPowerTerm = xVolatility * xVolatility;
          xPowerTerm = xPowerTerm * 0.5;

          xD1 = xRiskFreeRate + xPowerTerm;
          xD1 = xD1 * xTime;
          xD1 = xD1 + xLogTerm;

          xDen = xVolatility * xSqrtTime;
          xD1 = xD1 / xDen;
          xD2 = xD1 - xDen;

          d1 = xD1;
          d2 = xD2;

          NofXd1 = CNDF(d1);
          NofXd2 = CNDF(d2);

          FutureValueX = xStockPrice * (sycl::exp(-(xRiskFreeRate) * (xTime)));
          if (otype_acc[idx] == 0) {
            prices_acc[idx] = (xStockPrice * NofXd1) - (FutureValueX * NofXd2);
          } else {
            NegNofXd1 = (1.0f - NofXd1);
            NegNofXd2 = (1.0f - NofXd2);
            prices_acc[idx] = (FutureValueX * NegNofXd2) - (xStockPrice * NegNofXd1);
          }
        });
      }); // end_submit
    }
    
  }

  return 0;
}

int main(int argc, char **argv) {
  FILE *file;
  int i;
  int loopnum;
  fptype *buffer;
  int *buffer2;
  int rv;
  time_point start, end;

  start = get_time();

  if (argc != 4) {
    printf("Usage:\n\t%s <nthreads> <inputFile> <outputFile>\n", argv[0]);
    exit(1);
  }
  nThreads = atoi(argv[1]);
  char *inputFile = argv[2];
  char *outputFile = argv[3];

  // Read input data from file
  file = fopen(inputFile, "r");
  if (file == NULL) {
    printf("ERROR: Unable to open file `%s'.\n", inputFile);
    exit(1);
  }
  rv = fscanf(file, "%i", &numOptions);
  if (rv != 1) {
    printf("ERROR: Unable to read from file `%s'.\n", inputFile);
    fclose(file);
    exit(1);
  }

#if !defined(ENABLE_THREADS) && !defined(ENABLE_OPENMP) && !defined(ENABLE_TBB)
  if (nThreads != 1) {
    printf("Error: <nthreads> must be 1 (serial version)\n");
    exit(1);
  }
#endif

  // data = (OptionData*)malloc(numOptions*sizeof(OptionData));
  data = new OptionData[numOptions];
  // prices = (fptype*)malloc(numOptions*sizeof(fptype));
  prices = new fptype[numOptions];
  for (loopnum = 0; loopnum < numOptions; ++loopnum) {
    rv = fscanf(file, "%f %f %f %f %f %f %c %f %f", &data[loopnum].s,
                &data[loopnum].strike, &data[loopnum].r, &data[loopnum].divq,
                &data[loopnum].v, &data[loopnum].t, &data[loopnum].OptionType,
                &data[loopnum].divs, &data[loopnum].DGrefval);
    if (rv != 9) {
      printf("ERROR: Unable to read from file `%s'.\n", inputFile);
      fclose(file);
      exit(1);
    }
  }

  rv = fclose(file);
  if (rv != 0) {
    printf("ERROR: Unable to close file `%s'.\n", inputFile);
    exit(1);
  }

#ifdef ENABLE_THREADS
  MAIN_INITENV(, 8000000, nThreads);
#endif
  printf("Num of Options: %d\n", numOptions);
  printf("Num of Runs: %d\n", NUM_RUNS);

#define PAD 256
#define LINESIZE 64

  // buffer = (fptype *) malloc(5 * numOptions * sizeof(fptype) + PAD);
  buffer = new fptype[5 * numOptions * sizeof(fptype) + PAD];
  sptprice = (fptype *)(((unsigned long long)buffer + PAD) & ~(LINESIZE - 1));
  strike = sptprice + numOptions;
  rate = strike + numOptions;
  volatility = rate + numOptions;
  otime = volatility + numOptions;

  // buffer2 = (int *) malloc(numOptions * sizeof(fptype) + PAD);
  buffer2 = new int[numOptions * sizeof(fptype) + PAD];
  otype = (int *)(((unsigned long long)buffer2 + PAD) & ~(LINESIZE - 1));

  for (i = 0; i < numOptions; i++) {
    otype[i] = (data[i].OptionType == 'P') ? 1 : 0;
    sptprice[i] = data[i].s;
    strike[i] = data[i].strike;
    rate[i] = data[i].r;
    volatility[i] = data[i].v;
    otime[i] = data[i].t;
  }

  printf("Size of data: %lu\n",
         numOptions * (sizeof(OptionData) + sizeof(int)));

  end = get_time();
  float init_time = elapsed_time(start, end);

  // printf("\n\nBlackScholes Initialization took %8.8lf secs   \n", elapsed0);

  start = get_time();
  // Start instruction and cycles count of the region of interest
  unsigned long cycles1, cycles2, instr2, instr1;
#ifdef RISCV_BENCH
  instr1 = get_inst_count();
  cycles1 = get_cycles_count();
#endif

#ifdef ENABLE_OPENMP
  {
    int tid = 0;
    omp_set_num_threads(nThreads);
    bs_thread(&tid);
  }
#else  // ENABLE_OPENMP
  // serial version
  int tid = 0;
  bs_thread(&tid);
#endif // ENABLE_OPENMP

#ifdef RISCV_BENCH
  //  End instruction and cycles count of the region of interest
  instr2 = get_inst_count();
  cycles2 = get_cycles_count();
#endif

#ifdef RISCV_BENCH
  // Instruction and cycles count of the region of interest
  printf("NUMBER OF EXEC CYCLES :%lu\n", cycles2 - cycles1);
  printf("NUMBER OF INSTRUCTIONS EXECUTED :%lu\n", instr2 - instr1);
#endif
  end = get_time();
  float ref_time = elapsed_time(start, end);

  std::cout << "init_time [µ]: " << init_time << std::endl;
  std::cout << "ref_time [µ]: " << ref_time << std::endl;
  std::cout << "total_time [µ]: " << init_time + ref_time << std::endl;
  // #endif

  // Write prices to output file
  file = fopen(outputFile, "w");
  if (file == NULL) {
    printf("ERROR: Unable to open file `%s'.\n", outputFile);
    exit(1);
  }
  rv = fprintf(file, "%i\n", numOptions);
  if (rv < 0) {
    printf("ERROR: Unable to write to file `%s'.\n", outputFile);
    fclose(file);
    exit(1);
  }
  for (i = 0; i < numOptions; i++) {
    rv = fprintf(file, "%.18f\n", prices[i]);
    if (rv < 0) {
      printf("ERROR: Unable to write to file `%s'.\n", outputFile);
      fclose(file);
      exit(1);
    }
  }
  rv = fclose(file);
  if (rv != 0) {
    printf("ERROR: Unable to close file `%s'.\n", outputFile);
    exit(1);
  }

#ifdef ERR_CHK
  printf("Num Errors: %d\n", numError);
#endif
  // free(data);
  delete data;
  delete prices;
  // free(prices);

#ifdef ENABLE_PARSEC_HOOKS
  __parsec_bench_end();
#endif

  return 0;
}
