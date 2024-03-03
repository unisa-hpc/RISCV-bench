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

#include "timer.hpp"
#include <iostream>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef AX_EXP
#include <fastexp.h>
#define EXP(x) fastexp::exp<float>(x)
#else
#define EXP(x) std::exp(x)
#endif
#include <sycl/sycl.hpp>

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
const long M = INT_MAX;
/**
@var A value for LCG
*/
const int A = 1103515245;
/**
@var C value for LCG
*/
const int C = 12345;

/**
 * Takes in a float and returns an integer that approximates to that float
 * @return if the mantissa < .5 => return value < input value; else return value
 * > input value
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
 * Set values of the 3D array to a newValue if that value is equal to the
 * testValue
 * @param testValue The value to be replaced
 * @param newValue The value to replace testValue with
 * @param array3D The image vector
 * @param dimX The x dimension of the frame
 * @param dimY The y dimension of the frame
 * @param dimZ The number of frames
 */
void setIf(sycl::queue &q, int testValue, int newValue, int *array3D, int dimX,
           int dimY, int dimZ)
{
  {
    sycl::buffer<int, 1> array3D_buf{
        array3D, sycl::range<1>{static_cast<size_t>(dimX * dimY * dimZ)}};

    q.submit([&](sycl::handler &cgh)
             {
      sycl::accessor array3D_acc{array3D_buf, cgh, sycl::read_write};
      cgh.parallel_for(sycl::range<3>{static_cast<size_t>(dimX),
                                      static_cast<size_t>(dimY),
                                      static_cast<size_t>(dimZ)},
                       [=](sycl::id<3> id) {
                         int x = id[0];
                         int y = id[1];
                         int z = id[2];
                         int index = (x * dimY * dimZ) + (y * dimZ) + z;
                         if (index < dimX * dimY * dimZ) {
                           if (array3D_acc[index] == testValue)
                             array3D_acc[index] = newValue;
                         }
                       }); });
  }

  //   int x, y, z;
  //   for (x = 0; x < *dimX; x++) {
  //     for (y = 0; y < *dimY; y++) {
  //       for (z = 0; z < *dimZ; z++) {
  //         if (array3D[x * *dimY * *dimZ + y * *dimZ + z] == testValue)
  //           array3D[x * *dimY * *dimZ + y * *dimZ + z] = newValue;
  //       }
  //     }
  //   }
}
/**
 * Generates a uniformly distributed random number using the provided seed and
 * GCC's settings for the Linear Congruential Generator (LCG)
 * @see http://en.wikipedia.org/wiki/Linear_congruential_generator
 * @note This function is thread-safe
 * @param seed The seed array
 * @param index The specific index of the seed to be advanced
 * @return a uniformly distributed number [0, 1)
 */
float randu(sycl::accessor<int, 1, sycl::access::mode::read_write> seed,
            int index)
{
  int num = A * seed[index] + C;
  seed[index] = num % M;
  return fabs(seed[index] / ((float)M));
}

float randu(int *seed, int index)
{
  int num = A * seed[index] + C;
  seed[index] = num % M;
  return fabs(seed[index] / ((float)M));
}
// #endif // USE_RISCV_VECTOR
/**
 * Generates a normally distributed random number using the Box-Muller
 * transformation
 * @note This function is thread-safe
 * @param seed The seed array
 * @param index The specific index of the seed to be advanced
 * @return a float representing random number generated using the Box-Muller
 * algorithm
 * @see http://en.wikipedia.org/wiki/Normal_distribution, section computing
 * value for normal random distribution
 */
float randn(sycl::accessor<int, 1, sycl::access::mode::read_write> seed,
            int index)
{
  /*Box-Muller algorithm*/
  float u = randu(seed, index);
  float v = randu(seed, index);
  float cosine = cos(2 * PI * v);
  float rt = -2 * log(u);
  return sqrt(rt) * cosine;
}

/**
 * Sets values of 3D matrix using randomly generated numbers from a normal
 * distribution
 * @param array3D The video to be modified
 * @param dimX The x dimension of the frame
 * @param dimY The y dimension of the frame
 * @param dimZ The number of frames
 * @param seed The seed array
 */
