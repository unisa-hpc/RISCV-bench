
# Check if the script received an argument
if [ $# -ne 5 ]; then
  echo "Usage: $0 vectort_extention:<0.7|1.0> is_auto_vect:<0|1> omp_simd_enable:<0|1> path_to_llvm_epi_compiler install_dir_path"
  exit   
fi

# Store the argument in a variable
vec_ext=$1
is_auto_vect=$2
is_single_core=$3
cxx_compiler=$4
install_dir=$5
# Initialize the variable to hold the flag
auto_vect_flag=""
arch=""
# Set the auto-vect flag
if [ "$is_auto_vect" -eq 1 ]; then
  auto_vect_flag="-Rpass=loop-vectorize -Rpass-analysis=loop-vectorize"     #full description: -fopt-info-vec-all 
  if [ "$vec_ext" == "1.0" ]; then
    echo "v1.0"
    arch="-march=rv64gcv1p0"
  else 
    echo "v0.7"
    arch="-march=rv64gcv0p7"
  fi
elif [ "$is_auto_vect" -eq 0 ]; then
  auto_vect_flag="-fno-vectorize"  #full description: -fopt-info-vec-all
  if [ "$vec_ext" == "1.0" ]; then
    arch="-march=rv64gcv1p0"
  else 
    arch="-march=rv64gcv0p7"
  fi
else
  echo "Invalid input. Please enter 0 or 1."
  exit
fi
openmp_flag=""
if [ "$is_single_core" -eq 1 ]; then
  openmp_flag="-fopenmp-simd" #for openmp simd  support
  if [ "$vec_ext" == "1.0" ]; then
    arch="-march=rv64gcv1p0"
  else 
    arch="-march=rv64gcv0p7"
  fi
else 
    if [ "$vec_ext" == "1.0" ]; then
      arch="-march=rv64gcv1p0"
    else 
      arch="-march=rv64gcv0p7"
    fi
fi



echo "-O3 -mepi ${auto_vect_flag} ${openmp_flag}  -menable-experimental-extensions ${arch} --save-temps -static"

# 1 to generate vector instruction
cmake \
 -DCMAKE_CXX_COMPILER="${cxx_compiler}" \
 -DCMAKE_CXX_FLAGS="-O3    -mepi ${auto_vect_flag} ${openmp_flag}  -menable-experimental-extensions ${arch} --save-temps -static" \
 -DCMAKE_CXX_FLAGS_RELEASE="-O3  -mepi   ${auto_vect_flag} ${openmp_flag} -menable-experimental-extensions ${arch} --save-temps -static" \
 -DENABLE_RISCV_BENCH=OFF \
 -DSINGLE_CORE=${is_single_core} \
 -DMULTI_CORE=${is_multi_core} \
 -DENABLE_FAST_EXP=0 \
 -DCMAKE_BUILD_TYPE="Release" \
 -DCMAKE_INSTALL_PREFIX=${install_dir} \
..