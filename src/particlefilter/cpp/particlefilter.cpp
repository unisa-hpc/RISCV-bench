/**
 * @file ex_particle_OPENMP_seq.c
 * @author Michael Trotter & Matt Goodrum
 * @brief Particle filter implementation in C/OpenMP
 */

/*************************************************************************
 * RISC-V Vectorized Version
 * Author: Cristóbal Ramírez Lazo
 * email: cristobal.ramirez@bsc.es
 * Barcelona Supercomputing Center (2020)
 *************************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <iostream>
#include "timer.hpp"
#ifdef AX_EXP
#include <fastexp.h>
#define EXP(x) fastexp::exp<float>(x)
#else
#define EXP(x) std::exp(x)
#endif

// #ifdef USE_RISCV_VECTOR
// #include "../../common/vector_defines.h"
// #endif

#ifdef RISCV_BENCH
#include "riscv_util.h"
#endif

// #include <omp.h>
#include <limits.h>
#define PI 3.1415926535897932f
/**
@var M value for Linear Congruential Generator (LCG); use GCC's value
*/
long M = INT_MAX;
/**
@var A value for LCG
*/
int A = 1103515245;
/**
@var C value for LCG
*/
int C = 12345;

/**
 * Takes in a float and returns an integer that approximates to that float
 * @return if the mantissa < .5 => return value < input value; else return value > input value
 */
float roundDouble(float value)
{
    int newValue = (int)(value);
    if (value - newValue < .5)
        return newValue;
    else
        return newValue++;
}

void setIf(int testValue, int newValue, int *array3D, const int dimX, const int dimY, const int dimZ)
{
    int x, y, z;
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for collapse(3)
    #endif
    for (x = 0; x < dimX; x++)
    {
        for (y = 0; y < dimY; y++)
        {
            for (z = 0; z < dimZ; z++)
            {
                if (array3D[x * dimY * dimZ + y * dimZ + z] == testValue)
                    array3D[x * dimY * dimZ + y * dimZ + z] = newValue;
            }
        }
    }
}

float randu(int *seed, int index)
{
    int num = A * seed[index] + C;
    seed[index] = num % M;
    return fabs(seed[index] / ((float)M));
}


float randn(int *seed, int index)
{
    /*Box-Muller algorithm*/
    float u = randu(seed, index);
    float v = randu(seed, index);
    float cosine = cos(2 * PI * v);
    float rt = -2 * log(u);
    return sqrt(rt) * cosine;
}

void addNoise(int *array3D, const int dimX, const int dimY, const int dimZ, int *seed)
{
    int x, y, z;
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for collapse(3)
    #endif
    #pragma GCC ivdep
    for (x = 0; x < dimX; x++)
    {
        #pragma GCC ivdep
        for (y = 0; y < dimY; y++)
        {
            #pragma GCC ivdep        
            for (z = 0; z < dimZ; z++)
            {
                array3D[x * dimY * dimZ + y * dimZ + z] = array3D[x * dimY * dimZ + y * dimZ + z] + (int)(5 * randn(seed, 0));
            }
        }
    }
}
/**
 * Fills a radius x radius matrix representing the disk
 * @param disk The pointer to the disk to be made
 * @param radius  The radius of the disk to be made
 */
void strelDisk(int *disk, int radius)
{
    int diameter = radius * 2 - 1;
    int x, y;
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for collapse(2)
    #endif
    for (x = 0; x < diameter; x++)
    {
        for (y = 0; y < diameter; y++)
        {
            float distance = sqrt(pow((float)(x - radius + 1), 2) + pow((float)(y - radius + 1), 2));
            if (distance < radius)
                disk[x * diameter + y] = 1;
        }
    }
}

void dilate_matrix(int *matrix, int posX, int posY, int posZ, int dimX, int dimY, int dimZ, int error)
{
    int startX = posX - error;
    while (startX < 0)
        startX++;
    int startY = posY - error;
    while (startY < 0)
        startY++;
    int endX = posX + error;
    while (endX > dimX)
        endX--;
    int endY = posY + error;
    while (endY > dimY)
        endY--;
    int x, y;
    for (x = startX; x < endX; x++)
    {
        for (y = startY; y < endY; y++)
        {
            float distance = sqrt(pow((float)(x - posX), 2) + pow((float)(y - posY), 2));
            if (distance < error)
                matrix[x * dimY * dimZ + y * dimZ + posZ] = 1;
        }
    }
}


