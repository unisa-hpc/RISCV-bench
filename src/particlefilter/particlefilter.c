#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <sys/time.h>
#include <time.h> 
#include <limits.h>

#include "../../global/riscv_util.h"

#define PI 3.1415926535897932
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
/*****************************
*GET_TIME
*returns a long int representing the time
*****************************/
long long get_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000000) + tv.tv_usec;
}
// Returns the number of seconds elapsed between the two specified times
float elapsed_time(long long start_time, long long end_time) {
    return (float) (end_time - start_time) / (1000 * 1000);
}
/** 
* Takes in a float and returns an integer that approximates to that float
* @return if the mantissa < .5 => return value < input value; else return value > input value
*/
float roundDouble(float value){
    int newValue = (int)(value);
    if(value - newValue < .5)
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
void setIf(int testValue, int newValue, int * array3D, int * dimX, int * dimY, int * dimZ){
    int x, y, z;
    for(x = 0; x < *dimX; x++){
        for(y = 0; y < *dimY; y++){
            for(z = 0; z < *dimZ; z++){
                if(array3D[x * *dimY * *dimZ+y * *dimZ + z] == testValue)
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
float randu(int * seed, int index)
{
    int num = A*seed[index] + C;
    seed[index] = num % M;
    return fabs(seed[index]/((float) M));
}

float randn(int * seed, int index){
    /*Box-Muller algorithm*/
    float u = randu(seed, index);
    float v = randu(seed, index);
    float cosine = cos(2*PI*v);
    float rt = -2*log(u);
    return sqrt(rt)*cosine;
}

void addNoise(int * array3D, int * dimX, int * dimY, int * dimZ, int * seed){
    int x, y, z;
    for(x = 0; x < *dimX; x++){
        for(y = 0; y < *dimY; y++){
            for(z = 0; z < *dimZ; z++){
                array3D[x * *dimY * *dimZ + y * *dimZ + z] = array3D[x * *dimY * *dimZ + y * *dimZ + z] + (int)(5*randn(seed, 0));
            }
        }
    }
}

void strelDisk(int * disk, int radius)
{
    int diameter = radius*2 - 1;
    int x, y;
    for(x = 0; x < diameter; x++){
        for(y = 0; y < diameter; y++){
            float distance = sqrt(pow((float)(x-radius+1),2) + pow((float)(y-radius+1),2));
            if(distance < radius)
            disk[x*diameter + y] = 1;
        }
    }
}

void dilate_matrix(int * matrix, int posX, int posY, int posZ, int dimX, int dimY, int dimZ, int error)
{
    int startX = posX - error;
    while(startX < 0)
    startX++;
    int startY = posY - error;
    while(startY < 0)
    startY++;
    int endX = posX + error;
    while(endX > dimX)
    endX--;
    int endY = posY + error;
    while(endY > dimY)
    endY--;
    int x,y;
    for(x = startX; x < endX; x++){
        for(y = startY; y < endY; y++){
            float distance = sqrt( pow((float)(x-posX),2) + pow((float)(y-posY),2) );
            if(distance < error)
            matrix[x*dimY*dimZ + y*dimZ + posZ] = 1;
        }
    }
}

void imdilate_disk(int * matrix, int dimX, int dimY, int dimZ, int error, int * newMatrix)
{
    int x, y, z;
    for(z = 0; z < dimZ; z++){
        for(x = 0; x < dimX; x++){
            for(y = 0; y < dimY; y++){
                if(matrix[x*dimY*dimZ + y*dimZ + z] == 1){
                    dilate_matrix(newMatrix, x, y, z, dimX, dimY, dimZ, error);
                }
            }
        }
    }
}

void getneighbors(int * se, int numOnes, float * neighbors, int radius){
    int x, y;
    int neighY = 0;
    int center = radius - 1;
    int diameter = radius*2 -1;
    for(x = 0; x < diameter; x++){
        for(y = 0; y < diameter; y++){
            if(se[x*diameter + y]){
                neighbors[neighY*2] = (int)(y - center);
                neighbors[neighY*2 + 1] = (int)(x - center);
                neighY++;
            }
        }
    }
}

void videoSequence(int * I, int IszX, int IszY, int Nfr, int * seed){
    int k;
    int max_size = IszX*IszY*Nfr;
    /*get object centers*/
    int x0 = (int)roundDouble(IszY/2.0);
    int y0 = (int)roundDouble(IszX/2.0);
    I[x0 *IszY *Nfr + y0 * Nfr  + 0] = 1;
    
    /*move point*/
    int xk, yk, pos;
    for(k = 1; k < Nfr; k++){
        xk = abs(x0 + (k-1));
        yk = abs(y0 - 2*(k-1));
        pos = yk * IszY * Nfr + xk *Nfr + k;
        if(pos >= max_size)
        pos = 0;
        I[pos] = 1;
    }
    
    /*dilate matrix*/
    int * newMatrix = (int *)malloc(sizeof(int)*IszX*IszY*Nfr);
    imdilate_disk(I, IszX, IszY, Nfr, 5, newMatrix);
    int x, y;
    for(x = 0; x < IszX; x++){
        for(y = 0; y < IszY; y++){
            for(k = 0; k < Nfr; k++){
                I[x*IszY*Nfr + y*Nfr + k] = newMatrix[x*IszY*Nfr + y*Nfr + k];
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

float calcLikelihoodSum(int * I, int * ind, int numOnes){
    float likelihoodSum = 0.0;
    int y;
    for(y = 0; y < numOnes; y++)
    likelihoodSum += (pow((I[ind[y]] - 100),2) - pow((I[ind[y]]-228),2))/50.0;
    return likelihoodSum;
}

int findIndex(float * CDF, int lengthCDF, float value){
    int index = -1;
    int x;
    for(x = 0; x < lengthCDF; x++){
        if(CDF[x] >= value){
            index = x;
            break;
        }
    }
    if(index == -1){
        return lengthCDF-1;
    }
    return index;
}

void particleFilter(int * I, int IszX, int IszY, int Nfr, int * seed, int Nparticles){
    
    int max_size = IszX*IszY*Nfr;
    long long start = get_time();
    //original particle centroid
    float xe = roundDouble(IszY/2.0);
    float ye = roundDouble(IszX/2.0);
    
    //expected object locations, compared to center
    int radius = 5;
    int diameter = radius*2 - 1;
    int * disk = (int *)malloc(diameter*diameter*sizeof(int));
    strelDisk(disk, radius);
    int countOnes = 0;
    int x, y;
    for(x = 0; x < diameter; x++){
        for(y = 0; y < diameter; y++){
            if(disk[x*diameter + y] == 1)
                countOnes++;
        }
    }

    float * objxy = (float *)malloc(countOnes*2*sizeof(float));
    getneighbors(disk, countOnes, objxy, radius);
    
    long long get_neighbors = get_time();
    printf("TIME TO GET NEIGHBORS TOOK: %f\n", elapsed_time(start, get_neighbors));
    //initial weights are all equal (1/Nparticles)
    float * weights = (float *)malloc(sizeof(float)*Nparticles);
    for(x = 0; x < Nparticles; x++){
        weights[x] = 1/((float)(Nparticles));
    }
    long long get_weights = get_time();
    printf("TIME TO GET WEIGHTSTOOK: %f\n", elapsed_time(get_neighbors, get_weights));
    //initial likelihood to 0.0
    float * likelihood = (float *)malloc(sizeof(float)*Nparticles);
    float * arrayX = (float *)malloc(sizeof(float)*Nparticles);
    float * arrayY = (float *)malloc(sizeof(float)*Nparticles);
    float * xj = (float *)malloc(sizeof(float)*Nparticles);
    float * yj = (float *)malloc(sizeof(float)*Nparticles);
    float * CDF = (float *)malloc(sizeof(float)*Nparticles);
    float * u = (float *)malloc(sizeof(float)*Nparticles);
    int * ind = (int*)malloc(sizeof(int)*countOnes*Nparticles);
    for(x = 0; x < Nparticles; x++){
        arrayX[x] = xe;
        arrayY[x] = ye;
    }
    int k;
    
    printf("TIME TO SET ARRAYS TOOK: %f\n", elapsed_time(get_weights, get_time()));
    int indX, indY;
    for(k = 1; k < Nfr; k++){
        long long set_arrays = get_time();
        //apply motion model
        for(x = 0; x < Nparticles; x++){
            arrayX[x] += 1 + 5*randn(seed, x);
            arrayY[x] += -2 + 2*randn(seed, x);
        }
        long long error = get_time();
        printf("TIME TO SET ERROR TOOK: %f\n", elapsed_time(set_arrays, error));
        //particle filter likelihood
        for(x = 0; x < Nparticles; x++){
            for(y = 0; y < countOnes; y++){
                indX = roundDouble(arrayX[x]) + objxy[y*2 + 1];
                indY = roundDouble(arrayY[x]) + objxy[y*2];
                ind[x*countOnes + y] = fabs(indX*IszY*Nfr + indY*Nfr + k);
                if(ind[x*countOnes + y] >= max_size)
                    ind[x*countOnes + y] = 0;
            }
            likelihood[x] = 0;
            for(y = 0; y < countOnes; y++)
                likelihood[x] += (pow((I[ind[x*countOnes + y]] - 100),2) - pow((I[ind[x*countOnes + y]]-228),2))/50.0;
            likelihood[x] = likelihood[x]/((float) countOnes);
        }
        long long likelihood_time = get_time();
        printf("TIME TO GET LIKELIHOODS TOOK: %f\n", elapsed_time(error, likelihood_time));
        // update & normalize weights
        for(x = 0; x < Nparticles; x++){
            weights[x] = weights[x] * exp(likelihood[x]);
        }
        long long exponential = get_time();
        printf("TIME TO GET EXP TOOK: %f\n", elapsed_time(likelihood_time, exponential));
        float sumWeights = 0;
        for(x = 0; x < Nparticles; x++){
            sumWeights += weights[x];
        }
        long long sum_time = get_time();
        printf("TIME TO SUM WEIGHTS TOOK: %f\n", elapsed_time(exponential, sum_time));
        for(x = 0; x < Nparticles; x++){
            weights[x] = weights[x]/sumWeights;
        }
        long long normalize = get_time();
        printf("TIME TO NORMALIZE WEIGHTS TOOK: %f\n", elapsed_time(sum_time, normalize));
        xe = 0;
        ye = 0;
        for(x = 0; x < Nparticles; x++){
            xe += arrayX[x] * weights[x];
            ye += arrayY[x] * weights[x];
        }
        long long move_time = get_time();
        printf("TIME TO MOVE OBJECT TOOK: %f\n", elapsed_time(normalize, move_time));
        printf("XE: %lf\n", xe);
        printf("YE: %lf\n", ye);
        float distance = sqrt( pow((float)(xe-(int)roundDouble(IszY/2.0)),2) + pow((float)(ye-(int)roundDouble(IszX/2.0)),2) );
        printf("%lf\n", distance);
        
        //resampling
        CDF[0] = weights[0];
        for(x = 1; x < Nparticles; x++){
            CDF[x] = weights[x] + CDF[x-1];
        }
        long long cum_sum = get_time();
        printf("TIME TO CALC CUM SUM TOOK: %f\n", elapsed_time(move_time, cum_sum));
        float u1 = (1/((float)(Nparticles)))*randu(seed, 0);
        for(x = 0; x < Nparticles; x++){
            u[x] = u1 + x/((float)(Nparticles));
        }
        long long u_time = get_time();
        printf("TIME TO CALC U TOOK: %f\n", elapsed_time(cum_sum, u_time));
        int j, i;
        for(j = 0; j < Nparticles; j++){
            i = findIndex(CDF, Nparticles, u[j]);
            if(i == -1)
                    i = Nparticles-1;   
            xj[j] = arrayX[i];
            yj[j] = arrayY[i];
        }
        long long xyj_time = get_time();
        printf("TIME TO CALC NEW ARRAY X AND Y TOOK: %f\n", elapsed_time(u_time, xyj_time));
        for(x = 0; x < Nparticles; x++){
            arrayX[x] = xj[x];
            arrayY[x] = yj[x];
            weights[x] = 1/((float)(Nparticles));
        }
        long long reset = get_time();
        printf("TIME TO RESET WEIGHTS TOOK: %f\n", elapsed_time(xyj_time, reset));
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

int main(int argc, char * argv[]){
    
    char* usage = "openmp.out -x <dimX> -y <dimY> -z <Nfr> -np <Nparticles>";
    //check number of arguments
    if(argc != 9)
    {
        printf("%s\n", usage);
        return 0;
    }
    //check args deliminators
    if( strcmp( argv[1], "-x" ) ||  strcmp( argv[3], "-y" ) || strcmp( argv[5], "-z" ) || strcmp( argv[7], "-np" ) ) {
        printf( "%s\n",usage );
        return 0;
    }
    
    int IszX, IszY, Nfr, Nparticles;
    
    //converting a string to a integer
    if( sscanf( argv[2], "%d", &IszX ) == EOF ) {
       printf("ERROR: dimX input is incorrect");
       return 0;
    }
    
    if( IszX <= 0 ) {
        printf("dimX must be > 0\n");
        return 0;
    }
    
    //converting a string to a integer
    if( sscanf( argv[4], "%d", &IszY ) == EOF ) {
       printf("ERROR: dimY input is incorrect");
       return 0;
    }
    
    if( IszY <= 0 ) {
        printf("dimY must be > 0\n");
        return 0;
    }
    
    //converting a string to a integer
    if( sscanf( argv[6], "%d", &Nfr ) == EOF ) {
       printf("ERROR: Number of frames input is incorrect");
       return 0;
    }
    
    if( Nfr <= 0 ) {
        printf("number of frames must be > 0\n");
        return 0;
    }
    
    //converting a string to a integer
    if( sscanf( argv[8], "%d", &Nparticles ) == EOF ) {
       printf("ERROR: Number of particles input is incorrect");
       return 0;
    }
    
    if( Nparticles <= 0 ) {
        printf("Number of particles must be > 0\n");
        return 0;
    }
    //establish seed
    int * seed = (int *)malloc(sizeof(int)*Nparticles);
    int i;
    for(i = 0; i < Nparticles; i++)
    {
        seed[i] = time(0)*i;
    }
    //malloc matrix
    int * I = (int *)malloc(sizeof(int)*IszX*IszY*Nfr);
    long long start = get_time();
    //call video sequence
    videoSequence(I, IszX, IszY, Nfr, seed);
    long long endVideoSequence = get_time();
    printf("VIDEO SEQUENCE TOOK %f\n", elapsed_time(start, endVideoSequence));

    //call particle filter
    particleFilter(I, IszX, IszY, Nfr, seed, Nparticles);

    long long endParticleFilter = get_time();
    printf("PARTICLE FILTER TOOK %f\n", elapsed_time(endVideoSequence, endParticleFilter));
    printf("ENTIRE PROGRAM TOOK %f\n", elapsed_time(start, endParticleFilter));

    free(seed);
    free(I);
    return 0;
}
