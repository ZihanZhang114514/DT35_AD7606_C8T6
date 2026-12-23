# DT35 电压—距离拟合脚本使用说明

本文说明 `fit_linear_curve.py` 的用途、数据格式、运行方法和常见修改方式。

## 1. 脚本功能

`fit_linear_curve.py` 会完成以下工作：

1. 读取 `data.csv` 中的距离和电压数据；
2. 用最小二乘法拟合直线 `V = a × d + b`；
3. 在命令行输出斜率、截距、R²、RMSE、MAE、最大残差等结果；
4. 生成一张包含“拟合直线”和“残差图”的 PNG 图片 `fit_result.png`。

脚本只进行线性拟合并绘图。命令行还会额外打印一次二次拟合的对比结果，但图片中画的是线性拟合。

## 2. 文件说明

脚本默认使用同目录下的文件：

```text
python_serial_debugger/
├─ data.csv                         ← 输入数据
├─ fit_linear_curve.py              ← 拟合与绘图脚本
├─ fit_result.png                   ← 运行后生成的结果图
└─ fit_linear_curve_使用说明.md     ← 本文档
```

- `fit_linear_curve.py`：主程序，不要修改文件名；
- `data.csv`：距离—电压数据；
- `fit_result.png`：每次运行都会被重新生成并覆盖；
- 本文档：使用说明。

## 3. 环境要求

需要 Python 3 以及以下两个库：

- `numpy`：读取数据、最小二乘拟合；
- `matplotlib`：绘制图像。

本机可用的 Python 是：

```text
D:\Python_3.11.9\python.exe
```

该环境已经包含 `numpy` 和 `matplotlib`。不需要安装 `pandas`、`scipy`、`pyserial` 等其他库。

可以先检查环境是否正常：

```powershell
D:\Python_3.11.9\python.exe -c "import numpy, matplotlib; print('OK')"
```

如果显示 `OK`，说明环境可用。如果缺少库，可执行：

```powershell
D:\Python_3.11.9\python.exe -m pip install numpy matplotlib
```

## 4. 输入数据格式

`data.csv` 必须满足以下要求。

### 4.1 列的含义

| 列 | 含义 | 单位 |
|---|---|---|
| 第 1 列 | 距离 | mm |
| 第 2 列 | 电压 | mV |

默认就是**第一列距离、第二列电压**，与当前 `data.csv` 一致。程序中的对应代码为：

```python
distance = data[:, 0]
voltage = data[:, 1]
```

`data[:, 0]` 表示第 1 列，`data[:, 1]` 表示第 2 列。如果以后列顺序变化，修改这两个数字即可。

### 4.2 文件要求

- 使用逗号 `,` 分隔；
- 文件编码为 UTF-8；
- 第一行是表头，脚本会跳过，表头写中文或英文都可以；
- 距离和电压必须是纯数字，不能带 `mm`、`mV` 等单位；
- 不能有空的单元格或缺失数据；
- 脚本只读取前两列，多余列会被忽略。

示例：

```csv
距离（mm）,电压（mV）
50,4.8
100,51.8
150,103.2
200,153.2
```

当前 `data.csv` 共 30 行数据，距离范围 50～1500 mm，电压范围 4.8～1455.6 mV。

## 5. 运行方法

### 方法一：命令行运行（推荐）

1. 打开 PowerShell；
2. 进入脚本所在目录；
3. 执行脚本。

```powershell
cd "E:\STM_projects\HAL\DT35_AD7606_C8T6\python_serial_debugger"
D:\Python_3.11.9\python.exe .\fit_linear_curve.py
```

也可以使用单个命令：

```powershell
D:\Python_3.11.9\python.exe "E:\STM_projects\HAL\DT35_AD7606_C8T6\python_serial_debugger\fit_linear_curve.py"
```

如果系统中 `python` 命令已经指向正确环境，也可以直接写：

```powershell
python .\fit_linear_curve.py
```

### 方法二：在 PyCharm 中运行