void imdilate_disk(int *matrix, int dimX, int dimY, int dimZ, int error, int *newMatrix)
{
    int x, y, z;
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for collapse(3)
    #endif
    for (z = 0; z < dimZ; z++)
    {
        for (x = 0; x < dimX; x++)
        {
            for (y = 0; y < dimY; y++)
            {
                if (matrix[x * dimY * dimZ + y * dimZ + z] == 1)
                {
                    dilate_matrix(newMatrix, x, y, z, dimX, dimY, dimZ, error);
                }
            }
        }
    }
}

void getneighbors(int *se, int numOnes, float *neighbors, int radius)
{
    int x, y;
    int neighY = 0;
    int center = radius - 1;
    int diameter = radius * 2 - 1;
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for
    #endif
    for (x = 0; x < diameter; x++)
    {
        for (y = 0; y < diameter; y++)
        {
            if (se[x * diameter + y])
            {
                neighbors[neighY * 2] = (int)(y - center);
                neighbors[neighY * 2 + 1] = (int)(x - center);
                neighY++;
            }
        }
    }
}

void videoSequence(int *I, int IszX, int IszY, int Nfr, int *seed)
{
    int k;
    int max_size = IszX * IszY * Nfr;
    /*get object centers*/
    int x0 = (int)(IszY / 2.0f);
    int y0 = (int)(IszX / 2.0f);
    I[x0 * IszY * Nfr + y0 * Nfr + 0] = 1;

    /*move point*/
    int xk, yk, pos;
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for
    #endif
    for (k = 1; k < Nfr; k++)
    {
        xk = abs(x0 + (k - 1));
        yk = abs(y0 - 2 * (k - 1));
        pos = yk * IszY * Nfr + xk * Nfr + k;
        if (pos >= max_size)
            pos = 0;
        I[pos] = 1;
    }

    /*dilate matrix*/
    int *newMatrix = (int *)malloc(sizeof(int) * IszX * IszY * Nfr);
    imdilate_disk(I, IszX, IszY, Nfr, 5, newMatrix);
    int x, y;
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for collapse(3)
    #endif
    for (x = 0; x < IszX; x++)
    {
        for (y = 0; y < IszY; y++)
        {
            for (k = 0; k < Nfr; k++)
            {
                I[x * IszY * Nfr + y * Nfr + k] = newMatrix[x * IszY * Nfr + y * Nfr + k];
            }
        }
    }
    free(newMatrix);

    /*define background, add noise*/
    setIf(0, 100, I, IszX, IszY, Nfr);
    setIf(1, 228, I, IszX, IszY, Nfr);
    /*add noise*/
    addNoise(I, IszX, IszY, Nfr, seed);
}

float calcLikelihoodSum(int *I, int *ind, int numOnes)
{
    float likelihoodSum = 0.0f;
    int y;
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for
    #endif
    for (y = 0; y < numOnes; y++)
        likelihoodSum += (pow((I[ind[y]] - 100), 2) - pow((I[ind[y]] - 228), 2)) / 50.0f;
    return likelihoodSum;
}

int findIndex(float *__restrict__ CDF, int lengthCDF, float value)
{
    int index = -1;
    int x;

    // for(int a = 0; a < lengthCDF; a++)
    // {
    // printf("%f ",CDF[a]);
    // }
    // printf("\n");

    // printf("CDF[x] >= value ,%f >= %f \n",CDF[0],value);

    for (x = 0; x < lengthCDF; x++)
    {
        if (CDF[x] >= value)
        {
            index = x;
            break;
        }
    }
    if (index == -1)
    {
        return lengthCDF - 1;
    }
    return index;
}


int findIndexBin(float *__restrict__ CDF, int beginIndex, int endIndex, float value)
{

    if (endIndex < beginIndex)
        return -1;
    int middleIndex = beginIndex + ((endIndex - beginIndex) / 2);
    /*check the value*/
    if (CDF[middleIndex] >= value)
    {
        /*check that it's good*/
        if (middleIndex == 0)
            return middleIndex;
        else if (CDF[middleIndex - 1] < value)
            return middleIndex;
        else if (CDF[middleIndex - 1] == value)
        {
            while (middleIndex > 0 && CDF[middleIndex - 1] == value)
                middleIndex--;
            return middleIndex;
        }
    }
    if (CDF[middleIndex] > value)
        return findIndexBin(CDF, beginIndex, middleIndex + 1, value);
    return findIndexBin(CDF, middleIndex - 1, endIndex, value);
}

