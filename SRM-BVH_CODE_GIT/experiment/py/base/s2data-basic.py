#显式场景渲染时间和无加速的加速比折线图
import matplotlib.pyplot as plt
import numpy as np

# ---------------------- 全局样式（保留坐标轴+Nature风格） ----------------------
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

# ---------------------- 完整数据 ----------------------
x = [10, 50, 100, 200, 350, 500]  # 完整x轴数据

y_brute = [75.3787, 360.1193, 739.8262, 1644.9277, 4637.5071, 6542.4440]
y_single = [3.1162, 21.4339, 48.2497, 136.6767, 239.1521, 366.1241]
y_octree = [3.2969, 21.8756, 48.6076, 137.0435, 237.5928, 369.6403]
y_sah = [1.4486, 4.0823, 5.8719, 11.4605, 15.6573, 20.2441]
y_srm = [1.7193, 3.9246, 5.1629, 10.2228, 14.1273, 17.3549]

# ---------------------- 计算加速比 ----------------------
speedup_brute = [1.0]*len(x)
speedup_single = [y_brute[i]/y_single[i] for i in range(len(x))]
speedup_octree = [y_brute[i]/y_octree[i] for i in range(len(x))]
speedup_sah = [y_brute[i]/y_sah[i] for i in range(len(x))]
speedup_srm = [y_brute[i]/y_srm[i] for i in range(len(x))]
y_list = [speedup_brute, speedup_single, speedup_octree, speedup_sah, speedup_srm]

# ---------------------- 样式配置 ----------------------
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

# ---------------------- 核心修改1：先画最底层的基准线，再画折线，彻底避免覆盖 ----------------------
# 1. 基准线（最底层，zorder=0，折线默认zorder=2，会完全盖在基准线上方）
ax.axhline(y=1.0, color='#999999', linestyle='--', linewidth=1.2, alpha=0.6, zorder=0)

# 2. 再绘制各算法折线（上层，不会被基准线覆盖）
for i in range(len(y_list)):
    ax.plot(x, y_list[i],
            label=labels[i],
            color=colors[i],
            linestyle=linestyles[i],
            marker=markers[i],
            markersize=marker_sizes[i],
            markerfacecolor='white',
            markeredgecolor=colors[i],
            markeredgewidth=marker_edge_widths[i],
            zorder=2)  # 明确折线层级在基准线上方

# ---------------------- 核心设置（和另外两张图完全统一） ----------------------
# 坐标轴范围（下移避免贴轴）
ax.set_xlim(0, 520)  # x轴从0开始，完整容纳10-500
ax.set_ylim(-50, 400)

# 完整显示x轴所有刻度
ax.set_xticks(x)  # 强制显示：10, 50, 100, 200, 350, 500
ax.set_xticklabels([str(v) for v in x])

# y轴：隐藏0，从1开始显示
yticks = [1, 50, 100, 150, 200, 250, 300, 350, 400]
ax.set_yticks(yticks)
ax.set_yticklabels([str(v) for v in yticks])

# x轴位置下移到y=-50，避免贴轴
ax.spines['bottom'].set_position(('data', -50))

# ---------------------- 标签与标题 ----------------------
ax.set_xlabel('物体数量', fontsize=10)
ax.set_ylabel('加速比 (基准倍数)', fontsize=10)
ax.set_title('显式场景算法渲染加速比对比', fontsize=11, fontweight='bold', pad=15)

ax.legend(loc='upper left', bbox_to_anchor=(0.02, 0.98))
# 网格线放在最最底层（zorder=-1），不干扰任何线条
ax.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8, zorder=-1)

# ---------------------- 保存与显示 ----------------------
plt.tight_layout()
plt.savefig('explicit_render_speedup_plot.png', dpi=300, bbox_inches='tight', pad_inches=0.1)
plt.show()

# ---------------------- 输出数据 ----------------------
print("=== 显式场景加速比数据（保留4位小数）===")
print(f"物体个数: {x}")
print(f"Brute-force (基准): {[round(v,4) for v in speedup_brute]}")
print(f"Single-Level BVH: {[round(v,4) for v in speedup_single]}")
print(f"Octree BVH: {[round(v,4) for v in speedup_octree]}")
print(f"SAH-BVH: {[round(v,4) for v in speedup_sah]}")
print(f"SRM-BVH (Proposed): {[round(v,4) for v in speedup_srm]}")