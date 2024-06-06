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
df['mean-time'] = df['mean-time']/1000
# Pivot the dataframe to make it suitable for plotting
pivot_df = df.pivot(index='bench_name', columns='version', values='mean-time')

# Plotting
pivot_df.plot(kind='bar', figsize=(10, 6))
plt.xlabel('Benchmarks')
plt.ylabel('Mean Time [ms]')
plt.legend()
plt.xticks(rotation=45)
plt.tight_layout()
plt.savefig("riscv_multicore.pdf")