void particleFilter(int *__restrict__ I, int IszX, int IszY, int Nfr, int *__restrict__ seed, int Nparticles)
{

    int max_size = IszX * IszY * Nfr;
    auto start = get_time();
    // original particle centroid
    float xe = (float)(IszY / 2.0f);
    float ye = (float)(IszX / 2.0f);

    // expected object locations, compared to center
    int radius = 5;
    int diameter = radius * 2 - 1;
    int *disk = (int *)malloc(diameter * diameter * sizeof(int));
    strelDisk(disk, radius);
    int countOnes = 0;
    int x, y;
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for private(x,y) reduction(+:countOnes)
    #endif
    for (int x = 0; x < diameter; x++)
    {
        for (int y = 0; y < diameter; y++)
        {
            if (disk[x * diameter + y] == 1)
                countOnes++;
        }
    }

    // printf("countOnes = %d \n",countOnes); // 69

    float *objxy = (float *)malloc(countOnes * 2 * sizeof(float));
    getneighbors(disk, countOnes, objxy, radius);

    auto get_neighbors = get_time();

    auto neigh_time = elapsed_time(start, get_neighbors);

    // initial weights are all equal (1/Nparticles)
    float *weights = (float *)malloc(sizeof(float) * Nparticles);
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for shared(weights, Nparticles) private(x)
    #endif
    for (x = 0; x < Nparticles; x++)
    {
        weights[x] = 1.0f / ((float)(Nparticles));
    }
    auto get_weights = get_time();

    auto weight_time = elapsed_time(get_neighbors, get_weights);

    // initial likelihood to 0.0
    float *likelihood = (float *)malloc(sizeof(float) * Nparticles);
    float *arrayX = (float *)malloc(sizeof(float) * Nparticles);
    float *arrayY = (float *)malloc(sizeof(float) * Nparticles);
    float *xj = (float *)malloc(sizeof(float) * Nparticles);
    float *yj = (float *)malloc(sizeof(float) * Nparticles);
    float *CDF = (float *)malloc(sizeof(float) * Nparticles);
    float *u = (float *)malloc(sizeof(float) * Nparticles);
    int *ind = (int *)malloc(sizeof(int) * countOnes * Nparticles);
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for shared(arrayX, arrayY, xe, ye) private(x)
    #endif
    for (x = 0; x < Nparticles; x++)
    {
        arrayX[x] = xe;
        arrayY[x] = ye;
    }
    int k;

    auto set_arrays_time = elapsed_time(get_weights, get_time());
    int indX, indY;
    // #ifdef SINGLE_CORE
    // #pragma omp simd
    // #endif
    // #ifdef MULTI_CORE
    // #pragma omp parallel for
    // #endif
    for (k = 1; k < Nfr; k++)
    {
        auto set_arrays = get_time();
        // apply motion model
        // draws sample from motion model (random walk). The only prior information
        // is that the object moves 2x as fast as in the y direction
        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        #ifdef MULTI_CORE
        #pragma omp parallel for shared(arrayX, arrayY, Nparticles, seed) private(x)
        #endif
        for (x = 0; x < Nparticles; x++)
        {
            arrayX[x] += 1 + 5 * randn(seed, x);
            arrayY[x] += -2 + 2 * randn(seed, x);
        }
        auto error = get_time();
        auto error_set_time = elapsed_time(set_arrays, error);
        // particle filter likelihood
        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        #ifdef MULTI_CORE
        #pragma omp parallel for shared(likelihood, I, arrayX, arrayY, objxy, ind) private(x, y, indX, indY)
        #endif
        for (x = 0; x < Nparticles; x++)
        {
            // compute the likelihood: remember our assumption is that you know
            //  foreground and the background image intensity distribution.
            //  Notice that we consider here a likelihood ratio, instead of
            //  p(z|x). It is possible in this case. why? a hometask for you.
            // calc ind
            for (y = 0; y < countOnes; y++)
            {
                indX = (arrayX[x]) + objxy[y * 2 + 1];
                indY = (arrayY[x]) + objxy[y * 2];
                ind[x * countOnes + y] = fabs(indX * IszY * Nfr + indY * Nfr + k);
                if (ind[x * countOnes + y] >= max_size)
                    ind[x * countOnes + y] = 0;
            }
            likelihood[x] = 0;
            for (y = 0; y < countOnes; y++)
                likelihood[x] += (pow((I[ind[x * countOnes + y]] - 100), 2) - pow((I[ind[x * countOnes + y]] - 228), 2)) / 50.0;
            likelihood[x] = likelihood[x] / ((float)countOnes);
        }
        auto likelihood_time = get_time();
        auto time_get_likelihoods = elapsed_time(error, likelihood_time);
        // update & normalize weights
        // using equation (63) of Arulampalam Tutorial
        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        #ifdef MULTI_CORE
        #pragma omp parallel for shared(Nparticles, weights, likelihood) private(x)
        #endif
        for (x = 0; x < Nparticles; x++)
        {
            weights[x] = weights[x] * EXP(likelihood[x]);
        }
        auto exponential = get_time();
        auto exp_time = elapsed_time(likelihood_time, exponential);
        float sumWeights = 0;
        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        #ifdef MULTI_CORE
        #pragma omp parallel for private(x) reduction(+:sumWeights)
        #endif
        for (x = 0; x < Nparticles; x++)
        {
            sumWeights += weights[x];
        }
        auto sum_time = get_time();
        auto sum_weight_time = elapsed_time(exponential, sum_time);
        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        #ifdef MULTI_CORE
        #pragma omp parallel for shared(sumWeights, weights) private(x)
        #endif
        for (x = 0; x < Nparticles; x++)
        {
            weights[x] = weights[x] / sumWeights;
        }
        auto normalize = get_time();
        auto normalize_weight_time = elapsed_time(sum_time, normalize);
        xe = 0;
        ye = 0;
        // estimate the object location by expected values
        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        #ifdef MULTI_CORE
        #pragma omp parallel for private(x) reduction(+:xe, ye)
        #endif
        for (x = 0; x < Nparticles; x++)
        {
            xe += arrayX[x] * weights[x];
            ye += arrayY[x] * weights[x];
        }
        auto move_time = get_time();
        auto move_object_time = elapsed_time(normalize, move_time);
        printf("XE: %lf\n", xe);
        printf("YE: %lf\n", ye);
        float distance = sqrt(pow((float)(xe - (int)(IszY / 2.0)), 2) + pow((float)(ye - (int)(IszX / 2.0f)), 2));
        printf("%lf\n", distance);
        // display(hold off for now)

        // pause(hold off for now)

        // resampling

        CDF[0] = weights[0];
        for (x = 1; x < Nparticles; x++)
        {
            CDF[x] = weights[x] + CDF[x - 1];
        }
        auto cum_sum = get_time();
        auto cum_sum_time = elapsed_time(move_time, cum_sum);
        float u1 = (1 / ((float)(Nparticles))) * randu(seed, 0);
        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        #ifdef MULTI_CORE
        #pragma omp parallel for shared(u, u1, Nparticles) private(x)
        #endif
        for (x = 0; x < Nparticles; x++)
        {
            u[x] = u1 + x / ((float)(Nparticles));
        }
        auto u_time = get_time();
        auto calc_u_time = elapsed_time(cum_sum, u_time);
        int j, i;

        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        #ifdef MULTI_CORE
        #pragma omp parallel for shared(CDF, Nparticles, xj, yj, u, arrayX, arrayY) private(i, j)
        #endif
        for (j = 0; j < Nparticles; j++)
        {
            i = findIndex(CDF, Nparticles, u[j]);
            if (i == -1)
                i = Nparticles - 1;
            // printf("%d ", i);
            xj[j] = arrayX[i];
            yj[j] = arrayY[i];
        }
        // printf("\n");

        auto xyj_time = get_time();
        auto x_y_array_time = elapsed_time(u_time, xyj_time);

        #ifdef SINGLE_CORE
        #pragma omp simd
        #endif
        #ifdef MULTI_CORE
        #pragma omp parallel for shared(weights, Nparticles) private(x)
        #endif
        for (x = 0; x < Nparticles; x++)
        {
            // reassign arrayX and arrayY
            arrayX[x] = xj[x];
            arrayY[x] = yj[x];
            weights[x] = 1 / ((float)(Nparticles));
        }
        auto reset = get_time();
        auto reset_weight_time = elapsed_time(xyj_time, reset);
    }
    free(disk);
    free(objxy);
    free(weights);
    free(likelihood);
    free(xj);
    free(yj);
    free(arrayX);
    free(arrayY);
    free(CDF);
    free(u);
    free(ind);
}

