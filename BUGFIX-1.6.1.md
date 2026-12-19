# oiiaio-web-kepler 1.6.1 缺陷审计与修复报告

- 审计对象：PyPI `oiiaio-web-kepler` **1.6.0** 源码包（`oiiaio_web_kepler.c`，单文件 C 扩展，29 KB）
- 交付内容：修复版 `oiiaio_web_kepler.c`、`setup.py`、`README.md`、`tests/test_kepler.py`、本地编译产物 `dist/oiiaio_web_kepler.pyd`
- **未上传**：没有发布到 PyPI，没有推送任何仓库，全部改动只在本地。

---

## 0. 先说一个容易踩的坑：桌面上那个 `oiiaio_web_kepler.pyd` 不是 1.6.0

`C:\Users\Admin\Desktop\oiiaio_web_kepler.pyd`（16 KB）实测：

| 检查项 | 结果 |
|---|---|
| 依赖的 Python DLL | `python38.dll`（**不是** abi3 / `python3.dll`） |
| 导出函数 | 只有 `compute_gravity`、`orbital_velocity`、`update_information` |
| 在 Python 3.15 下 | `ImportError: DLL load failed` |
| 在 Python 3.8 下 | 可导入，但 `hohmann_transfer` 等**全部不存在** |

也就是说它是 **v1.1.x 时期的旧构建**，只能跑在 3.8 上。如果它被当成 1.6.0 发出去，用户会直接报“函数不存在”。本报告的所有测试都基于重新编译的 1.6.0 源码，而不是这个文件。

---

## 1. 缺陷总表

严重度：**P0** 崩溃 / 功能完全不可用，**P1** 物理结果错误，**P2** 误判与校验缺失，**P3** 体验与文档。

| # | 级别 | 函数 | 现象（实测 1.6.0） | 根因 | 状态 |
|---|------|------|--------------------|------|------|
| 1 | P0 | `hohmann_transfer(数字)` | `SystemError: returned a result with an exception set`，数字模式在 3.12+ **完全不可用** | 先用 `PyArg_ParseTuple("ss")` 试探，失败后未 `PyErr_Clear()` 就继续解析 `"ddd"` 并返回结果 | 已修复 |
| 2 | P0 | `multi_body_gravity` | 元素传 `list`、或含非数值 → `SystemError`；旧 Python（≤3.11）上 `PyTuple_GetItem` 对 list 返回 NULL 后 `PyFloat_AsDouble(NULL)` 可能**直接段错误** | 未做类型检查，未检查 `PyFloat_AsDouble` 的错误 | 已修复 |
| 3 | P1 | `hohmann_transfer('Earth','Mars')` | 返回 `(-1317.85, -1546.05, 2863.90, 1696.49 s)`，**转移时间 28.3 分钟**，转移轨道半长轴 4.88e6 m **小于地球半径 6.371e6 m**（轨道穿过地球内部） | 行星际转移用「星球半径」当「轨道半径」 | 已修复 |
| 4 | P1 | `hohmann_transfer('地球','月球')` | `(-2731.75, -3840.82, 6572.57, 1284.53 s)`，21 分钟到月球 | 同上：把月球半径 1737 km 当目标轨道半径 | 已修复 |
| 5 | P1 | `lagrange_point` | L1/L2/L3 用 m1 中心系，L4/L5 用质心系；两者差 `mu*r` = 4 728 km。L3 的牛顿导数符号错误，离心项漏掉质心偏移 | 参考系混用 + 公式推导错误 | 已修复 |
| 6 | P1 | `lagrange_point`（m2 > m1） | L1 与 L3 返回**同一个点**，牛顿法越过奇点跳到相邻区间的根 | 无区间约束的牛顿迭代 | 已修复（改为区间二分） |
| 7 | P1 | `multi_body_gravity` | 结果随输入顺序翻转：`[地球, 月球]` 给 +1.98e20，`[月球, 地球]` 给 −1.98e20；3 体时给 3.606e22（既不是任何天体的受力，也不是合力） | 对所有 i<j 单向累加，语义未定义 | 已修复（明确为「作用在天体 0 上」） |
| 8 | P2 | `kepler_third_law` | 真实地球/火星数据被判**验证失败**（误差 1.58e-4） | 绝对误差阈值 1e-6，且量纲相关 | 已修复（相对误差，默认 1%，可传 `tol`） |
| 9 | P2 | `apsis_distances` | `e = -0.5` 返回 `(10.5e6, 3.5e6)`，近点在远点之外 | 只挡了 `e >= 1`，未挡 `e < 0` | 已修复 |
| 10 | P2 | 模块 | 没有 `__version__`，`k.__version__` → `AttributeError` | 初始化时未注册 | 已修复（另加 `G`、`__all__`） |
| 11 | P2 | `planet_information` | `"earth"`、`" 地球 "` 都报「未知星球」 | 严格 `strcmp` | 已修复（英文忽略大小写 + 去首尾空白） |
| 12 | P2 | `setup.py` | `bdist_wheel.py_limited_api = "cp314"`：打出的 wheel 在 **3.8~3.13 全部装不上**；且未固定 `Py_LIMITED_API`，在 3.15 上构建会把限制 API 定到 3.15，二进制回不到 3.8 | 打包配置错误 | 已修复（`cp38` + `define_macros`） |
| 13 | P3 | 全体 | 无 `NaN` / `inf` / 负质量校验；文档未说明多体引力语义、拉格朗日参考系、离心率的切向假设 | — | 已修复 |
| 14 | P3 | 数据 | 缺「轨道半长轴」，这正是 #3 的成因 | — | 已补（行星日心、月球地心） |

