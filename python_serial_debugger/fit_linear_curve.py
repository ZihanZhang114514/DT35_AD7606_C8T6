"""Fit the DT35 voltage-distance data and export a calibration figure."""

from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.gridspec import GridSpec
from matplotlib.ticker import FuncFormatter, MultipleLocator

CSV_PATH = Path(__file__).with_name("data.csv")
OUT_PATH = Path(__file__).with_name("fit_result.png")

data = np.genfromtxt(
    CSV_PATH,
    delimiter=",",
    skip_header=1,
    encoding="utf-8",
    usecols=(0, 1),
)
distance = data[:, 0]
voltage = data[:, 1]
n = len(distance)

# Least-squares line: V = a * d + b
a, b = np.polyfit(distance, voltage, 1)
voltage_fit = a * distance + b
residual = voltage - voltage_fit
rmse = np.sqrt(np.mean(residual**2))
ss_res = np.sum(residual**2)
ss_tot = np.sum((voltage - voltage.mean()) ** 2)
r2 = 1.0 - ss_res / ss_tot
max_abs_residual = np.max(np.abs(residual))

# Optional quadratic check reported in the console.
qa, qb, qc = np.polyfit(distance, voltage, 2)
quad_residual = voltage - (qa * distance**2 + qb * distance + qc)
quad_rmse = np.sqrt(np.mean(quad_residual**2))

plt.rcParams.update(
    {
        "font.sans-serif": ["Microsoft YaHei", "DengXian", "SimHei", "DejaVu Sans"],
        "axes.unicode_minus": False,
        "figure.facecolor": "white",
        "axes.facecolor": "white",
        "axes.edgecolor": "#b7c0cc",
        "axes.labelcolor": "#25313f",
        "xtick.color": "#4a5563",
        "ytick.color": "#4a5563",
        "text.color": "#1f2933",
    }
)

blue = "#1f4e79"
orange = "#e8590c"
grid_color = "#d8dee7"

fig = plt.figure(figsize=(12.6, 8.2), dpi=180)
gs = GridSpec(
    2,
    1,
    figure=fig,
    height_ratios=(3.15, 1.12),
    hspace=0.10,
    left=0.075,
    right=0.975,
    top=0.885,
    bottom=0.095,
)
ax = fig.add_subplot(gs[0])
ax_res = fig.add_subplot(gs[1], sharex=ax)

# Main calibration plot
ax.set_axisbelow(True)
ax.grid(True, which="major", color=grid_color, linewidth=0.85, alpha=0.72)
ax.scatter(
    distance,
    voltage,
    s=42,
    color=blue,
    edgecolors="white",
    linewidths=1.0,
    zorder=4,
    label=f"实测数据（n = {n}）",
)
d_line = np.linspace(0, 1550, 500)
ax.plot(
    d_line,
    a * d_line + b,
    color=orange,
    linewidth=2.3,
    zorder=3,
    label="最小二乘拟合直线",
)

ax.set_xlim(-15, 1565)
ax.set_ylim(-110, 1600)
ax.xaxis.set_major_locator(MultipleLocator(150))
ax.yaxis.set_major_locator(MultipleLocator(200))
ax.xaxis.set_major_formatter(FuncFormatter(lambda value, _: f"{value:.0f}"))
ax.yaxis.set_major_formatter(FuncFormatter(lambda value, _: f"{value:.0f}"))
ax.set_ylabel("电压 V / mV", fontsize=13, labelpad=9)
ax.tick_params(axis="both", labelsize=10.5, length=3.5)
ax.tick_params(axis="x", labelbottom=False)

ax.set_title(
    "DT35 电压–距离标定曲线",
    fontsize=22,
    fontweight="bold",
    pad=18,
    color="#17212b",
)
ax.text(
    0.0,
    1.014,
    "30 个实测点  ·  距离 50–1500 mm  ·  电压 4.8–1455.6 mV",
    transform=ax.transAxes,
    fontsize=10.5,
    color="#5a6675",
    va="bottom",
)

