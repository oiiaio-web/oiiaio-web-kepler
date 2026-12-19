# oiiaio-web-kepler

**轨道计算器 / Orbital Mechanics Calculator**

A Python library for orbital mechanics calculations.

当前版本 / Current version：**1.6.1**

```python
import oiiaio_web_kepler as k
print(k.__version__)   # '1.6.1'
```

---

## 介绍 / Introduction

**中文：**
`oiiaio-web-kepler` 是一个用于计算轨道周期、引力、二体问题等轨道力学数据的 Python 库。

**English:**
`oiiaio-web-kepler` is a Python library for calculating orbital periods, gravitational forces, and two-body problem solutions.

---

## 安装 / Installation

**中文：**
使用 pip 安装：

**English:**
Install with pip:

```bash
pip install oiiaio-web-kepler
```

---

## 导入 / Import

**中文：**
安装后，在 Python 中导入并使用，注意是 `import oiiaio_web_kepler`

**English:**
After installation, import and use in Python. Note: `import oiiaio_web_kepler`

---

## 使用方法 / Usage

**中文：**
安装后，在 Python 中导入并使用。所有物理量均使用国际单位制（SI），每个参数的单位见下方注释。

**English:**
After installation, import and use in Python. All quantities use SI units; unit annotations are given in the comments below.

```python
import oiiaio_web_kepler as k

# ========== 引力 / Gravity ==========
# 参数：m1(kg), m2(kg), distance(m)
# 返回：力(N)
# Parameters: m1(kg), m2(kg), distance(m)
# Returns: force(N)
force = k.compute_gravity(5.972e24, 1000, 6371000)
print(f"引力 / Gravity: {force} N")


# ========== 轨道速度 / Orbital velocity ==========
# 参数：mass(kg) 中心天体质量, radius(m) 轨道半径
# 返回：速度(m/s)
# Parameters: mass(kg) central body mass, radius(m) orbital radius
# Returns: velocity(m/s)
v = k.orbital_velocity(5.972e24, 6800000)
print(f"轨道速度 / Orbital velocity: {v} m/s")


# ========== 霍曼转移（数字模式）/ Hohmann transfer (numeric) ==========
# 参数：r1(m) 起始轨道半径, r2(m) 目标轨道半径, mu(m³/s²) 引力常数G*M
# 返回：(delta_v1, delta_v2, total_delta_v, transfer_time)
#       delta_v1(m/s), delta_v2(m/s), total_delta_v(m/s), transfer_time(s)
# Parameters: r1(m), r2(m), mu(m^3/s^2)
# Returns: (delta_v1(m/s), delta_v2(m/s), total_delta_v(m/s), transfer_time(s))
result = k.hohmann_transfer(6371000, 42164000, 3.986e14)
print(f"霍曼转移 / Hohmann transfer: {result}")


# ========== 霍曼转移（星球名模式）/ Hohmann transfer (planet names) ==========
# 行星际转移：以太阳为中心天体，半径取两颗行星的轨道半长轴
# Interplanetary: heliocentric, radii = semi-major axes
result = k.hohmann_transfer('Earth', 'Mars')
print(f"地球→火星 / Earth to Mars: {result}")

# 卫星转移：第一颗星球为中心天体，起点为其表面，终点为卫星轨道半长轴
# Satellite transfer: first planet is the central body
result = k.hohmann_transfer('地球', '月球')
print(f"地球→月球 / Earth to Moon: {result}")


# ========== 开普勒第三定律 / Kepler's third law ==========
# 参数：a1(m), T1(s), a2(m), T2(s), 可选 tol（相对误差容限，默认 0.01）
# 返回：验证结果字符串(str)
# Parameters: a1(m), T1(s), a2(m), T2(s), optional tol (relative, default 0.01)
# Returns: verification result(str)
print(k.kepler_third_law(1.0, 1.0, 4.0, 8.0))
print(k.kepler_third_law(1.496e11, 3.1558e7, 2.279e11, 5.9354e7))  # 真实地球/火星数据


# ========== 轨道离心率 / Orbital eccentricity ==========
# 参数：v(m/s) 总速度, r(m) 距离, mu(m³/s²) 引力常数,
#       可选 v_radial(m/s) 径向速度分量（默认 0，即纯切向运动）
# 返回：离心率(float，无单位)
# Parameters: v(m/s), r(m), mu(m^3/s^2), optional v_radial(m/s), default 0
# Returns: eccentricity(float, dimensionless)
e = k.orbital_eccentricity(10000, 7000000, 3.986e14)
print(f"离心率 / Eccentricity: {e}")


# ========== 近远点距离 / Apsis distances ==========
# 参数：a(m) 半长轴, e(无单位) 离心率
# 返回：(r_periapsis(m), r_apoapsis(m))
# Parameters: a(m) semi-major axis, e(dimensionless) eccentricity
# Returns: (r_periapsis(m), r_apoapsis(m))
rp, ra = k.apsis_distances(7000000, 0.1)
print(f"近点 / Periapsis: {rp} m, 远点 / Apoapsis: {ra} m")


# ========== 拉格朗日点 / Lagrange point ==========
# 坐标系：原点为系统质心，x 轴由 m1 指向 m2
# Frame: origin at the barycenter, x axis from m1 to m2
# 参数：m1(kg), m2(kg), r(m) 两天体间距, point(int) 1~5
# 返回：(x(m), y(m))
# Parameters: m1(kg), m2(kg), r(m), point(int) 1~5
# Returns: (x(m), y(m))
x, y = k.lagrange_point(5.972e24, 7.342e22, 3.84e8, 4)
print(f"L4 位置 / L4 position: ({x} m, {y} m)")


# ========== 多体引力 / Multi-body gravity ==========
# 返回作用在第一个天体 bodies[0] 上的引力合力（其余天体对它的引力之和）
# Net force acting on bodies[0] due to all other bodies
# 参数：bodies(序列)，元素为 (mass(kg), x(m), y(m))；list / tuple / 生成器均可
# Parameters: sequence of (mass(kg), x(m), y(m)); list, tuple or generator
# 返回：(fx(N), fy(N))
# Returns: (fx(N), fy(N))
bodies = [
    (5.972e24, 0, 0),      # 地球 / Earth
    (7.342e22, 3.84e8, 0), # 月球 / Moon
]
fx, fy = k.multi_body_gravity(bodies)
print(f"合力 / Net force: ({fx} N, {fy} N)")


# ========== 星球信息 / Planet information ==========
# 参数：星球名（中英文均可）/ planet name (Chinese or English)
# 返回：包含半径(m)、质量(kg)、表面重力(m/s²)、逃逸速度(m/s)、
#       公转周期(s)、自转周期(s)、大气层高度(m)、海洋深度(m)的字符串
# Returns: a string with radius(m), mass(kg), surface gravity(m/s^2),
#          escape velocity(m/s), orbital period(s), rotation period(s),
#          atmosphere height(m), ocean depth(m)
print(k.planet_information("地球"))
print(k.ptmation("Mars"))


# ========== 版本更新信息 / Version info ==========
print(k.update_information("1.6.1"))
```

