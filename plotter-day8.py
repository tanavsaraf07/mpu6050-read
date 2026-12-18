import numpy as np
import matplotlib.pyplot as plt

data = np.genfromtxt("gaps.csv", delimiter=",", skip_header=1)
gaps = data[1:, 1]

# TODO 1: decide whether to drop the first gap (index 0). Put your choice in a comment.
# I will drop the first gap (index 0) as it might be an outlier or a measurement error.
# TODO 2: print these:
#   count, mean, std, min, max, median
#   1st / 99th percentile        (hint: np.percentile)
#   rate in Hz                   (hint: 1e6 / mean gap)
#   how many gaps are >1% off 10000
print("Count:", len(gaps))
print("Mean:", np.mean(gaps))
print("Std:", np.std(gaps))
print("Min:", np.min(gaps))
print("Max:", np.max(gaps))
print("Median:", np.median(gaps))
print("1st Percentile:", np.percentile(gaps, 1))
print("99th Percentile:", np.percentile(gaps, 99))
print("Rate in Hz:", 1e6 / np.mean(gaps))
print("Gaps >1% off 10000:", np.sum(np.abs(gaps - 10000) > 100))

# TODO 3: plot A: gap vs sample index
#   plt.plot(...), label both axes (units!), zoom y to about 9900..10150
#   plt.savefig("gap_vs_index.png")
plt.plot(gaps)
plt.xlabel("Sample Index")
plt.ylabel("Gap (microseconds)")
plt.ylim(9900, 10150)
plt.savefig("gap_vs_index.png")
plt.show()
# TODO 4: plot B: histogram of gaps
#   plt.hist(gaps, bins=...), zoom the range to about 9900..10150
#   plt.savefig("gap_hist.png")

plt.hist(gaps, bins=50)
plt.xlabel("Gap (microseconds)")
plt.ylabel("Frequency")
plt.xlim(9900, 10150)
plt.savefig("gap_hist.png")

plt.show()