info_text = (
    "线性拟合结果\n"
    f"V(d) = {a:.6f}·d − {abs(b):.6f}\n"
    f"R² = {r2:.6f}     RMSE = {rmse:.3f} mV\n"
    f"最大绝对残差 = {max_abs_residual:.3f} mV"
)
ax.text(
    0.025,
    0.965,
    info_text,
    transform=ax.transAxes,
    ha="left",
    va="top",
    fontsize=11.5,
    linespacing=1.45,
    color="#24313f",
    bbox={
        "boxstyle": "round,pad=0.65",
        "facecolor": "white",
        "edgecolor": "#c5ced9",
        "linewidth": 0.9,
        "alpha": 0.96,
    },
    zorder=6,
)

legend = ax.legend(
    loc="lower right",
    frameon=True,
    fontsize=10.5,
    borderpad=0.7,
    handlelength=1.7,
    handletextpad=0.7,
    labelspacing=0.5,
)
legend.get_frame().set_facecolor("white")
legend.get_frame().set_edgecolor("#c5ced9")
legend.get_frame().set_linewidth(0.9)
legend.get_frame().set_alpha(0.96)
legend.set_zorder(6)

for spine in ax.spines.values():
    spine.set_linewidth(0.9)
for spine in ax_res.spines.values():
    spine.set_linewidth(0.9)

# Residual plot
ax_res.set_axisbelow(True)
ax_res.grid(True, which="major", color=grid_color, linewidth=0.75, alpha=0.65)
ax_res.axhline(0, color="#68727e", linewidth=0.9, zorder=1)
ax_res.fill_between(
    [0, 1550],
    -rmse,
    rmse,
    color="#74a7cc",
    alpha=0.13,
    linewidth=0,
    zorder=0,
    label=f"±RMSE（±{rmse:.3f} mV）",
)
ax_res.vlines(distance, 0, residual, color="#9eb3c9", linewidth=1.1, zorder=2)
ax_res.scatter(
    distance,
    residual,
    s=30,
    color=blue,
    edgecolors="white",
    linewidths=0.7,
    zorder=3,
)
ax_res.set_ylim(-5.7, 5.7)
ax_res.set_xlim(-15, 1565)
ax_res.yaxis.set_major_locator(MultipleLocator(2))
ax_res.set_ylabel("残差 / mV", fontsize=11, labelpad=8)
ax_res.set_xlabel("距离 d / mm", fontsize=13, labelpad=8)
ax_res.tick_params(axis="both", labelsize=10, length=3.5)
ax_res.xaxis.set_major_locator(MultipleLocator(150))
ax_res.xaxis.set_major_formatter(FuncFormatter(lambda value, _: f"{value:.0f}"))
ax_res.text(
    0.0,
    1.025,
    "拟合残差  V实测 − V拟合",
    transform=ax_res.transAxes,
    fontsize=11,
    color="#3c4754",
    va="bottom",
)
res_legend = ax_res.legend(
    loc="upper right",
    frameon=False,
    fontsize=9.5,
    handlelength=1.1,
    borderpad=0.0,
)
res_legend.set_zorder(5)

fig.savefig(OUT_PATH, dpi=200, facecolor="white")
plt.close(fig)

print(f"a = {a:.10f} mV/mm")
print(f"b = {b:.10f} mV")
print(f"R^2 = {r2:.10f}")
print(f"RMSE = {rmse:.6f} mV")
print(f"MAE = {np.mean(np.abs(residual)):.6f} mV")
print(f"max |residual| = {max_abs_residual:.6f} mV")
print(f"inverse: d = {1 / a:.10f} * V + {-b / a:.10f} mm")
print(
    "quadratic: "
    f"V = {qa:.12e} d^2 + {qb:.10f} d + {qc:.10f}, RMSE = {quad_rmse:.6f} mV"
)
print(f"saved: {OUT_PATH}")
