import pandas as pd
import matplotlib.pyplot as plt
import sys
import seaborn as sns

sns.set_theme()
if len(sys.argv) != 2:
    print("Usage: <path_to_csv_file>")
    exit()

csv_path = sys.argv[1]
df = pd.read_csv(csv_path)

# # seconds to milliseconds
# df['mean-time'] = df['mean-time']*1000

# Extract the median-time for each bench-name with version 'single-thread'
baseline_medians = df[df['version'] == 'single-thread'].set_index('bench-name')['median-time']

# Define a function to compute the speedup
def compute_speedup(row):
    baseline_median = baseline_medians.get(row['bench-name'], None)
    if baseline_median is not None:
        return baseline_median / row['median-time']
    else:
        return None

df['speedup'] = df.apply(compute_speedup, axis=1)
# Remove the single thread version since we use it as baseline for the speedup
df = df[df['version'] != 'single-thread']

# Pivot the dataframe to make it suitable for plotting
pivot_df = df.pivot(index='bench-name', columns='version', values='speedup')

# Split the pivot dataframe into two halves
midpoint = len(pivot_df) // 2
first_half = pivot_df.iloc[:midpoint]
second_half = pivot_df.iloc[midpoint:]

# Plotting
fig, axes = plt.subplots(nrows=2, ncols=1, figsize=(20, 5))

# Plot the first half
first_half.plot(kind='bar', ax=axes[0])
# Add the dashed red line for the baseline in the first half
axes[0].axhline(1, color='red', linestyle='--', label='no-vec')
axes[0].set_xlabel('')
axes[0].set_ylabel('Speedup')
axes[0].legend(loc='best')
axes[0].set_title('')
axes[0].tick_params(axis='x', rotation=45)
axes[0].set_xticklabels(first_half.index, rotation=45)

# Plot the second half
second_half.plot(kind='bar', ax=axes[1])
# Add the dashed red line for the baseline in the second half
axes[1].axhline(1, color='red', linestyle='--', label='no-vec')
axes[1].set_xlabel('Benchmarks')
axes[1].set_ylabel('Speedup')
axes[1].legend(loc='best')
axes[1].set_title('')
axes[1].tick_params(axis='x', rotation=45)
axes[1].set_xticklabels(second_half.index, rotation=45)

plt.tight_layout()
plt.savefig("riscv_multicore.pdf")