---

## 支持的星球 / Supported Planets

内置 10 个星球参数，支持中英文名称查询（英文不区分大小写，允许首尾空格）。
Built-in data for 10 planets; names are matched case-insensitively (English) with surrounding whitespace ignored.

| 中文名 | English | 半径 Radius (m) | 质量 Mass (kg) | 表面重力 Gravity (m/s²) | 逃逸速度 Escape Velocity (m/s) | 轨道半长轴 Semi-major Axis (m) |
|--------|---------|----------------|----------------|------------------------|-------------------------------|-------------------------------|
| 水星 | Mercury | 2,439,700 | 3.301e23 | 3.70 | 4,250 | 5.7909e10 |
| 金星 | Venus | 6,051,800 | 4.867e24 | 8.87 | 10,360 | 1.08209e11 |
| 地球 | Earth | 6,371,000 | 5.972e24 | 9.80 | 11,186 | 1.49598e11 |
| 火星 | Mars | 3,389,500 | 6.417e23 | 3.71 | 5,030 | 2.27939e11 |
| 木星 | Jupiter | 69,911,000 | 1.898e27 | 24.79 | 59,500 | 7.7857e11 |
| 土星 | Saturn | 58,232,000 | 5.683e26 | 10.44 | 35,500 | 1.43353e12 |
| 天王星 | Uranus | 25,362,000 | 8.681e25 | 8.87 | 21,300 | 2.87246e12 |
| 海王星 | Neptune | 24,622,000 | 1.024e26 | 11.15 | 23,500 | 4.49506e12 |
| 月球 | Moon | 1,737,400 | 7.342e22 | 1.62 | 2,380 | 3.844e8（地心 geocentric） |
| 太阳 | Sun | 696,340,000 | 1.989e30 | 274.00 | 617,700 | —（中心天体 central body） |

