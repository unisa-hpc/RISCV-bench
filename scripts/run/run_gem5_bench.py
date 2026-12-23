# Run the benchmarks in gem5 (SE mode) with the BPI-F3 configuration.
# gem5 is deterministic, so each benchmark runs once.
import os
import subprocess
import sys

if len(sys.argv) != 7:
    print("Usage: <path_to_exe_folder> <path_to_src_folder> <output_folder> <path_to_gem5.opt> <path_to_gem5_config> <size: t|s|m|l>")
    sys.exit(1)

exe_folder, src_folder, out_folder, gem5_exe, gem5_config, size = sys.argv[1:7]
size = size.lower()

# Same inputs as scripts/run/run_bananapi_bench.py
benchmarks = {
    't': {
        "axpy": "256",
        "blackscholes": f'1 {src_folder}/blackscholes/input/in_512.input prices.txt',
        "jacobi-2d": "256 1 output.txt",
        "pathfinder": "32 32 output.txt",
        "particlefilter": "-x 128 -y 128 -z 2 -np 256",
        "streamcluster": "3 10 128 128 128 10 none output.txt 1",
        "tsvc-old": "",
        "nw": "1024 1 1"
    },
    's': {
        "axpy": "512",
        "blackscholes": f'1 {src_folder}/blackscholes/input/in_4K.input prices.txt',
        "jacobi-2d": "128 10 output.txt",
        "pathfinder": "1024 128 output.txt",
        "particlefilter": "-x 128 -y 128 -z 8 -np 1024",
        "streamcluster": "10 20 128 4096 4096 1000 none output.txt 1",
        "tsvc-old": "",
        "nw": "1024 1 1"
    },
    'm': {
        "axpy": "1024",
        "blackscholes": f'1 {src_folder}/blackscholes/input/in_16K.input prices.txt',
        "jacobi-2d": "256 100 output.txt",
        "pathfinder": "2048 256 output.txt",
        "particlefilter": "-x 128 -y 128 -z 16 -np 4096",
        "streamcluster": "10 20 128 8192 8192 1000 none output.txt 1",
        "tsvc-old": "",
        "nw": "2048 10 1"
    },
    'l': {
        "axpy": "2048",
        "blackscholes": f'1 {src_folder}/blackscholes/input/in_64K.input prices.txt',
        "jacobi-2d": "256 2000 output.txt",
        "pathfinder": "2048 1024 output.txt",
        "particlefilter": "-x 128 -y 128 -z 24 -np 8192",
        "streamcluster": "10 20 128 8192 8192 1000 none output.txt 1",
        "tsvc-old": "",
        "nw": "10240 10 1"
    }
}
if size not in benchmarks:
    print("Invalid size. Choose t (tiny), s (small), m (medium) or l (large)")
    sys.exit(1)

for name in sorted(os.listdir(exe_folder)):
    if name not in benchmarks[size]:
        print(f"Skipping {name}: not in the benchmark list")
        continue

    # gem5 writes stats.txt and config.ini here, one folder per benchmark
    bench_out = os.path.join(out_folder, name)
    os.makedirs(bench_out, exist_ok=True)
    command = [gem5_exe, "-d", bench_out, gem5_config,
               os.path.join(exe_folder, name)] + benchmarks[size][name].split()
    print("Running:", " ".join(command))

    with open(os.path.join(bench_out, f"{name}.log"), "w") as log:
        result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT)
    status = "done" if result.returncode == 0 else f"FAILED (code {result.returncode})"
    print(f"{name}: {status}, see {bench_out}")
