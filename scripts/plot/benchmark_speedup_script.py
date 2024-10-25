
import os
import re
import csv
import matplotlib.pyplot as plt
from statistics import mean
import numpy as np
import seaborn as sns
import pandas as pd
import sys

def parse_filename(filename):
    split_filename = filename.split("_")
    run_number = split_filename[-1].replace(".log", "").replace("run", "")
    return run_number

def parse_file(filepath):
    with open(filepath, 'r') as file:
        content = file.read()
        match = re.search(r'ref_time \[µ\]: ([\deE\+\-\.]+)', content)
        if match:
            return float(match.group(1)) / 1000  
    return None

def process_files(directory):
    benchmarks = {}
    for compiler_dir in os.listdir(directory):
        compiler_path = os.path.join(directory, compiler_dir)
        if not os.path.isdir(compiler_path):
            continue
        for version_dir in os.listdir(compiler_path):
            if version_dir == "tsvc-old":
                continue
            version_path = os.path.join(compiler_path, version_dir)
            if not os.path.isdir(version_path):
                continue
            for bench_dir in os.listdir(version_path):
                bench_path = os.path.join(version_path, bench_dir)
                if not os.path.isdir(bench_path):
                    continue
                for filename in os.listdir(bench_path):
                    if filename.endswith('.log'):
                        filepath = os.path.join(bench_path, filename)
                        bench_name = bench_dir
                        run_time = parse_file(filepath)
                        if "nw" in bench_name:
                            bench_name = "needleman-wun"
                        version = "auto-vec" if version_dir == "auto-vec" else "no-auto-vec"
                        if run_time is not None:
                            key = (compiler_dir, bench_name, version)
                            if key not in benchmarks:
                                benchmarks[key] = []
                            benchmarks[key].append(run_time)
    return benchmarks

def compute_statistics(benchmarks):
    results = []
    speedups = []
    for (compiler, bench_name, version), times in benchmarks.items():
        mean_time = mean(times)
        results.append([compiler, bench_name, version, mean_time])
    for (compiler, bench_name, _), _ in benchmarks.items():
        no_auto_vec_key = (compiler, bench_name, "no-auto-vec")
        auto_vec_key = (compiler, bench_name, "auto-vec")
        if no_auto_vec_key in benchmarks and auto_vec_key in benchmarks:
            no_auto_vec_time = mean(benchmarks[no_auto_vec_key])
            auto_vec_time = mean(benchmarks[auto_vec_key])
            if auto_vec_time > 0:
                speedup = no_auto_vec_time / auto_vec_time
                speedups.append([compiler, bench_name, speedup])
    return results, speedups

def write_speedup_to_csv(speedups, output_file):
    with open(output_file, 'w', newline='') as csvfile:
        csvwriter = csv.writer(csvfile)
        csvwriter.writerow(['compiler', 'application', 'speed-up'])
        csvwriter.writerows(speedups)

def plot_speedups_custom_style(speedups, output_plot):
    # Convert to DataFrame for easy handling
    df_speedup = pd.DataFrame(speedups, columns=['Compiler', 'Category', 'Speed-up'])

    # Remove duplicates by taking the mean if necessary
    df_speedup = df_speedup.groupby(['Category', 'Compiler'], as_index=False).mean()

    # Pivot for plotting
    category_plot = df_speedup.pivot(index='Category', columns='Compiler', values='Speed-up')

    # Set the style to whitegrid
    sns.set(style="whitegrid")

    # Create the bar plot with custom colors
    category_plot.plot(kind='bar', figsize=(12, 6), 
                       color=['#1f77b4', '#ff7f0e', '#2ca02c', '#d62728', '#9467bd'], width=0.5)

    # Set plot title and labels
    plt.title(' Speed-up of real applications for each Compiler', fontsize=14)
    plt.ylabel('Speed-up', fontsize=12)
    plt.xlabel('')

    # Rotate x-ticks and adjust their alignment
    plt.xticks(rotation=45, ha="right", fontsize=10)

    # Set y-axis limit
    plt.ylim(0, 4)

    # Customize legend
    plt.legend(title='Compiler', loc='upper center', bbox_to_anchor=(0.5, -0.3), fancybox=True, shadow=True, ncol=5)

    # Adjust layout to make room for legend
    plt.tight_layout()

    # Save the plot as a PDF file
    plt.savefig('output_plot.pdf')

    # Show the plot
    plt.show()

def main(input_dir, output_csv, output_plot):
    # Process benchmark data
    benchmarks = process_files(input_dir)
    
    # Compute statistics and speedups
    _, speedups = compute_statistics(benchmarks)
    
    # Save speedups to CSV
    write_speedup_to_csv(speedups, output_csv)
    
    # Plot speedups with custom style
    plot_speedups_custom_style(speedups, output_plot)

if __name__ == "__main__":
    if len(sys.argv) != 4:
        print("Usage: python benchmark_speedup_script.py <input_dir> <output_csv_file> <output_plot_file>")
        sys.exit(1)
    
    input_dir = sys.argv[1]
    output_csv = sys.argv[2]
    output_plot = sys.argv[3]
    
    main(input_dir, output_csv, output_plot)
