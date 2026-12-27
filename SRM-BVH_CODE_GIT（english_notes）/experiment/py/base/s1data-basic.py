# Implicit-scene rendering-time speedup relative to the unaccelerated baseline.

import matplotlib.pyplot as plt
import numpy as np

plt.rcParams.update({
    'font.family': ['SimHei', 'Arial'],  # Use a CJK-capable font for the Chinese figure labels.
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
    'savefig.dpi': 300,
    'axes.unicode_minus': False
})

# Measured render times.
x = [715, 1331, 2071, 2460, 2833, 3205]

y_brute = [28.2241, 58.7968, 105.8970, 133.2657, 169.2458, 200.8365]
y_single = [9.6942, 16.7944, 23.1658, 28.5492, 32.1071, 33.7667]
y_octree = [9.7450, 16.1879, 22.0727, 24.8790, 18.2442, 33.6479]
y_sah = [4.5357, 6.2608, 7.5016, 7.9768, 8.4996, 8.6076]
y_srm = [4.2493, 5.8290, 6.9210, 7.2646, 7.5796, 7.5667]

# Compute ratios relative to the brute-force baseline (baseline / method).
# Speedup S = T_baseline / T_method (larger values indicate better performance).
speedup_single = [y_brute[i]/y_single[i] for i in range(len(x))]
speedup_octree = [y_brute[i]/y_octree[i] for i in range(len(x))]
speedup_sah = [y_brute[i]/y_sah[i] for i in range(len(x))]
speedup_srm = [y_brute[i]/y_srm[i] for i in range(len(x))]
speedup_brute = [1.0]*len(x)  # Brute-force reference (ratio = 1).

y_list = [speedup_brute, speedup_single, speedup_octree, speedup_sah, speedup_srm]

labels = [
    'Brute-force (Baseline)', 
    'Single-Level BVH', 
    'Octree BVH', 
    'SAH-BVH', 
    'SRM-BVH (Proposed)'
]

colors = [
    '#003f5c',
    '#bc5090',
    '#ffa600',
    '#58508d',
    '#008080'
]

linestyles = [
    '-',
    '--',
    '-.',
    ':',
    (0, (5, 1))
]

markers = ['o', 's', '^', 'd', 'p']
marker_sizes = [7, 7, 7, 7, 8]
marker_edge_widths = [1.5, 1.5, 1.5, 1.5, 2.0]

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

ax.axhline(y=1.0, color='#999999', linestyle='--', linewidth=1.0, alpha=0.8)

ax.set_xlim(min(x)-50, max(x)+50)
ax.set_ylim(0, 30)
ax.set_yticks(np.arange(0, 31, 5))

ax.set_xlabel('物体数量', fontsize=10, fontweight='normal')
ax.set_ylabel('加速比 (×)', fontsize=10, fontweight='normal')

ax.set_title('隐式场景算法渲染加速比对比', 
             fontsize=11, fontweight='bold', pad=15)

ax.legend(loc='upper left', bbox_to_anchor=(0.02, 0.98))

ax.grid(True, axis='y', linestyle='--', alpha=0.2, color='#666666', linewidth=0.8)

plt.tight_layout()
plt.savefig('render_speedup_plot_cn.png', format='png', dpi=300, 
            bbox_inches='tight', pad_inches=0.1)
plt.show()

print("=== 加速比数据 ===")
print(f"物体个数: {x}")
print(f"Brute-force (基准): {[round(v,4) for v in speedup_brute]}")
print(f"Single-Level BVH: {[round(v,4) for v in speedup_single]}")
print(f"Octree BVH: {[round(v,4) for v in speedup_octree]}")
print(f"SAH-BVH: {[round(v,4) for v in speedup_sah]}")
print(f"SRM-BVH (Proposed): {[round(v,4) for v in speedup_srm]}")