int main(int argc, char *argv[])
{

    const char *usage = "openmp.out -x <dimX> -y <dimY> -z <Nfr> -np <Nparticles>";
    // check number of arguments
    if (argc != 9)
    {
        printf("%s\n", usage);
        return 0;
    }
    // check args deliminators
    if (strcmp(argv[1], "-x") || strcmp(argv[3], "-y") || strcmp(argv[5], "-z") || strcmp(argv[7], "-np"))
    {
        printf("%s\n", usage);
        return 0;
    }

    int IszX, IszY, Nfr, Nparticles;

    // converting a string to a integer
    if (sscanf(argv[2], "%d", &IszX) == EOF)
    {
        printf("ERROR: dimX input is incorrect");
        return 0;
    }

    if (IszX <= 0)
    {
        printf("dimX must be > 0\n");
        return 0;
    }

    // converting a string to a integer
    if (sscanf(argv[4], "%d", &IszY) == EOF)
    {
        printf("ERROR: dimY input is incorrect");
        return 0;
    }

    if (IszY <= 0)
    {
        printf("dimY must be > 0\n");
        return 0;
    }

    // converting a string to a integer
    if (sscanf(argv[6], "%d", &Nfr) == EOF)
    {
        printf("ERROR: Number of frames input is incorrect");
        return 0;
    }

    if (Nfr <= 0)
    {
        printf("number of frames must be > 0\n");
        return 0;
    }

    // converting a string to a integer
    if (sscanf(argv[8], "%d", &Nparticles) == EOF)
    {
        printf("ERROR: Number of particles input is incorrect");
        return 0;
    }

    if (Nparticles <= 0)
    {
        printf("Number of particles must be > 0\n");
        return 0;
    }
    // establish seed
    int *seed = (int *)malloc(sizeof(int) * Nparticles);
    int i;
    #ifdef SINGLE_CORE
    #pragma omp simd
    #endif
    #ifdef MULTI_CORE
    #pragma omp parallel for
    #endif
    for (i = 0; i < Nparticles; i++)
    {
        seed[i] = time(0) * i;
    }
    // malloc matrix
    int *I = (int *)malloc(sizeof(int) * IszX * IszY * Nfr); // 128 * 128 * 10 = 163840 * sizeof(int)
    auto start = get_time();
    // call video sequence
    videoSequence(I, IszX, IszY, Nfr, seed);
    auto endVideoSequence = get_time();
    auto video_sequence_time = elapsed_time(start, endVideoSequence);

    // Start instruction and cycles count of the region of interest
    unsigned long cycles1, cycles2, instr2, instr1;
#ifdef RISCV_BENCH
    instr1 = get_inst_count();
    cycles1 = get_cycles_count();
#endif

    // call particle filter
    particleFilter(I, IszX, IszY, Nfr, seed, Nparticles);
#ifdef RISCV_BENCH
    // End instruction and cycles count of the region of interest
    instr2 = get_inst_count();
    cycles2 = get_cycles_count();
#endif
    auto endParticleFilter = get_time();
    std::cout << "video_seq_time [µ]: " << video_sequence_time << std::endl;
    std::cout << "particel_filter_time [µ]: " << elapsed_time(endVideoSequence, endParticleFilter) << std::endl;
    std::cout << "ref_time [µ]: " << elapsed_time(start, endParticleFilter)  << std::endl;

#ifdef RISCV_BENCH
    // Instruction and cycles count of the region of interest
    printf("-CSR   NUMBER OF EXEC CYCLES :%lu\n", cycles2 - cycles1);
    printf("-CSR   NUMBER OF INSTRUCTIONS EXECUTED :%lu\n", instr2 - instr1);
#endif


    free(seed);
    free(I);
    return 0;
}
