#隐式场景渲染时间和无加速的加速比折线图

import matplotlib.pyplot as plt
import numpy as np

# ---------------------- 全局样式设置（新增中文支持） ----------------------
plt.rcParams.update({
    'font.family': ['SimHei', 'Arial'],  # 优先黑体，兼容中文+英文
    'font.size': 10,                     # 正文字号
    'axes.linewidth': 1.0,               # 坐标轴宽度
    'xtick.major.width': 1.0,            # x轴主刻度宽度
    'ytick.major.width': 1.0,            # y轴主刻度宽度
    'xtick.minor.width': 0.8,            # x轴次刻度宽度
    'ytick.minor.width': 0.8,            # x轴次刻度宽度
    'lines.linewidth': 1.8,              # 加粗线条，增强辨识度
    'lines.markersize': 7,               # 增大标记点
    'lines.solid_capstyle': 'round',     # 线条端点圆润
    'axes.spines.top': False,            # 隐藏顶部边框
    'axes.spines.right': False,          # 隐藏右侧边框
    'legend.frameon': False,             # 图例无边框（Nature风格）
    'legend.fancybox': False,
    'legend.shadow': False,
    'legend.fontsize': 9,
    'figure.dpi': 300,                   # 高清渲染
    'savefig.dpi': 300,                  # 兼容旧版本
    'axes.unicode_minus': False          # 解决负号显示异常
})

# ---------------------- 原始数据（保留你原有的绝对值） ----------------------
# 定义x轴数据（物体个数）
x = [715, 1331, 2071, 2460, 2833, 3205]

# 原始y数据（渲染时间，秒）
y_brute = [28.2241, 58.7968, 105.8970, 133.2657, 169.2458, 200.8365]  # Brute-force（基准）
y_single = [9.6942, 16.7944, 23.1658, 28.5492, 32.1071, 33.7667]       # Single-Level BVH
y_octree = [9.7450, 16.1879, 22.0727, 24.8790, 18.2442, 33.6479]       # Octree BVH
y_sah = [4.5357, 6.2608, 7.5016, 7.9768, 8.4996, 8.6076]                # SAH-BVH
y_srm = [4.2493, 5.8290, 6.9210, 7.2646, 7.5796, 7.5667]                # SRM-BVH(Proposed)

# ---------------------- 计算加速比（核心修改） ----------------------
# 加速比 = Brute-force时间 / 对应算法时间 → 值越大性能越好
speedup_single = [y_brute[i]/y_single[i] for i in range(len(x))]
speedup_octree = [y_brute[i]/y_octree[i] for i in range(len(x))]
speedup_sah = [y_brute[i]/y_sah[i] for i in range(len(x))]
speedup_srm = [y_brute[i]/y_srm[i] for i in range(len(x))]
speedup_brute = [1.0]*len(x)  # 基准线，加速比恒为1

# 整理加速比数据列表
y_list = [speedup_brute, speedup_single, speedup_octree, speedup_sah, speedup_srm]

# ---------------------- 样式配置（保留英文图例） ----------------------
# 算法名称（保留英文，符合学术规范）
labels = [
    'Brute-force (Baseline)', 
    'Single-Level BVH', 
    'Octree BVH', 
    'SAH-BVH', 
    'SRM-BVH (Proposed)'
]

# 配色（保留你原有的Nature风格配色）
colors = [
    '#003f5c',  # 深海军蓝（Brute-force）
    '#bc5090',  # 玫红色（Single-Level BVH）
    '#ffa600',  # 亮橙色（Octree BVH）
    '#58508d',  # 深紫色（SAH-BVH）
    '#008080'   # 青绿色（SRM-BVH）
]

# 线型（强化区分度）
linestyles = [
    '-',    # 实线（基准线）
    '--',   # 虚线
    '-.',   # 点划线
    ':',    # 点线
    (0, (5, 1))  # 自定义长虚线（突出提案算法）
]

# 标记样式
markers = ['o', 's', '^', 'd', 'p']  # 圆、方、三角、菱形、五边形
marker_sizes = [7, 7, 7, 7, 8]       # 提案方法标记点更大
marker_edge_widths = [1.5, 1.5, 1.5, 1.5, 2.0]

# ---------------------- 创建图表（单图，更紧凑） ----------------------
fig, ax = plt.subplots(figsize=(8, 5))

# 绘制各算法加速比折线
for i in range(len(y_list)):
    ax.plot(x, y_list[i], 
            label=labels[i],
            color=colors[i],
            linestyle=linestyles[i],
            marker=markers[i],
            markersize=marker_sizes[i],
            markerfacecolor='white',  # 空心标记，更清晰
            markeredgecolor=colors[i],
            markeredgewidth=marker_edge_widths[i])

# ---------------------- 图表优化（SCI标准+中文适配） ----------------------
# 绘制基准线（y=1），突出对比
ax.axhline(y=1.0, color='#999999', linestyle='--', linewidth=1.0, alpha=0.8)

# 设置坐标轴范围和刻度
ax.set_xlim(min(x)-50, max(x)+50)  # x轴留少量边距
ax.set_ylim(0, 30)                 # y轴范围适配加速比（0-30倍）
ax.set_yticks(np.arange(0, 31, 5)) # y轴刻度间隔5

# 设置坐标轴标签（改为中文）
ax.set_xlabel('物体数量', fontsize=10, fontweight='normal')
ax.set_ylabel('加速比 (×)', fontsize=10, fontweight='normal')  # 加速比标签

# 设置标题（改为中文）
ax.set_title('隐式场景算法渲染加速比对比', 
             fontsize=11, fontweight='bold', pad=15)

# 图例位置（右上角，不遮挡数据）
ax.legend(loc='upper left', bbox_to_anchor=(0.02, 0.98))

# 网格线（仅y轴，浅色虚线）
ax.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8)

# ---------------------- 保存与显示 ----------------------
plt.tight_layout()
plt.savefig('render_speedup_plot_cn.png', format='png', dpi=300, 
            bbox_inches='tight', pad_inches=0.1)
plt.show()

# ---------------------- 输出加速比数据（用于表格） ----------------------
print("=== 加速比数据（保留4位小数）===")
print(f"物体个数: {x}")
print(f"Brute-force (基准): {[round(v,4) for v in speedup_brute]}")
print(f"Single-Level BVH: {[round(v,4) for v in speedup_single]}")
print(f"Octree BVH: {[round(v,4) for v in speedup_octree]}")
print(f"SAH-BVH: {[round(v,4) for v in speedup_sah]}")
print(f"SRM-BVH (Proposed): {[round(v,4) for v in speedup_srm]}")