import matplotlib.pyplot as plt
import numpy as np

# Shared plotting style across subplots.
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
    'axes.spines.top': False,
    'axes.spines.right': False,
    'axes.spines.bottom': True,
    'axes.spines.left': True,
    'legend.frameon': False,
    'legend.fancybox': False,
    'legend.shadow': False,
    'legend.fontsize': 9,
    'figure.dpi': 300,
    'savefig.dpi': 300,
    'axes.unicode_minus': False
})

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

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(16, 5))

# Left panel: rendering-time speedup.
# Object counts and measured render times.
x_render = [715, 1331, 2071, 2460, 2833, 3205]
y_brute_render = [28.2241, 58.7968, 105.8970, 133.2657, 169.2458, 200.8365]
y_single_render = [9.6942, 16.7944, 23.1658, 28.5492, 32.1071, 33.7667]
y_octree_render = [9.7450, 16.1879, 22.0727, 24.8790, 18.2442, 33.6479]
y_sah_render = [4.5357, 6.2608, 7.5016, 7.9768, 8.4996, 8.6076]
y_srm_render = [4.2493, 5.8290, 6.9210, 7.2646, 7.5796, 7.5667]

# Compute rendering-time speedup relative to brute force.
speedup_brute_render = [1.0]*len(x_render)
speedup_single_render = [y_brute_render[i]/y_single_render[i] for i in range(len(x_render))]
speedup_octree_render = [y_brute_render[i]/y_octree_render[i] for i in range(len(x_render))]
speedup_sah_render = [y_brute_render[i]/y_sah_render[i] for i in range(len(x_render))]
speedup_srm_render = [y_brute_render[i]/y_srm_render[i] for i in range(len(x_render))]
y_list_render = [speedup_brute_render, speedup_single_render, speedup_octree_render, speedup_sah_render, speedup_srm_render]

ax1.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8, zorder=-1)
ax1.axhline(y=1.0, color='#999999', linestyle='--', linewidth=1.2, alpha=0.6, zorder=0)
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

ax1.set_xlim(650, 3300)
ax1.set_ylim(-5, 30)  # Lower y-limit of -5 adds visual margin below the data range.
ax1.set_xticks(x_render)
ax1.set_xticklabels([str(v) for v in x_render])
yticks_render = [1, 5, 10, 15, 20, 25, 30]
ax1.set_yticks(yticks_render)
ax1.set_yticklabels([str(v) for v in yticks_render])
ax1.spines['bottom'].set_position(('data', -5))

ax1.set_xlabel('数量', fontsize=10)
ax1.set_ylabel('渲染加速比 (S)', fontsize=10)
ax1.legend(loc='upper left', bbox_to_anchor=(0.02, 0.98))

# Right panel: reduction in ray-primitive intersection counts.
x_intersect = [715, 1331, 2071, 2460, 2833, 3205]
y_brute_intersect = [622423945, 1350910429, 2316985096, 2837142600, 3380570739, 3795046910]
y_single_intersect = [9972664, 20294656, 41922718, 41064394, 40447096, 41781102]
y_octree_intersect = [10004920, 17790538, 36348828, 33602618, 19114130, 40304108]
y_sah_intersect = [3477280, 5028902, 6058830, 6402304, 6727302, 6363846]
y_srm_intersect = [3223024, 4466718, 5306856, 5502500, 5704470, 5432970]

# Compute intersection-count reduction relative to brute force.
speedup_brute_intersect = [1.0]*len(x_intersect)
speedup_single_intersect = [y_brute_intersect[i]/y_single_intersect[i] for i in range(len(x_intersect))]
speedup_octree_intersect = [y_brute_intersect[i]/y_octree_intersect[i] for i in range(len(x_intersect))]
speedup_sah_intersect = [y_brute_intersect[i]/y_sah_intersect[i] for i in range(len(x_intersect))]
speedup_srm_intersect = [y_brute_intersect[i]/y_srm_intersect[i] for i in range(len(x_intersect))]
y_list_intersect = [speedup_brute_intersect, speedup_single_intersect, speedup_octree_intersect, speedup_sah_intersect, speedup_srm_intersect]

ax2.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8, zorder=-1)
ax2.axhline(y=1.0, color='#999999', linestyle='--', linewidth=1.2, alpha=0.6, zorder=0)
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

ax2.set_xlim(650, 3300)
ax2.set_ylim(-50, 800)
ax2.set_xticks(x_intersect)
ax2.set_xticklabels([str(v) for v in x_intersect])
yticks_intersect = [1, 100, 200, 300, 400, 500, 600, 700, 800]
ax2.set_yticks(yticks_intersect)
ax2.set_yticklabels([str(v) for v in yticks_intersect])
ax2.spines['bottom'].set_position(('data', -50))

ax2.set_xlabel('数量', fontsize=10)
ax2.set_ylabel('光线求交加速比 (C)', fontsize=10)
ax2.legend(loc='upper left', bbox_to_anchor=(0.02, 0.98))

fig.suptitle('隐式几何场景算法性能对比', fontsize=13, fontweight='bold', y=1.02)
plt.tight_layout()

plt.savefig('implicit_scene_performance_comparison.png', dpi=300, bbox_inches='tight', pad_inches=0.1)
plt.show()

print("=== 左图：隐式场景渲染时间加速比（保留4位小数）===")
print(f"物体个数: {x_render}")
print(f"Brute-force (基准): {[round(v,4) for v in speedup_brute_render]}")
print(f"Single-Level BVH: {[round(v,4) for v in speedup_single_render]}")
print(f"Octree BVH: {[round(v,4) for v in speedup_octree_render]}")
print(f"SAH-BVH: {[round(v,4) for v in speedup_sah_render]}")
print(f"SRM-BVH (Proposed): {[round(v,4) for v in speedup_srm_render]}")

print("\n=== 右图：隐式场景求交次数降低倍数（保留2位小数）===")
print(f"物体个数: {x_intersect}")
print(f"Brute-force (基准): {[round(v,2) for v in speedup_brute_intersect]}")
print(f"Single-Level BVH: {[round(v,2) for v in speedup_single_intersect]}")
print(f"Octree BVH: {[round(v,2) for v in speedup_octree_intersect]}")
print(f"SAH-BVH: {[round(v,2) for v in speedup_sah_intersect]}")
print(f"SRM-BVH (Proposed): {[round(v,2) for v in speedup_srm_intersect]}")