import matplotlib.pyplot as plt
import numpy as np
import pandas as pd 

path = r"C:\Users\Tanav\Downloads\Robo_self\NOV to y27\mpu6050-readings\readings-vertical-d2.txt"

readings = np.loadtxt(path, delimiter=",", skiprows=1)
readings[:,0] /= 1000
readings[:,1:4] /= 16384
readings[:,4:7] /= 131
readings[:,7] = (readings[:,7] / 340) + 36.53

detail = ["time","Acc X", "Acc Y", "Acc Z", "Gyro X", "Gyro Y", "Gyro Z","Temp"]
unit = ["s", "g", "g", "g", "deg/s", "deg/s", "deg/s", "°C"]

summary_data = []
for i in range(1,readings.shape[1]):
    plt.subplot(5, 3, i)
    plt.grid()
    plt.tight_layout(pad=.2, w_pad=.3, h_pad=1)
    plt.plot(readings[:, 0], readings[:, i], label=detail[i])
    plt.xlabel("Time (s)")
    plt.ylabel(unit[i])
    
    
    # 2. Append a dictionary for each sensor metric
    summary_data.append({
        "Metric": detail[i],
        "Mean": np.mean(readings[:, i]),
        "Std Dev": np.std(readings[:, i])
    })

    plt.axhline(y=np.mean(readings[:, i]), color='r', linestyle='--', label='Mean')
    plt.axhline(y=np.mean(readings[:, i]) + np.std(readings[:, i]), color='black', linestyle='--')
    plt.axhline(y=np.mean(readings[:, i]) - np.std(readings[:, i]), color='black', linestyle='--')
    plt.legend()

end_table = pd.DataFrame(summary_data).set_index("Metric")

axes=["x","y","z"]
acc_bias=[]
acc_scale=[]
for i in axes:
    path2_p= f"{i}_p_vert.txt"
    path2_n= f"{i}_n_vert.txt"
    val_p=np.mean(np.loadtxt(path2_p, delimiter=",", skiprows=1)[:,axes.index(i)+1],axis=0)
    val_n=np.mean(np.loadtxt(path2_n, delimiter=",", skiprows=1)[:,axes.index(i)+1],axis=0)
    raw_bias=(val_p+val_n)/2
    acc_bias.append(raw_bias/16384)
    acc_scale.append((val_p-val_n)/(2*16384))


correction_acc = (readings[:, 1:4] - acc_bias) / acc_scale
print("Acc Bias (g):", acc_bias)

gyro_bias = np.mean(readings[:, 4:7], axis=0)
correction_gyro = readings[:, 4:7] - gyro_bias
print("Gyro Bias (deg/s):", gyro_bias)

for i in range(3):
    plt.subplot(5, 3, i + 11)
    plt.plot(readings[:, 0], correction_acc[:, i], label=detail[i + 1])
    plt.title("Acc Bias Corrected")
    plt.xlabel("Time (s)")
    plt.ylabel(unit[i + 1])
    plt.grid()
for i in range(3):
    plt.subplot(5, 3, i + 8)
    plt.plot(readings[:, 0], correction_gyro[:, i], label=detail[i + 4])
    plt.title("Gyro Bias Corrected")
    plt.xlabel("Time (s)")
    plt.ylabel(unit[i + 4])
    plt.grid()
print(end_table)
plt.show()


