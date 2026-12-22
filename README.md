# RISCV-bench

Benchmarks to measure compiler autovectorization on RISC-V boards with the
vector extension (RVV 0.7 and RVV 1.0).

| Folder | Content |
|---|---|
| `src/TSVC` | TSVC-2, a loop suite for vectorizing compilers |
| `src/` | Applications: axpy, blackscholes, jacobi-2d, particlefilter, pathfinder, streamcluster, Needleman-Wunsch (`nw`) |
| `intrinsics-rvv` | Small kernels written with RVV intrinsics (with and without fractional LMUL) |
| `scripts` | Build, run, parse and plot scripts |

Each benchmark is built in three versions:

- `single-thread`: no vectorization (baseline)
- `auto-vec`: the compiler vectorizes the loops
- `openmp-simd`: loops marked with `#pragma omp simd`

## Boards

| Board | CPU | Cores | ISA | Vector width | Memory |
|---|---|---|---|---|---|
| Banana Pi BPI-F3 | SpacemiT K1 (X60) | 8, 64-bit | RV64GCVB, RVV 1.0 | 256 bits | 4 GB LPDDR4 |
| Allwinner D1 (Nezha) | XuanTie C906, 1.0 GHz | 1, 64-bit | RV64GCV, RVV 0.7 | 128 bits | 1 GB DDR3 |

## Requirements

- CMake 3.5+
- A RISC-V C++ compiler: GCC or LLVM 16+
- Python 3 with `pandas numpy scipy matplotlib seaborn`

## Quick start

Example with GCC on the Banana Pi BPI-F3 (RVV 1.0).

**1. Build** (on your PC, from the `build` folder):

```
git clone --recursive https://github.com/unisa-hpc/RISCV-bench.git
cd RISCV-bench && mkdir build && cd build
../scripts/launch_compile_rvv_gcc_bananapi.sh <path_to_g++> <install_dir> <path_to_RISCV-bench>
```

This builds all versions into `<install_dir>/single-thread`,
`<install_dir>/auto-vec`, `<install_dir>/openmp-simd` and `<install_dir>/openMP`.

**2. Copy to the board:**

```
scripts/send_exe.sh <board_ip> <install_dir> <user> <folder_on_board>
```

**3. Run** (on the board, from the `RISCV-bench` folder). Size is `t`, `s`, `m` or `l`:

```
scripts/run/launch_run_bananapi.sh <install_dir>/auto-vec src <results_dir> <size> <num_runs>
```

**4. Collect the results:**

```
python3 scripts/parse/parse_log.py <results_dir> <output_dir>
```

This writes `<output_dir>/benchmark_results.csv`.

## Build scripts

Run them from the `build` folder. Run any script without arguments to see its usage.

| Compiler | Target | Script |
|---|---|---|
| GCC | RVV 1.0 (Banana Pi BPI-F3) | `launch_compile_rvv_gcc_bananapi.sh <g++> <install_dir> <repo_dir>` |
| GCC | RVV 0.7 (Allwinner D1) | `launch_compile_rvv_gcc.sh <g++> <install_dir> <repo_dir>` |
| LLVM 16+ | RVV 1.0 | `launch_compile_llvm16.sh <clang++> <install_dir> <repo_dir>` |
| EPI LLVM | RVV 0.7 or 1.0 | `launch_compile_llvm_epi.sh <0.7\|1.0> <clang++> <install_dir> <repo_dir>` |
| AdaptiveCpp | SYCL | `build_acpp.sh <0\|1> <acpp> <install_dir>`, then `make install -j` |

To build only one version, use the matching single script (`rvv_gcc_bananapi.sh`,
`rvv_gcc.sh`, `rvv1_llvm.sh`, `llvm_epi.sh`) and then `make install -j`.
The GCC scripts take `<autovec 0|1> <omp_simd 0|1> <omp_parallel 0|1> <g++> <install_dir>`:

```
../scripts/rvv_gcc_bananapi.sh 1 0 0 <g++> <install_dir>/auto-vec
make install -j
```

## Run scripts

Run them on the board, from the `RISCV-bench` folder.

| Board | Script |
|---|---|
| Banana Pi BPI-F3 (RVV 1.0) | `scripts/run/launch_run_bananapi.sh <exe_dir> src <results_dir> <t\|s\|m\|l> <num_runs>` |
| Allwinner D1 (RVV 0.7) | `scripts/run/launch_run_riscv.sh <exe_dir> src <results_dir> <num_runs>` (medium size) |

`<exe_dir>` is one version folder, for example `<install_dir>/auto-vec`.
Logs are saved as `<results_dir>/<benchmark>/<benchmark>_run<N>.log`.
The input arguments of each size are in `scripts/run/run_bananapi_bench.py`.

## Parse and plot

| Script | Input | Output |
|---|---|---|
| `parse/parse_log.py` | results folder | CSV of the application times |
| `parse/parse_tsvc.py` | TSVC results folder | CSV of the time of each loop |
| `plot/bench_plot.py` | CSV | `real_bench.pdf` |
| `plot/multicore.py` | CSV | `riscv_multicore.pdf` |
| `plot/tsvc_plot.py` | CSV | TSVC plot |
| `plot/benchmark_speedup_script.py` | results folder | speedup CSV and plot |
| `plot/tsvc_analysis_script.py` | `base_path` set in the file | TSVC speedups and geometric means per compiler |

## Other parts

- **RVV intrinsics**: not part of the CMake build. Compile one file directly, for example
  `riscv64-unknown-linux-gnu-g++ -O3 -march=rv64gcv1p0 intrinsics-rvv/frac_lmul.cpp -o frac_lmul`
- **TSVC alone**: use the Makefiles in `src/TSVC` (see `src/TSVC/README.md`).

## Notes

- The LLVM scripts (`rvv1_llvm.sh`, `launch_compile_llvm16.sh`) use the toolchain
  path `/software-local/riscv-gcc-13/`. Change it to your own path.
- `<repo_dir>` is the path of `RISCV-bench`. The build scripts clean
  `<repo_dir>/build/` between versions.

## Citation

L. Carpentieri, M. Vazir Panah, B. Cosenza.
*A Performance Analysis of Autovectorization on RVV RISC-V Boards.*
IEEE PDP 2025. https://ieeexplore.ieee.org/document/10974828
