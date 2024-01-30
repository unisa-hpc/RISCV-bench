#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <assert.h>
#include <string.h>

#define T float
// Enable RESULT_PRINT in order to see the result vector, for instruction count it should be disable
#define RESULT_PRINT
//#define INPUT_PRINT
#define MAXNAMESIZE 1024 // max filename length
#define M_SEED 9
#define MAX_WEIGHT 10
#define NUM_RUNS 100

int rows, cols;
int* wall;
int* result;
char outfilename[MAXNAMESIZE];

void init(int argc, char** argv);
void run();
void output_printfile(int *dst, char* filename);
void fatal(const char *s); 

/*************************************************************************
*GET_TIME
*returns a long int representing the time
*************************************************************************/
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

void init(int argc, char** argv)
{
    if(argc != 4){
        printf("Usage: pathfinder width num_of_steps output_file\n");
        exit(0);
    }

    cols = atoi(argv[1]);
    rows = atoi(argv[2]);
    strncpy(outfilename, argv[3], MAXNAMESIZE);

    printf("cols: %d rows: %d \n", cols , rows);

    wall = (int*)malloc(sizeof(int) * rows * cols);
    result = (int*)malloc(sizeof(int) * cols);
    
    if (wall == NULL || result == NULL) {
        fatal("Memory allocation failed\n");
    }

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            wall[i * cols + j] = rand() % 10;
        }
    }
}

void fatal(const char *s)
{
    fprintf(stderr, "error: %s\n", s);
    exit(1);
}

#define IN_RANGE(x, min, max)   ((x) >= (min) && (x) <= (max))
#define CLAMP_RANGE(x, min, max) x = (x < (min)) ? min : ((x > (max)) ? max : x )
#define MIN(a, b) ((a) <= (b) ? (a) : (b))

int main(int argc, char** argv)
{
    long long start_0 = get_time();
    init(argc, argv);
    long long end_0 = get_time();
    printf("TIME TO INIT DATA: %f\n", elapsed_time(start_0, end_0));

    run();

    free(wall);
    free(result);

    return EXIT_SUCCESS;
}

void run()
{
    int min;
    int *src, *dst, *temp;
        
    printf("NUMBER OF RUNS: %d\n", NUM_RUNS);
    long long start = get_time();


    for (int j = 0; j < NUM_RUNS; j++) {
        
        src = (int*)malloc(sizeof(int) * cols);
        if (src == NULL) {
            fatal("Memory allocation failed\n");
        }
        //#pragma omp simd aligned(result,wall:32)
        for (int x = 0; x < cols; x++) {
            result[x] = wall[x];
        }

        dst = result;
        // #pragma omp simd aligned(src,dst:32)
        for (int t = 0; t < rows - 1; t++) {
            temp = src;
            src = dst;
            dst = temp;

            //#pragma omp simd aligned(src,dst,wall:32)
            for (int n = 0; n < cols; n++) {
                min = src[n];
                if (n > 0)
                    min = MIN(min, src[n - 1]);
                if (n < cols - 1)
                    min = MIN(min, src[n + 1]);
                dst[n] = wall[(t + 1) * cols + n] + min;
            }
        }   

        free(src);
    }

    long long end = get_time();
    printf("TIME TO FIND THE SMALLEST PATH: %f\n", elapsed_time(start, end));
}

void output_printfile(int *dst, char* outfile) {
    FILE *myfile = fopen(outfile, "w");
    if (myfile == NULL) {
        fatal("Failed to open output file\n");
    }

    for (int j = 0; j < cols; j++) {
        fprintf(myfile, "%d ", dst[j]);
    }
    fclose(myfile);
}
