import matplotlib.pyplot as plt
import numpy as np

# ---------------------- 全局样式设置（完全保留原有） ----------------------
plt.rcParams.update({
    'font.family': 'Arial',          # Nature指定字体
    'font.size': 10,                 # 正文字号
    'axes.linewidth': 1.0,           # 坐标轴宽度
    'xtick.major.width': 1.0,        # x轴主刻度宽度
    'ytick.major.width': 1.0,        # y轴主刻度宽度
    'xtick.minor.width': 0.8,        # x轴次刻度宽度
    'ytick.minor.width': 0.8,        # x轴次刻度宽度
    'lines.linewidth': 1.8,          # 加粗线条，增强辨识度
    'lines.markersize': 7,           # 增大标记点
    'lines.solid_capstyle': 'round', # 线条端点圆润
    'axes.spines.top': False,        # 隐藏顶部边框
    'axes.spines.right': False,      # 隐藏右侧边框
    'legend.frameon': False,         # 图例无边框（Nature风格）
    'legend.fancybox': False,
    'legend.shadow': False,
    'legend.fontsize': 9,
    'figure.dpi': 300,               # 高清渲染
    'savefig.dpi': 300               # 兼容旧版本
})

# ---------------------- 数据准备（显式场景新数据，直接用原始值） ----------------------
# 定义x轴数据（新的物体数量：10/50/100/200/350/500）
x = [10, 50, 100, 200, 350, 500]

# 原始y数据（显式场景渲染时间，已去除's'，仅保留数值）
y1 = [75.3787, 360.1193, 739.8262, 1644.9277, 4637.5071, 6542.4440]  # 大数值-线1
y2 = [3.1162, 21.4339, 48.2497, 136.6767, 239.1521, 366.1241]        # 中数值-线2
y3 = [3.2969, 21.8756, 48.6076, 137.0435, 237.5928, 369.6403]        # 中数值-线3
y4 = [1.4486, 4.0823, 5.8719, 11.4605, 15.6573, 20.2441]             # 小数值-线4
y5 = [1.7193, 3.9246, 5.1629, 10.2228, 14.1273, 17.3549]             # 小数值-线5

# 自定义折线名称（沿用原有命名体系）
labels = [
    'Brute-force', 
    'Single-Level BVH', 
    'Octree BVH', 
    'SAH-BVH', 
    'SRM-BVH(Proposed)'
]

# ---------------------- 样式配置（完全保留原有） ----------------------
colors = [
    '#003f5c',  # 深海军蓝（Brute-force）
    '#bc5090',  # 玫红色（Single-Level BVH）
    '#ffa600',  # 亮橙色（Octree BVH）
    '#58508d',  # 深紫色（SAH-BVH）
    '#008080'   # 青绿色（SRM-BVH）
]

linestyles = [
    '-',    # 实线
    '--',   # 虚线
    '-.',   # 点划线
    ':',    # 点线
    (0, (5, 1))  # 自定义长虚线
]

markers = ['o', 's', '^', 'd', 'p']  # 圆、方、三角、菱形、五边形
marker_sizes = [7, 7, 7, 7, 8]       # 提案方法标记点更大
marker_edge_widths = [1.5, 1.5, 1.5, 1.5, 2.0]

# ---------------------- 创建3行1列子图（紧凑不拉长） ----------------------
fig, (ax1, ax2, ax3) = plt.subplots(3, 1, figsize=(8, 8), sharex=True)
fig.subplots_adjust(hspace=0.2)  # 减小子图间距，更紧凑

# ===================== 上半部分：小数值（4/5号线） =====================
ax1.plot(x, y4, label=labels[3], color=colors[3], linestyle=linestyles[3],
         marker=markers[3], markersize=marker_sizes[3], markerfacecolor='white',
         markeredgecolor=colors[3], markeredgewidth=marker_edge_widths[3])
ax1.plot(x, y5, label=labels[4], color=colors[4], linestyle=linestyles[4],
         marker=markers[4], markersize=marker_sizes[4], markerfacecolor='white',
         markeredgecolor=colors[4], markeredgewidth=marker_edge_widths[4])

# 上半部分y轴倒转（小值在上）+ 适配新数据刻度
ax1.set_ylim(25, 0)  # 聚焦0-25秒区间（覆盖4/5号线最大值）
ax1.set_yticks([0, 5, 10, 15, 20, 25])
ax1.set_yticklabels(['0', '5', '10', '15', '20', '25'])
ax1.legend(loc='upper right')
ax1.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8)

# ===================== 中间部分：中数值（2/3号线） =====================
ax2.plot(x, y2, label=labels[1], color=colors[1], linestyle=linestyles[1],
         marker=markers[1], markersize=marker_sizes[1], markerfacecolor='white',
         markeredgecolor=colors[1], markeredgewidth=marker_edge_widths[1])
ax2.plot(x, y3, label=labels[2], color=colors[2], linestyle=linestyles[2],
         marker=markers[2], markersize=marker_sizes[2], markerfacecolor='white',
         markeredgecolor=colors[2], markeredgewidth=marker_edge_widths[2])

# 核心调整：上限缩到370，加密刻度，彻底分开两条线
ax2.set_ylim(370, 0)  # 进一步缩小上限，精准聚焦两条线的数值区间
ax2.set_yticks([0, 40, 80, 120, 160, 200, 240, 280, 320, 360])  # 加密刻度，步长40
ax2.set_yticklabels(['0', '40', '80', '120', '160', '200', '240', '280', '320', '360'])
ax2.legend(loc='upper right')
ax2.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8)

# ===================== 下半部分：大数值（1号线） =====================
ax3.plot(x, y1, label=labels[0], color=colors[0], linestyle=linestyles[0],
         marker=markers[0], markersize=marker_sizes[0], markerfacecolor='white',
         markeredgecolor=colors[0], markeredgewidth=marker_edge_widths[0])

# 下半部分y轴倒转 + 适配新数据刻度
ax3.set_ylim(7000, 0)  # 聚焦0-7000秒区间（覆盖1号线最大值）
ax3.set_yticks([0, 1000, 2000, 3000, 4000, 5000, 6000, 7000])
ax3.set_yticklabels(['0', '1000', '2000', '3000', '4000', '5000', '6000', '7000'])
ax3.set_xlabel('Object Number', fontsize=10)
ax3.legend(loc='upper right')
ax3.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8)

# ---------------------- 全局标签与标题（显式场景英文） ----------------------
# 显式场景专业英文：Explicit Scene
fig.supylabel('Render Time (s)', x=0.03, fontsize=10)  # 统一y轴标签
fig.suptitle('Explicit Scene Render Time', y=0.97, fontsize=11, fontweight='bold')

# ---------------------- 保存与显示 ----------------------
plt.tight_layout()
plt.savefig('explicit_scene_render_time_3_parts.png', format='png', dpi=300, 
            bbox_inches='tight', pad_inches=0.1)
plt.show()