import matplotlib.pyplot as plt
import numpy as np

# ---------------------- 全局样式（统一设置） ----------------------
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

# ---------------------- 公共样式配置 ----------------------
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

# ---------------------- 创建1行2列的左右布局 ----------------------
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(16, 5))  # 总宽度16，高度5，左右并排

# ---------------------- 左图：显式场景渲染时间加速比 ----------------------
# 渲染时间数据
x_render = [10, 50, 100, 200, 350, 500]
y_brute_render = [75.3787, 360.1193, 739.8262, 1644.9277, 4637.5071, 6542.4440]
y_single_render = [3.1162, 21.4339, 48.2497, 136.6767, 239.1521, 366.1241]
y_octree_render = [3.2969, 21.8756, 48.6076, 137.0435, 237.5928, 369.6403]
y_sah_render = [1.4486, 4.0823, 5.8719, 11.4605, 15.6573, 20.2441]
y_srm_render = [1.7193, 3.9246, 5.1629, 10.2228, 14.1273, 17.3549]

# 计算渲染时间加速比
speedup_brute_render = [1.0]*len(x_render)
speedup_single_render = [y_brute_render[i]/y_single_render[i] for i in range(len(x_render))]
speedup_octree_render = [y_brute_render[i]/y_octree_render[i] for i in range(len(x_render))]
speedup_sah_render = [y_brute_render[i]/y_sah_render[i] for i in range(len(x_render))]
speedup_srm_render = [y_brute_render[i]/y_srm_render[i] for i in range(len(x_render))]
y_list_render = [speedup_brute_render, speedup_single_render, speedup_octree_render, speedup_sah_render, speedup_srm_render]

# 绘制左图
# 1. 最底层：网格线
ax1.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8, zorder=-1)
# 2. 次底层：基准线
ax1.axhline(y=1.0, color='#999999', linestyle='--', linewidth=1.2, alpha=0.6, zorder=0)
# 3. 最上层：折线
for i in range(len(y_list_render)):
    ax1.plot(x_render, y_list_render[i],
             label=labels[i],
             color=colors[i],
             linestyle=linestyles[i],
             marker=markers[i],
             markersize=marker_sizes[i],
             markerfacecolor='white',
             markeredgecolor=colors[i],
             markeredgewidth=marker_edge_widths[i],
             zorder=2)

# 左图坐标轴设置
ax1.set_xlim(0, 520)
ax1.set_ylim(-50, 400)
ax1.set_xticks(x_render)
ax1.set_xticklabels([str(v) for v in x_render])
yticks_render = [1, 50, 100, 150, 200, 250, 300, 350, 400]
ax1.set_yticks(yticks_render)
ax1.set_yticklabels([str(v) for v in yticks_render])
ax1.spines['bottom'].set_position(('data', -50))  # x轴下移到-50

# 左图文本
ax1.set_xlabel('物体数量', fontsize=10)
ax1.set_ylabel('渲染时间加速比 (×)', fontsize=10)
ax1.set_title('渲染时间加速比对比', fontsize=11, fontweight='bold', pad=15)
ax1.legend(loc='upper left', bbox_to_anchor=(0.02, 0.98))

# ---------------------- 右图：显式场景求交次数降低倍数 ----------------------
# 求交次数数据
x_intersect = [715, 1331, 2071, 2460, 2833, 3205]
y_brute_intersect = [1409761164, 7576553416, 15483039864, 33783880240, 62881110372, 89602869902]
y_single_intersect = [1989082, 14622788, 33307980, 97739202, 173325454, 198863872]
y_octree_intersect = [2075376, 14700012, 31882482, 95962130, 177254456, 193316340]
y_sah_intersect = [669692, 3651326, 6304140, 16063488, 23632052, 31685354]
y_srm_intersect = [664350, 3355690, 5867200, 14548360, 20957356, 27959660]