### 星球参数说明 / Planet Data Fields

| 字段 Field | 单位 Unit | 说明 Description |
|------------|-----------|------------------|
| 半径 Radius | 米 m | 星球赤道半径 / equatorial radius |
| 质量 Mass | 千克 kg | 星球总质量 / total mass |
| 表面重力 Surface Gravity | m/s² | 星球表面重力加速度 / surface gravitational acceleration |
| 逃逸速度 Escape Velocity | 米/秒 m/s | 脱离星球引力所需的最小速度 / minimum speed to escape gravity |
| 公转周期 Orbital Period | 秒 s | 绕太阳公转一周的时间，月球为地心公转；太阳为 0 / time to orbit the Sun (Moon: geocentric; Sun: 0) |
| 自转周期 Rotation Period | 秒 s | 自转一周的时间（恒星日） / sidereal rotation period |
| 大气层高度 Atmosphere Height | 米 m | 大气层厚度，0 表示无大气 / atmosphere thickness, 0 = none |
| 海洋深度 Ocean Depth | 米 m | 海洋深度，0 表示无海洋 / ocean depth, 0 = none |
| 轨道半长轴 Semi-major Axis | 米 m | 行星为日心半长轴，月球为地心半长轴 / heliocentric for planets, geocentric for the Moon |

### 约定 / Conventions

以下约定会影响返回值，升级前请确认：

1. **拉格朗日点**使用质心坐标系：原点为系统质心，x 轴由 m1 指向 m2，
   m1 在 `(-mu*r, 0)`，m2 在 `((1-mu)*r, 0)`，其中 `mu = m2/(m1+m2)`。
   L4/L5 因此恒满足「到两天体距离都等于 r」。
2. **多体引力**返回的是**作用在 `bodies[0]` 上**的合力，因此交换列表顺序会改变符号。
3. **霍曼转移（星球名模式）**：行星际用日心半长轴与太阳的 GM；`('Earth', 'Moon')`
   用地球的 GM，起点取地球表面、终点取月球轨道半长轴。太阳不能作为端点。
4. **轨道离心率**默认认为速度全部为切向分量；有径向速度时请传第四个参数 `v_radial`。

### 查询示例 / Query Example

```python
import oiiaio_web_kepler as k

# 中文名查询 / Query by Chinese name
print(k.planet_information("地球"))

# 英文名查询 / Query by English name
print(k.ptmation("Mars"))

# 支持所有 10 个星球 / All 10 planets are supported
print(k.ptmation("Sun"))
print(k.ptmation("月球"))
```

---

## 更新日志 / Changelog

<details>
<summary>点击查看完整的更新日志（Click to expand）</summary>

### [1.6.1] - 2026-12-19

#### 修复 / Fixed

**中文：**
- 修复 `hohmann_transfer()` 数字模式在 Python 3.12+ 直接抛 `SystemError: returned a result with an exception set`（`PyArg_ParseTuple("ss")` 试探失败后未清除异常）。现在按参数个数分派，数字模式全部可用。
- 修复星球名模式把「星球半径」当作「轨道半径」的问题：地球→火星曾给出 28 分钟的转移时间（转移轨道穿过地球内部）。行星际转移改用日心轨道半长轴与太阳的 GM，地球→火星现在为 5.59 km/s、258.8 天；`('Earth', 'Moon')` 走地心模式。
- 修复 `kepler_third_law()` 使用绝对误差阈值 1e-6 导致真实行星数据被判「验证失败」。改为相对误差，默认容限 1%，新增可选 `tol` 参数。
- 修复 `apsis_distances()` 接受负离心率并返回互换后的近/远点。现在要求 `0 <= e < 1`。
- 修复 `lagrange_point()` 参考系不一致：L4/L5 用质心系、L1/L2/L3 用 m1 中心系，且 L3 的牛顿迭代导数符号错误、离心项漏掉质心偏移。现统一为质心系；共线三点改为按两个引力奇点分三段的带夹逼二分法求解，同时修复了 `m2 > m1` 时牛顿法越界、导致 **L1 与 L3 返回同一个点** 的缺陷。
- 修复 `multi_body_gravity()`：结果随列表顺序翻转（语义不明）；只接受 `list`；元素为 `list` 或含非数值时抛 `SystemError`（旧 Python 上可能直接崩溃）。现接受任意序列，明确返回「作用在天体 0 上的合力」，非法输入抛 `ValueError`/`TypeError`。
- 补充 `__version__`、`G`、`__all__`；补齐 `update_information("1.6.1")`。
- `planet_information()` 英文名改为不区分大小写并忽略首尾空格，输出新增「轨道半长轴」。
- 所有函数补充 `NaN` / `inf` / 负质量等输入校验。

