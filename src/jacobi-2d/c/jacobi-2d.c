#include <time.h>
#include <sys/time.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// #ifdef USE_RISCV_VECTOR
// Include RISC-V Vector headers if needed
// #endif

#define DATA_TYPE float
#define RESULT_PRINT
char outfilename[256];

/* Array initialization. */
static void init_array(int n, DATA_TYPE **A, DATA_TYPE **B) {
    int i, j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            A[i][j] = ((DATA_TYPE) i*(j+2) + 2) / n;
            B[i][j] = ((DATA_TYPE) i*(j+3) + 3) / n;
        }
    }
}

// #ifdef USE_RISCV_VECTOR
// void kernel_jacobi_2d_vector(...) { ... }
// #endif

/* Main computational kernel. The whole function will be timed, including the call and return. */
static void kernel_jacobi_2d(int tsteps, int n, DATA_TYPE **A, DATA_TYPE **B) {
    int t, i, j;
    // #ifndef USE_RISCV_VECTOR
    for (t = 0; t < tsteps; t++) {
        for (i = 1; i < n - 1; i++)
            for (j = 1; j < n - 1; j++)
                B[i][j] = (0.2) * (A[i][j] + A[i][j-1] + A[i][1+j] + A[1+i][j] + A[i-1][j]);
        for (i = 1; i < n - 1; i++)
            for (j = 1; j < n - 1; j++)
                A[i][j] = (0.2) * (B[i][j] + B[i][j-1] + B[i][1+j] + B[1+i][j] + B[i-1][j]);
    }
    // #else
    // kernel_jacobi_2d_vector calls
    // #endif
}

long long get_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000000) + tv.tv_usec;
}

// Returns the number of seconds elapsed between the two specified times
double elapsed_time(long long start_time, long long end_time) {
    return (double) (end_time - start_time) / (1000 * 1000);
}

void output_printfile(int n, DATA_TYPE **A, char* outfile) {
    FILE *myfile = fopen(outfile, "w");
    assert(myfile != NULL);
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            fprintf(myfile, "%.4f ", A[i][j]);
            if (j == n-1) fprintf(myfile, "%.4f\n", A[i][j]);
        }
    }
    fclose(myfile);
}

int main(int argc, char** argv) {
    if (argc != 4) {
        printf("Usage: pathfinder width N TSTEPS output_file\n");
        exit(0);
    }

    int N = atoi(argv[1]);
    int TSTEPS = atoi(argv[2]);
    strncpy(outfilename, argv[3], 255);
    outfilename[255] = '\0'; // Ensure null termination

    /* Retrieve problem size. */
    int n = N;
    int tsteps = TSTEPS;

    DATA_TYPE** A;
    DATA_TYPE** B;
    /* Variable declaration/allocation. */
    A = (DATA_TYPE **)malloc(n * sizeof(DATA_TYPE *));
    B = (DATA_TYPE **)malloc(n * sizeof(DATA_TYPE *));
    for (int i = 0; i < n; i++) {
        A[i] = (DATA_TYPE *)malloc(n * sizeof(DATA_TYPE));
        B[i] = (DATA_TYPE *)malloc(n * sizeof(DATA_TYPE));
    }

    /* Initialize array(s). */
    init_array(n, A, B);

    /* Start timer. */
    long long start = get_time();

    /* Run kernel. */
    kernel_jacobi_2d(tsteps, n, A, B);

    // Stopping time
    long long end = get_time();
    printf("time: %lf\n", elapsed_time(start, end));
#ifdef RESULT_PRINT
    output_printfile(n, A, outfilename);
#endif  // RESULT_PRINT

    /* Be clean. */
    for (int i = 0; i < n; i++) {
        free(A[i]);
        free(B[i]);
    }
    free(A);
    free(B);

    return 0;
}