# 计算求交次数降低倍数
speedup_brute_intersect = [1.0]*len(x_intersect)
speedup_single_intersect = [y_brute_intersect[i]/y_single_intersect[i] for i in range(len(x_intersect))]
speedup_octree_intersect = [y_brute_intersect[i]/y_octree_intersect[i] for i in range(len(x_intersect))]
speedup_sah_intersect = [y_brute_intersect[i]/y_sah_intersect[i] for i in range(len(x_intersect))]
speedup_srm_intersect = [y_brute_intersect[i]/y_srm_intersect[i] for i in range(len(x_intersect))]
y_list_intersect = [speedup_brute_intersect, speedup_single_intersect, speedup_octree_intersect, speedup_sah_intersect, speedup_srm_intersect]

# 绘制右图
# 1. 最底层：网格线
ax2.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8, zorder=-1)
# 2. 次底层：基准线
ax2.axhline(y=1.0, color='#999999', linestyle='--', linewidth=1.2, alpha=0.6, zorder=0)
# 3. 最上层：折线
for i in range(len(y_list_intersect)):
    ax2.plot(x_intersect, y_list_intersect[i],
             label=labels[i],
             color=colors[i],
             linestyle=linestyles[i],
             marker=markers[i],
             markersize=marker_sizes[i],
             markerfacecolor='white',
             markeredgecolor=colors[i],
             markeredgewidth=marker_edge_widths[i],
             zorder=2)

# 右图坐标轴设置
ax2.set_xlim(650, 3300)
ax2.set_ylim(-50, 3300)
ax2.set_xticks(x_intersect)
ax2.set_xticklabels([str(v) for v in x_intersect])
yticks_intersect = [1, 300, 600, 900, 1200, 1500, 1800, 2100, 2400, 2700, 3000, 3300]
ax2.set_yticks(yticks_intersect)
ax2.set_yticklabels([str(v) for v in yticks_intersect])
ax2.spines['bottom'].set_position(('data', -50))  # x轴下移到-50

# 右图文本
ax2.set_xlabel('物体数量', fontsize=10)
ax2.set_ylabel('求交次数降低倍数 (×)', fontsize=10)
ax2.set_title('求交次数降低倍数对比', fontsize=11, fontweight='bold', pad=15)
ax2.legend(loc='upper left', bbox_to_anchor=(0.02, 0.98))

# ---------------------- 总标题与布局 ----------------------
fig.suptitle('显式场景算法性能对比', fontsize=13, fontweight='bold', y=1.02)  # 总标题，y=1.02避免遮挡
plt.tight_layout()

# 保存与显示
plt.savefig('explicit_scene_performance_comparison.png', dpi=300, bbox_inches='tight', pad_inches=0.1)
plt.show()

# ---------------------- 输出数据 ----------------------
print("=== 左图：显式场景渲染时间加速比（保留4位小数）===")
print(f"物体个数: {x_render}")
print(f"Brute-force (基准): {[round(v,4) for v in speedup_brute_render]}")
print(f"Single-Level BVH: {[round(v,4) for v in speedup_single_render]}")
print(f"Octree BVH: {[round(v,4) for v in speedup_octree_render]}")
print(f"SAH-BVH: {[round(v,4) for v in speedup_sah_render]}")
print(f"SRM-BVH (Proposed): {[round(v,4) for v in speedup_srm_render]}")

print("\n=== 右图：显式场景求交次数降低倍数（保留2位小数）===")
print(f"物体个数: {x_intersect}")
print(f"Brute-force (基准): {[round(v,2) for v in speedup_brute_intersect]}")
print(f"Single-Level BVH: {[round(v,2) for v in speedup_single_intersect]}")
print(f"Octree BVH: {[round(v,2) for v in speedup_octree_intersect]}")
print(f"SAH-BVH: {[round(v,2) for v in speedup_sah_intersect]}")
print(f"SRM-BVH (Proposed): {[round(v,2) for v in speedup_srm_intersect]}")