1. 用 PyCharm 打开 `python_serial_debugger` 文件夹；
2. 在 `File → Settings → Project → Python Interpreter` 中选择包含 `numpy` 和 `matplotlib` 的解释器，例如 `D:\Python_3.11.9\python.exe`；
3. 在左侧文件列表中右键 `fit_linear_curve.py`；
4. 选择 `Run 'fit_linear_curve'`。

运行结果会显示在 PyCharm 的 Run 窗口中，图片仍会保存为同目录下的 `fit_result.png`。

> 注意：脚本使用了 `matplotlib.use("Agg")`，所以运行时**不会弹出绘图窗口**，而是直接把图片保存成 PNG。请打开 `fit_result.png` 查看图像。

## 6. 运行结果

脚本运行后，命令行会输出类似以下内容：

```text
a = 1.0041548387 mV/mm
b = -46.3466666667 mV
R^2 = 0.9999848765
RMSE = 1.690009 mV
MAE = 1.338179 mV
max |residual| = 4.285591 mV
inverse: d = 0.9958623525 * V + 46.1549004994 mm
quadratic: V = -2.695455267758e-06 d^2 + 1.0083327944 d + -47.4607881773, RMSE = 1.628780 mV
saved: E:\STM_projects\HAL\DT35_AD7606_C8T6\python_serial_debugger\fit_result.png
```

各项含义如下：

| 输出 | 含义 |
|---|---|
| `a` | 直线斜率，单位 mV/mm |
| `b` | 直线截距，单位 mV |
| `R^2` | 拟合优度，越接近 1 表示线性关系越好 |
| `RMSE` | 均方根误差，单位 mV |
| `MAE` | 平均绝对误差，单位 mV |
| `max \|residual\|` | 最大绝对残差，单位 mV |
| `inverse` | 由电压反算距离的公式 |
| `quadratic` | 二次拟合的对比结果，仅供判断是否需要二次项 |
| `saved` | 生成的图片路径 |

根据当前数据得到的拟合公式为：

```text
V(d) = 1.0041548 × d - 46.3467       （V：mV，d：mm）

d(V) = 0.9958624 × V + 46.1549      （d：mm，V：mV）
```

其中：

- `V(d)` 用于“已知距离，估算电压”；
- `d(V)` 用于“已知电压，反算距离”；
- 拟合范围是 50～1500 mm；
- 截距 `-46.3467 mV` 是拟合得到的数学截距，不代表 0 mm 处的真实传感器输出，不要在标定范围外随意外推。

生成的图片如下：

![DT35 电压—距离拟合结果](fit_result.png)

图片上半部分是实测点和拟合直线，下半部分是每个测点的残差；残差图可以直观看到各点偏离拟合直线的程度。

## 7. 修改数据文件或输出路径

### 7.1 默认行为

默认读取脚本同目录下的 `data.csv`，并把图片保存为脚本同目录下的 `fit_result.png`，对应代码位于脚本开头：

```python
CSV_PATH = Path(__file__).with_name("data.csv")
OUT_PATH = Path(__file__).with_name("fit_result.png")
```

`Path(__file__).with_name(...)` 的意思是“取脚本所在目录下的某个文件”。因此只要把 `data.csv` 和脚本放在同一个文件夹，就**不需要修改任何路径**。

### 7.2 改用其他位置的 CSV

如果 CSV 不在脚本旁边，把 `CSV_PATH` 改成绝对路径：

```python
CSV_PATH = Path(r"E:\你的数据目录\data.csv")
```

Windows 路径建议使用 `r"..."` 原始字符串，避免反斜杠转义问题。

### 7.3 修改输出图片路径

例如希望保存到桌面：

```python
OUT_PATH = Path(r"C:\Users\你的用户名\Desktop\fit_result.png")
```

也可改成相对脚本目录的子文件夹路径，但需要确保目标文件夹已存在。

## 8. 常见修改

脚本中与数据读取有关的代码如下：

