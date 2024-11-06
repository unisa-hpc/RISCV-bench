#include <stdlib.h>
#include <stdio.h>
#include <iostream>
// #include <timer.hpp>
#include <riscv_vector.h>
#include <chrono>
#define INT_8 int8_t
#define INT_64 long

#define ALIGNMENT_8 8
#define ALIGNMENT_64 64


// void add_ref(const INT_64 N,
//     INT_8 *__restrict__ c_c, INT_8 *__restrict__ c_a, INT_8 *__restrict__ c_b,
//     INT_64 *__restrict__ l_c, INT_64 *__restrict__ l_a, INT_64 *__restrict__ l_b,
//     INT_64 *__restrict__ l_d, INT_64 *__restrict__ l_e, INT_64 *__restrict__ l_f,
//     INT_64 *__restrict__ l_g, INT_64 *__restrict__ l_h, INT_64 *__restrict__ l_i,
//     INT_64 *__restrict__ l_j, INT_64 *__restrict__ l_k, INT_64 *__restrict__ l_l,
//     INT_64 *__restrict__ l_m, size_t avl) {
  
//   for (size_t vl, i = 0; i < N; i += vl) {
//     // Set vector length for 16-bit operations and load vectors for `c_c = c_a + c_b`
//     vl = __riscv_vsetvl_e8mf8(avl);
//     vint8mf8_t vec_src_lhs_8 = __riscv_vle8_v_i8mf8(c_a + i, vl);
//     vint8mf8_t vec_src_rhs_8 = __riscv_vle8_v_i8mf8(c_b + i, vl);
//     vint8mf8_t vec_acc_8 = __riscv_vadd_vv_i8mf8(vec_src_lhs_8, vec_src_rhs_8, vl);
//     __riscv_vse8_v_i8mf8(c_c + i, vec_acc_8, vl);

//     // Set vector length for 64-bit operations for `l_c = l_a + l_b`
//     vl = __riscv_vsetvl_e64m1(avl);
//     vint64m1_t vec_src_lhs_64 = __riscv_vle64_v_i64m1(l_a + i, vl);
//     vint64m1_t vec_src_rhs_64 = __riscv_vle64_v_i64m1(l_b + i, vl);
//     vint64m1_t vec_acc_64 = __riscv_vadd_vv_i64m1(vec_src_lhs_64, vec_src_rhs_64, vl);
//     __riscv_vse64_v_i64m1(l_c + i, vec_acc_64, vl);

//     // Repeat for other additions (l_f = l_d + l_e, l_i = l_g + l_h, l_l = l_k + l_j)
//     vec_src_lhs_64 = __riscv_vle64_v_i64m1(l_d + i, vl);
//     vec_src_rhs_64 = __riscv_vle64_v_i64m1(l_e + i, vl);
//     vec_acc_64 = __riscv_vadd_vv_i64m1(vec_src_lhs_64, vec_src_rhs_64, vl);
//     __riscv_vse64_v_i64m1(l_f + i, vec_acc_64, vl);

//     vec_src_lhs_64 = __riscv_vle64_v_i64m1(l_g + i, vl);
//     vec_src_rhs_64 = __riscv_vle64_v_i64m1(l_h + i, vl);
//     vec_acc_64 = __riscv_vadd_vv_i64m1(vec_src_lhs_64, vec_src_rhs_64, vl);
//     __riscv_vse64_v_i64m1(l_i + i, vec_acc_64, vl);

//     vec_src_lhs_64 = __riscv_vle64_v_i64m1(l_k + i, vl);
//     vec_src_rhs_64 = __riscv_vle64_v_i64m1(l_j + i, vl);
//     vec_acc_64 = __riscv_vadd_vv_i64m1(vec_src_lhs_64, vec_src_rhs_64, vl);
//     __riscv_vse64_v_i64m1(l_l + i, vec_acc_64, vl);

//     // Implement `l_m[i] += l_m[i] + l_c[i] + l_f[i] + l_i[i] + l_l[i];`
//     vint64m1_t vec_l_m = __riscv_vle64_v_i64m1(l_m + i, vl);  // Load l_m[i]
//     vint64m1_t vec_l_c = __riscv_vle64_v_i64m1(l_c + i, vl);  // Load l_c[i]
//     vint64m1_t vec_l_f = __riscv_vle64_v_i64m1(l_f + i, vl);  // Load l_f[i]
//     vint64m1_t vec_l_i = __riscv_vle64_v_i64m1(l_i + i, vl);  // Load l_i[i]
//     vint64m1_t vec_l_l = __riscv_vle64_v_i64m1(l_l + i, vl);  // Load l_l[i]

