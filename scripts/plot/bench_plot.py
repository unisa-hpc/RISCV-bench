import pandas as pd
import matplotlib.pyplot as plt
import sys
import seaborn as sns

sns.set_theme()
if len(sys.argv)!=2:
    print("Usage <path_to_csv_file>")
    exit()

csv_path=sys.argv[1]
df = pd.read_csv(csv_path)

# # seconds to millisecons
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
#remove the single thread version since we use it as baseline for the speedup
df = df[df['version'] != 'single-thread']

# Pivot the dataframe to make it suitable for plotting
pivot_df = df.pivot(index='bench-name', columns='version', values='speedup')

# Plotting
pivot_df.plot(kind='bar', figsize=(10, 6))
plt.xlabel('Benchmarks')
plt.ylabel('Speedup')
plt.legend()
plt.xticks(rotation=45)
plt.tight_layout()
plt.savefig("real_bench.pdf")