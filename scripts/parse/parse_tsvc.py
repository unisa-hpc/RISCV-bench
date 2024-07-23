import os
import pandas as pd
import sys

if(len(sys.argv) != 3):
    print("Usage: <path_to_tsvc_results> <output_dir>")
    exit()
# Define the directory containing the files
directory = sys.argv[1]
output_file = sys.argv[2]

# Initialize a dictionary to store data from all files
data_dict = {}

# Function to process each file and update the data dictionary
def process_file(filepath):
    df = pd.read_csv(filepath)
    for _, row in df.iterrows():
        loop = row['Loop'].strip()
        time = pd.to_numeric(row['Time(sec)'], errors='coerce')
        if loop not in data_dict:
            data_dict[loop] = []
        data_dict[loop].append(time)

results = []
# The directory folder contains a folder for each version (openmp, no_vect, auto_vect)
for version_dir in os.listdir(directory):
    data_dict = {}
    for bench in os.listdir(f'{directory}/{version_dir}'):
        if "tsvc" in bench:
            for filename in os.listdir(f'{directory}/{version_dir}/{bench}'):
                filepath = os.path.join(f'{directory}/{version_dir}/{bench}', filename)            
                if filename.endswith('.log'):
                    process_file(filepath)

    # Calculate mean and median for each loop
    for loop, values in data_dict.items():
        mean_val = pd.Series(values).mean()
        median_val = pd.Series(values).median()
        stddev_val = pd.Series(values).std()
        
        results.append([loop, version_dir, mean_val, median_val, stddev_val])

# Create a DataFrame and write to CSV
df = pd.DataFrame(results, columns=['bench-name', 'version', 'mean-time', 'median-time', 'stddev-time'])
df.to_csv(output_file, index=False)

print(f'Results have been written to {output_file}')