```python
data = np.genfromtxt(
    CSV_PATH,
    delimiter=",",
    skip_header=1,
    encoding="utf-8",
    usecols=(0, 1),
)
distance = data[:, 0]
voltage = data[:, 1]
```

### 8.1 CSV 没有表头

把 `skip_header=1` 改成 `skip_header=0`：

```python
data = np.genfromtxt(
    CSV_PATH,
    delimiter=",",
    skip_header=0,
    encoding="utf-8",
    usecols=(0, 1),
)
```

### 8.2 CSV 不是逗号分隔

- 分号分隔：`delimiter=";"`
- 制表符分隔：`delimiter="\t"`
- 空格分隔：`delimiter=None`（按任意空白字符分隔）

### 8.3 第一列、第二列的位置互换

例如第一列是电压、第二列是距离时：

```python
distance = data[:, 1]
voltage = data[:, 0]
```

### 8.4 CSV 不是 UTF-8 编码

如果用 Excel 保存后出现 `UnicodeDecodeError`，可把 `encoding="utf-8"` 改成 `encoding="gbk"`，或者重新另存为“CSV UTF-8（逗号分隔）”。

### 8.5 图中坐标范围或副标题不对

当前脚本里的图形范围、直线起止点和副标题是按这组数据手动设置的，例如：

```python
d_line = np.linspace(0, 1550, 500)
ax.set_xlim(-15, 1565)
ax.set_ylim(-110, 1600)
```

以及图中的文字：

```text
30 个实测点  ·  距离 50–1500 mm  ·  电压 4.8–1455.6 mV
```

如果换用距离范围差别很大的数据，数值计算仍然正确，但图片可能显示不全，标题中的点数/范围也不会自动更新。此时需要同步修改这些数值和文字，或按新数据重新调整绘图参数。

## 9. 在单片机中使用拟合结果

如果要在 STM32 等单片机中直接使用这组系数，可写成：

```c
float dt35_voltage_mV(float distance_mm)
{
    return 1.0041548f * distance_mm - 46.3467f;
}

float dt35_distance_mm(float voltage_mV)
{
    return 0.9958624f * voltage_mV + 46.1549f;
}
```

注意：

- `distance_mm` 的有效范围按标定数据取 50～1500 mm；
- 拟合系数是四舍五入后的值，需要更高精度时以脚本输出为准；
- 实际使用时建议再加限幅和异常值处理。

## 10. 常见问题

| 现象 | 可能原因 | 解决方法 |
|---|---|---|
| `ModuleNotFoundError: No module named 'numpy'` | 当前 Python 环境没装 numpy，或解释器选错 | 使用 `D:\Python_3.11.9\python.exe`，或安装 numpy |
| `ModuleNotFoundError: No module named 'matplotlib'` | 当前 Python 环境没装 matplotlib | 执行 `python -m pip install matplotlib` |
| `FileNotFoundError: data.csv` | CSV 不在脚本目录，或文件名不一致 | 放同目录，或修改 `CSV_PATH` |
| `UnicodeDecodeError` | CSV 编码不是 UTF-8 | 改存为 CSV UTF-8，或把编码改为 `gbk` |
| `ValueError: could not convert string to float` | 单元格含单位、空值或文本 | 清理 CSV，确保只有数字 |
| 没有弹出图窗 | 脚本使用 Agg 后端，设计为静默保存 | 直接打开 `fit_result.png` |
| 图片中文显示为方框 | 系统缺少中文字体 | 安装微软雅黑/黑体，或修改脚本中的字体列表 |
| 图被截断或范围不对 | 图形范围是按当前数据写死的 | 修改 `xlim`、`ylim`、`d_line` 和副标题 |

## 11. 备注

- 当前拟合采用带截距的最小二乘线性模型：`V = a × d + b`；
- 二次拟合的 RMSE 只从 1.690 mV 降到 1.629 mV，提升很小，因此日常使用建议保留线性公式；
- 脚本的全部输出都只依赖 `data.csv` 和上述代码，不会修改原始 CSV 文件；
- 每次运行都会覆盖 `fit_result.png`。