---

## 2. 关键缺陷详解

### 2.1 P0：数字模式在 Python 3.12+ 直接崩掉（#1）

```c
if (PyArg_ParseTuple(args, "ss", &planet1, &planet2)) {   /* 失败，已设置 TypeError */
    ...
} else if (PyArg_ParseTuple(args, "ddd", &r1, &r2, &mu)) { /* 成功，但异常仍挂着 */
    ...
}
return Py_BuildValue("(dddd)", ...);   /* 返回非 NULL 且异常已设置 → SystemError */
```

`PyArg_ParseTuple` 失败**不会**自动清除异常。CPython 3.12 起 `_Py_CheckFunctionResult` 对「有返回值却带着异常」直接抛 `SystemError`。复现：

```python
>>> k.hohmann_transfer(6371000, 42164000, 3.986e14)
SystemError: <built-in function hohmann_transfer> returned a result with an exception set
```

顺带一个错误类型错乱：`hohmann_transfer(-1, 2, 3)` 报的是「支持两种调用方式」的 `TypeError`，而不是 `ValueError: r1 必须为正`。

**修复**：按 `PyTuple_Size(args)` 分派，2 个参数走星球名、3 个参数走数值，非法时 `PyErr_Clear()` 后给出明确的 `TypeError`。参数类型不对时不再留下悬挂异常。

### 2.2 P1：星球名模式的霍曼转移算的是「穿地球」

原实现：

```c
r1 = radius1;   /* 地球半径 6 371 km */
r2 = radius2;   /* 火星半径 3 390 km */
mu = G * mass1; /* 地球 GM */
```

于是「地球→火星」变成一条**以地球为中心、从地表下到 3 390 km** 的下降轨道——3 390 km 在地球内部。转移时间 `π√(a³/μ)` 只有 1 696 s。

**修复**（新增 `semi_major` 字段）：

| 调用 | 语义 | 结果 |
|---|---|---|
| `('Earth','Mars')` | 日心转移，μ = 太阳 GM，r 取两颗行星轨道半长轴 | 2 945.1 + 2 649.3 = **5 594.4 m/s**，**258.8 天**（实际任务 ≈5.6 km/s / 259 天） |
| `('Earth','Moon')` | 地心转移，μ = 地球 GM，起点地球表面，终点月球轨道半长轴 | 3 184.7 + 834.4 = **4 019.1 m/s**，**4.97 天** |
| `('Earth','Sun')` | 太阳不能当端点 | `ValueError` |
| `('Moon','Earth')` | 卫星不能当出发天体 | `ValueError` |

### 2.3 P1：拉格朗日点参考系混用（#5、#6）

旧版同一函数里：

- L1 实测 `x = 325 634 610`（m1 中心系，即距地球中心的距离）
- L4 实测 `x = 187 336 423 = r(0.5 − μ)`（**质心系**）

两者相差 `μr = 4 728 000 m`。用户把 L1 和 L4 画在同一张图上，位置就错了 4 728 km。

