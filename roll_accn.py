import numpy as np
import matplotlib.pyplot as plt

def ang_from_acc(acc):
    roll=np.arctan2(acc[:,2],acc[:,0])
    pitch=np.arctan2(-acc[:,1],np.sqrt(acc[:,2]**2+acc[:,0]**2))
    return roll,pitch

path="readings-vertical-d2.txt"
readings = np.loadtxt(path, delimiter=",", skiprows=1)
readings[:,0] /= 1000
readings[:,1:4] /= 16384
readings[:,4:7] /= 131
readings[:,7] = (readings[:,7] / 340) + 36.53

detail = ["time","Acc X", "Acc Y", "Acc Z", "Gyro X", "Gyro Y", "Gyro Z","Temp"]
unit = ["s", "g", "g", "g", "deg/s", "deg/s", "deg/s", "°C"]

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
print("Acc Scale:", acc_scale)


roll=np.rad2deg(ang_from_acc(correction_acc)[0])
pitch=np.rad2deg(ang_from_acc(correction_acc)[1])


plt.plot(readings[:,0],roll,label="Roll")
plt.plot(readings[:,0],pitch,label="Pitch")

stats=[]
stats.append([np.mean(roll),np.std(roll)])
stats.append([np.mean(pitch),np.std(pitch)])
print(stats)

plt.show()