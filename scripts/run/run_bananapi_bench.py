import sys
import os 
import subprocess

# Check for correct number of arguments
if len(sys.argv) != 6:
    print("Usage: <path_to_exe_folder> <path_to_src_folder> <output_file_folder> <size_of_bench> <num_runs>")
    exit()

exe_folder = sys.argv[1]
src_folder = sys.argv[2]
out_folder = sys.argv[3]
size_benchmarks = sys.argv[4].lower()
num_runs = int(sys.argv[5])

# Define the size mappings
size_benchmarks_mapping = {
    't': 'Tiny',
    's': 'Small',
    'm': 'Medium',
    'l': 'Large'
}

# Check if the benchmark size is valid
if size_benchmarks not in size_benchmarks_mapping:
    print("Invalid size of benchmarks. Choose from tiny=t, small=s, medium=m, large=l")
    exit()

size_name = size_benchmarks_mapping[size_benchmarks]

# Define benchmarks for different sizes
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
        "nw": "2048 10 1"
    }
}[size_benchmarks]

# Iterate over each subfolder in the output directory
for subfolder in os.listdir(out_folder):
    subfolder_path = os.path.join(out_folder, subfolder)
    
    # Skip if it is not a directory
    if not os.path.isdir(subfolder_path):
        continue
    
    # Iterate over executables in each subfolder
    for file in os.listdir(os.path.join(exe_folder, subfolder)):
        file_path = os.path.join(exe_folder, subfolder, file)
        benchmark_name = os.path.basename(file)

        # Skip benchmarks not in the list
        if benchmark_name not in benchmarks:
            print(f"Skipping {benchmark_name} as it is not in the benchmarks list.")
            continue

        print(f'********** Executing benchmark {benchmark_name} in {subfolder} with {size_name} size **********\n')

        for run in range(num_runs):
            log_file = os.path.join(subfolder_path, f'{benchmark_name}_run{run}.log')
            os.makedirs(os.path.dirname(log_file), exist_ok=True)

            # Prepare command to execute
            exe_args = benchmarks[benchmark_name].split()
            command = [file_path] + exe_args

            print(f"Running command: {' '.join(command)}")

            with open(log_file, 'a+') as log:
                try:
                    result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, check=True)
                    print(f"Finished benchmark {benchmark_name}, run {run}")
                except subprocess.CalledProcessError as e:
                    print(f"Error running benchmark {benchmark_name}, run {run}: {e}")
                    print(f"Check log file: {log_file}")
                    result = e

            if result.returncode != 0:
                print(f"Command failed with return code {result.returncode}")
            else:
                print(f"Command completed successfully with return code {result.returncode}")
