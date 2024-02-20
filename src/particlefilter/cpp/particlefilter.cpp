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
#if AX_EXP == 1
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
/**
 * Set values of the 3D array to a newValue if that value is equal to the testValue
 * @param testValue The value to be replaced
 * @param newValue The value to replace testValue with
 * @param array3D The image vector
 * @param dimX The x dimension of the frame
 * @param dimY The y dimension of the frame
 * @param dimZ The number of frames
 */
void setIf(int testValue, int newValue, int *array3D, int *dimX, int *dimY, int *dimZ)
{
    int x, y, z;
    for (x = 0; x < *dimX; x++)
    {
        for (y = 0; y < *dimY; y++)
        {
            for (z = 0; z < *dimZ; z++)
            {
                if (array3D[x * *dimY * *dimZ + y * *dimZ + z] == testValue)
                    array3D[x * *dimY * *dimZ + y * *dimZ + z] = newValue;
            }
        }
    }
}
/**
 * Generates a uniformly distributed random number using the provided seed and GCC's settings for the Linear Congruential Generator (LCG)
 * @see http://en.wikipedia.org/wiki/Linear_congruential_generator
 * @note This function is thread-safe
 * @param seed The seed array
 * @param index The specific index of the seed to be advanced
 * @return a uniformly distributed number [0, 1)
 */
float randu(int *seed, int index)
{
    int num = A * seed[index] + C;
    seed[index] = num % M;
    return fabs(seed[index] / ((float)M));
}

// #ifdef USE_RISCV_VECTOR
// /*
// inline _MMR_f64 randu_vector(int * seed, int index ,unsigned long int gvl)
// {
//     _MMR_i32    xseed = _MM_LOAD_i32(&seed[index],gvl);
//     _MMR_i32    xA = _MM_SET_i32(A,gvl);
//     _MMR_i32    xC = _MM_SET_i32(C,gvl);
//     _MMR_i32    xM = _MM_SET_i32((int)M,gvl);

//     xseed =  _MM_MUL_i32(xseed,xA,gvl);
//     xseed =  _MM_ADD_i32(xseed,xC,gvl);
//     xseed =  _MM_REM_i32(xseed,xM,gvl);

//     _MM_STORE_i32(&seed[index],xseed,gvl);
//     FENCE();
//     _MMR_f64    xResult;
//     xResult = _MM_DIV_f64(_MM_VFWCVT_f64_f32(_MM_VFCVT_F_X_f32(xseed,gvl),gvl),_MM_SET_f64((float)M,gvl),gvl);
//     xResult = _MM_VFSGNJX_f64(xResult,xResult,gvl);
//     return xResult;
// }
// */
// inline _MMR_f64 randu_vector(long int * seed, int index , float* result, int* num, unsigned long int gvl)
// {
//     /*
//     Esta parte del codigo deberia ser en 32 bits, pero las instrucciones de conversion aún no están disponibles,
//     moviendo todo a 64 bits el resultado cambia ya que no se desborda, y las variaciones son muchas.
//     */
//     //float result[256];
//     //int num[256];
//     for(int x = index; x < index+gvl; x++){
//         num[x-index] = A*seed[x] + C;
//         seed[x] = num[x-index] % M;
//         result[x-index] = fabs(seed[x]/((float) M));
//     }
//     _MMR_f64    xResult;
//     xResult = _MM_LOAD_f64(&result[0],gvl);
//     FENCE();
//     return xResult;
// }
// #endif // USE_RISCV_VECTOR
/**
 * Generates a normally distributed random number using the Box-Muller transformation
 * @note This function is thread-safe
 * @param seed The seed array
 * @param index The specific index of the seed to be advanced
 * @return a float representing random number generated using the Box-Muller algorithm
 * @see http://en.wikipedia.org/wiki/Normal_distribution, section computing value for normal random distribution
 */
float randn(int *seed, int index)
{
    /*Box-Muller algorithm*/
    float u = randu(seed, index);
    float v = randu(seed, index);
    float cosine = cos(2 * PI * v);
    float rt = -2 * log(u);
    return sqrt(rt) * cosine;
}

// #ifdef USE_RISCV_VECTOR
// inline _MMR_f64 randn_vector(long int * seed, int index ,float* randu_vector_result,int* randu_vector_num,unsigned long int gvl){
//     /*Box-Muller algorithm*/
//     _MMR_f64    xU = randu_vector(seed,index,randu_vector_result,randu_vector_num,gvl);
//     _MMR_f64    xV = randu_vector(seed,index,randu_vector_result,randu_vector_num,gvl);
//     _MMR_f64    xCosine;
//     _MMR_f64    xRt;

