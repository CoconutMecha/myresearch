
#隐式场景求交次数和无加速的加速比折线图
import matplotlib.pyplot as plt
import numpy as np

# ---------------------- 全局样式（支持中文+Nature风格） ----------------------
plt.rcParams.update({
    'font.family': ['SimHei', 'Arial'],
    'font.size': 10,
    'axes.linewidth': 1.0,
    'xtick.major.width': 1.0,
    'ytick.major.width': 1.0,
    'xtick.minor.width': 0.8,
    'ytick.minor.width': 0.8,
    'lines.linewidth': 1.8,
    'lines.markersize': 7,
    'lines.solid_capstyle': 'round',
    'axes.spines.top': False,      # 只隐藏上、右
    'axes.spines.right': False,
    'axes.spines.bottom': True,    # 恢复下坐标轴
    'axes.spines.left': True,      # 恢复左坐标轴
    'legend.frameon': False,
    'legend.fancybox': False,
    'legend.shadow': False,
    'legend.fontsize': 9,
    'figure.dpi': 300,
    'savefig.dpi': 300,
    'axes.unicode_minus': False
})

# ---------------------- 原始数据 ----------------------
x = [715, 1331, 2071, 2460, 2833, 3205]

y_brute = [622423945, 1350910429, 2316985096, 2837142600, 3380570739, 3795046910]
y_single = [9972664, 20294656, 41922718, 41064394, 40447096, 41781102]
y_octree = [10004920, 17790538, 36348828, 33602618, 19114130, 40304108]
y_sah = [3477280, 5028902, 6058830, 6402304, 6727302, 6363846]
y_srm = [3223024, 4466718, 5306856, 5502500, 5704470, 5432970]

# ---------------------- 加速比 ----------------------
speedup_brute = [1.0]*len(x)
speedup_single = [y_brute[i]/y_single[i] for i in range(len(x))]
speedup_octree = [y_brute[i]/y_octree[i] for i in range(len(x))]
speedup_sah = [y_brute[i]/y_sah[i] for i in range(len(x))]
speedup_srm = [y_brute[i]/y_srm[i] for i in range(len(x))]

y_list = [speedup_brute, speedup_single, speedup_octree, speedup_sah, speedup_srm]

# ---------------------- 图例【完全保留英文算法名】 ----------------------
labels = [
    'Brute-force (Baseline)',
    'Single-Level BVH',
    'Octree BVH',
    'SAH-BVH',
    'SRM-BVH (Proposed)'
]

colors = ['#003f5c', '#bc5090', '#ffa600', '#58508d', '#008080']
linestyles = ['-', '--', '-.', ':', (0, (5, 1))]
markers = ['o', 's', '^', 'd', 'p']
marker_sizes = [7,7,7,7,8]
marker_edge_widths = [1.5,1.5,1.5,1.5,2.0]

# ---------------------- 绘图 ----------------------
fig, ax = plt.subplots(figsize=(8, 5))

for i in range(len(y_list)):
    ax.plot(x, y_list[i], 
            label=labels[i],
            color=colors[i],
            linestyle=linestyles[i],
            marker=markers[i],
            markersize=marker_sizes[i],
            markerfacecolor='white',
            markeredgecolor=colors[i],
            markeredgewidth=marker_edge_widths[i])

# ---------------------- 核心优化（和渲染时间图风格统一） ----------------------
# 1. 保留基准线
ax.axhline(y=1.0, color='#666666', linestyle='--', linewidth=1.2, alpha=1.0, zorder=0)

# 2. 坐标轴范围（下移避免贴轴）
ax.set_xlim(650, 3300)  # x轴留边距
ax.set_ylim(-50, 800)    # y轴从-50开始

# 3. 完整显示x轴所有刻度
ax.set_xticks(x)
ax.set_xticklabels([str(v) for v in x])

# 4. y轴：隐藏0，从1开始显示
yticks = [1, 100, 200, 300, 400, 500, 600, 700, 800]
ax.set_yticks(yticks)
ax.set_yticklabels([str(v) for v in yticks])

# 5. x轴位置下移到y=-50，避免贴轴
ax.spines['bottom'].set_position(('data', -50))

# ---------------------- 坐标轴 + 标题 中文 ----------------------
ax.set_xlabel('物体数量', fontsize=10)
ax.set_ylabel('求交次数降低倍数 (×)', fontsize=10)
ax.set_title('光线求交次数降低倍数对比', fontsize=11, fontweight='bold', pad=15)

ax.legend(loc='upper left', bbox_to_anchor=(0.02, 0.98))
ax.grid(axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8)

plt.tight_layout()
plt.savefig('ray_intersection_reduction_ratio_optimized.png', dpi=300, bbox_inches='tight', pad_inches=0.1)
plt.show()

# ---------------------- 输出 ----------------------
print("=== 求交次数降低倍数（保留2位小数）===")
print(f"物体个数: {x}")
print(f"Brute-force (基准): {[round(v,2) for v in speedup_brute]}")
print(f"Single-Level BVH: {[round(v,2) for v in speedup_single]}")
print(f"Octree BVH: {[round(v,2) for v in speedup_octree]}")
print(f"SAH-BVH: {[round(v,2) for v in speedup_sah]}")
print(f"SRM-BVH (Proposed): {[round(v,2) for v in speedup_srm]}")
