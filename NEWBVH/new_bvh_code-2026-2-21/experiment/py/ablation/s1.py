import matplotlib.pyplot as plt
import numpy as np

# ---------------------- 全局样式（和之前完全统一） ----------------------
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
    'SRM-BVH (Proposed, Full, Baseline)',
    'Ablation RM',
    'Ablation SDF'
]
# 配色：目标算法用最醒目的青绿色
colors = ['#008080', '#ffa600', '#003f5c']
# 差异化线型
linestyles = [(0, (5, 1)), '-.', '-']
# 标记样式
markers = ['p', '^', 'o']
marker_sizes = [8,7,7]
marker_edge_widths = [2.0,1.5,1.5]

# ---------------------- 消融实验原始数据 ----------------------
x = [715, 1331, 2071, 2460, 2833, 3205]  # 物体数量

# 1. 目标算法SRM（完整，作为基准）
y_render_full = [4.2493, 5.8290, 6.9210, 7.2646, 7.5796, 7.5667]
y_intersect_full = [3223024, 4466718, 5306856, 5502500, 5704470, 5432970]

# 2. Ablation RM（消融步进加速）
y_render_ablation_rm = [7.1897, 16.4557, 23.2221, 27.5469, 30.3850, 33.6724]
y_intersect_ablation_rm = [6761588, 19279058, 40177430, 39982902, 38938116, 40252762]

# 3. Ablation SDF（消融SDF+步进加速）
y_render_ablation_sdf = [9.8197, 15.9375, 21.9938, 24.9247, 18.2032, 33.2503]
y_intersect_ablation_sdf = [9234836, 17695634, 36235668, 33471656, 19107188, 40289040]

# ---------------------- 计算逻辑完全不变 ----------------------
# 渲染时间相对值
relative_full = [1.0]*len(x)
relative_ablation_rm_render = [y_render_ablation_rm[i]/y_render_full[i] for i in range(len(x))]
relative_ablation_sdf_render = [y_render_ablation_sdf[i]/y_render_full[i] for i in range(len(x))]
y_list_render = [relative_full, relative_ablation_rm_render, relative_ablation_sdf_render]

# 求交次数相对值
relative_ablation_rm_intersect = [y_intersect_ablation_rm[i]/y_intersect_full[i] for i in range(len(x))]
relative_ablation_sdf_intersect = [y_intersect_ablation_sdf[i]/y_intersect_full[i] for i in range(len(x))]
y_list_intersect = [relative_full, relative_ablation_rm_intersect, relative_ablation_sdf_intersect]

# ---------------------- 创建1行2列的左右布局 ----------------------
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(16, 5))

# ---------------------- 左图：渲染时间相对值（保持原范围） ----------------------
# 1. 最底层：网格线
ax1.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8, zorder=-1)
# 2. 次底层：基准线
ax1.axhline(y=1.0, color='#999999', linestyle='--', linewidth=1.2, alpha=0.6, zorder=0)
# 3. 最上层：折线
for i in range(len(y_list_render)):
    ax1.plot(x, y_list_render[i],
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
ax1.set_xlim(650, 3300)
ax1.set_ylim(0.5, 4.5)  # 渲染时间范围小
ax1.set_xticks(x)
ax1.set_xticklabels([str(v) for v in x])
yticks_render = [1, 1.5, 2, 2.5, 3, 3.5, 4, 4.5]
ax1.set_yticks(yticks_render)
ax1.set_yticklabels([str(v) for v in yticks_render])
ax1.spines['bottom'].set_position(('data', 4.5))  # x轴移到顶部
ax1.invert_yaxis()  # 翻转y轴

# 左图文本
ax1.set_xlabel('物体数量', fontsize=10)
ax1.set_ylabel('渲染时间相对值 (×)', fontsize=10)
ax1.set_title('渲染时间相对值对比', fontsize=11, fontweight='bold', pad=15)
ax1.legend(loc='lower left', bbox_to_anchor=(0.02, 0.02))

# ---------------------- 右图：求交次数相对值（【关键】单独调整y轴范围） ----------------------
# 1. 最底层：网格线
ax2.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8, zorder=-1)
# 2. 次底层：基准线
ax2.axhline(y=1.0, color='#999999', linestyle='--', linewidth=1.2, alpha=0.6, zorder=0)
# 3. 最上层：折线
for i in range(len(y_list_intersect)):
    ax2.plot(x, y_list_intersect[i],
             label=labels[i],
             color=colors[i],
             linestyle=linestyles[i],
             marker=markers[i],
             markersize=marker_sizes[i],
             markerfacecolor='white',
             markeredgecolor=colors[i],
             markeredgewidth=marker_edge_widths[i],
             zorder=2)

# 【核心修改】右图坐标轴设置：扩大y轴范围以容纳更大的求交次数相对值
ax2.set_xlim(650, 3300)
ax2.set_ylim(0.5, 8.5)  # 【关键】求交次数范围大，设为0.5-8.5
ax2.set_xticks(x)
ax2.set_xticklabels([str(v) for v in x])
yticks_intersect = [1, 2, 3, 4, 5, 6, 7, 8, 8.5]  # 【关键】刻度间隔调整为1
ax2.set_yticks(yticks_intersect)
ax2.set_yticklabels([str(v) for v in yticks_intersect])
ax2.spines['bottom'].set_position(('data', 8.5))  # 【关键】x轴移到顶部（对应新的y轴上限）
ax2.invert_yaxis()  # 翻转y轴，保持基准在最上面

# 右图文本
ax2.set_xlabel('物体数量', fontsize=10)
ax2.set_ylabel('求交次数相对值 (×)', fontsize=10)
ax2.set_title('求交次数相对值对比', fontsize=11, fontweight='bold', pad=15)
ax2.legend(loc='lower left', bbox_to_anchor=(0.02, 0.02))

# ---------------------- 总标题与布局 ----------------------
fig.suptitle('隐式场景消融实验性能对比', fontsize=13, fontweight='bold', y=1.02)
plt.tight_layout()

# 保存与显示
plt.savefig('implicit_scene_ablation_comparison.png', dpi=300, bbox_inches='tight', pad_inches=0.1)
plt.show()

# ---------------------- 输出数据 ----------------------
print("=== 左图：消融实验渲染时间相对值（保留4位小数）===")
print(f"物体个数: {x}")
print(f"SRM-BVH (基准): {[round(v,4) for v in relative_full]}")
print(f"Ablation RM: {[round(v,4) for v in relative_ablation_rm_render]}")
print(f"Ablation SDF: {[round(v,4) for v in relative_ablation_sdf_render]}")

print("\n=== 右图：消融实验求交次数相对值（保留2位小数）===")
print(f"物体个数: {x}")
print(f"SRM-BVH (基准): {[round(v,2) for v in relative_full]}")
print(f"Ablation RM: {[round(v,2) for v in relative_ablation_rm_intersect]}")
print(f"Ablation SDF: {[round(v,2) for v in relative_ablation_sdf_intersect]}")