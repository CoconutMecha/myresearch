
# -*- coding: utf-8 -*-
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d import Axes3D
import numpy as np

# -------------------------- 1. 初始化3D画布 --------------------------


fig = plt.figure(figsize=(10, 8), dpi=100)
ax = fig.add_subplot(111, projection='3d')

# 坐标轴范围，让所有元素居中显示
ax.set_xlim(-2, 2)
ax.set_ylim(-2, 2)
ax.set_zlim(-2, 2)

# 标注坐标轴
ax.set_xlabel('X 轴', fontsize=12, labelpad=10)
ax.set_ylabel('Y 轴', fontsize=12, labelpad=10)
ax.set_zlabel('Z 轴', fontsize=12, labelpad=10)
ax.tick_params(labelsize=10)  # 刻度字号

# -------------------------- 2. 核心参数（通用符号） --------------------------
h = 1.0  # 微小步长SDF_GRAD_STEP，示意图仅作展示，数值无意义
P = np.array([0, 0, 0])      # 目标点P(0,0,0)，梯度求解的核心点

# 6个轴向偏移点：x±h、y±h、z±h（仅单轴偏移，其余轴不变）
P_x_plus = P + np.array([h, 0, 0])   # P+h?
P_x_minus = P - np.array([h, 0, 0])  # P-h?
P_y_plus = P + np.array([0, h, 0])   # P+h?
P_y_minus = P - np.array([0, h, 0])  # P-h?
P_z_plus = P + np.array([0, 0, h])   # P+h_z
P_z_minus = P - np.array([0, 0, h])  # P-h_z

# 示例梯度向量（单位化，模拟代码里的unit_vector(grad)），方向可自行调整
grad = np.array([1, 1, 1])  # 梯度方向示例
grad_unit = grad / np.linalg.norm(grad)  # 单位化

# -------------------------- 3. 绘制核心元素 --------------------------
# ① 绘制目标点P：红色实心大圆点，最显眼
ax.scatter(P[0], P[1], P[2], c='red', s=200, marker='o', label='$P(0,0,0)$')
ax.text(P[0]+0.1, P[1]+0.1, P[2]+0.1, '$P$', fontsize=14, color='red', weight='bold')

# ② 绘制6个偏移点：蓝色空心圆点，区分正负方向
offset_points = [P_x_plus, P_x_minus, P_y_plus, P_y_minus, P_z_plus, P_z_minus]
offset_labels = ['$P+h_x$', '$P-h_x$', '$P+h_y$', '$P-h_y$', '$P+h_z$', '$P-h_z$']
for point, label in zip(offset_points, offset_labels):
    ax.scatter(point[0], point[1], point[2], c='blue', s=100, marker='o', facecolors='none', edgecolors='blue')
    ax.text(point[0]+0.1, point[1]+0.1, point[2]+0.1, label, fontsize=12, color='blue')

# ③ 绘制偏移线段：灰色虚线，连接P和各偏移点，标注步长h
dashed_style = '--'
ax.plot([P[0], P_x_plus[0]], [P[1], P_x_plus[1]], [P[2], P_x_plus[2]], c='gray', linestyle=dashed_style)
ax.plot([P[0], P_x_minus[0]], [P[1], P_x_minus[1]], [P[2], P_x_minus[2]], c='gray', linestyle=dashed_style)
ax.plot([P[0], P_y_plus[0]], [P[1], P_y_plus[1]], [P[2], P_y_plus[2]], c='gray', linestyle=dashed_style)
ax.plot([P[0], P_y_minus[0]], [P[1], P_y_minus[1]], [P[2], P_y_minus[2]], c='gray', linestyle=dashed_style)
ax.plot([P[0], P_z_plus[0]], [P[1], P_z_plus[1]], [P[2], P_z_plus[2]], c='gray', linestyle=dashed_style)
ax.plot([P[0], P_z_minus[0]], [P[1], P_z_minus[1]], [P[2], P_z_minus[2]], c='gray', linestyle=dashed_style)

# 标注步长h（在x轴正方向线段旁，其余轴同理，无需重复标注）
ax.text(0.5*h, 0, 0, '$h$', fontsize=12, color='gray', weight='bold')

# ④ 绘制梯度向量?f(P)：橙色箭头，从P出发，单位化后长度1.5（显眼）
ax.quiver(P[0], P[1], P[2], grad_unit[0], grad_unit[1], grad_unit[2], 
          color='orange', arrow_length_ratio=0.2, length=1.5, linewidth=2)
ax.text(grad_unit[0]*1.5+0.1, grad_unit[1]*1.5+0.1, grad_unit[2]*1.5+0.1, 
        '$\\nabla f(P)$', fontsize=14, color='orange', weight='bold')

# -------------------------- 4. 标注核心公式（和代码1:1对应） --------------------------
# 标注位置选在坐标系空白处，避免遮挡，可根据需要调整(x,y,z)
# ① x轴偏导数公式
ax.text(1, -2, 0, r'$\frac{\partial f}{\partial x} \approx \frac{f(P+h_x)-f(P-h_x)}{2h}$', 
        fontsize=12, color='black')
# ② y轴偏导数公式
ax.text(-2, 1, 0, r'$\frac{\partial f}{\partial y} \approx \frac{f(P+h_y)-f(P-h_y)}{2h}$', 
        fontsize=12, color='black')
# ③ z轴偏导数公式
ax.text(0, -2, 1, r'$\frac{\partial f}{\partial z} \approx \frac{f(P+h_z)-f(P-h_z)}{2h}$', 
        fontsize=12, color='black')
# ④ 梯度向量组合公式（核心，和代码vec3(grad)对应）
ax.text(1, 1, 1.5, r'$\nabla f(P) = \left( \frac{\partial f}{\partial x}, \frac{\partial f}{\partial y}, \frac{\partial f}{\partial z} \right)_P$', 
        fontsize=14, color='black', weight='bold')

# -------------------------- 5. 调整视角+显示 --------------------------
ax.view_init(elev=20, azim=30)  # 视角：仰角20°，方位角30°，可自行调整
plt.legend(loc='upper right', fontsize=10)
plt.tight_layout()
plt.show()