//     xV = _MM_MUL_f64(_MM_SET_f64(PI*2.0,gvl),xV,gvl);
//     xCosine =_MM_COS_f64(xV,gvl);
//     //FENCE();
//     xU = _MM_LOG_f64(xU,gvl);
//     xRt =  _MM_MUL_f64(_MM_SET_f64(-2.0,gvl),xU,gvl);
//     return _MM_MUL_f64(_MM_SQRT_f64(xRt,gvl),xCosine,gvl);
// }
// #endif // USE_RISCV_VECTOR
/**
 * Sets values of 3D matrix using randomly generated numbers from a normal distribution
 * @param array3D The video to be modified
 * @param dimX The x dimension of the frame
 * @param dimY The y dimension of the frame
 * @param dimZ The number of frames
 * @param seed The seed array
 */
void addNoise(int *array3D, int *dimX, int *dimY, int *dimZ, int *seed)
{
    int x, y, z;
    for (x = 0; x < *dimX; x++)
    {
        for (y = 0; y < *dimY; y++)
        {
            for (z = 0; z < *dimZ; z++)
            {
                array3D[x * *dimY * *dimZ + y * *dimZ + z] = array3D[x * *dimY * *dimZ + y * *dimZ + z] + (int)(5 * randn(seed, 0));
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
/**
 * Dilates the provided video
 * @param matrix The video to be dilated
 * @param posX The x location of the pixel to be dilated
 * @param posY The y location of the pixel to be dilated
 * @param poxZ The z location of the pixel to be dilated
 * @param dimX The x dimension of the frame
 * @param dimY The y dimension of the frame
 * @param dimZ The number of frames
 * @param error The error radius
 */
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

/**
 * Dilates the target matrix using the radius as a guide
 * @param matrix The reference matrix
 * @param dimX The x dimension of the video
 * @param dimY The y dimension of the video
 * @param dimZ The z dimension of the video
 * @param error The error radius to be dilated
 * @param newMatrix The target matrix
 */
void imdilate_disk(int *matrix, int dimX, int dimY, int dimZ, int error, int *newMatrix)
{
    int x, y, z;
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
/**
 * Fills a 2D array describing the offsets of the disk object
 * @param se The disk object
 * @param numOnes The number of ones in the disk
 * @param neighbors The array that will contain the offsets
 * @param radius The radius used for dilation
 */
void getneighbors(int *se, int numOnes, float *neighbors, int radius)
{
    int x, y;
    int neighY = 0;
    int center = radius - 1;
    int diameter = radius * 2 - 1;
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
/**
 * The synthetic video sequence we will work with here is composed of a
 * single moving object, circular in shape (fixed radius)
 * The motion here is a linear motion
 * the foreground intensity and the backgrounf intensity is known
 * the image is corrupted with zero mean Gaussian noise
 * @param I The video itself
 * @param IszX The x dimension of the video
 * @param IszY The y dimension of the video
 * @param Nfr The number of frames of the video
 * @param seed The seed array used for number generation
 */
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
    setIf(0, 100, I, &IszX, &IszY, &Nfr);
    setIf(1, 228, I, &IszX, &IszY, &Nfr);
    /*add noise*/
    addNoise(I, &IszX, &IszY, &Nfr, seed);
}
/**
 * Determines the likelihood sum based on the formula: SUM( (IK[IND] - 100)^2 - (IK[IND] - 228)^2)/ 100
 * @param I The 3D matrix
 * @param ind The current ind array
 * @param numOnes The length of ind array
 * @return A float representing the sum
 */
float calcLikelihoodSum(int *I, int *ind, int numOnes)
{
    float likelihoodSum = 0.0f;
    int y;
    for (y = 0; y < numOnes; y++)
        likelihoodSum += (pow((I[ind[y]] - 100), 2) - pow((I[ind[y]] - 228), 2)) / 50.0f;
    return likelihoodSum;
}
/**
 * Finds the first element in the CDF that is greater than or equal to the provided value and returns that index
 * @note This function uses sequential search
 * @param CDF The CDF
 * @param lengthCDF The length of CDF
 * @param value The value to be found
 * @return The index of value in the CDF; if value is never found, returns the last index
 */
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

/**
 * Finds the first element in the CDF that is greater than or equal to the provided value and returns that index
 * @note This function uses binary search before switching to sequential search
 * @param CDF The CDF
 * @param beginIndex The index to start searching from
 * @param endIndex The index to stop searching
 * @param value The value to find
 * @return The index of value in the CDF; if value is never found, returns the last index
 * @warning Use at your own risk; not fully tested
 */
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
/**
 * The implementation of the particle filter using OpenMP for many frames
 * @see http://openmp.org/wp/
 * @note This function is designed to work with a video of several frames. In addition, it references a provided MATLAB function which takes the video, the objxy matrix and the x and y arrays as arguments and returns the likelihoods
 * @param I The video to be run
 * @param IszX The x dimension of the video
 * @param IszY The y dimension of the video
 * @param Nfr The number of frames
 * @param seed The seed array used for random number generation
 * @param Nparticles The number of particles to be used
 */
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
    for (x = 0; x < diameter; x++)
    {
        for (y = 0; y < diameter; y++)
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
    // #pragma omp parallel for shared(weights, Nparticles) private(x)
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
    // #pragma omp parallel for shared(arrayX, arrayY, xe, ye) private(x)
    for (x = 0; x < Nparticles; x++)
    {
        arrayX[x] = xe;
        arrayY[x] = ye;
    }
    int k;

    auto set_arrays_time = elapsed_time(get_weights, get_time());
    int indX, indY;
    for (k = 1; k < Nfr; k++)
    {
        auto set_arrays = get_time();
        // apply motion model
        // draws sample from motion model (random walk). The only prior information
        // is that the object moves 2x as fast as in the y direction
        // #pragma omp parallel for shared(arrayX, arrayY, Nparticles, seed) private(x)
        for (x = 0; x < Nparticles; x++)
        {
            arrayX[x] += 1 + 5 * randn(seed, x);
            arrayY[x] += -2 + 2 * randn(seed, x);
        }
        auto error = get_time();
        auto error_set_time = elapsed_time(set_arrays, error);
        // particle filter likelihood
        // #pragma omp parallel for shared(likelihood, I, arrayX, arrayY, objxy, ind) private(x, y, indX, indY)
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
        // #pragma omp parallel for shared(Nparticles, weights, likelihood) private(x)
        for (x = 0; x < Nparticles; x++)
        {
            weights[x] = weights[x] * EXP(likelihood[x]);
        }
        auto exponential = get_time();
        auto exp_time = elapsed_time(likelihood_time, exponential);
        float sumWeights = 0;
        // #pragma omp parallel for private(x) reduction(+:sumWeights)
        for (x = 0; x < Nparticles; x++)
        {
            sumWeights += weights[x];
        }
        auto sum_time = get_time();
        auto sum_weight_time = elapsed_time(exponential, sum_time);
        // #pragma omp parallel for shared(sumWeights, weights) private(x)
        for (x = 0; x < Nparticles; x++)
        {
            weights[x] = weights[x] / sumWeights;
        }
        auto normalize = get_time();
        auto normalize_weight_time = elapsed_time(sum_time, normalize);
        xe = 0;
        ye = 0;
        // estimate the object location by expected values
        // #pragma omp parallel for private(x) reduction(+:xe, ye)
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
        // #pragma omp parallel for shared(u, u1, Nparticles) private(x)
        for (x = 0; x < Nparticles; x++)
        {
            u[x] = u1 + x / ((float)(Nparticles));
        }
        auto u_time = get_time();
        auto calc_u_time = elapsed_time(cum_sum, u_time);
        int j, i;

        // #pragma omp parallel for shared(CDF, Nparticles, xj, yj, u, arrayX, arrayY) private(i, j)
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

        // #pragma omp parallel for shared(weights, Nparticles) private(x)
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

    char *usage = "openmp.out -x <dimX> -y <dimY> -z <Nfr> -np <Nparticles>";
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
    printf("PARTICLE FILTER TOOK %f\n", elapsed_time(endVideoSequence, endParticleFilter));
    printf("ENTIRE PROGRAM TOOK %f\n", elapsed_time(start, endParticleFilter));
    std::cout << "video_seq_time [µ]: " << video_sequence_time << std::endl;
    std::cout << "particel_filter_time [µ]: " << elapsed_time(endVideoSequence, endParticleFilter) << std::endl;
    std::cout << "total_time [µ]: " << elapsed_time(start, endParticleFilter)  << std::endl;

#ifdef RISCV_BENCH
    // Instruction and cycles count of the region of interest
    printf("-CSR   NUMBER OF EXEC CYCLES :%lu\n", cycles2 - cycles1);
    printf("-CSR   NUMBER OF INSTRUCTIONS EXECUTED :%lu\n", instr2 - instr1);
#endif
    // #ifdef USE_RISCV_VECTOR
    // free(randu_vector_result);
    // free(randu_vector_num);
    // #endif

    free(seed);
    free(I);
    return 0;
}
