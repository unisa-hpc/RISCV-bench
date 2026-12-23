# RISCV-bench

Benchmarks to measure compiler autovectorization on RISC-V boards with the vector extension (RVV 0.7 and RVV 1.0).

## Contents

- `src/TSVC`: TSVC-2, a loop suite for vectorizing compilers
- `src/`: applications (axpy, blackscholes, jacobi-2d, particlefilter, pathfinder, streamcluster, Needleman-Wunsch)
- `intrinsics-rvv`: small kernels written with RVV intrinsics (with and without fractional LMUL)
- `scripts`: build, run, parse and plot scripts

Each benchmark is built in three versions:

- `single-thread`: no vectorization (baseline)
- `auto-vec`: the compiler vectorizes the loops
- `openmp-simd`: loops marked with `#pragma omp simd`

## Boards

| Board | CPU | Cores | RVV | VLEN | RAM |
|---|---|---|---|---|---|
| Banana Pi BPI-F3 | SpacemiT K1 | 8 | 1.0 | 256 bit | 4 GB |
| Allwinner D1 Nezha | XuanTie C906 | 1 | 0.7 | 128 bit | 1 GB |

## Requirements

- CMake 3.5+
- A RISC-V C++ compiler: GCC or LLVM 16+
- Python 3 with `pandas numpy scipy matplotlib seaborn`

## Quick start

Example with GCC on the Banana Pi BPI-F3.

**1. Build** (on your PC):

```
git clone --recursive https://github.com/unisa-hpc/RISCV-bench.git
cd RISCV-bench && mkdir build && cd build
../scripts/launch_compile_rvv_gcc_bananapi.sh <g++> <install_dir> <repo_dir>
```

`<repo_dir>` is the path of `RISCV-bench`. The script builds every version into its own folder: `<install_dir>/single-thread`, `<install_dir>/auto-vec`, `<install_dir>/openmp-simd` and `<install_dir>/openMP`.

**2. Copy to the board:**

```
scripts/send_exe.sh <board_ip> <install_dir> <user> <folder_on_board>
```

**3. Run** (on the board, from the `RISCV-bench` folder):

```
scripts/run/launch_run_bananapi.sh <install_dir>/auto-vec src <results_dir> <size> <num_runs>
```

`<size>` is `t` (tiny), `s` (small), `m` (medium) or `l` (large).

**4. Collect the results:**

```
python3 scripts/parse/parse_log.py <results_dir> <output_dir>
```

This writes `<output_dir>/benchmark_results.csv`.

## Build

Run the build scripts from the `build` folder. Run a script without arguments to see its usage.

| Compiler | Board | Script |
|---|---|---|
| GCC | BPI-F3 | `launch_compile_rvv_gcc_bananapi.sh` |
| GCC | D1 | `launch_compile_rvv_gcc.sh` |
| LLVM 16+ | BPI-F3 | `launch_compile_llvm16.sh` |
| EPI LLVM | both | `launch_compile_llvm_epi.sh` |
| AdaptiveCpp | SYCL | `build_acpp.sh` |

Arguments:

```
../scripts/launch_compile_rvv_gcc_bananapi.sh <g++> <install_dir> <repo_dir>
../scripts/launch_compile_rvv_gcc.sh          <g++> <install_dir> <repo_dir>
../scripts/launch_compile_llvm16.sh           <clang++> <install_dir> <repo_dir>
../scripts/launch_compile_llvm_epi.sh <0.7|1.0> <clang++> <install_dir> <repo_dir>
../scripts/build_acpp.sh <0|1> <acpp> <install_dir> && make install -j
```

To build only one version, use the single script (`rvv_gcc_bananapi.sh`, `rvv_gcc.sh`, `rvv1_llvm.sh` or `llvm_epi.sh`) and then `make install -j`. For example, GCC with autovectorization:

```
# flags: <autovec 0|1> <omp_simd 0|1> <omp_parallel 0|1>
../scripts/rvv_gcc_bananapi.sh 1 0 0 <g++> <install_dir>/auto-vec
make install -j
```

## Run

Run on the board, from the `RISCV-bench` folder. `<exe_dir>` is one version folder, for example `<install_dir>/auto-vec`.

```
# Banana Pi BPI-F3, size t, s, m or l
scripts/run/launch_run_bananapi.sh <exe_dir> src <results_dir> <size> <num_runs>

# Allwinner D1, medium size
scripts/run/launch_run_riscv.sh <exe_dir> src <results_dir> <num_runs>
```

Logs are saved as `<results_dir>/<benchmark>/<benchmark>_run<N>.log`. The input arguments of each size are in `scripts/run/run_bananapi_bench.py`.

## Simulation with gem5

`scripts/gem5/bpi_f3.py` models one cluster of the Banana Pi BPI-F3 in gem5 (SE mode):

| Parameter | Value |
|---|---|
| CPU | 1 core, 1.6 GHz, TimingSimpleCPU |
| Vector | RVV 1.0, VLEN 256, ELEN 64 |
| Caches | 32 KiB L1I + 32 KiB L1D, 512 KiB shared L2 |
| Memory | 4 GiB DDR4 |

The values are constants at the top of the file, so you can change them.

**1. Build** static RVV 1.0 binaries (gem5 SE mode needs static binaries):

```
cd build
EXTRA_CXX_FLAGS=-static ../scripts/launch_compile_rvv_gcc_bananapi.sh <g++> <install_dir> <repo_dir>
```

**2. Run** from the `RISCV-bench` folder:

```
scripts/run/launch_run_gem5.sh <install_dir>/auto-vec src <results_dir> <path_to_gem5.opt> <size>
```

Each benchmark runs once, because gem5 is deterministic. The results are in `<results_dir>/<benchmark>/`: the program output in `<benchmark>.log` and the gem5 statistics in `stats.txt`.

## Parse and plot

| Script | Input | Output |
|---|---|---|
| `parse/parse_log.py` | results folder | CSV of app times |
| `parse/parse_tsvc.py` | TSVC results | CSV of loop times |
| `plot/bench_plot.py` | CSV | `real_bench.pdf` |
| `plot/multicore.py` | CSV | `riscv_multicore.pdf` |
| `plot/tsvc_plot.py` | CSV | TSVC plot |
| `plot/benchmark_speedup_script.py` | results folder | speedup plot |
| `plot/tsvc_analysis_script.py` | see note | TSVC speedups |

`tsvc_analysis_script.py` has no arguments: set `base_path` at the top of the file to your results folder.

## Other parts

RVV intrinsics are not part of the CMake build. Compile a file directly:

```
riscv64-unknown-linux-gnu-g++ -O3 -march=rv64gcv1p0 intrinsics-rvv/frac_lmul.cpp -o frac_lmul
```

TSVC can also be built alone with the Makefiles in `src/TSVC` (see `src/TSVC/README.md`).

## Notes

- The LLVM scripts (`rvv1_llvm.sh`, `launch_compile_llvm16.sh`) use the toolchain path `/software-local/riscv-gcc-13/`. Change it to your own path.
- The build scripts clean `<repo_dir>/build/` between versions.

## Citation

L. Carpentieri, M. Vazir Panah, B. Cosenza. *A Performance Analysis of Autovectorization on RVV RISC-V Boards.* IEEE PDP 2025. https://ieeexplore.ieee.org/document/10974828