L3 分支的导数还写错了符号（`-2m2/r2³` 应为 `+2m2/r2³`），并且离心项用了 `x·ω²` 而不是 `(x − x_bary)·ω²`。

更隐蔽的是 #6：m2 > m1（如 `m1=1e20, m2=9e20`）时，L3 的初始猜值在 m1 左侧，牛顿步会**跨过 m1 的奇点**收敛到中间的 L1 根，导致 `lagrange_point(...,1)` 与 `lagrange_point(...,3)` 返回同一个数（实测都是 −609 035 110）。

**修复**：统一到质心系（文档已声明），把实轴按两个奇点分成三段，每段内用**带夹逼的二分法**求唯一根，不再依赖初值和导数：

| 点 | 1.6.0 | 1.6.1 | 说明 |
|---|---|---|---|
| L1 | 325 634 610（m1 系） | **321 386 472** | 距地球 326 114 km，与文献一致 |
| L2 | 447 811 691（m1 系） | **443 773 303** | |
| L3 | −382 829 355（m1 系，公式有误） | **−385 943 119** | 距地球 381 215 km |
| L4/L5 | (187 336 423, ±332 553 755) | 不变 | 恒满足到两天体距离都等于 r |

归一化残差全部 ≤ 1.3e-15（机器精度）。

### 2.4 P1：多体引力的语义是空的（#7）

旧实现对每一对 `(i, j), i<j` 加一个「从 i 指向 j」的力。由牛顿第三定律，真正的内力和恒为 0；而单向累加既不等于任何天体的受力，又依赖输入顺序：

```
[地球, 月球]              -> +1.98e20
[月球, 地球]              -> -1.98e20      ← 同一个物理系统，符号相反
[地球, 月球, 太阳]        -> +3.606e22     ← 无物理意义
```

**修复**：定义为「**作用在 `bodies[0]` 上的合力**」（函数名 + 文档同步）。两天体时数值与旧版完全一致（地球受月球引力 1.98462e20 N），三天体时给出真实值 3.562e22 N（月球 + 太阳对地球的合力）。同时支持 list / tuple / 生成器 / 元素为 list，非法输入抛 `ValueError` / `TypeError` 而不是 `SystemError`。

### 2.5 P2：开普勒第三定律误判真实数据（#8）

```
kepler_third_law(1.496e11, 3.1558e7, 2.279e11, 5.9354e7)
1.6.0: ❌ 验证失败！误差 1.58e-04 过大
1.6.1: ✅ 通过！相对误差 0.056%（容限 1.000%）
```

旧版用绝对误差 `|T1²/T2² − a1³/a2³| < 1e-6`，与轨道尺度强相关，真实行星数据（含四舍五入）几乎必然超出。改为**相对误差** `|lhs − rhs| / rhs`，默认容限 1%，并新增可选参数 `tol`。

### 2.6 P2：近远点距离接受负离心率（#9）

`apsis_distances(7e6, -0.5)` → `(10.5e6, 3.5e6)`，近点大于远点。文档写的是 `0 <= e < 1`，代码只挡了上界。已补下界。

### 2.7 P2：打包配置打不出能用的 wheel（#12）

```python
options={'bdist_wheel': {'py_limited_api': 'cp314'}}
```

wheel 名会变成 `...-cp314-abi3-...`，而 abi3 只向后兼容，等于**放弃 3.8~3.13**。同时 `py_limited_api=True` 在 3.15 上构建会把 `Py_LIMITED_API` 定成 3.15，二进制回不到 3.8。修复：`define_macros=[("Py_LIMITED_API", "0x03080000")]` + `py_limited_api: "cp38"`。

**实测**：同一份 `.pyd` 在 CPython **3.8.9** 和 **3.15.1** 下都能 `import` 并算出相同结果。

---

## 3. 兼容性影响（升级前请确认）

