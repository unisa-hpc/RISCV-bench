
import pandas as pd
import numpy as np
import glob
from scipy.stats import gmean
import matplotlib.pyplot as plt
import seaborn as sns

# Set the theme using seaborn
sns.set_theme()

# Define the base path for the data
base_path = '/home/mohammad/Downloads/results-bananapi/TSVC-5runs'

# Define the compilers
compilers = ['gcc-13', 'gcc-14', 'llvm-16', 'llvm-19', 'llvm-epi']

# Define the flags (auto-vectorization and no auto-vectorization)
flags = ['auto-vec', 'no-auto-vec']

# Function to extract data from log files
def extract_loop_data(log_file):
    data = pd.read_csv(log_file, skipinitialspace=True)
    return data[['Loop', 'Time(sec)']]

# Step 1: Process data for median, mean, and standard deviation
results = []
for compiler in compilers:
    for flag in flags:
        log_dir = f"{base_path}/{compiler}/{flag}"
        log_files = glob.glob(f"{log_dir}/*.log")
        
        loop_times = {}
        for log_file in log_files:
            log_data = extract_loop_data(log_file)
            for _, row in log_data.iterrows():
                loop_name = row['Loop'].strip()
                loop_time = row['Time(sec)']
                if loop_name not in loop_times:
                    loop_times[loop_name] = []
                loop_times[loop_name].append(loop_time)
        
        for loop_name, times in loop_times.items():
            median_time = np.median(times)
            mean_time = np.mean(times)
            std_time = np.std(times)
            results.append([compiler, loop_name, flag, median_time, mean_time, std_time])

df_results = pd.DataFrame(results, columns=['Compiler', 'Loop', 'Flag', 'Median Time', 'Mean Time', 'Standard Deviation'])
df_results.to_csv('loop_timing_statistics.csv', index=False)

# Step 2: Calculate speed-up
speedup_results = []
df_pivot = df_results.pivot_table(index=['Compiler', 'Loop'], columns='Flag', values='Mean Time').reset_index()

for _, row in df_pivot.iterrows():
    compiler = row['Compiler']
    loop = row['Loop']
    no_auto_vec_time = row.get('no-auto-vec', np.nan)
    auto_vec_time = row.get('auto-vec', np.nan)
    
    if pd.notnull(no_auto_vec_time) and pd.notnull(auto_vec_time) and auto_vec_time != 0:
        speedup = no_auto_vec_time / auto_vec_time
    else:
        speedup = np.nan
    
    speedup_results.append([compiler, loop, speedup])

df_speedup = pd.DataFrame(speedup_results, columns=['Compiler', 'Loop', 'Speed-up'])
df_speedup.to_csv('speedup_results.csv', index=False)

# Step 3: Categorize speed-up data and calculate geometric means
loop_categories = {
    'Global Data Flow': ['s131', 's132', 's141', 's151', 's152', 's431', 's451', 's452', 's471', 's4121'],
    'Control Loops': ['va', 'vag', 'vas', 'vif', 'vpv', 'vtv', 'vpvtv', 'vpvts', 'vpvpv', 'vtvtv', 'vsumr', 'vdotr', 'vbor'],
    'Node Splitting': ['s241', 's242', 's243', 's244', 's1244', 's2244'],
    'Crossing Thresholds': ['s281', 's1281', 's291', 's292', 's293', 's2101', 's2102', 's2111'],
    'Searching': ['s331', 's332'],
    'Linear Dependence': ['s000', 's111', 's1111', 's112', 's1112', 's113', 's1113', 's114', 's115', 's1115', 's116', 's118', 's119', 's1119'],
    'Indirect Addressing': ['s491', 's4112', 's4113', 's4114', 's4115', 's4116', 's4117'],
    'Recurrences': ['s321', 's322', 's323'],
    'Equivalencing': ['s421', 's1421', 's422', 's423', 's424'],
    'Induction Variable': ['s121', 's122', 's123', 's124', 's125', 's126', 's127', 's128', 's453'],
    'Symbolics': ['s171', 's172', 's173', 's174', 's175', 's176'],
    'Packing': ['s341', 's342', 's343'],
    'Reductions': ['s311', 's31111', 's312', 's313', 's314', 's315', 's316', 's317', 's318', 's319', 's3110', 's13110', 's3111', 's3112', 's3113'],
    'Expansion': ['s251', 's1251', 's2251', 's3251', 's252', 's253', 's254', 's255', 's256', 's257', 's258', 's261'],
    'Loop Restructuring': ['s221', 's1221', 's222', 's231', 's232', 's1232', 's233', 's2233', 's235'],
    'Control Flow': ['s161', 's1161', 's162', 's271', 's272', 's273', 's274', 's275', 's2275', 's276', 's277', 's278', 's279', 's1279', 's2710', 's2711', 's2712', 's441', 's442', 's443', 's481', 's482'],
    'Loop Rerolling': ['s351', 's1351', 's352', 's353'],
    'Statement Reordering': ['s211', 's212', 's1213']
}

