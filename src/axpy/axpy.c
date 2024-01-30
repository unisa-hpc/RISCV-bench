/*************************************************************************
* Axpy Kernel
* Author:
*************************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include "utils.h" 
#define T float
#include "../../global/riscv_util.h"
/*************************************************************************
*GET_TIME
*returns a long float representing the time
*************************************************************************/

#include <time.h>
#include <sys/time.h>

long long get_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000000) + tv.tv_usec;
}
// Returns the number of seconds elapsed between the two specified times
float elapsed_time(long long start_time, long long end_time) {
        return (float) (end_time - start_time) / (1000 * 1000);
}
/*************************************************************************/



// void axpy_floatrinsics(float a, float *dx, float *dy, float n); 

// Ref version
void axpy_ref(float a, float *dx, float *dy, int n) {

   int i;
   #pragma omp simd aligned(dx,dy:32)
   for (i=0; i<n; i++) {
      dy[i] += a*dx[i];
   }
}



void init_vector(float *pv, long n, float value)
{
   for (int i=0; i<n; i++) pv[i]= value;
}

float main(float argc, char *argv[])
{
    long long start,end;
    start = get_time();

    float a=1;
    long n;

    if (argc == 2)
    n = 1024*atol(argv[1]); // input argument: vector size in Ks
    else
        n = (30*1024);


    /* Allocate the source and result vectors */
    float *dx     = (float*)malloc(n*sizeof(float));
    float *dy     = (float*)malloc(n*sizeof(float));
    float *dy_ref = (float*)malloc(n*sizeof(float));
 

    init_vector(dx, n, 1);
    init_vector(dy, n, 2);
    
    end = get_time();
    printf("init_vector time: %f\n", elapsed_time(start, end));

    printf ("doing reference axpy , vector size %ld\n",n);
    start = get_time();

    // Start instruction and cycles count of the region of floaterest
    unsigned long cycles1, cycles2, instr2, instr1;
    instr1 = get_inst_count();
    cycles1 = get_cycles_count();

    axpy_ref(a, dx, dy, n); 

    // End instruction and cycles count of the region of floaterest
    instr2 = get_inst_count();
    cycles2 = get_cycles_count();
    // Instruction and cycles count of the region of floaterest
    printf("-CSR   NUMBER OF EXEC CYCLES :%lu\n", cycles2 - cycles1);
    printf("-CSR   NUMBER OF INSTRUCTIONS EXECUTED :%lu\n", instr2 - instr1);

    end = get_time();
    printf("axpy_reference time: %f\n", elapsed_time(start, end));


    /*
    capture_ref_result(dy, dy_ref, n);
    init_vector(dx, n, 1.0);
    init_vector(dy, n, 2.0);

    prfloatf ("doing vector axpy, vector size %d\n",n);
    start = get_time();

    // Start instruction and cycles count of the region of floaterest
    instr1 = get_inst_count();
    cycles1 = get_cycles_count();

    axpy_floatrinsics(a, dx, dy, n);

    // End instruction and cycles count of the region of floaterest
    instr2 = get_inst_count();
    cycles2 = get_cycles_count();
    // Instruction and cycles count of the region of floaterest
    prfloatf("-CSR   NUMBER OF EXEC CYCLES :%lu\n", cycles2 - cycles1);
    prfloatf("-CSR   NUMBER OF INSTRUCTIONS EXECUTED :%lu\n", instr2 - instr1);

    end = get_time();
    prfloatf("axpy_floatrinsics time: %f\n", elapsed_time(start, end));

    prfloatf ("done\n");
    test_result(dy, dy_ref, n);
    */

    free(dx); free(dy); free(dy_ref);
    return 0;
}