| 变化 | 影响 |
|---|---|
| `hohmann_transfer('星球','星球')` 数值全变 | **破坏性**。旧值无物理意义；需要旧语义请用数字模式 |
| `lagrange_point` L1/L2/L3 平移 `−μr` | 数值变化（L4/L5 不变）。坐标系仍是文档所说的质心系 |
| `multi_body_gravity` 语义定为「天体 0 受力」 | 两天体结果不变；三天体及以上结果变化；顺序现在有明确含义 |
| `apsis_distances(e<0)` 由返回改为抛错 | 仅影响非法输入 |
| `kepler_third_law` 默认容限改为相对 1% | 之前被误判为失败的正确数据现在通过 |
| `planet_information` 多一行「轨道半长轴」 | 若你按行号解析输出需要调整 |
| `hohmann_transfer('Earth','Sun')` 抛 `ValueError` | 太阳不再被当成普通端点 |
| 新增 `k.__version__` / `k.G` / `k.__all__` | 纯增量 |
| `ptmation`、`hohmann` 别名 | **保留不变** |

---

## 4. 验证方式与结果

| 项目 | 方法 | 结果 |
|---|---|---|
| 数值正确性 | `verify.py`：33 项与解析式/独立算法对照（霍曼闭式解、拉格朗日点独立二分、轨道正演反查离心率、斜向引力分量） | **33 / 33 通过**，误差 ≤ 1.5e-16 |
| 回归测试 | `tests/test_kepler.py`（unittest，每条 bug 一个用例） | **40 / 40 通过** |
| 跨版本 | 同一 `.pyd` 在 CPython 3.8.9 与 3.15.1 导入并计算 | 通过，结果一致 |
| 引用计数 | `getrefcount` 前后各 20 万次调用 | 不变（无泄漏） |
| 性能 | `planet_information` 30 万次 | 9.7 µs/次 |
| 极端质量比 | m2/m1 = 0.011、9、100 三组，L1/L2/L3 三根互异 | 通过，残差 ≤1.3e-15 |

经典校核值（可直接对照教科书）：

```
LEO(200 km) -> GEO : 2 456.7 + 1 478.0 = 3 934.7 m/s，18 927.7 s（5.26 h）
Earth -> Mars      : 2 945.1 + 2 649.3 = 5 594.4 m/s，258.8 d
Earth-Moon L1      : 距地球 326 114 km（质心系 x = +321 386 km）
```

---

## 5. 未改动 / 仍存在的已知限制

1. **星球数据本身未改**：金星大气高度 250 km、各气态行星“大气层高度”等都是约定值，不具严格物理意义，但已按文档语义保留。
2. **`ptmation` 这个名字**很怪（`planet_information` 的缩写方式不直观），但它是已公开的别名，保留以免破坏兼容。
3. **月球公转周期是地心值**（27.32 天），而其它行星是日心值；已在表格注释中标明，未改数值。
4. **`orbital_eccentricity` 只能给出离心率大小**，不含轨道面/近点幅角方向；有径向速度时必须显式传 `v_radial`。这是 API 形态决定的，已在 docstring 与 README 写明。
5. **只在 Windows + MSVC 验证过**。Linux/macOS 用的是同一份标准 C11 代码（`cbrt`、`isfinite`、`snprintf` 均为 C99/C11），但未在 GCC/Clang 上实测，建议发布前在 CI 上跑一遍。
6. **许可与作者信息未改**。

---

## 6. 构建与测试

```bat
:: Windows / MSVC（本次验证方式，Py_LIMITED_API 固定 3.8）
cl /nologo /LD /O2 /std:c11 /utf-8 /DPy_LIMITED_API=0x03080000 ^
   /I"C:\Program Files\Python315\include" oiiaio_web_kepler.c ^
   /link /LIBPATH:"C:\Program Files\Python315\libs" python3.lib ^
   /OUT:oiiaio_web_kepler.pyd
```

```bash
# 标准方式（任意平台）
pip install .                 # 或 python setup.py build_ext --inplace
python -m unittest discover -s tests -v
```

```bash
# 出包（注意现在是 cp38-abi3，一个 wheel 覆盖 3.8~3.15）
python -m build --wheel
```

## 7. 文件清单

| 文件 | 说明 |
|---|---|
| `oiiaio_web_kepler.c` | 修复后的完整源码（1.6.1） |
| `setup.py` | 修正版本号、`Py_LIMITED_API`、wheel tag |
| `README.md` | 增补 1.6.1 更新日志、半长轴列、约定说明、示例同步 |
| `tests/test_kepler.py` | 40 条回归测试 |
| `verify.py` | 33 项独立数值对照脚本 |
| `dist/oiiaio_web_kepler.pyd` | 本地编译产物（abi3，3.8~3.15 通用，Windows x64） |
