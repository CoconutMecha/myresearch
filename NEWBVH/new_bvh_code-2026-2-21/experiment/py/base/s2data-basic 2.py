#显式场景渲染求交次数的加速比折线图
import matplotlib.pyplot as plt
import numpy as np

# ---------------------- 全局样式（和之前三张图100%统一） ----------------------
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

# ---------------------- 完整数据（新求交次数+沿用x轴） ----------------------
x = [715, 1331, 2071, 2460, 2833, 3205]  # 沿用之前的物体数量

# 新求交次数数据（去掉空格和“次”）
y_brute = [1409761164, 7576553416, 15483039864, 33783880240, 62881110372, 89602869902]
y_single = [1989082, 14622788, 33307980, 97739202, 173325454, 198863872]
y_octree = [2075376, 14700012, 31882482, 95962130, 177254456, 193316340]
y_sah = [669692, 3651326, 6304140, 16063488, 23632052, 31685354]
y_srm = [664350, 3355690, 5867200, 14548360, 20957356, 27959660]

# ---------------------- 计算加速比 ----------------------
speedup_brute = [1.0]*len(x)
speedup_single = [y_brute[i]/y_single[i] for i in range(len(x))]
speedup_octree = [y_brute[i]/y_octree[i] for i in range(len(x))]
speedup_sah = [y_brute[i]/y_sah[i] for i in range(len(x))]
speedup_srm = [y_brute[i]/y_srm[i] for i in range(len(x))]
y_list = [speedup_brute, speedup_single, speedup_octree, speedup_sah, speedup_srm]

# ---------------------- 样式配置（和之前完全统一） ----------------------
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

# ---------------------- 绘图（严格层级：网格→基准→折线） ----------------------
fig, ax = plt.subplots(figsize=(8, 5))

# 1. 最底层：网格线
ax.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8, zorder=-1)

# 2. 次底层：基准线（先画，不覆盖折线）
ax.axhline(y=1.0, color='#999999', linestyle='--', linewidth=1.2, alpha=0.6, zorder=0)

# 3. 最上层：各算法折线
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
            zorder=2)

# ---------------------- 核心设置（适配新数据+统一风格） ----------------------
# 坐标轴范围（下移避免贴轴，y轴上限适配新加速比）
ax.set_xlim(650, 3300)
ax.set_ylim(-50, 3300)

# 完整显示x轴所有刻度
ax.set_xticks(x)
ax.set_xticklabels([str(v) for v in x])

# y轴：隐藏0，从1开始显示，间隔300适配新数据
yticks = [1, 300, 600, 900, 1200, 1500, 1800, 2100, 2400, 2700, 3000, 3300]
ax.set_yticks(yticks)
ax.set_yticklabels([str(v) for v in yticks])

# x轴位置下移到y=-50
ax.spines['bottom'].set_position(('data', -50))

# ---------------------- 文本配置（中文标签+英文图例） ----------------------
ax.set_xlabel('物体数量', fontsize=10)
ax.set_ylabel('求交次数降低倍数 (×)', fontsize=10)
ax.set_title('光线求交次数降低倍数对比', fontsize=11, fontweight='bold', pad=15)

ax.legend(loc='upper left', bbox_to_anchor=(0.02, 0.98))

# ---------------------- 保存与显示 ----------------------
plt.tight_layout()
plt.savefig('new_ray_intersection_reduction_ratio.png', dpi=300, bbox_inches='tight', pad_inches=0.1)
plt.show()

# ---------------------- 输出数据（保留2位小数，和求交次数图一致） ----------------------
print("=== 求交次数降低倍数（保留2位小数）===")
print(f"物体个数: {x}")
print(f"Brute-force (基准): {[round(v,2) for v in speedup_brute]}")
print(f"Single-Level BVH: {[round(v,2) for v in speedup_single]}")
print(f"Octree BVH: {[round(v,2) for v in speedup_octree]}")
print(f"SAH-BVH: {[round(v,2) for v in speedup_sah]}")
print(f"SRM-BVH (Proposed): {[round(v,2) for v in speedup_srm]}")