**English:**
- Fixed `hohmann_transfer()` numeric mode raising `SystemError: returned a result with an exception set` on Python 3.12+ (uncleared exception after a speculative `PyArg_ParseTuple("ss")`). Dispatch is now by argument count.
- Fixed planet-name mode using planetary *radii* as *orbit radii* (Earth→Mars previously reported a 28-minute transfer passing through Earth's interior). Interplanetary transfers now use heliocentric semi-major axes and the Sun's GM: Earth→Mars = 5.59 km/s, 258.8 days. `('Earth', 'Moon')` uses the geocentric mode.
- Fixed `kepler_third_law()` rejecting real planetary data because of an absolute `1e-6` threshold. Now relative error with a default 1% tolerance and an optional `tol` argument.
- Fixed `apsis_distances()` accepting negative eccentricity and returning swapped apsides. Now requires `0 <= e < 1`.
- Fixed inconsistent Lagrange frames (L4/L5 barycentric vs L1–L3 primary-centred), a sign error in the L3 Newton derivative, and a missing barycentre offset in the centrifugal term. All five points are now barycentric; the three collinear roots are solved by a bracketed bisection split at the two gravitational singularities, which also fixes L1 and L3 collapsing onto the same point when `m2 > m1`.
- Fixed `multi_body_gravity()`: order-dependent sign, `list`-only input, and `SystemError` (potential crash on older Pythons) for `list` elements or non-numeric values. Accepts any sequence, documents "net force on body 0", raises `ValueError`/`TypeError` on bad input.
- Added `__version__`, `G`, `__all__`, plus a `1.6.1` entry in `update_information()`.
- `planet_information()` now matches English names case-insensitively, trims whitespace, and reports the semi-major axis.
- Added `NaN` / `inf` / negative-mass validation across the API.

### [1.6.0] - 2026-10-17

#### 添加 / Added

**中文：**
- hohmann_transfer 支持直接输入星球名称（如 'Earth', 'Mars'），自动查数据库计算星际转移轨道。
- 所有函数补充中英双语 docstring，help() 可查看参数含义、单位和返回值格式。

**English:**
- hohmann_transfer now accepts planet names (e.g., 'Earth', 'Mars') and automatically computes interplanetary transfer orbits.
- Added bilingual (CN/EN) docstrings for all functions; help() now shows parameter meanings, units, and return formats.

### [1.5.0] - 2026-10-11

#### 添加 / Added

**中文：**
- 新增 `planet_information()` 函数，内置 10 个星球参数。
- 新增 `ptmation()` 短名，功能相同。
- 支持星球：水星、金星、地球、火星、木星、土星、天王星、海王星、月球、太阳。

**English:**
- Added `planet_information()` function with built-in data for 10 planets.
- Added `ptmation()` alias.
- Supported planets: Mercury, Venus, Earth, Mars, Jupiter, Saturn, Uranus, Neptune, Moon, Sun.

### [1.4.2] - 2026-10-11

#### 添加 / Added

**中文：**
- 新增 Python 3.15。

**English:**
- Added with Python 3.15.

### [1.4.1] - 2026-10-04

#### 添加 / Added

**中文：**
- 新增 macOS Intel（x86_64）预编译包。
- 新增 macOS Apple Silicon（arm64）预编译包。
- 新增 Linux aarch64 预编译包。
- 使用 GitHub Actions 自动编译全平台安装包。

**English:**
- Added prebuilt wheel for macOS Intel (x86_64).
- Added prebuilt wheel for macOS Apple Silicon (arm64).
- Added prebuilt wheel for Linux aarch64.
- Automated cross-platform builds with GitHub Actions.

### 🚀 [1.4.0] - 2026-09-25 · 史前大更新 · Prehistoric Mega Update

> **中文：这是 `oiiaio-web-kepler` 诞生以来最大的一次更新。一夜之间，它从一个“只会算引力和轨道速度”的小库，进化成了一个拥有 8 大物理模块的“航天模拟器引擎”。**
>
> **English: This is the biggest update since `oiiaio-web-kepler` was born. Overnight, it evolved from a library that could only calculate gravity and orbital velocity, into a "spaceflight simulator engine" with 8 major physics modules.**

#### 添加 / Added

**中文：**
- 新增 `kepler_third_law()` 函数，支持开普勒第三定律验证。
- 新增 `orbital_eccentricity()` 函数，支持轨道离心率计算。
- 新增 `apsis_distances()` 函数，支持最近/最远点距离计算。
- 新增 `lagrange_point()` 函数，支持 L1~L5 拉格朗日点计算。
- 新增 `multi_body_gravity()` 函数，支持多体引力合力计算。

**English:**
- Added `kepler_third_law()` function for Kepler's third law verification.
- Added `orbital_eccentricity()` function for orbital eccentricity calculation.
- Added `apsis_distances()` function for apsis distances calculation.
- Added `lagrange_point()` function for L1~L5 Lagrange point calculation.
- Added `multi_body_gravity()` function for multi-body gravity calculation.

#### 模块总览 / Module Overview

| 模块 | 功能 | 难度 |
|------|------|------|
| `compute_gravity` | 万有引力计算 | ⭐ |
| `orbital_velocity` | 轨道速度计算 | ⭐ |
| `hohmann_transfer` | 霍曼转移轨道 | ⭐⭐⭐ |
| `kepler_third_law` | 开普勒第三定律验证 | ⭐⭐ |
| `orbital_eccentricity` | 轨道离心率 | ⭐⭐⭐ |
| `apsis_distances` | 近远点距离 | ⭐ |
| `lagrange_point` | 拉格朗日点 L1~L5 | ⭐⭐⭐⭐⭐ |
| `multi_body_gravity` | 多体引力合力 | ⭐⭐⭐⭐ |

**从此，`oiiaio-web-kepler` 不再只是一个“计算器”，它是你的航天模拟器物理引擎。**

**From now on, `oiiaio-web-kepler` is no longer just a "calculator" — it's your spaceflight simulator physics engine.**

#### 修复 / Fixed

**中文：**
- 修正 `Homepage` 链接为项目仓库地址。

**English:**
- Fixed `Homepage` link to point to the project repository.

### [1.3.1] - 2026-09-12

#### 改进 / Improved

**中文：**
- 添加 `python_requires='>=3.8'`，明确 Python 版本要求。
- 添加 `classifiers`，完善 PyPI 页面分类。
- 添加 `project_urls`，指向 GitHub 仓库和 Issues。
- 优化 `setup.py`，支持 Linux 和 Windows 双平台编译。
- README 改用 `utf-8-sig` 读取，避免 BOM 影响。
- 修正 README 中 `update_information()` 示例版本号为 `1.3.1`。

**English:**
- Added `python_requires='>=3.8'` to specify Python version requirement.
- Added `classifiers` for PyPI page categorization.
- Added `project_urls` pointing to GitHub repository and Issues.
- Improved `setup.py` to support both Linux and Windows compilation.
- README now reads with `utf-8-sig` to avoid BOM issues.
- Fixed `update_information()` example version in README to `1.3.1`.

### [1.3.0] - 2026-09-11

#### 添加 / Added

**中文：**
- 新增 `hohmann_transfer()` 函数，支持霍曼转移轨道计算。
- 新增 `hohmann()` 别名，与 `hohmann_transfer()` 功能相同。

**English:**
- Added `hohmann_transfer()` function for Hohmann transfer orbit calculation.
- Added `hohmann()` alias, same function as `hohmann_transfer()`.

### [1.2.2] - 2026-09-11

#### 移除 / Removed

**中文：**
- 移除了 `play_desktop()` 功能，不再依赖 pygame-ce，纯轨道计算器。

**English:**
- Removed `play_desktop()` function, no longer depends on pygame-ce, pure orbital mechanics calculator.

### [1.2.1] - 2026-09-06

#### 添加 / Added

**中文：**
- 更新了 abi3 稳定接口，明确支持 Python 3.8~3.14 版本。

**English:**
- Updated abi3 stable interface, clearly supports Python 3.8~3.14 versions.

### [1.2.0.post1] - 2026-08-28

#### 修复 / Fixed

**中文：**
- 修复了 PyPI 页面显示更新日志的问题。

**English:**
- Fixed the issue of displaying changelog on the PyPI page.

### [1.2.0] - 2026-08-28

#### 发布 / Release

**中文：**
- 正式发布 1.2.0 版本。
- 修复了部分用户无法安装的 bug。

**English:**
- Officially released version 1.2.0.
- Fixed installation bugs for some users.

### [1.2.0rc1] - 2026-08-28

#### 添加 / Added

**中文：**
- 新增游戏模块，可打开自制桌面系统。

**English:**
- Added game module, can open custom desktop system.

### [1.2.0b1] - 2026-08-28

#### 添加 / Added

**中文：**
- Beta 测试版，使用 abi3 稳定接口，支持所有 Python 3.8+ 版本。

**English:**
- Beta version, uses abi3 stable interface, supports all Python 3.8+ versions.

### [1.2.0a2.post3] - 2026-08-28

#### 修复 / Fixed

**中文：**
- 修复必要 bug。

**English:**
- Fixed necessary bugs.

### [1.2.0a2.post2] - 2026-08-28

#### 修复 / Fixed

**中文：**
- 使用微软编译器（MSVC）重新编译，修复 DLL 依赖问题。

**English:**
- Recompiled with Microsoft compiler (MSVC), fixed DLL dependency issues.

### [1.2.0a2.post1] - 2026-08-28

#### 添加 / Added

**中文：**
- 使用 abi3 稳定接口，支持所有 Python 3.8+ 版本。

**English:**
- Uses abi3 stable interface, supports all Python 3.8+ versions.

### [1.2.0a2] - 2026-08-28

#### 添加 / Added

**中文：**
- 在 1.2.0a1 的基础上，增加了 abi3 稳定接口，支持所有 Python 3.8+ 版本。

**English:**
- Added abi3 stable interface on top of 1.2.0a1, supports all Python 3.8+ versions.

### [1.2.0a1] - 2026-08-28

#### 添加 / Added

**中文：**
- 首次使用 abi3 稳定接口，支持所有 Python 3.8+ 版本。

**English:**
- First use of abi3 stable interface, supports all Python 3.8+ versions.

### [1.1.5.post2] - 2026-08-28

#### 文档 / Documentation

**中文：**
- 更新了 Apache License 2.0 许可证中的版权信息。

**English:**
- Updated copyright information in the Apache License 2.0.

### [1.1.5.post1] - 2026-08-28

#### 修复 / Fixed

**中文：**
- 修正了 README 中 1.0.0 和 1.0.1 的发布日期。

**English:**
- Fixed the release dates of versions 1.0.0 and 1.0.1 in the README.

### [1.1.5] - 2026-08-28

#### 修复 / Fixed

**中文：**
- 修复了网页显示的 bug。

**English:**
- Fixed the webpage display bug.

### [1.1.4] - 2026-08-28

#### 添加 / Added

**中文：**
- 升级到新版本，新增功能。

**English:**
- Upgraded to new version, added new features.

### [1.1.3] - 2026-08-28

#### 修复 / Fixed

**中文：**
- 修复了 `update_information()` 功能中的编码错误。

**English:**
- Fixed encoding error in `update_information()` function.

### [1.1.2] - 2026-08-28

#### 文档 / Documentation

**中文：**
- 完善了项目描述，添加了安装和使用说明。

**English:**
- Improved project description, added installation and usage instructions.

### [1.1.1] - 2026-08-28

#### 添加 / Added

**中文：**
- 新增了 `update_information()` 功能，支持查询版本更新信息。
- 更新了许可证为 Apache License 2.0。

**English:**
- Added `update_information()` function to query version update information.
- Updated license to Apache License 2.0.

### [1.1.0] - 2026-08-28

#### 添加 / Added

**中文：**
- 新增了 `update_information()` 功能。

**English:**
- Added `update_information()` function.

### [1.0.1] - 2026-08-27

#### 文档 / Documentation

**中文：**
- 更新了 README，添加了项目描述。
- 更新了许可证为 MIT License。

**English:**
- Updated README, added project description.
- Updated license to MIT License.

### [1.0.0] - 2026-08-27

#### 添加 / Added

**中文：**
- 首次发布：支持计算引力和轨道速度。

**English:**
- Initial release with gravity and orbital velocity calculations.

</details>

---

## 许可证 / License

本项目采用 **Apache License 2.0**。

This project is licensed under the **Apache License 2.0**.

```text
                                 Apache License
                           Version 2.0, January 2004
                        http://www.apache.org/licenses/

   TERMS AND CONDITIONS FOR USE, REPRODUCTION, AND DISTRIBUTION

   1. Definitions.

      "License" shall mean the terms and conditions for use, reproduction,
      and distribution as defined by Sections 1 through 9 of this document.

      "Licensor" shall mean the copyright owner or entity authorized by
      the copyright owner that is granting the License.

      "Legal Entity" shall mean the union of the acting entity and all
      other entities that control, are controlled by, or are under common
      control with that entity. For the purposes of this definition,
      "control" means (i) the power, direct or indirect, to cause the
      direction or management of such entity, whether by contract or
      otherwise, or (ii) ownership of fifty percent (50%) or more of the
      outstanding shares, or (iii) beneficial ownership of such entity.

      "You" (or "Your") shall mean an individual or Legal Entity
      exercising permissions granted by this License.

      "Source" form shall mean the preferred form for making modifications,
      including but not limited to software source code, documentation
      source, and configuration files.

      "Object" form shall mean any form resulting from mechanical
      transformation or translation of a Source form, including but
      not limited to compiled object code, generated documentation,
      and conversions to other media types.

      "Work" shall mean the work of authorship, whether in Source or
      Object form, made available under the License, as indicated by a
      copyright notice that is included in or attached to the work
      (an example is provided in the Appendix below).

      "Derivative Works" shall mean any work, whether in Source or Object
      form, that is based on (or derived from) the Work and for which the
      editorial revisions, annotations, elaborations, or other modifications
      represent, as a whole, an original work of authorship. For the purposes
      of this License, Derivative Works shall not include works that remain
      separable from, or merely link (or bind by name) to the interfaces of,
      the Work and Derivative Works thereof.

      "Contribution" shall mean any work of authorship, including
      the original version of the Work and any modifications or additions
      to that Work or Derivative Works thereof, that is intentionally
      submitted to Licensor for inclusion in the Work by the copyright owner
      or by an individual or Legal Entity authorized to submit on behalf of
      the copyright owner. For the purposes of this definition, "submitted"
      means any form of electronic, verbal, or written communication sent
      to the Licensor or its representatives, including but not limited to
      communication on electronic mailing lists, source code control systems,
      and issue tracking systems that are managed by, or on behalf of, the
      Licensor for the purpose of discussing and improving the Work, but
      excluding communication that is conspicuously marked or otherwise
      designated in writing by the copyright owner as "Not a Contribution."

      "Contributor" shall mean Licensor and any individual or Legal Entity
      on behalf of whom a Contribution has been received by Licensor and
      subsequently incorporated within the Work.

   2. Grant of Copyright License. Subject to the terms and conditions of
      this License, each Contributor hereby grants to You a perpetual,
      worldwide, non-exclusive, no-charge, royalty-free, irrevocable
      copyright license to reproduce, prepare Derivative Works of,
      publicly display, publicly perform, sublicense, and distribute the
      Work and such Derivative Works in Source or Object form.

   3. Grant of Patent License. Subject to the terms and conditions of
      this License, each Contributor hereby grants to You a perpetual,
      worldwide, non-exclusive, no-charge, royalty-free, irrevocable
      (except as stated in this section) patent license to make, have made,
      use, offer to sell, sell, import, and otherwise transfer the Work,
      where such license applies only to those patent claims licensable
      by such Contributor that are necessarily infringed by their
      Contribution(s) alone or by combination of their Contribution(s)
      with the Work to which such Contribution(s) was submitted. If You
      institute patent litigation against any entity (including a
      cross-claim or counterclaim in a lawsuit) alleging that the Work
      or a Contribution incorporated within the Work constitutes direct
      or contributory patent infringement, then any patent licenses
      granted to You under this License for that Work shall terminate
      as of the date such litigation is filed.

   4. Redistribution. You may reproduce and distribute copies of the
      Work or Derivative Works thereof in any medium, with or without
      modifications, and in Source or Object form, provided that You
      meet the following conditions:

      (a) You must give any other recipients of the Work or
          Derivative Works a copy of this License; and

      (b) You must cause any modified files to carry prominent notices
          stating that You changed the files; and

      (c) You must retain, in the Source form of any Derivative Works
          that You distribute, all copyright, patent, trademark, and
          attribution notices from the Source form of the Work,
          excluding those notices that do not pertain to any part of
          the Derivative Works; and

      (d) If the Work includes a "NOTICE" text file as part of its
          distribution, then any Derivative Works that You distribute must
          include a readable copy of the attribution notices contained
          within such NOTICE file, excluding those notices that do not
          pertain to any part of the Derivative Works, in at least one
          of the following places: within a NOTICE text file distributed
          as part of the Derivative Works; within the Source form or
          documentation, if provided along with the Derivative Works; or,
          within a display generated by the Derivative Works, if and
          wherever such third-party notices normally appear. The contents
          of the NOTICE file are for informational purposes only and
          do not modify the License. You may add Your own attribution
          notices within Derivative Works that You distribute, alongside
          or as an addendum to the NOTICE text from the Work, provided
          that such additional attribution notices cannot be construed
          as modifying the License.

      You may add Your own copyright statement to Your modifications and
      may provide additional or different license terms and conditions
      for use, reproduction, or distribution of Your modifications, or
      for any such Derivative Works as a whole, provided Your use,
      reproduction, and distribution of the Work otherwise complies with
      the conditions stated in this License.

   5. Submission of Contributions. Unless You explicitly state otherwise,
      any Contribution intentionally submitted for inclusion in the Work
      by You to the Licensor shall be under the terms and conditions of
      this License, without any additional terms or conditions.
      Notwithstanding the above, nothing herein shall supersede or modify
      the terms of any separate license agreement you may have executed
      with Licensor regarding such Contributions.

   6. Trademarks. This License does not grant permission to use the trade
      names, trademarks, service marks, or product names of the Licensor,
      except as required for reasonable and customary use in describing the
      origin of the Work and reproducing the content of the NOTICE file.

   7. Disclaimer of Warranty. Unless required by applicable law or
      agreed to in writing, Licensor provides the Work (and each
      Contributor provides its Contributions) on an "AS IS" BASIS,
      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or
      implied, including, without limitation, any warranties or conditions
      of TITLE, NON-INFRINGEMENT, MERCHANTABILITY, or FITNESS FOR A
      PARTICULAR PURPOSE. You are solely responsible for determining the
      appropriateness of using or redistributing the Work and assume any
      risks associated with Your exercise of permissions under this License.

   8. Limitation of Liability. In no event and under no legal theory,
      whether in tort (including negligence), contract, or otherwise,
      unless required by applicable law (such as deliberate and grossly
      negligent acts) or agreed to in writing, shall any Contributor be
      liable to You for damages, including any direct, indirect, special,
      incidental, or consequential damages of any character arising as a
      result of this License or out of the use or inability to use the
      Work (including but not limited to damages for loss of goodwill,
      work stoppage, computer failure or malfunction, or any and all
      other commercial damages or losses), even if such Contributor
      has been advised of the possibility of such damages.

   9. Accepting Warranty or Additional Liability. While redistributing
      the Work or Derivative Works thereof, You may choose to offer,
      and charge a fee for, acceptance of support, warranty, indemnity,
      or other liability obligations. However, in accepting such
      obligations, You may act only on Your own behalf and on Your
      sole responsibility, not on behalf of any other Contributor,
      and only if You agree to indemnify, defend, and hold each
      Contributor harmless for any liability incurred by, or claims
      asserted against, such Contributor by reason of your accepting any
      such warranty or additional liability.

   END OF TERMS AND CONDITIONS

   APPENDIX: How to apply the Apache License to your work.

      To apply the Apache License to your work, attach the following
      boilerplate notice, with the fields enclosed by brackets "[]"
      replaced with your own identifying information. (Don't include
      the brackets!)  The text should be enclosed in the appropriate
      comment syntax for the file format. We also recommend that a
      file or class name and description of purpose be included on the
      same "printed page" as the copyright notice for easier
      identification within third-party archives.

   Copyright 2026 oiiaio-web

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

       http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.
```
