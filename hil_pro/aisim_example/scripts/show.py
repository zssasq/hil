import numpy as np
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d import Axes3D
import pandas as pd

# ===========================
# 读取 CSV 文件
# ===========================
df = pd.read_csv("acceleration_table.csv")

# 速度和扭矩
speeds = df['Speed(m/s)'].values          # m/s
torques = df.columns[1:].astype(float)    # N·m

# 构建加速度矩阵
acc_matrix = df.iloc[:, 1:].values        # shape: (speed_points, torque_points)

# ===========================
# 绘制 3D 曲面
# ===========================
S, T = np.meshgrid(speeds*3.6, torques)  # km/h, N·m
fig = plt.figure(figsize=(10,7))
ax = fig.add_subplot(111, projection='3d')
surf = ax.plot_surface(S, T, acc_matrix.T, cmap='viridis')

ax.set_xlabel("Vehicle Speed [km/h]")
ax.set_ylabel("Motor Torque [N·m]")
ax.set_zlabel("Acceleration [m/s²]")
ax.set_title("Tesla Model 3 Longitudinal Acceleration (from CSV)")
fig.colorbar(surf, shrink=0.5, aspect=5)
plt.show()