categorized_data = []
for compiler in compilers:
    for category, loops in loop_categories.items():
        category_speeds = df_speedup[(df_speedup['Compiler'] == compiler) & (df_speedup['Loop'].isin(loops))]['Speed-up'].dropna()
        if len(category_speeds) > 0:
            geo_mean = gmean(category_speeds)
        else:
            geo_mean = np.nan
        for loop in loops:
            speed = df_speedup[(df_speedup['Compiler'] == compiler) & (df_speedup['Loop'] == loop)]['Speed-up'].values
            if len(speed) > 0:
                categorized_data.append([compiler, category, loop, speed[0]])
        
        categorized_data.append([compiler, category, 'Geometric Mean', geo_mean])

df_categorized = pd.DataFrame(categorized_data, columns=['Compiler', 'Category', 'Loop', 'Speed-up'])
df_categorized.to_csv('categorized_speedup_data.csv', index=False)

# Step 4: Calculate overall geometric mean for each compiler
overall_geo_means = []
df_category_geo = df_categorized[df_categorized['Loop'] == 'Geometric Mean'].dropna()

for compiler in compilers:
    category_geomeans = df_category_geo[df_category_geo['Compiler'] == compiler]['Speed-up'].dropna()
    if len(category_geomeans) > 0:
        overall_geo_mean = gmean(category_geomeans)
    else:
        overall_geo_mean = np.nan
    overall_geo_means.append([compiler, overall_geo_mean])

df_overall_geo = pd.DataFrame(overall_geo_means, columns=['Compiler', 'Overall Geomean'])
df_overall_geo.to_csv('overall_geomean.csv', index=False)

# Step 5: Plot the results with improved colors
sns.set(style="whitegrid")

# Plot for geometric means of categories
category_plot = df_category_geo.pivot(index='Category', columns='Compiler', values='Speed-up')
# category_plot.plot(kind='bar', figsize=(12, 8), colormap='tab20')
category_plot.plot(kind='bar', figsize=(12, 8), color=['#1f77b4', '#ff7f0e', '#2ca02c', '#d62728', '#9467bd'])  
plt.title('Geometric Mean of Speed-up by Category and Compiler')
plt.ylabel('Geometric Mean of Speed-up')
plt.xlabel('Category')
plt.xticks(rotation=45, ha="right")
plt.tight_layout()
plt.savefig('geomean_by_category.png')
plt.show()

# Plot for overall geometric means
plt.figure(figsize=(6, 4))
# colors = sns.color_palette("coolwarm", len(compilers))
colors = ['#1f77b4', '#ff7f0e', '#2ca02c', '#d62728', '#9467bd']  
plt.bar(df_overall_geo['Compiler'], df_overall_geo['Overall Geomean'], color=colors, width=0.4)
plt.title('Overall Geometric Mean of Speed-up by Compiler')
plt.ylabel('Geometric Mean of Speed-up')
plt.xlabel('Compiler')
plt.tight_layout()
plt.savefig('overall_geomean.png')
plt.show()
