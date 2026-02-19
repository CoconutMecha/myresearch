import matplotlib.pyplot as plt
import numpy as np

# ---------------------- 全局样式（保持Nature/SIGGRAPH风格） ----------------------
plt.rcParams.update({
    'font.family': 'Arial',
    'font.size': 10,
    'axes.linewidth': 1.0,
    'xtick.major.width': 1.0,
    'ytick.major.width': 1.0,
    'xtick.minor.width': 0.8,
    'ytick.minor.width': 0.8,
    'lines.linewidth': 1.8,
    'lines.markersize': 7,
    'lines.solid_capstyle': 'round',
    'axes.spines.top': False,
    'axes.spines.right': False,
    'legend.frameon': False,
    'legend.fancybox': False,
    'legend.shadow': False,
    'legend.fontsize': 9,
    'figure.dpi': 300,
    'savefig.dpi': 300
})

# ---------------------- 原始数据 ----------------------
x = [715, 1331, 2071, 2460, 2833, 3205]

# 原始求交次数数据
y_brute = [622423945, 1350910429, 2316985096, 2837142600, 3380570739, 3795046910]
y_single = [9972664, 20294656, 41922718, 41064394, 40447096, 41781102]
y_octree = [10004920, 17790538, 36348828, 33602618, 19114130, 40304108]
y_sah = [3477280, 5028902, 6058830, 6402304, 6727302, 6363846]
y_srm = [3223024, 4466718, 5306856, 5502500, 5704470, 5432970]

# ---------------------- 计算加速比（核心修改） ----------------------
# 加速比 = Brute-force求交次数 / 对应算法求交次数 → 值越大求交次数越少、性能越好
speedup_brute = [1.0]*len(x)  # 基准线，加速比恒为1
speedup_single = [y_brute[i]/y_single[i] for i in range(len(x))]
speedup_octree = [y_brute[i]/y_octree[i] for i in range(len(x))]
speedup_sah = [y_brute[i]/y_sah[i] for i in range(len(x))]
speedup_srm = [y_brute[i]/y_srm[i] for i in range(len(x))]

# 整理加速比数据列表
y_list = [speedup_brute, speedup_single, speedup_octree, speedup_sah, speedup_srm]

# ---------------------- 样式配置（保留原有） ----------------------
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

# ---------------------- 创建单图（SCI标准紧凑布局） ----------------------
fig, ax = plt.subplots(figsize=(8, 5))

# 绘制各算法加速比折线
for i in range(len(y_list)):
    ax.plot(x, y_list[i], 
            label=labels[i],
            color=colors[i],
            linestyle=linestyles[i],
            marker=markers[i],
            markersize=marker_sizes[i],
            markerfacecolor='white',  # 空心标记，增强区分度
            markeredgecolor=colors[i],
            markeredgewidth=marker_edge_widths[i])

# ---------------------- 图表优化（修复基准线重合问题） ----------------------
# 1. 绘制基准线（y=1），加粗+深色，避免和坐标轴重合
ax.axhline(y=1.0, color='#666666', linestyle='--', linewidth=1.2, alpha=1.0, zorder=0)

# 2. 调整y轴范围：从-50开始（留出空白），避免基准线和x轴贴紧
ax.set_xlim(min(x)-50, max(x)+50)  # x轴留少量边距
ax.set_ylim(-50, 800)              # 关键修改：y轴从-50开始，基准线y=1清晰分离
ax.set_yticks(np.arange(0, 801, 100))  # y轴刻度仍从0开始显示
ax.set_yticklabels(['0', '100', '200', '300', '400', '500', '600', '700', '800'])

# 3. 调整x轴位置：让x轴显示在y=0处，基准线y=1在x轴上方
ax.spines['bottom'].set_position(('data', 0))

# 设置坐标轴标签（SCI规范表述）
ax.set_xlabel('Object Number', fontsize=10, fontweight='normal')
ax.set_ylabel('Reduction Ratio (×)', fontsize=10, fontweight='normal')

# 设置标题（贴合求交次数主题）
ax.set_title('Ray Intersection Count Reduction Ratio', 
             fontsize=11, fontweight='bold', pad=15)

# 图例位置（左上，不遮挡核心数据）
ax.legend(loc='upper left', bbox_to_anchor=(0.02, 0.98))

# 网格线（仅y轴，浅色虚线，不干扰视觉）
ax.grid(axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8)

# ---------------------- 保存与显示 ----------------------
plt.tight_layout()
plt.savefig('ray_intersection_reduction_ratio_fixed.png', dpi=300, bbox_inches='tight', pad_inches=0.1)
plt.show()

# ---------------------- 输出加速比数据（用于表格） ----------------------
print("=== 求交次数降低倍数（保留2位小数）===")
print(f"物体个数: {x}")
print(f"Brute-force (基准): {[round(v,2) for v in speedup_brute]}")
print(f"Single-Level BVH: {[round(v,2) for v in speedup_single]}")
print(f"Octree BVH: {[round(v,2) for v in speedup_octree]}")
print(f"SAH-BVH: {[round(v,2) for v in speedup_sah]}")
print(f"SRM-BVH (Proposed): {[round(v,2) for v in speedup_srm]}")