void addNoise(sycl::queue &q, int *array3D, int dimX, int dimY, int dimZ,
              int *seed, int Nparticles)
{
  {
    sycl::buffer<int, 1> array3D_buf{
        array3D, sycl::range<1>{static_cast<size_t>(dimX * dimY * dimZ)}};
    sycl::buffer<int, 1> seed_buf{
        seed, sycl::range<1>{static_cast<size_t>(Nparticles)}};

    q.submit([&](sycl::handler &cgh)
             {
      sycl::accessor array3D_acc{array3D_buf, cgh, sycl::read_write};
      sycl::accessor seed_acc{seed_buf, cgh, sycl::read_write};

      cgh.parallel_for(sycl::range<3>{static_cast<size_t>(dimX),
                                      static_cast<size_t>(dimY),
                                      static_cast<size_t>(dimZ)},
                       [=](sycl::id<3> id) {
                         auto x = id[0];
                         auto y = id[1];
                         auto z = id[2];
                         array3D_acc[x * dimY * dimZ + y * dimZ + z] =
                             array3D_acc[x * dimY * dimZ + y * dimZ + z] +
                             (int)(5 * randn(seed_acc, 0));
                       }); });
  }

  //   int x, y, z;
  //   for (x = 0; x < *dimX; x++) {
  //     for (y = 0; y < *dimY; y++) {
  //       for (z = 0; z < *dimZ; z++) {
  //         array3D[x * *dimY * *dimZ + y * *dimZ + z] =
  //             array3D[x * *dimY * *dimZ + y * *dimZ + z] +
  //             (int)(5 * randn(seed, 0));
  //       }
  //     }
  //   }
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
      float distance = sqrt(pow((float)(x - radius + 1), 2) +
                            pow((float)(y - radius + 1), 2));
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
void dilate_matrix(
    sycl::accessor<int, 1, sycl::access::mode::read_write> matrix, int posX,
    int posY, int posZ, int dimX, int dimY, int dimZ, int error)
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
      float distance = sycl::sqrt(sycl::pown((float)(x - posX), 2) +
                                  sycl::pown((float)(y - posY), 2));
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
void imdilate_disk(sycl::queue &q, int *matrix, int dimX, int dimY, int dimZ,
                   int error, int *newMatrix)
{
  {
    sycl::buffer<int, 1> matrix_buf{
        matrix, sycl::range<1>{static_cast<size_t>(dimX * dimY * dimZ)}};
    sycl::buffer<int, 1> newMatrix_buf{
        newMatrix, sycl::range<1>{static_cast<size_t>(dimX * dimY * dimZ)}};
    q.submit([&](sycl::handler &cgh)
             {
      sycl::accessor matrix_acc{matrix_buf, cgh, sycl::read_only};
      sycl::accessor newMatrix_acc{newMatrix_buf, cgh, sycl::read_write};
      cgh.parallel_for(
          sycl::range<3>{static_cast<size_t>(dimX), static_cast<size_t>(dimY),
                         static_cast<size_t>(dimZ)},
          [=](sycl::id<3> id) {
            auto x = id[0];
            auto y = id[1];
            auto z = id[2];
            if (matrix_acc[x * dimY * dimZ + y * dimZ + z] == 1) {
              dilate_matrix(newMatrix_acc, x, y, z, dimX, dimY, dimZ, error);
            }
          }); });
  }
  // int x, y, z;
  // for (z = 0; z < dimZ; z++)
  // {
  //     for (x = 0; x < dimX; x++)
  //     {
  //         for (y = 0; y < dimY; y++)
  //         {
  //             if (matrix[x * dimY * dimZ + y * dimZ + z] == 1)
  //             {
  //                 dilate_matrix(newMatrix, x, y, z, dimX, dimY, dimZ, error);
  //             }
  //         }
  //     }
  // }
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
  // 142
  for (x = 0; x < diameter; x++)
  {
    for (y = 0; y < diameter; y++)
    {
      if (se[x * diameter + y])
      {
        if (neighY * 2 < numOnes * 2)
          neighbors[neighY * 2] = (int)(y - center);
        if (neighY * 2 + 1 < numOnes * 2)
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
void videoSequence(sycl::queue &q, int *I, int IszX, int IszY, int Nfr,
                   int *seed, int Nparticles)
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
  imdilate_disk(q, I, IszX, IszY, Nfr, 5, newMatrix);

  {
    sycl::buffer<int, 1> I_buf{
        I, sycl::range<1>{static_cast<size_t>(IszX * IszY * Nfr)}};
    sycl::buffer<int, 1> newMatrix_buf{
        newMatrix, sycl::range<1>{static_cast<size_t>(IszX * IszY * Nfr)}};

    q.submit([&](sycl::handler &cgh)
             {
      sycl::accessor I_acc{I_buf, cgh, sycl::read_write};
      sycl::accessor newMatrix_acc{newMatrix_buf, cgh, sycl::read_only};
      cgh.parallel_for(sycl::range<3>{static_cast<size_t>(IszX),
                                      static_cast<size_t>(IszY),
                                      static_cast<size_t>(Nfr)},
                       [=](sycl::id<3> id) {
                         auto x = id[0];
                         auto y = id[1];
                         auto z = id[2];
                         I_acc[x * IszY * Nfr + y * Nfr + k] =
                             newMatrix_acc[x * IszY * Nfr + y * Nfr + k];
                       }); });
  }

  //   int x, y;
  //   for (x = 0; x < IszX; x++) {
  //     for (y = 0; y < IszY; y++) {
  //       for (k = 0; k < Nfr; k++) {
  //         I[x * IszY * Nfr + y * Nfr + k] =
  //             newMatrix[x * IszY * Nfr + y * Nfr + k];
  //       }
  //     }
  //   }
  free(newMatrix);

  //   /*define background, add noise*/
  setIf(q, 0, 100, I, IszX, IszY, Nfr);
  setIf(q, 1, 228, I, IszX, IszY, Nfr);
  /*add noise*/
  addNoise(q, I, IszX, IszY, Nfr, seed, Nparticles);
}
/**
 * Determines the likelihood sum based on the formula: SUM( (IK[IND] - 100)^2 -
 * (IK[IND] - 228)^2)/ 100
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
    likelihoodSum +=
        (pow((I[ind[y]] - 100), 2) - pow((I[ind[y]] - 228), 2)) / 50.0f;
  return likelihoodSum;
}
/**
 * Finds the first element in the CDF that is greater than or equal to the
 * provided value and returns that index
 * @note This function uses sequential search
 * @param CDF The CDF
 * @param lengthCDF The length of CDF
 * @param value The value to be found
 * @return The index of value in the CDF; if value is never found, returns the
 * last index
 */
int findIndex(sycl::accessor<float, 1, sycl::access::mode::read> CDF, int lengthCDF, float value)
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
 * Finds the first element in the CDF that is greater than or equal to the
 * provided value and returns that index
 * @note This function uses binary search before switching to sequential search
 * @param CDF The CDF
 * @param beginIndex The index to start searching from
 * @param endIndex The index to stop searching
 * @param value The value to find
 * @return The index of value in the CDF; if value is never found, returns the
 * last index
 * @warning Use at your own risk; not fully tested
 */
int findIndexBin(float *__restrict__ CDF, int beginIndex, int endIndex,
                 float value)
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
 * @note This function is designed to work with a video of several frames. In
 * addition, it references a provided MATLAB function which takes the video, the
 * objxy matrix and the x and y arrays as arguments and returns the likelihoods
 * @param I The video to be run
 * @param IszX The x dimension of the video
 * @param IszY The y dimension of the video
 * @param Nfr The number of frames
 * @param seed The seed array used for random number generation
 * @param Nparticles The number of particles to be used
 */
void particleFilter(sycl::queue &q, int *I, int IszX, int IszY,
                    int Nfr, int *seed, int Nparticles)
{

  const int max_size = IszX * IszY * Nfr;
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
  float *objxy = (float *)malloc((countOnes * 2) * sizeof(float));
  getneighbors(disk, countOnes, objxy, radius);

  auto get_neighbors = get_time();

  auto neigh_time = elapsed_time(start, get_neighbors);

  // initial weights are all equal (1/Nparticles)
  float *weights = (float *)malloc(sizeof(float) * Nparticles);

  // #pragma omp parallel for shared(weights, Nparticles) private(x)
  // for (x = 0; x < Nparticles; x++) {
  //   weights[x] = 1.0f / ((float)(Nparticles));
  // }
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
  {
    sycl::buffer<float, 1> weights_buf{
        weights, sycl::range<1>{static_cast<size_t>(Nparticles)}};
    sycl::buffer<float, 1> arrayX_buf{
        arrayX, sycl::range<1>{static_cast<size_t>(Nparticles)}};
    sycl::buffer<float, 1> arrayY_buf{
        arrayY, sycl::range<1>{static_cast<size_t>(Nparticles)}};

    q.submit([&](sycl::handler &cgh)
             {
               sycl::accessor weights_acc{weights_buf, cgh, sycl::write_only};
               sycl::accessor arrayX_acc{arrayX_buf, cgh, sycl::write_only};
               sycl::accessor arrayY_acc{arrayY_buf, cgh, sycl::write_only};

               cgh.parallel_for(sycl::range<1>{static_cast<size_t>(Nparticles)},
                                [=](sycl::id<1> id)
                                {
                                  weights_acc[id] = 1.0f / ((float)(Nparticles));
                                  arrayX_acc[id] = xe;
                                  arrayY_acc[id] = ye;
                                }); // end parallel_for
             });                    // end submit
  }

  // #pragma omp parallel for shared(arrayX, arrayY, xe, ye) private(x)
  // for (x = 0; x < Nparticles; x++) {
  //   arrayX[x] = xe;
  //   arrayY[x] = ye;
  // }
  int k;

  auto set_arrays_time = elapsed_time(get_weights, get_time());
  int indX, indY;
  for (k = 1; k < Nfr; k++)
  {
    auto set_arrays = get_time();
    // apply motion model
    // draws sample from motion model (random walk). The only prior information
    // is that the object moves 2x as fast as in the y direction
    // #pragma omp parallel for shared(arrayX, arrayY, Nparticles, seed)
    // private(x)
    {
      sycl::buffer<int, 1> seed_buf{
          seed, sycl::range<1>{static_cast<size_t>(Nparticles)}};
      sycl::buffer<float, 1> arrayX_buf{
          arrayX, sycl::range<1>{static_cast<size_t>(Nparticles)}};
      sycl::buffer<float, 1> arrayY_buf{
          arrayY, sycl::range<1>{static_cast<size_t>(Nparticles)}};

      q.submit([&](sycl::handler &cgh)
               {
                 sycl::accessor seed_acc{seed_buf, cgh, sycl::read_write};
                 sycl::accessor arrayX_acc{arrayX_buf, cgh, sycl::read_write};
                 sycl::accessor arrayY_acc{arrayY_buf, cgh, sycl::read_write};

                 cgh.parallel_for(sycl::range<1>{static_cast<size_t>(Nparticles)},
                                  [=](sycl::id<1> id)
                                  {
                                    arrayX_acc[id] += 1 + 5 * randn(seed_acc, id);
                                    arrayY_acc[id] += -2 + 2 * randn(seed_acc, id);
                                  }); // end parallel_for
               });
    }
    // for (x = 0; x < Nparticles; x++) {
    //   arrayX[x] += 1 + 5 * randn(seed, x);
    //   arrayY[x] += -2 + 2 * randn(seed, x);
    // }
    auto error = get_time();
    auto error_set_time = elapsed_time(set_arrays, error);
    // particle filter likelihood
    // #pragma omp parallel for shared(likelihood, I, arrayX, arrayY, objxy,
    // ind) private(x, y, indX, indY)
    // TODO: parallel_for sycl
    q.wait();
    {
      sycl::buffer<int, 1> ind_buf{
          ind, sycl::range<1>{static_cast<size_t>(countOnes * Nparticles)}};
      sycl::buffer<float, 1> likelihood_buf{
          likelihood, sycl::range<1>{static_cast<size_t>(Nparticles)}};
      sycl::buffer<int, 1> I_buf{
          I, sycl::range<1>{static_cast<size_t>(IszX * IszY * Nfr)}};
      sycl::buffer<float, 1> arrayX_buf{
          arrayX, sycl::range<1>{static_cast<size_t>(Nparticles)}};
      sycl::buffer<float, 1> arrayY_buf{
          arrayY, sycl::range<1>{static_cast<size_t>(Nparticles)}};
      sycl::buffer<float, 1> objxy_buf{
          objxy, sycl::range<1>{static_cast<size_t>(countOnes * 2)}};
      sycl::buffer<int, 1> countOnes_buf{&countOnes, 1};
      q.submit([&](sycl::handler &cgh)
               {
                 sycl::accessor ind_acc{ind_buf, cgh, sycl::read_write};
                 sycl::accessor likelihood_acc{likelihood_buf, cgh, sycl::read_write};
                 sycl::accessor I_acc{I_buf, cgh, sycl::read_write};
                 sycl::accessor arrayX_acc{arrayX_buf, cgh, sycl::read_only};
                 sycl::accessor arrayY_acc{arrayY_buf, cgh, sycl::read_only};
                 sycl::accessor objxy_acc{objxy_buf, cgh, sycl::read_write};
                 sycl::accessor countOnes_acc{countOnes_buf, cgh, sycl::read_only};

                 cgh.parallel_for(
                     sycl::range<1>{static_cast<size_t>(Nparticles)},
                     [=](sycl::id<1> id)
                     {
                       int x = id[0];
                       for (int y = 0; y < countOnes; y++)
                       {

                         int indX = (arrayX_acc[x]) + objxy_acc[y * 2 + 1];
                         int indY = (arrayY_acc[x]) + objxy_acc[y * 2];
                         ind_acc[x * countOnes + y] =
                             sycl::abs(indX * IszY * Nfr + indY * Nfr + k);
                         if (ind_acc[x * countOnes + y] >= max_size)
                           ind_acc[x * countOnes + y] = 0;
                       }

                       likelihood_acc[x] = 0;
                       for (int y = 0; y < countOnes; y++)
                       {
                         likelihood_acc[x] +=
                             (sycl::pown(
                                  (float)(I_acc[ind_acc[x * countOnes + y]] - 100), 2) -
                              sycl::pown(
                                  (float)(I_acc[ind_acc[x * countOnes + y]] - 228), 2)) /
                             50.0;
                       }
                       likelihood_acc[x] = likelihood_acc[x] / ((float)countOnes);
                     }); // end parallel_for
               });       // end submit
    }

    // Done
    // for (x = 0; x < Nparticles; x++) {
    //   // compute the likelihood: remember our assumption is that you know
    //   //  foreground and the background image intensity distribution.
    //   //  Notice that we consider here a likelihood ratio, instead of
    //   //  p(z|x). It is possible in this case. why? a hometask for you.
    //   // calc ind
    //   for (y = 0; y < countOnes; y++) {
    //     indX = (arrayX[x]) + objxy[y * 2 + 1];
    //     indY = (arrayY[x]) + objxy[y * 2];
    //     ind[x * countOnes + y] = fabs(indX * IszY * Nfr + indY * Nfr + k);
    //     if (ind[x * countOnes + y] >= max_size)
    //       ind[x * countOnes + y] = 0;
    //   }
    //   likelihood[x] = 0;
    //   for (y = 0; y < countOnes; y++) {
    //     likelihood[x] += (pow((I[ind[x * countOnes + y]] - 100), 2) -
    //                       pow((I[ind[x * countOnes + y]] - 228), 2)) /
    //                      50.0;
    //   }
    //   likelihood[x] = likelihood[x] / ((float)countOnes);
    // }
    auto likelihood_time = get_time();
    auto time_get_likelihoods = elapsed_time(error, likelihood_time);
        // update & normalize weights
        // using equation (63) of Arulampalam Tutorial
        // #pragma omp parallel for shared(Nparticles, weights, likelihood)
        // private(x)

        {

          sycl::buffer<float, 1> weights_buf{
              weights, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> likelihood_buf{
              likelihood, sycl::range<1>{static_cast<size_t>(Nparticles)}};

          q.submit([&](sycl::handler &cgh) {
            sycl::accessor weights_acc{weights_buf, cgh, sycl::read_write};
            sycl::accessor likelihood_acc{likelihood_buf, cgh, sycl::read_only};

            cgh.parallel_for(sycl::range<1>{static_cast<size_t>(Nparticles)},
                             [=](sycl::id<1> id) {
                               weights_acc[id] =
                                   weights_acc[id] * sycl::exp(likelihood_acc[id]);
                             }); // end parallel_for
          });
        }
        // Done: parallel_for sycl
        // for (x = 0; x < Nparticles; x++) {
        //   weights[x] = weights[x] * EXP(likelihood[x]);
        // }
        auto exponential = get_time();
        auto exp_time = elapsed_time(likelihood_time, exponential);
        float sumWeights = 0;
        {
          sycl::buffer<float, 1> sumWeights_buf{&sumWeights, 1};
          sycl::buffer<float, 1> weights_buf{
              weights, sycl::range<1>{static_cast<size_t>(Nparticles)}};

          q.submit([&](sycl::handler &cgh) {
          // Update reduction variables to SYCL 2020 spec behavior #578:
          // https://github.com/AdaptiveCpp/AdaptiveCpp/pull/578
    #ifdef __ACPP__
            auto r = sycl::reduction(
                sumWeights_buf.template get_access<sycl::access_mode::read_write>(
                    cgh),
                sycl::plus<float>());
    #else
            auto r = sycl::reduction(sumWeights_buf, cgh, sycl::plus<float>());
    #endif
            sycl::accessor weights_acc{weights_buf, cgh, sycl::read_only};
            cgh.parallel_for(
                sycl::range<1>{static_cast<size_t>(Nparticles)}, r,
                [=](sycl::id<1> idx, auto &op) { op.combine(weights_acc[idx]); });
          });
        }
        // Done sycl reduction
        //  #pragma omp parallel for private(x) reduction(+:sumWeights)
        // for (x = 0; x < Nparticles; x++) {
        //   sumWeights += weights[x];
        // }
        auto sum_time = get_time();
        auto sum_weight_time = elapsed_time(exponential, sum_time);

        {

          sycl::buffer<float, 1> weights_buf{
              weights, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> sumWeights_buf{&sumWeights, 1};

          q.submit([&](sycl::handler &cgh) {
            sycl::accessor weights_acc{weights_buf, cgh, sycl::read_write};
            sycl::accessor sumWeights_acc{sumWeights_buf, cgh, sycl::read_only};

            cgh.parallel_for(sycl::range<1>{static_cast<size_t>(Nparticles)},
                             [=](sycl::id<1> id) {
                               weights_acc[id] =
                                   weights_acc[id] / sumWeights_acc[0];
                             }); // end parallel_for
          });
        }

        // // #pragma omp parallel for shared(sumWeights, weights) private(x)
        // // Done: parallel_for
        // for (x = 0; x < Nparticles; x++) {
        //   weights[x] = weights[x] / sumWeights;
        // }
        auto normalize = get_time();
        auto normalize_weight_time = elapsed_time(sum_time, normalize);
        xe = 0;
        ye = 0;
        {
          sycl::buffer<float, 1> xe_buf{&xe, 1};
          sycl::buffer<float, 1> ye_buf{&ye, 1};
          sycl::buffer<float, 1> arrayX_buf{
              arrayX, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> arrayY_buf{
              arrayY, sycl::range<1>{static_cast<size_t>(Nparticles)}};

          sycl::buffer<float, 1> weights_buf{
              weights, sycl::range<1>{static_cast<size_t>(Nparticles)}};

          q.submit([&](sycl::handler &cgh) {
          // Update reduction variables to SYCL 2020 spec behavior #578:
          // https://github.com/AdaptiveCpp/AdaptiveCpp/pull/578
    #ifdef __ACPP__
            auto r1 = sycl::reduction(
                xe_buf.template get_access<sycl::access_mode::read_write>(cgh),
                sycl::plus<float>());
            auto r2 = sycl::reduction(
                ye_buf.template get_access<sycl::access_mode::read_write>(cgh),
                sycl::plus<float>());
    #else
            auto r1 = sycl::reduction(xe_buf, cgh, sycl::plus<float>());

    #endif
            sycl::accessor weights_acc{weights_buf, cgh, sycl::read_only};
            sycl::accessor arrayX_acc{arrayX_buf, cgh, sycl::read_only};
            sycl::accessor arrayY_acc{arrayY_buf, cgh, sycl::read_only};

            cgh.parallel_for(sycl::range<1>{static_cast<size_t>(Nparticles)}, r1,
                             [=](sycl::id<1> idx, auto &op1) {
                               float tmp_val = arrayX_acc[idx] * weights_acc[idx];
                               op1.combine(tmp_val);
                             });
          });

          q.submit([&](sycl::handler &cgh) {
          // Update reduction variables to SYCL 2020 spec behavior #578:
          // https://github.com/AdaptiveCpp/AdaptiveCpp/pull/578
    #ifdef __ACPP__
            auto r1 = sycl::reduction(
                ye_buf.template get_access<sycl::access_mode::read_write>(cgh),
                sycl::plus<float>());

    #else
            auto r1 = sycl::reduction(ye_buf, cgh, sycl::plus<float>());

    #endif
            sycl::accessor weights_acc{weights_buf, cgh, sycl::read_only};
            sycl::accessor arrayX_acc{arrayX_buf, cgh, sycl::read_only};
            sycl::accessor arrayY_acc{arrayY_buf, cgh, sycl::read_only};

            cgh.parallel_for(sycl::range<1>{static_cast<size_t>(Nparticles)}, r1,
                             [=](sycl::id<1> idx, auto &op1) {
                               float tmp_val = arrayX_acc[idx] * weights_acc[idx];
                               op1.combine(tmp_val);
                             });
          });
        }
        // // estimate the object location by expected values
        // // #pragma omp parallel for private(x) reduction(+:xe, ye)
        // // Done: parallel_for it is a reduction
        // for (x = 0; x < Nparticles; x++) {
        //   xe += arrayX[x] * weights[x];
        //   ye += arrayY[x] * weights[x];
        // }
        auto move_time = get_time();
        auto move_object_time = elapsed_time(normalize, move_time);
        // printf("XE: %lf\n", xe);
        // printf("YE: %lf\n", ye);
        float distance = sqrt(pow((float)(xe - (int)(IszY / 2.0)), 2) +
                              pow((float)(ye - (int)(IszX / 2.0f)), 2));
        // printf("%lf\n", distance);
        // display(hold off for now)

        // pause(hold off for now)

        // resampling

        CDF[0] = weights[0];
        for (x = 1; x < Nparticles; x++) {
          CDF[x] = weights[x] + CDF[x - 1];
        }
        auto cum_sum = get_time();
        auto cum_sum_time = elapsed_time(move_time, cum_sum);
        float u1 = (1 / ((float)(Nparticles))) * randu(seed, 0);
        {
          sycl::buffer<float, 1> u_buf{
              u, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          q.submit([&](sycl::handler &cgh) {
            sycl::accessor u_acc{u_buf, cgh, sycl::write_only};
            cgh.parallel_for(sycl::range<1>{static_cast<size_t>(Nparticles)},
                             [=](sycl::id<1> id) {
                               u_acc[id] = u1 + (id[0] / ((float)(Nparticles)));
                             });
          });
        }
        // Done: sycl parallell for
        //  #pragma omp parallel for shared(u, u1, Nparticles) private(x)
        //  for (x = 0; x < Nparticles; x++) {
        //    u[x] = u1 + x / ((float)(Nparticles));
        //  }
        auto u_time = get_time();
        auto calc_u_time = elapsed_time(cum_sum, u_time);
        int j, i;

        {
          sycl::buffer<float, 1> xj_buf{
              xj, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> yj_buf{
              yj, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> arrayX_buf{
              arrayX, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> arrayY_buf{
              arrayY, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> CDF_buf{
              CDF, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> u_buf{
              u, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          q.submit([&](sycl::handler &cgh) {
            sycl::accessor xj_acc{xj_buf, cgh, sycl::read_write};
            sycl::accessor yj_acc{yj_buf, cgh, sycl::read_write};
            sycl::accessor arrayX_acc{arrayX_buf, cgh, sycl::read_only};
            sycl::accessor arrayY_acc{arrayY_buf, cgh, sycl::read_only};
            sycl::accessor CDF_acc{CDF_buf, cgh, sycl::read_only};
            sycl::accessor u_acc{u_buf, cgh, sycl::read_only};

            cgh.parallel_for(sycl::range<1>{static_cast<size_t>(Nparticles)},
                             [=](sycl::id<1> id) {
                               int i = findIndex(CDF_acc, Nparticles, u_acc[id]);
                               if (i == -1)
                                 i = Nparticles - 1;
                               // printf("%d ", i);
                               xj_acc[id] = arrayX_acc[i];
                               yj_acc[id] = arrayY_acc[i];
                             });
          });
        }
        // Done: sycl parallel_for
        // #pragma omp parallel for shared(CDF, Nparticles, xj, yj, u, arrayX,
        // arrayY) private(i, j)
        // for (j = 0; j < Nparticles; j++) {
        //   i = findIndex(CDF, Nparticles, u[j]);
        //   if (i == -1)
        //     i = Nparticles - 1;
        //   // printf("%d ", i);
        //   xj[j] = arrayX[i];
        //   yj[j] = arrayY[i];
        // }
        // printf("\n");

        auto xyj_time = get_time();
        auto x_y_array_time = elapsed_time(u_time, xyj_time);

            {
          sycl::buffer<float, 1> xj_buf{
              xj, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> yj_buf{
              yj, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> arrayX_buf{
              arrayX, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> arrayY_buf{
              arrayY, sycl::range<1>{static_cast<size_t>(Nparticles)}};
          sycl::buffer<float, 1> weights_buf{
              weights, sycl::range<1>{static_cast<size_t>(Nparticles)}};

          q.submit([&](sycl::handler &cgh) {
            sycl::accessor xj_acc{xj_buf, cgh, sycl::read_only};
            sycl::accessor yj_acc{yj_buf, cgh, sycl::read_only};
            sycl::accessor arrayX_acc{arrayX_buf, cgh, sycl::read_write};
            sycl::accessor arrayY_acc{arrayY_buf, cgh, sycl::read_write};
            sycl::accessor weights_acc{weights_buf, cgh, sycl::read_write};

            cgh.parallel_for(sycl::range<1>{static_cast<size_t>(Nparticles)},
                             [=](sycl::id<1> id) {
                                   arrayX_acc[id] = xj_acc[id];
                                   arrayY_acc[id] = yj_acc[id];
                                   weights_acc[id] = 1 / ((float)(Nparticles));
                             });
          });
        }
        // Done: sycl parallel for
        //  // #pragma omp parallel for shared(weights, Nparticles) private(x)
        //  for (x = 0; x < Nparticles; x++) {
        //    // reassign arrayX and arrayY
        //    arrayX[x] = xj[x];
        //    arrayY[x] = yj[x];
        //    weights[x] = 1 / ((float)(Nparticles));
        //  }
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

  sycl::queue q{sycl::gpu_selector_v};
  std::cout << "Device name: "
            << q.get_device().get_info<sycl::info::device::name>() << std::endl;

  std::string usage =
      "openmp.out -x <dimX> -y <dimY> -z <Nfr> -np <Nparticles>";
  // check number of arguments
  if (argc != 9)
  {
    std::cout << usage << std::endl;
    return 0;
  }
  // check args deliminators
  if (strcmp(argv[1], "-x") || strcmp(argv[3], "-y") || strcmp(argv[5], "-z") ||
      strcmp(argv[7], "-np"))
  {
    std::cout << usage << std::endl;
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
  int *I = (int *)malloc(sizeof(int) * IszX * IszY *
                         Nfr); // 128 * 128 * 10 = 163840 * sizeof(int)
  auto start = get_time();
  // call video sequence
  videoSequence(q, I, IszX, IszY, Nfr, seed, Nparticles);
  auto endVideoSequence = get_time();
  auto video_sequence_time = elapsed_time(start, endVideoSequence);

  // Start instruction and cycles count of the region of interest
  unsigned long cycles1, cycles2, instr2, instr1;
#ifdef RISCV_BENCH
  instr1 = get_inst_count();
  cycles1 = get_cycles_count();
#endif

  // call particle filter
  // TODO: implements particel filter kernel
  particleFilter(q, I, IszX, IszY, Nfr, seed, Nparticles);
#ifdef RISCV_BENCH
  // End instruction and cycles count of the region of interest
  instr2 = get_inst_count();
  cycles2 = get_cycles_count();
#endif
  auto endParticleFilter = get_time();
  // printf("PARTICLE FILTER TOOK %f\n",
  // elapsed_time(endVideoSequence,endParticleFilter)); printf("ENTIRE PROGRAM
  // TOOK %f\n", elapsed_time(start, endParticleFilter));
  std::cout << "video_seq_time [µ]: " << video_sequence_time << std::endl;
  std::cout << "particel_filter_time [µ]: "
            << elapsed_time(endVideoSequence, endParticleFilter) << std::endl;
  std::cout << "total_time [µ]: " << elapsed_time(start, endParticleFilter)
            << std::endl;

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
