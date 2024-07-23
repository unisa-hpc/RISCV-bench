import os
import re
import csv
import sys
from statistics import mean, median

def parse_filename(filename):
    """Parse the filename to extract run number."""
    split_filename=filename.split("_")
    len_split=len(split_filename)
    run_number=split_filename[len_split-1].replace(".log","").replace("run", "") 
    return run_number

def parse_file(filepath):
    """Parse the file to extract the run time."""
    with open(filepath, 'r') as file:
        content = file.read()
        match = re.search(r'ref_time \[µ\]: ([\deE\+\-\.]+)', content)
        if match:
            return float(match.group(1))/1000 
    return None

def extract_version(version_name):
    """Extract the version from the benchmark name."""
    if 'multi-thread' in version_name:
        return 'OpenMP'
    elif 'single-thread' in version_name:
        return 'single-thread'
    elif 'sycl' in version_name:
        return 'SYCL-OpenMP'
    elif 'auto-vec' in version_name:
        return 'auto-vec'
    elif 'openmp-simd' in version_name:
        return 'omp-simd'
    else:
        return 'Unknown'

def process_files(directory):
    """Process all files in the directory and return a dictionary with benchmark statistics."""
    benchmarks = {}
    
    for version_dir in os.listdir(directory):
        for bench_dir in os.listdir(f'{directory}/{version_dir}/'):
            for filename in os.listdir(f'{directory}/{version_dir}/{bench_dir}'):
                if "tsvc" in filename:
                    continue
                if filename.endswith('.log'):  # Assuming files have a .log extension
                    filepath = os.path.join(f'{directory}/{version_dir}/{bench_dir}', filename)
                    bench_name = bench_dir
                    run_number = parse_filename(filename)
                    # print(f'{bench_name}, {run_number}, {version_dir}')
                    if bench_name:
                        if "nw" in bench_name:
                            bench_name = "needleman-wun"
                        version = extract_version(version_dir)
                        run_time = parse_file(filepath)
                        if run_time is not None:
                            key = (bench_name, version)
                            if key not in benchmarks:
                                benchmarks[key] = []
                            benchmarks[key].append(run_time)
                        else:
                            print(bench_name)

    return benchmarks

def compute_statistics(benchmarks):
    """Compute mean and median times for each benchmark version."""
    stats = []
    for (bench_name, version), times in benchmarks.items():
        mean_time = mean(times)
        median_time = median(times)
        stats.append([bench_name, version, mean_time, median_time])
    return stats

def write_to_csv(stats, output_file):
    """Write the statistics to a CSV file."""
    with open(output_file, 'w', newline='') as csvfile:
        csvwriter = csv.writer(csvfile)
        csvwriter.writerow(['bench-name', 'version', 'mean-time', 'median-time'])
        csvwriter.writerows(stats)

def main(directory, output_file):
    benchmarks = process_files(directory)
    print(benchmarks)
    stats = compute_statistics(benchmarks)
    write_to_csv(stats, output_file)

if __name__ == '__main__':
    if(len(sys.argv) != 3):
        print("Usage: <input_dir> <output_dir>")
        exit()
    input_dir = sys.argv[1]  # Replace with your directory path
    output_dir = sys.argv[2]
    output_csv = f'{output_dir}/benchmark_results.csv'
    main(input_dir, output_csv)
