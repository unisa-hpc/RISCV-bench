#include <stdio.h>
#include <stdlib.h>
#include <chrono>
#include<iostream>

#define INT_X int8_t
#define INT_Y int64_t
#define ALIGNMENT 64
#define ALIGNMENT_16 8

void add_ref(INT_Y N,
    INT_X*__restrict__ c_c, INT_X*__restrict__ c_a, INT_X*__restrict__ c_b,
    INT_Y *__restrict__ l_c, INT_Y *__restrict__ l_a, INT_Y *__restrict__ l_b,
    INT_Y *__restrict__ l_d, INT_Y *__restrict__ l_e, INT_Y *__restrict__ l_f,
    INT_Y *__restrict__ l_g, INT_Y *__restrict__ l_h, INT_Y *__restrict__ l_i,
    INT_Y *__restrict__ l_j, INT_Y *__restrict__ l_k, INT_Y *__restrict__ l_l,
    INT_Y *__restrict__ l_m);

int main() {
    const INT_Y N = 4096*128;  // Example array size, you can adjust as needed.

    // Allocate memory for INT_Xarrays
    INT_X*c_a = (INT_X*)aligned_alloc(ALIGNMENT_16, N * sizeof(INT_X));
    INT_X*c_b = (INT_X*)aligned_alloc(ALIGNMENT_16, N * sizeof(INT_X));
    INT_X*c_c = (INT_X*)aligned_alloc(ALIGNMENT_16, N * sizeof(INT_X));

    // Allocate memory for INT_Y integer arrays
    INT_Y *l_a = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_b = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_c = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_d = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_e = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_f = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_g = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_h = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_i = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_j = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_k = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_l = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));
    INT_Y *l_m = (INT_Y *)aligned_alloc(ALIGNMENT, N * sizeof(INT_Y));

    // Initialize the arrays with some values for testing
    for (INT_Y i = 0; i < N; i++) {
        c_a[i] = i;
        c_b[i] = i * 2;
        l_a[i] = i;
        l_b[i] = i + 1;
        l_d[i] = i + 2;
        l_e[i] = i + 3;
        l_g[i] = i + 4;
        l_h[i] = i + 5;
        l_j[i] = i + 6;
        l_k[i] = i + 7;
        l_m[i] = i * 10;
    }
    auto start = std::chrono::high_resolution_clock::now();

    // Call the function
    add_ref(N, c_c, c_a, c_b, l_c, l_a, l_b, l_d, l_e, l_f, l_g, l_h, l_i, l_j, l_k, l_l, l_m);
    auto end = std::chrono::high_resolution_clock::now();

    // Print the results
    printf("Results:\n");
    for (INT_Y i = 0; i < N; i++) {
        printf("c_c[%ld] = %d\n", i, c_c[i]);
        printf("l_c[%ld] = %ld\n", i, l_c[i]);
        printf("l_f[%ld] = %ld\n", i, l_f[i]);
        printf("l_i[%ld] = %ld\n", i, l_i[i]);
        printf("l_l[%ld] = %ld\n", i, l_l[i]);
        printf("l_m[%ld] = %ld\n", i, l_m[i]);
        printf("\n");
    }

    std::cout<< "Time frac_mul: " << std::chrono::duration_cast<std::chrono::microseconds>(end-start).count() << " microseconds" <<std::endl;


    // Free allocated memory
    free(c_a);
    free(c_b);
    free(c_c);
    free(l_a);
    free(l_b);
    free(l_c);
    free(l_d);
    free(l_e);
    free(l_f);
    free(l_g);
    free(l_h);
    free(l_i);
    free(l_j);
    free(l_k);
    free(l_l);
    free(l_m);

    return 0;
}

void add_ref(const INT_Y N,
    INT_X *__restrict__ c_c, INT_X *__restrict__ c_a, INT_X *__restrict__ c_b,
    INT_Y *__restrict__ l_c, INT_Y *__restrict__ l_a, INT_Y *__restrict__ l_b,
    INT_Y *__restrict__ l_d, INT_Y *__restrict__ l_e, INT_Y *__restrict__ l_f,
    INT_Y *__restrict__ l_g, INT_Y *__restrict__ l_h, INT_Y *__restrict__ l_i,
    INT_Y *__restrict__ l_j, INT_Y *__restrict__ l_k, INT_Y *__restrict__ l_l,
    INT_Y *__restrict__ l_m) {
  
  // Loop over all elements
  for (INT_Y i = 0; i < N; i++) {
    // 8-bit operations: c_c[i] = c_a[i] + c_b[i]
    c_c[i] = c_a[i] + c_b[i];

    // 64-bit operations for various array additions
    l_c[i] = l_a[i] + l_b[i];
    l_f[i] = l_d[i] + l_e[i];
    l_i[i] = l_g[i] + l_h[i];
    l_l[i] = l_k[i] + l_j[i];

    // Accumulate multiple arrays into l_m[i]
    l_m[i] = l_m[i] + l_c[i] + l_f[i] + l_i[i] + l_l[i];

    // Additional operations to mimic increased register pressure:
    // Adding multiplications and subtractions as extra steps
    INT_Y mul_result = l_a[i] * l_b[i];     // Simulate vector multiplication
    INT_Y sub_result = l_a[i] - l_b[i];     // Simulate vector subtraction
    INT_Y temp_result = mul_result + sub_result;  // Intermediate addition result

    // Further adding intermediate results to l_m
    l_m[i] += temp_result;
  }
}

// void add_ref(INT_Y N,
//     INT_X*__restrict__ c_c, INT_X*__restrict__ c_a, INT_X*__restrict__ c_b,
//     INT_Y *__restrict__ l_c, INT_Y *__restrict__ l_a, INT_Y *__restrict__ l_b,
//     INT_Y *__restrict__ l_d, INT_Y *__restrict__ l_e, INT_Y *__restrict__ l_f,
//     INT_Y *__restrict__ l_g, INT_Y *__restrict__ l_h, INT_Y *__restrict__ l_i,
//     INT_Y *__restrict__ l_j, INT_Y *__restrict__ l_k, INT_Y *__restrict__ l_l,
//     INT_Y *__restrict__ l_m) {
//   INT_Y i;
//   for (i = 0; i < N; i++) {
//     c_c[i] = c_a[i] + c_b[i]; // Note this 'char' addition that creates a mixed type situation
//     l_c[i] = l_a[i] + l_b[i];
//     l_f[i] = l_d[i] + l_e[i];
//     l_i[i] = l_g[i] + l_h[i];
//     l_l[i] = l_k[i] + l_j[i];
//     l_m[i] += l_m[i] + l_c[i] + l_f[i] + l_i[i] + l_l[i];
//   }
// } 