//     // Perform the additions
//     vint64m1_t vec_sum = __riscv_vadd_vv_i64m1(vec_l_m, vec_l_c, vl);  // vec_sum = l_m[i] + l_c[i]
//     vec_sum = __riscv_vadd_vv_i64m1(vec_sum, vec_l_f, vl);             // vec_sum += l_f[i]
//     vec_sum = __riscv_vadd_vv_i64m1(vec_sum, vec_l_i, vl);             // vec_sum += l_i[i]
//     vec_sum = __riscv_vadd_vv_i64m1(vec_sum, vec_l_l, vl);             // vec_sum += l_l[i]
//     vec_l_m = __riscv_vadd_vv_i64m1(vec_l_m, vec_sum, vl);             // l_m[i] += vec_sum

//     // Store the result back to l_m
//     __riscv_vse64_v_i64m1(l_m + i, vec_l_m, vl);
//   }
// }


void add_ref(const INT_64 N,
    INT_8 *__restrict__ c_c, INT_8 *__restrict__ c_a, INT_8 *__restrict__ c_b,
    INT_64 *__restrict__ l_c, INT_64 *__restrict__ l_a, INT_64 *__restrict__ l_b,
    INT_64 *__restrict__ l_d, INT_64 *__restrict__ l_e, INT_64 *__restrict__ l_f,
    INT_64 *__restrict__ l_g, INT_64 *__restrict__ l_h, INT_64 *__restrict__ l_i,
    INT_64 *__restrict__ l_j, INT_64 *__restrict__ l_k, INT_64 *__restrict__ l_l,
    INT_64 *__restrict__ l_m, size_t avl) {
  
  for (size_t vl, i = 0; i < N; i += vl) {
    // Set vector length for 8-bit operations
    vl = __riscv_vsetvl_e8mf8(avl);
    vint8mf8_t vec_src_lhs_8 = __riscv_vle8_v_i8mf8(c_a + i, vl);
    vint8mf8_t vec_src_rhs_8 = __riscv_vle8_v_i8mf8(c_b + i, vl);
    vint8mf8_t vec_acc_8 = __riscv_vadd_vv_i8mf8(vec_src_lhs_8, vec_src_rhs_8, vl);
    __riscv_vse8_v_i8mf8(c_c + i, vec_acc_8, vl);

    // Set vector length for 64-bit operations
    vl = __riscv_vsetvl_e64m1(avl);
    vint64m1_t vec_src_lhs_64 = __riscv_vle64_v_i64m1(l_a + i, vl);
    vint64m1_t vec_src_rhs_64 = __riscv_vle64_v_i64m1(l_b + i, vl);
    vint64m1_t vec_acc_64 = __riscv_vadd_vv_i64m1(vec_src_lhs_64, vec_src_rhs_64, vl);
    __riscv_vse64_v_i64m1(l_c + i, vec_acc_64, vl);

    // Additional operations to increase register pressure
    vint64m1_t vec_mul_64 = __riscv_vmul_vv_i64m1(vec_src_lhs_64, vec_src_rhs_64, vl);  // Multiplication
    vint64m1_t vec_sub_64 = __riscv_vsub_vv_i64m1(vec_src_lhs_64, vec_src_rhs_64, vl);  // Subtraction
    vint64m1_t vec_temp_64 = __riscv_vadd_vv_i64m1(vec_mul_64, vec_sub_64, vl);         // Temp variable for addition

    // Additional computations involving multiple arrays
    vec_src_lhs_64 = __riscv_vle64_v_i64m1(l_d + i, vl);
    vec_src_rhs_64 = __riscv_vle64_v_i64m1(l_e + i, vl);
    vec_acc_64 = __riscv_vadd_vv_i64m1(vec_src_lhs_64, vec_src_rhs_64, vl);
    __riscv_vse64_v_i64m1(l_f + i, vec_acc_64, vl);

    vec_src_lhs_64 = __riscv_vle64_v_i64m1(l_g + i, vl);
    vec_src_rhs_64 = __riscv_vle64_v_i64m1(l_h + i, vl);
    vec_acc_64 = __riscv_vadd_vv_i64m1(vec_src_lhs_64, vec_src_rhs_64, vl);
    __riscv_vse64_v_i64m1(l_i + i, vec_acc_64, vl);

    vec_src_lhs_64 = __riscv_vle64_v_i64m1(l_k + i, vl);
    vec_src_rhs_64 = __riscv_vle64_v_i64m1(l_j + i, vl);
    vec_acc_64 = __riscv_vadd_vv_i64m1(vec_src_lhs_64, vec_src_rhs_64, vl);
    __riscv_vse64_v_i64m1(l_l + i, vec_acc_64, vl);

    // Final accumulation with more intermediate values
    vint64m1_t vec_l_m = __riscv_vle64_v_i64m1(l_m + i, vl); 
    vint64m1_t vec_l_c = __riscv_vle64_v_i64m1(l_c + i, vl);  
    vint64m1_t vec_l_f = __riscv_vle64_v_i64m1(l_f + i, vl);  
    vint64m1_t vec_l_i = __riscv_vle64_v_i64m1(l_i + i, vl);  
    vint64m1_t vec_l_l = __riscv_vle64_v_i64m1(l_l + i, vl);  

    vint64m1_t vec_sum = __riscv_vadd_vv_i64m1(vec_l_m, vec_l_c, vl); 
    vec_sum = __riscv_vadd_vv_i64m1(vec_sum, vec_l_f, vl);            
    vec_sum = __riscv_vadd_vv_i64m1(vec_sum, vec_l_i, vl);            
    vec_sum = __riscv_vadd_vv_i64m1(vec_sum, vec_l_l, vl);            

    vec_l_m = __riscv_vadd_vv_i64m1(vec_l_m, vec_sum, vl); 

    // Store the result back to l_m
    __riscv_vse64_v_i64m1(l_m + i, vec_l_m, vl);
  }
}


