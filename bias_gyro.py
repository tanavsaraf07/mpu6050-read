import numpy as np 
import matplotlib.pyplot as plt

f="static-d3.txt"
readings = np.loadtxt(f, delimiter=",", skiprows=1)[:,4:7]
bias = np.mean(readings,axis=0)
sd=np.std(readings,axis=0)
print("Gyro Bias (deg/s):", bias/131)
print("Gyro Standard Deviation (deg/s):", sd/131   )