#include <time.h>
#include <sys/time.h>
#include <assert.h>
#include <string.h>
#include <iostream>
#include <fstream>
#include <string>
#ifdef RISCV_BENCH
#include "riscv_util.h"
#endif
#include "timer.hpp"
#define ALIGNMENT 32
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

//Enable RESULT_PRINT in order to see the result vector, for instruction count it should be disable
#define RESULT_PRINT
//#define INPUT_PRINT
#define MAXNAMESIZE 1024 // max filename length
#define M_SEED 9
#define MAX_WEIGHT 10
#define NUM_RUNS 1

int rows, cols;
int* wall;
int* result;
float init_vec_time;
string inputfilename;
string outfilename;


void init(int argc, char** argv);
void run();
void run_vector();
void output_printfile(int *dst, string& filename);


/*************************************************************************/

void init(int argc, char** argv)
{
    if(argc!=4){
        printf("Usage: pathfinder cols, rows, output_file_name\n");
        exit(0);
    }

    cols = atoi(argv[1]);
    rows = atoi(argv[2]);
    outfilename = argv[3];

    printf("cols: %d rows: %d \n", cols , rows);

    wall = (int *) aligned_alloc(ALIGNMENT, sizeof(int) * rows * cols);
    result = (int *) aligned_alloc(ALIGNMENT, sizeof(int) * cols);

    // wall = static_cast<int*>(malloc(cols * rows * sizeof(int)));
    // result = static_cast<int*>(malloc(cols * sizeof(int)));


    
    #ifdef MULTI_CORE
    #pragma omp parallel for
    #endif
    for (int i = 0; i < rows; i++)
    {   
        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        for (int j = 0; j < cols; j++)
        {
            // wall[i*cols+j] = rand() % 10; 
            wall[i*cols+j] = i*j;
            
        }
    }
    
#ifdef INPUT_PRINT

    #ifdef MULTI_CORE
    #pragma omp parallel for
    #endif
    for (int i = 0; i < rows; i++)
    {   
        #ifdef SINGLE_CORE
         #pragma omp simd
        #endif
        for (int j = 0; j < cols; j++)
        {
            printf("%d ",wall[i*cols+j]) ;
        }
        printf("\n") ;
    }
#endif
}

void fatal(char *s)
{
    fprintf(stderr, "error: %s\n", s);

}

#define IN_RANGE(x, min, max)   ((x)>=(min) && (x)<=(max))
#define CLAMP_RANGE(x, min, max) x = (x<(min)) ? min : ((x>(max)) ? max : x )
#define MIN(a, b) ((a)<=(b) ? (a) : (b))

int main(int argc, char** argv)
{
 
auto start_init = get_time();

#ifdef RISCV_BENCH
    auto instr1 = get_inst_count();
    auto cycles1 = get_cycles_count();
#endif

// init function
init(argc,argv);

#ifdef RISCV_BENCH
    // End instruction and cycles count of the region of interest
    auto instr2 = get_inst_count();
    auto cycles2 = get_cycles_count();
#endif

auto end_init = get_time();
init_vec_time = elapsed_time(start_init, end_init);
std::cout << "init_time [µ]: " << init_vec_time << std::endl;

    
 run();

#ifdef RISCV_BENCH
    std::cout << "NUMBER OF EXEC CYCLES :" << cycles2 - cycles1 << std::endl;
    std::cout << "NUMBER OF INSTRUCTIONS EXECUTED :" << instr2 - instr1 << std::endl;
#endif
return EXIT_SUCCESS;
}


void run()
{

    int min;
    int *src,*dst, *temp;
    const int ccols = cols;
    const int rrows = rows;
    auto start = get_time();

  
    for (int j = 0; j < NUM_RUNS; j++){
        src = (int*) aligned_alloc(ALIGNMENT, sizeof(int)*ccols) ;
        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        // #ifdef MULTI_CORE
        //     #pragma omp parallel for
        // #endif
        #pragma GCC ivdep
        for (int x = 0; x < ccols; x++){
            result[x] = wall[x];
        }

        dst = result;
        // #ifdef MULTI_CORE
        //     #pragma omp parallel for
        // #endif
        #pragma GCC ivdep
        for (int t = 0; t < rrows-1; t++) {
            temp = src;
            src = dst;
            dst = temp;
            #ifdef SINGLE_CORE
            #pragma omp simd aligned(src,dst, wall: 32)
            #endif
            #ifdef MULTI_CORE
                #pragma omp parallel for private(min)
            #endif
            #pragma GCC ivdep
            for(int n = 0; n < ccols; n++){
              min = src[n];
              if (n > 0)
                min = MIN(min, src[n-1]);
              if (n < ccols-1)
                min = MIN(min, src[n+1]);
              dst[n] = wall[(t+1)*ccols + n]+min;
            }
        }   
    }
    auto end = get_time();
    float single_run_time = elapsed_time(start, end) / NUM_RUNS;
    std::cout << "ref_time [µ]: " << elapsed_time(start, end) / NUM_RUNS << std::endl;
    std::cout << "total_time [µ]: " << init_vec_time + single_run_time << std::endl;


#ifdef RESULT_PRINT

    output_printfile(dst, outfilename );

#endif  // RESULT_PRINT
    free(dst);
    free(wall);
    free(src);
}

void output_printfile(int *dst,  string& outfile ) {
    ofstream myfile;
    myfile.open(outfile);
    assert(myfile.is_open());

    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for
    #endif
    for (int j = 0; j < cols; j++)
    {
        myfile << dst[j] <<" " ;
    }
    myfile.close();
}