int main() {
    const INT_64 N = 4096*128;  // Size of the arrays

    // Allocate memory for signed char arrays
    INT_8 *c_c = (INT_8 *)aligned_alloc(ALIGNMENT_8, N * sizeof(INT_8));
    INT_8 *c_a = (INT_8 *)aligned_alloc(ALIGNMENT_8, N * sizeof(INT_8));
    INT_8 *c_b = (INT_8 *)aligned_alloc(ALIGNMENT_8, N * sizeof(INT_8));

    // Allocate memory for INT_64 arrays
    INT_64 *l_c = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_a = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_b = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_d = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_e = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_f = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_g = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_h = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_i = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_j = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_k = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_l = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));
    INT_64 *l_m = (INT_64 *)aligned_alloc(ALIGNMENT_64, N * sizeof(INT_64));

    // Initialize arrays with sample data
    for (INT_64 i = 0; i < N; i++) {
        c_a[i] = i;    // Example values for signed char arrays
        c_b[i] = i * 2;
        
        l_a[i] = i + 1;   // Example values for INT_64 arrays
        l_b[i] = i + 2;
        l_d[i] = i + 3;
        l_e[i] = i + 4;
        l_g[i] = i + 5;
        l_h[i] = i + 6;
        l_j[i] = i + 7;
        l_k[i] = i + 8;
        l_m[i] = i;       // Initialize l_m with some base values
    }
    
    auto start = std::chrono::high_resolution_clock::now();

    // Call the add_ref function
    add_ref(N, c_c, c_a, c_b, l_c, l_a, l_b, l_d, l_e, l_f, l_g, l_h, l_i, l_j, l_k, l_l, l_m, N);
    auto end = std::chrono::high_resolution_clock::now();

    // auto end = get_time();
    // float ref_time = elapsed_time(start, end);
    // std::cout << "ref_time [µ]: " << ref_time << std::endl;

    // Print results to verify the output
    printf("Results:\n");
    for (INT_64 i = 0; i < 1024; i++) {
        printf("c_c[%ld] = %d, l_c[%ld] = %ld, l_f[%ld] = %ld, l_i[%ld] = %ld, l_l[%ld] = %ld, l_m[%ld] = %ld\n",
               i, c_c[i], i, l_c[i], i, l_f[i], i, l_i[i], i, l_l[i], i, l_m[i]);
    }

    std::cout<< "Time frac_mul: " << std::chrono::duration_cast<std::chrono::microseconds>(end-start).count() << " microseconds" <<std::endl;

    // Free allocated memory
    free(c_c);
    free(c_a);
    free(c_b);
    free(l_c);
    free(l_a);
    free(l_b);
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