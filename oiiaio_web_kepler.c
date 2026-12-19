/*
 * oiiaio-web-kepler 1.6.1
 * 轨道力学计算器 / Orbital Mechanics Calculator
 *
 * 1.6.1 修复清单见 BUGFIX-1.6.1.md
 */
#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#define strcasecmp_ascii _stricmp
#else
#define strcasecmp_ascii strcasecmp
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define KEPLER_VERSION "1.6.1"

/* 万有引力常数 / gravitational constant (CODATA 2018) */
static const double G_CONST = 6.67430e-11;

/* ========== 星球数据库 / Planet database ========== */

typedef struct {
    const char *name_cn;
    const char *name_en;
    double radius;             /* 赤道半径 m */
    double mass;               /* 质量 kg */
    double gravity;            /* 表面重力 m/s^2 */
    double escape_velocity;    /* 逃逸速度 m/s */
    double semi_major;         /* 轨道半长轴 m（行星：日心；月球：地心） */
    double orbital_period;     /* 公转周期 s（月球为地心公转） */
    double rotation_period;    /* 自转周期 s（恒星日） */
    double atmosphere_height;  /* 大气层高度 m，0 = 无 */
    double ocean_depth;        /* 海洋深度 m，0 = 无 */
    int parent;                /* 中心天体索引，-1 = 绕太阳 */
} PlanetInfo;

enum { P_MERCURY, P_VENUS, P_EARTH, P_MARS, P_JUPITER,
       P_SATURN, P_URANUS, P_NEPTUNE, P_MOON, P_SUN };

static const PlanetInfo PLANETS[] = {
    {"水星", "Mercury", 2439700, 3.301e23, 3.7, 4250,
     5.7909e10, 7600521, 5067000, 0, 0, -1},
    {"金星", "Venus", 6051800, 4.867e24, 8.87, 10360,
     1.08209e11, 19414146, 20997000, 250000, 0, -1},
    {"地球", "Earth", 6371000, 5.972e24, 9.8, 11186,
     1.49598e11, 31558149, 86164, 100000, 5000, -1},
    {"火星", "Mars", 3389500, 6.417e23, 3.71, 5030,
     2.27939e11, 59354294, 88642, 100000, 0, -1},
    {"木星", "Jupiter", 69911000, 1.898e27, 24.79, 59500,
     7.7857e11, 374335776, 35730, 500000, 0, -1},
    {"土星", "Saturn", 58232000, 5.683e26, 10.44, 35500,
     1.43353e12, 929596608, 38360, 600000, 0, -1},
    {"天王星", "Uranus", 25362000, 8.681e25, 8.87, 21300,
     2.87246e12, 2651486400, 62064, 300000, 0, -1},
    {"海王星", "Neptune", 24622000, 1.024e26, 11.15, 23500,
     4.49506e12, 5197910400, 57996, 300000, 0, -1},
    {"月球", "Moon", 1737400, 7.342e22, 1.62, 2380,
     3.844e8, 2360591, 2360591, 0, 0, P_EARTH},
    {"太阳", "Sun", 696340000, 1.989e30, 274.0, 617700,
     0.0, 0.0, 2192832, 0, 0, -1},
};

#define PLANET_COUNT ((int)(sizeof(PLANETS) / sizeof(PLANETS[0])))

/* 去掉首尾空白（就地改写副本）/ trim in place */
static void trim_copy(char *dst, size_t dst_size, const char *src) {
    size_t n;
    if (dst_size == 0) return;
    while (*src == ' ' || *src == '\t' || *src == '\r' || *src == '\n') src++;
    n = strlen(src);
    while (n > 0 && (src[n - 1] == ' ' || src[n - 1] == '\t' ||
                     src[n - 1] == '\r' || src[n - 1] == '\n')) n--;
    if (n >= dst_size) n = dst_size - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

/* 按中英文名查找星球；返回索引，未找到返回 -1 */
static int find_planet(const char *name) {
    char key[64];
    int i;
    trim_copy(key, sizeof(key), name);
    if (key[0] == '\0') return -1;
    for (i = 0; i < PLANET_COUNT; i++) {
        if (strcmp(key, PLANETS[i].name_cn) == 0) return i;
        if (strcasecmp_ascii(key, PLANETS[i].name_en) == 0) return i;
    }
    return -1;
}

/* 取星球数据；成功 1，失败 0 */
static int get_planet_data(const char *planet_name, double *out_mass, double *out_radius) {
    int idx = find_planet(planet_name);
    if (idx < 0) return 0;
    *out_mass = PLANETS[idx].mass;
    *out_radius = PLANETS[idx].radius;
    return 1;
}

/* ========== 基础物理 / Basic physics ========== */

static PyObject *compute_gravity(PyObject *self, PyObject *args) {
    double m1, m2, distance, force;
    if (!PyArg_ParseTuple(args, "ddd", &m1, &m2, &distance)) return NULL;
    if (!isfinite(m1) || !isfinite(m2) || !isfinite(distance)) {
        PyErr_SetString(PyExc_ValueError, "参数必须为有限数值 / parameters must be finite");
        return NULL;
    }
    if (m1 < 0 || m2 < 0) {
        PyErr_SetString(PyExc_ValueError, "质量不能为负 / mass must be non-negative");
        return NULL;
    }
    if (distance <= 0) {
        PyErr_SetString(PyExc_ValueError, "距离必须为正 / distance must be positive");
        return NULL;
    }
    force = G_CONST * m1 * m2 / (distance * distance);
    return Py_BuildValue("d", force);
}

static PyObject *orbital_velocity(PyObject *self, PyObject *args) {
    double mass, radius, v;
    if (!PyArg_ParseTuple(args, "dd", &mass, &radius)) return NULL;
    if (!isfinite(mass) || !isfinite(radius)) {
        PyErr_SetString(PyExc_ValueError, "参数必须为有限数值 / parameters must be finite");
        return NULL;
    }
    if (mass < 0) {
        PyErr_SetString(PyExc_ValueError, "中心天体质量不能为负 / mass must be non-negative");
        return NULL;
    }
    if (radius <= 0) {
        PyErr_SetString(PyExc_ValueError, "轨道半径必须为正 / radius must be positive");
        return NULL;
    }
    v = sqrt(G_CONST * mass / radius);
    return Py_BuildValue("d", v);
}

/* ========== 霍曼转移 / Hohmann transfer ========== */

static PyObject *hohmann_core(double r1, double r2, double mu) {
    double a_transfer, v1, v2, v_circular1, v_circular2;
    double delta_v1, delta_v2, total_delta_v, transfer_time;

    if (!isfinite(r1) || !isfinite(r2) || !isfinite(mu)) {
        PyErr_SetString(PyExc_ValueError, "参数必须为有限数值 / parameters must be finite");
        return NULL;
    }
    if (r1 <= 0 || r2 <= 0 || mu <= 0) {
        PyErr_SetString(PyExc_ValueError,
                        "r1、r2、mu 必须为正 / r1, r2, mu must be positive");
        return NULL;
    }

    a_transfer = (r1 + r2) / 2.0;
    v1 = sqrt(mu * (2.0 / r1 - 1.0 / a_transfer));
    v2 = sqrt(mu * (2.0 / r2 - 1.0 / a_transfer));
    v_circular1 = sqrt(mu / r1);
    v_circular2 = sqrt(mu / r2);
    delta_v1 = v1 - v_circular1;
    delta_v2 = v_circular2 - v2;
    total_delta_v = fabs(delta_v1) + fabs(delta_v2);
    transfer_time = M_PI * sqrt(a_transfer * a_transfer * a_transfer / mu);

    return Py_BuildValue("(dddd)", delta_v1, delta_v2, total_delta_v, transfer_time);
}

static PyObject *hohmann_planets(PyObject *a1, PyObject *a2) {
    PyObject *b1 = NULL;
    PyObject *b2 = NULL;
    PyObject *ret = NULL;
    const char *n1;
    const char *n2;
    int i1, i2;
    double r1, r2, mu;

    if (!PyUnicode_Check(a1) || !PyUnicode_Check(a2)) {
        PyErr_SetString(PyExc_TypeError,
                        "星球名模式需要两个字符串 / planet mode requires two strings");
        return NULL;
    }
    b1 = PyUnicode_AsUTF8String(a1);
    if (b1 == NULL) goto done;
    b2 = PyUnicode_AsUTF8String(a2);
    if (b2 == NULL) goto done;
    n1 = PyBytes_AsString(b1);
    n2 = PyBytes_AsString(b2);
    if (n1 == NULL || n2 == NULL) goto done;

    i1 = find_planet(n1);
    i2 = find_planet(n2);
    if (i1 < 0) {
        PyErr_SetString(PyExc_ValueError, "未知的第一颗星球！ / Unknown first planet!");
        goto done;
    }
    if (i2 < 0) {
        PyErr_SetString(PyExc_ValueError, "未知的第二颗星球！ / Unknown second planet!");
        goto done;
    }
    if (i1 == P_SUN) {
        PyErr_SetString(PyExc_ValueError,
                        "太阳不能作为出发天体 / Sun cannot be the departure body");
        goto done;
    }
    if (i2 == P_SUN) {
        PyErr_SetString(PyExc_ValueError,
                        "太阳不能作为目标天体 / Sun cannot be the target body");
        goto done;
    }

    if (i2 == i1) {
        /* 同一星球：零转移 / same body: trivial transfer */
        ret = Py_BuildValue("(dddd)", 0.0, 0.0, 0.0, 0.0);
        goto done;
    }

    if (PLANETS[i2].parent == i1) {
        /*
         * 卫星转移：以第一颗星球为中心天体。
         * 起点取中心天体表面，终点取卫星轨道半长轴。
         * Moon transfer: first planet is the central body.
         */
        r1 = PLANETS[i1].radius;
        r2 = PLANETS[i2].semi_major;
        mu = G_CONST * PLANETS[i1].mass;
    } else if (PLANETS[i1].parent >= 0) {
        PyErr_SetString(PyExc_ValueError,
                        "卫星不能作为出发天体，请以它的中心天体为起点 / "
                        "a satellite cannot be the departure body");
        goto done;
    } else {
        /*
         * 行星际转移：以太阳为中心天体，半径取各自轨道半长轴。
         * Interplanetary transfer: heliocentric, radii = semi-major axes.
         */
        r1 = PLANETS[i1].semi_major;
        r2 = PLANETS[i2].semi_major;
        mu = G_CONST * PLANETS[P_SUN].mass;
    }

    ret = hohmann_core(r1, r2, mu);

done:
    Py_XDECREF(b1);
    Py_XDECREF(b2);
    return ret;
}

static PyObject *hohmann_transfer(PyObject *self, PyObject *args) {
    Py_ssize_t nargs = PyTuple_Size(args);
    int ok;

    if (nargs < 0) return NULL;

    if (nargs == 2) {
        return hohmann_planets(PyTuple_GetItem(args, 0), PyTuple_GetItem(args, 1));
    }
    if (nargs == 3) {
        double r1, r2, mu;
        ok = PyArg_ParseTuple(args, "ddd", &r1, &r2, &mu);
        if (!ok) {
            PyErr_Clear();
            PyErr_SetString(PyExc_TypeError,
                            "hohmann_transfer 支持两种调用方式 / supports two forms:\n"
                            "  1) hohmann_transfer(r1_m, r2_m, mu_m3_s2)\n"
                            "  2) hohmann_transfer('Earth', 'Mars')");
            return NULL;
        }
        return hohmann_core(r1, r2, mu);
    }

    PyErr_SetString(PyExc_TypeError,
                    "hohmann_transfer 支持两种调用方式 / supports two forms:\n"
                    "  1) hohmann_transfer(r1_m, r2_m, mu_m3_s2)\n"
                    "  2) hohmann_transfer('Earth', 'Mars')");
    return NULL;
}

/* ========== 轨道分析 / Orbital analysis ========== */

static PyObject *kepler_third_law(PyObject *self, PyObject *args) {
    double a1, T1, a2, T2, tol = 1e-2;
    double lhs, rhs, rel;
    char result[512];
    char pct[32];
    char tolpct[32];

    if (!PyArg_ParseTuple(args, "dddd|d", &a1, &T1, &a2, &T2, &tol)) return NULL;
    if (!isfinite(a1) || !isfinite(T1) || !isfinite(a2) || !isfinite(T2) || !isfinite(tol)) {
        PyErr_SetString(PyExc_ValueError, "参数必须为有限数值 / parameters must be finite");
        return NULL;
    }
    if (a1 <= 0 || a2 <= 0 || T1 <= 0 || T2 <= 0) {
        PyErr_SetString(PyExc_ValueError,
                        "所有参数必须为正 / all parameters must be positive");
        return NULL;
    }
    if (tol <= 0) {
        PyErr_SetString(PyExc_ValueError,
                        "tol 必须为正的相对误差容限 / tol must be a positive relative tolerance");
        return NULL;
    }

    /* 两组参数完全相同则无可比性 / identical input is meaningless */
    if (a1 == a2 && T1 == T2) {
        PyErr_SetString(PyExc_ValueError,
                        "两组参数完全相同，无法验证 / identical inputs cannot be verified");
        return NULL;
    }

    /*
     * 用比值形式避免大数溢出：(T1/T2)^2 与 (a1/a2)^3 的相对偏差。
     * Use ratio form to avoid overflow, compare relative deviation.
     */
    lhs = (T1 * T1) / (T2 * T2);
    rhs = (a1 * a1 * a1) / (a2 * a2 * a2);
    rel = fabs(lhs - rhs) / rhs;

    snprintf(pct, sizeof(pct), "%.3f%%", rel * 100.0);
    snprintf(tolpct, sizeof(tolpct), "%.3f%%", tol * 100.0);

    if (rel <= tol) {
        snprintf(result, sizeof(result),
                 "✅ 开普勒第三定律验证通过！相对误差 %s（容限 %s）"
                 " | ✅ Kepler's third law verified! Relative error %s (tolerance %s)",
                 pct, tolpct, pct, tolpct);
    } else {
        snprintf(result, sizeof(result),
                 "❌ 开普勒第三定律验证失败！相对误差 %s 超出容限 %s"
                 " | ❌ Kepler's third law verification failed! Relative error %s exceeds tolerance %s",
                 pct, tolpct, pct, tolpct);
    }
    return Py_BuildValue("s", result);
}

static PyObject *orbital_eccentricity(PyObject *self, PyObject *args) {
    double v, r, mu, v_radial = 0.0;
    double v2, vt2, vt, epsilon, h, inner, e;

    if (!PyArg_ParseTuple(args, "ddd|d", &v, &r, &mu, &v_radial)) return NULL;
    if (!isfinite(v) || !isfinite(r) || !isfinite(mu) || !isfinite(v_radial)) {
        PyErr_SetString(PyExc_ValueError, "参数必须为有限数值 / parameters must be finite");
        return NULL;
    }
    if (r <= 0 || mu <= 0) {
        PyErr_SetString(PyExc_ValueError,
                        "r 与 mu 必须为正 / r and mu must be positive");
        return NULL;
    }
    if (v < 0) {
        PyErr_SetString(PyExc_ValueError, "速度不能为负 / speed must be non-negative");
        return NULL;
    }
    if (fabs(v_radial) > v) {
        PyErr_SetString(PyExc_ValueError,
                        "径向速度不能超过总速度 / radial speed cannot exceed total speed");
        return NULL;
    }

    v2 = v * v;
    vt2 = v2 - v_radial * v_radial;   /* 切向速度平方 / tangential speed squared */
    vt = sqrt(vt2);
    epsilon = v2 / 2.0 - mu / r;      /* 比轨道能 / specific orbital energy */
    h = r * vt;                       /* 比角动量 / specific angular momentum */

    inner = 1.0 + (2.0 * epsilon * h * h) / (mu * mu);
    if (inner < 0.0) inner = 0.0;     /* 数值噪声保护 / numerical floor */
    e = sqrt(inner);
    return Py_BuildValue("d", e);
}

static PyObject *apsis_distances(PyObject *self, PyObject *args) {
    double a, e, r_p, r_a;
    if (!PyArg_ParseTuple(args, "dd", &a, &e)) return NULL;
    if (!isfinite(a) || !isfinite(e)) {
        PyErr_SetString(PyExc_ValueError, "参数必须为有限数值 / parameters must be finite");
        return NULL;
    }
    if (a <= 0) {
        PyErr_SetString(PyExc_ValueError, "半长轴必须为正 / a must be positive");
        return NULL;
    }
    if (e < 0.0 || e >= 1.0) {
        PyErr_SetString(PyExc_ValueError,
                        "e 必须满足 0 <= e < 1 / e must satisfy 0 <= e < 1");
        return NULL;
    }
    r_p = a * (1.0 - e);
    r_a = a * (1.0 + e);
    return Py_BuildValue("(dd)", r_p, r_a);
}

/*
 * 共线平衡方程（质心系）：
 *   F(x) = -m1*(x-x1)/|x-x1|^3 - m2*(x-x2)/|x-x2|^3 + x*omega^2
 * 其中 x1 = -mu*r，x2 = (1-mu)*r，omega^2 = (m1+m2)/r^3。
 * 两个奇点把实轴分成三段，每段内 F 严格单调且恰有一个零点：
 *   (-inf, x1) -> L3，(x1, x2) -> L1，(x2, +inf) -> L2
 */
static double collinear_residual(double x, double m1, double m2,
                                 double x1, double x2, double omega2) {
    double d1 = x - x1;
    double d2 = x - x2;
    return -m1 * d1 / (d1 * d1 * fabs(d1))
           - m2 * d2 / (d2 * d2 * fabs(d2))
           + x * omega2;
}

/* 在区间 [lo, hi] 内二分求根（要求两端异号）/ bisection on a bracketed root */
static int bisect_root(double *out, double lo, double hi, double m1, double m2,
                       double x1, double x2, double omega2) {
    double flo = collinear_residual(lo, m1, m2, x1, x2, omega2);
    double fhi = collinear_residual(hi, m1, m2, x1, x2, omega2);
    int i;

    if ((flo > 0.0) == (fhi > 0.0)) return 0;

    for (i = 0; i < 300; i++) {
        double mid = 0.5 * (lo + hi);
        double fm = collinear_residual(mid, m1, m2, x1, x2, omega2);
        if (mid == lo || mid == hi) break;      /* 已达浮点精度 */
        if ((fm > 0.0) == (flo > 0.0)) {
            lo = mid;
            flo = fm;
        } else {
            hi = mid;
        }
    }
    *out = 0.5 * (lo + hi);
    return 1;
}

static PyObject *lagrange_point(PyObject *self, PyObject *args) {
    double m1, m2, r, mu_ratio, x, y;
    int point;
    int found;

    if (!PyArg_ParseTuple(args, "dddi", &m1, &m2, &r, &point)) return NULL;
    if (!isfinite(m1) || !isfinite(m2) || !isfinite(r)) {
        PyErr_SetString(PyExc_ValueError, "参数必须为有限数值 / parameters must be finite");
        return NULL;
    }
    if (m1 <= 0 || m2 <= 0 || r <= 0) {
        PyErr_SetString(PyExc_ValueError,
                        "m1、m2、r 必须为正 / m1, m2, r must be positive");
        return NULL;
    }
    if (point < 1 || point > 5) {
        PyErr_SetString(PyExc_ValueError,
                        "point 必须是 1、2、3、4、5 / point must be 1, 2, 3, 4 or 5");
        return NULL;
    }

    mu_ratio = m2 / (m1 + m2);

    if (point == 4 || point == 5) {
        /* 等边三角形顶点 / equilateral triangle apex */
        x = r * (0.5 - mu_ratio);
        y = r * sqrt(3.0) / 2.0;
        if (point == 5) y = -y;
        return Py_BuildValue("(d,d)", x, y);
    }

    {
        double x1 = -mu_ratio * r;            /* m1 位置 */
        double x2 = (1.0 - mu_ratio) * r;     /* m2 位置 */
        double omega2 = (m1 + m2) / (r * r * r);
        double delta = 1e-12 * r;             /* 避开奇点 */
        double lo, hi;
        int k;

        if (point == 1) {
            found = bisect_root(&x, x1 + delta, x2 - delta, m1, m2, x1, x2, omega2);
        } else if (point == 2) {
            lo = x2 + delta;
            hi = x2 + 2.0 * r;
            found = bisect_root(&x, lo, hi, m1, m2, x1, x2, omega2);
            for (k = 0; k < 60 && !found; k++) {
                hi = x2 + (hi - x2) * 2.0;
                found = bisect_root(&x, lo, hi, m1, m2, x1, x2, omega2);
            }
        } else {
            hi = x1 - delta;
            lo = x1 - 2.0 * r;
            found = bisect_root(&x, lo, hi, m1, m2, x1, x2, omega2);
            for (k = 0; k < 60 && !found; k++) {
                lo = x1 - (x1 - lo) * 2.0;
                found = bisect_root(&x, lo, hi, m1, m2, x1, x2, omega2);
            }
        }

        if (!found) {
            PyErr_SetString(PyExc_RuntimeError,
                            "拉格朗日点求解未收敛 / Lagrange point solver did not converge");
            return NULL;
        }
    }

    return Py_BuildValue("(d,d)", x, 0.0);
}

/* 解析一个 (mass, x, y) 三元组 / parse one (mass, x, y) triple */
static int get_body(PyObject *body, double *m, double *px, double *py) {
    PyObject *trip;
    PyObject *item;
    Py_ssize_t size;
    int ok = 0;

    trip = PySequence_Fast(body,
                           "每个天体必须是 (mass, x, y) 三元组 / "
                           "each body must be a (mass, x, y) triple");
    if (trip == NULL) return 0;

    size = PySequence_Size(trip);
    if (size < 0) goto done;
    if (size != 3) {
        PyErr_SetString(PyExc_ValueError,
                        "每个天体必须恰好有 3 个元素 / each body must have exactly 3 items");
        goto done;
    }

    item = PySequence_GetItem(trip, 0);
    if (item == NULL) goto done;
    *m = PyFloat_AsDouble(item);
    Py_DECREF(item);
    if (PyErr_Occurred()) goto done;

    item = PySequence_GetItem(trip, 1);
    if (item == NULL) goto done;
    *px = PyFloat_AsDouble(item);
    Py_DECREF(item);
    if (PyErr_Occurred()) goto done;

    item = PySequence_GetItem(trip, 2);
    if (item == NULL) goto done;
    *py = PyFloat_AsDouble(item);
    Py_DECREF(item);
    if (PyErr_Occurred()) goto done;

    ok = 1;
done:
    Py_DECREF(trip);
    return ok;
}

static PyObject *multi_body_gravity(PyObject *self, PyObject *args) {
    PyObject *seq;
    PyObject *fast;
    PyObject *body;
    Py_ssize_t n, j;
    double m0, x0, y0, fx = 0.0, fy = 0.0;
    double *mass = NULL;
    double *xs = NULL;
    double *ys = NULL;

    if (!PyArg_ParseTuple(args, "O", &seq)) return NULL;
    fast = PySequence_Fast(seq,
                           "bodies 必须是 (mass, x, y) 的序列 / "
                           "bodies must be a sequence of (mass, x, y)");
    if (fast == NULL) return NULL;

    n = PySequence_Size(fast);
    if (n < 0) goto done;
    if (n <= 1) {
        Py_DECREF(fast);
        return Py_BuildValue("(dd)", 0.0, 0.0);
    }

    mass = (double *)PyMem_Malloc((size_t)n * sizeof(double));
    xs = (double *)PyMem_Malloc((size_t)n * sizeof(double));
    ys = (double *)PyMem_Malloc((size_t)n * sizeof(double));
    if (mass == NULL || xs == NULL || ys == NULL) {
        PyErr_NoMemory();
        goto done;
    }

    for (j = 0; j < n; j++) {
        body = PySequence_GetItem(fast, j);
        if (body == NULL) goto done;
        if (!get_body(body, &mass[j], &xs[j], &ys[j])) {
            Py_DECREF(body);
            goto done;
        }
        Py_DECREF(body);
        if (!isfinite(mass[j]) || !isfinite(xs[j]) || !isfinite(ys[j])) {
            PyErr_SetString(PyExc_ValueError,
                            "天体参数必须为有限数值 / body values must be finite");
            goto done;
        }
        if (mass[j] < 0) {
            PyErr_SetString(PyExc_ValueError,
                            "质量不能为负 / mass must be non-negative");
            goto done;
        }
    }

    /*
     * 返回作用在第一个天体上的合力。
     * Net force acting on bodies[0] due to all other bodies.
     */
    m0 = mass[0];
    x0 = xs[0];
    y0 = ys[0];
    for (j = 1; j < n; j++) {
        double dx = xs[j] - x0;
        double dy = ys[j] - y0;
        double dist2 = dx * dx + dy * dy;
        double dist, F;
        if (dist2 <= 0.0) continue;      /* 位置重合，跳过 / coincident */
        dist = sqrt(dist2);
        F = G_CONST * m0 * mass[j] / dist2;
        fx += F * dx / dist;
        fy += F * dy / dist;
    }

done:
    if (mass) PyMem_Free(mass);
    if (xs) PyMem_Free(xs);
    if (ys) PyMem_Free(ys);
    Py_DECREF(fast);
    if (PyErr_Occurred()) return NULL;
    return Py_BuildValue("(dd)", fx, fy);
}

/* ========== 星球参数查询 / Planet info ========== */

static PyObject *planet_information(PyObject *self, PyObject *args) {
    const char *planet_name;
    int idx;
    char result[4096];
    int written;

    if (!PyArg_ParseTuple(args, "s", &planet_name)) return NULL;
    if (planet_name == NULL) return NULL;

    idx = find_planet(planet_name);
    if (idx < 0) {
        PyErr_SetString(PyExc_ValueError,
            "未知星球！支持：水星、金星、地球、火星、木星、土星、天王星、海王星、月球、太阳\n"
            "Unknown planet! Supported: Mercury, Venus, Earth, Mars, Jupiter, Saturn, Uranus, Neptune, Moon, Sun");
        return NULL;
    }

    written = snprintf(result, sizeof(result),
        "【中文】星球：%s\n"
        "  半径：%.0f 米\n"
        "  质量：%.3e 千克\n"
        "  表面重力：%.2f m/s²\n"
        "  逃逸速度：%.0f m/s\n"
        "  轨道半长轴：%.4e 米\n"
        "  公转周期：%.0f 秒\n"
        "  自转周期：%.0f 秒\n"
        "  大气层高度：%.0f 米\n"
        "  海洋深度：%.0f 米\n"
        "【English】Planet: %s\n"
        "  Radius: %.0f m\n"
        "  Mass: %.3e kg\n"
        "  Surface Gravity: %.2f m/s^2\n"
        "  Escape Velocity: %.0f m/s\n"
        "  Semi-major Axis: %.4e m\n"
        "  Orbital Period: %.0f s\n"
        "  Rotation Period: %.0f s\n"
        "  Atmosphere Height: %.0f m\n"
        "  Ocean Depth: %.0f m",
        PLANETS[idx].name_cn,
        PLANETS[idx].radius,
        PLANETS[idx].mass,
        PLANETS[idx].gravity,
        PLANETS[idx].escape_velocity,
        PLANETS[idx].semi_major,
        PLANETS[idx].orbital_period,
        PLANETS[idx].rotation_period,
        PLANETS[idx].atmosphere_height,
        PLANETS[idx].ocean_depth,
        PLANETS[idx].name_en,
        PLANETS[idx].radius,
        PLANETS[idx].mass,
        PLANETS[idx].gravity,
        PLANETS[idx].escape_velocity,
        PLANETS[idx].semi_major,
        PLANETS[idx].orbital_period,
        PLANETS[idx].rotation_period,
        PLANETS[idx].atmosphere_height,
        PLANETS[idx].ocean_depth);

    if (written < 0 || (size_t)written >= sizeof(result)) {
        PyErr_SetString(PyExc_RuntimeError,
                        "内部缓冲区不足 / internal buffer too small");
        return NULL;
    }
    return Py_BuildValue("s", result);
}

/* ========== 版本更新信息 / Version info ========== */

static const char *get_update_info(const char *version) {
    if (strcmp(version, "1.6.1") == 0) {
        return "【中文】1.6.1 版本：修复霍曼转移数字模式在 Python 3.12+ 报 SystemError、星球模式用星球半径当轨道半径导致结果无物理意义、开普勒第三定律容限过严（改用相对误差并支持 tol 参数）、近远点距离接受负离心率、拉格朗日点参考系不一致（统一为质心系，并修复 m2 > m1 时 L1 与 L3 收敛到同一点的缺陷）、多体引力结果随输入顺序翻转且非法元素会触发 SystemError、缺少 __version__ 等问题。【English】Version 1.6.1: Fixed SystemError in numeric Hohmann mode on Python 3.12+, non-physical planet-name Hohmann results (now heliocentric semi-major axes), over-strict Kepler tolerance (now relative, with tol parameter), negative eccentricity accepted by apsis_distances, inconsistent Lagrange reference frames (now barycentric, with L1 and L3 collapsing onto one point when m2 > m1 fixed), order-dependent multi-body gravity and SystemError on malformed bodies, and missing __version__.";
    }
    if (strcmp(version, "1.6.0") == 0) {
        return "【中文】1.6.0 版本：hohmann_transfer 支持直接输入星球名称（如 'Earth', 'Mars'），自动计算星际转移轨道。【English】Version 1.6.0: hohmann_transfer now accepts planet names (e.g., 'Earth', 'Mars') for automatic interplanetary transfer calculations.";
    }
    if (strcmp(version, "1.5.0") == 0) {
        return "【中文】1.5.0 版本：新增 planet_information() / ptmation() 函数，内置 10 个星球参数。【English】Version 1.5.0: Added planet_information() / ptmation() functions with built-in data for 10 planets.";
    }
    if (strcmp(version, "1.4.2") == 0) {
        return "【中文】1.4.2 版本：新增 Python 3.15 兼容。【English】Version 1.4.2: Added Python 3.15 compatibility.";
    }
    if (strcmp(version, "1.4.1") == 0) {
        return "【中文】1.4.1 版本：新增 macOS、Linux aarch64、musllinux 预编译包，全平台制霸。【English】Version 1.4.1: Added macOS, Linux aarch64, and musllinux wheels. Now available on all platforms.";
    }
    if (strcmp(version, "1.4.0") == 0) {
        return "【中文】1.4.0 版本：新增开普勒第三定律、轨道离心率、近远点距离、拉格朗日点、多体引力合力五大物理模块。【English】Version 1.4.0: Added 5 physics modules — Kepler's third law, orbital eccentricity, apsis distances, Lagrange points, and multi-body gravity.";
    }
    if (strcmp(version, "1.3.2") == 0) {
        return "【中文】1.3.2 版本：新增 macOS x86_64、macOS arm64、Linux aarch64 平台的预编译包。【English】Version 1.3.2: Added prebuilt wheels for macOS x86_64, macOS arm64, and Linux aarch64.";
    }
    if (strcmp(version, "1.3.1") == 0) {
        return "【中文】1.3.1 版本：添加 python_requires、classifiers、project_urls，优化 setup.py 支持 Linux 和 Windows 双平台编译。【English】Version 1.3.1: Added python_requires, classifiers, project_urls, and improved setup.py to support both Linux and Windows compilation.";
    }
    if (strcmp(version, "1.3.0") == 0) {
        return "【中文】1.3.0 版本：新增霍曼转移轨道计算函数 hohmann_transfer()，并提供别名 hohmann()。【English】Version 1.3.0: Added hohmann_transfer() function for Hohmann transfer orbit calculation, with alias hohmann().";
    }
    if (strcmp(version, "1.2.2") == 0) {
        return "【中文】1.2.2 版本：移除了 play_desktop() 功能，不再依赖 pygame-ce，纯轨道计算器。【English】Version 1.2.2: Removed play_desktop() function, no longer depends on pygame-ce, pure orbital mechanics calculator.";
    }
    if (strcmp(version, "1.2.1") == 0) {
        return "【中文】1.2.1 版本：更新了 abi3 稳定接口，明确支持 Python 3.8~3.14 版本。【English】Version 1.2.1: Updated abi3 stable interface, clearly supports Python 3.8~3.14 versions.";
    }
    if (strcmp(version, "1.2.0") == 0) {
        return "【中文】1.2.0 版本：正式发布，修复了部分用户无法安装的 bug。【English】Version 1.2.0: Officially released, fixed installation bugs for some users.";
    }
    if (strcmp(version, "1.1.5") == 0) {
        return "【中文】1.1.5 版本：修复了网页显示的 bug。【English】Version 1.1.5: Fixed the webpage display bug.";
    }
    if (strcmp(version, "1.1.1") == 0) {
        return "【中文】1.1.1 版本：新增了 update_information 功能，更新了许可证为 Apache 2.0。【English】Version 1.1.1: Added update_information function, updated license to Apache 2.0.";
    }
    if (strcmp(version, "1.0.0") == 0) {
        return "【中文】1.0.0 版本：首次发布，支持计算引力和轨道速度。【English】Version 1.0.0: Initial release with gravity and orbital velocity calculations.";
    }
    return NULL;
}

static PyObject *update_information(PyObject *self, PyObject *args) {
    const char *version;
    const char *info;

    if (!PyArg_ParseTuple(args, "s", &version)) return NULL;
    if (version == NULL) return NULL;
    info = get_update_info(version);
    if (info == NULL) {
        PyErr_SetString(PyExc_ValueError,
                        "版本号不存在！ / Version not found!");
        return NULL;
    }
    return Py_BuildValue("s", info);
}

/* ========== 方法表 / Method table ========== */

static PyMethodDef KeplerMethods[] = {
    {
        "compute_gravity", compute_gravity, METH_VARARGS,
        "compute_gravity(m1, m2, distance) -> float\n\n"
        "计算两个物体之间的万有引力（牛顿）。\n"
        "Calculate the gravitational force between two bodies (Newtons).\n\n"
        "参数 / Parameters:\n"
        "    m1       : float，物体1质量，单位千克(kg)，>= 0\n"
        "    m2       : float，物体2质量，单位千克(kg)，>= 0\n"
        "    distance : float，两物体中心距离，单位米(m)，必须 > 0\n\n"
        "返回 / Returns:\n"
        "    float，引力大小，单位牛顿(N)\n\n"
        "示例 / Example:\n"
        "    compute_gravity(5.972e24, 1000, 6371000)"
    },
    {
        "orbital_velocity", orbital_velocity, METH_VARARGS,
        "orbital_velocity(mass, radius) -> float\n\n"
        "计算圆轨道环绕速度。\n"
        "Calculate circular orbital velocity.\n\n"
        "参数 / Parameters:\n"
        "    mass   : float，中心天体质量，单位千克(kg)，>= 0\n"
        "    radius : float，轨道半径（自中心天体中心算起），单位米(m)，必须 > 0\n\n"
        "返回 / Returns:\n"
        "    float，环绕速度，单位米/秒(m/s)\n\n"
        "示例 / Example:\n"
        "    orbital_velocity(5.972e24, 6800000)"
    },
    {
        "hohmann_transfer", hohmann_transfer, METH_VARARGS,
        "hohmann_transfer(...) -> tuple\n\n"
        "霍曼转移轨道计算，支持两种调用方式。\n"
        "Hohmann transfer calculation, two calling forms.\n\n"
        "方式1（数字）/ Form 1 (numeric):\n"
        "    hohmann_transfer(r1, r2, mu)\n"
        "    r1 : 起始圆轨道半径，米，> 0\n"
        "    r2 : 目标圆轨道半径，米，> 0\n"
        "    mu : 中心天体 G*M，m^3/s^2，> 0\n\n"
        "方式2（星球名）/ Form 2 (planet names):\n"
        "    hohmann_transfer('Earth', 'Mars')\n"
        "    行星际转移：以太阳为中心天体，r1/r2 取两颗行星的轨道半长轴。\n"
        "    Interplanetary: heliocentric, r1/r2 = semi-major axes.\n"
        "    卫星转移（如 'Earth', 'Moon'）：以第一颗星球为中心天体，\n"
        "    起点为中心天体表面，终点为卫星轨道半长轴。\n"
        "    Satellite transfer: first planet is the central body.\n\n"
        "返回 / Returns:\n"
        "    tuple(delta_v1, delta_v2, total_delta_v, transfer_time)\n"
        "    delta_v1/delta_v2 : m/s，下降轨道为负值 / negative when descending\n"
        "    total_delta_v     : m/s，两段速度增量绝对值之和\n"
        "    transfer_time     : s，转移飞行时间\n\n"
        "示例 / Example:\n"
        "    hohmann_transfer(6371000, 42164000, 3.986e14)\n"
        "    hohmann_transfer('Earth', 'Mars')"
    },
    {
        "hohmann", hohmann_transfer, METH_VARARGS,
        "hohmann(...) -> tuple\n\n"
        "hohmann_transfer 的别名，参数与返回值完全相同。\n"
        "Alias of hohmann_transfer; identical parameters and return value."
    },
    {
        "kepler_third_law", kepler_third_law, METH_VARARGS,
        "kepler_third_law(a1, T1, a2, T2[, tol]) -> str\n\n"
        "验证开普勒第三定律 T^2 ∝ a^3。\n"
        "Verify Kepler's third law, T^2 proportional to a^3.\n\n"
        "参数 / Parameters:\n"
        "    a1, a2 : 半长轴，米，> 0\n"
        "    T1, T2 : 周期，秒，> 0\n"
        "    tol    : 可选，相对误差容限，默认 0.01（即 1%）\n"
        "             optional relative tolerance, default 1%\n\n"
        "返回 / Returns:\n"
        "    str，验证结果与相对误差（中英双语）\n"
        "    bilingual verification result with relative error"
    },
    {
        "orbital_eccentricity", orbital_eccentricity, METH_VARARGS,
        "orbital_eccentricity(v, r, mu[, v_radial]) -> float\n\n"
        "由速度、半径、引力常数计算轨道离心率。\n"
        "Calculate orbital eccentricity from speed, radius and mu.\n\n"
        "参数 / Parameters:\n"
        "    v        : 总速度，米/秒，>= 0\n"
        "    r        : 到中心天体距离，米，> 0\n"
        "    mu       : 中心天体 G*M，m^3/s^2，> 0\n"
        "    v_radial : 可选，径向速度分量，米/秒，默认 0\n"
        "               optional radial velocity component, default 0\n"
        "               留空表示速度全部为切向分量。\n"
        "               leaving it out assumes purely tangential motion.\n\n"
        "返回 / Returns:\n"
        "    float，离心率 e：e<1 椭圆、e=1 抛物线、e>1 双曲线\n"
        "    eccentricity: e<1 ellipse, e=1 parabola, e>1 hyperbola"
    },
    {
        "apsis_distances", apsis_distances, METH_VARARGS,
        "apsis_distances(a, e) -> tuple\n\n"
        "计算椭圆轨道的近点与远点距离。\n"
        "Calculate periapsis and apoapsis distances of an elliptic orbit.\n\n"
        "参数 / Parameters:\n"
        "    a : 半长轴，米，> 0\n"
        "    e : 离心率，必须满足 0 <= e < 1 / must satisfy 0 <= e < 1\n\n"
        "返回 / Returns:\n"
        "    tuple(r_periapsis, r_apoapsis)，单位米(m)"
    },
    {
        "lagrange_point", lagrange_point, METH_VARARGS,
        "lagrange_point(m1, m2, r, point) -> tuple\n\n"
        "计算两天体系统的拉格朗日点位置。\n"
        "Calculate Lagrange point coordinates.\n\n"
        "坐标系 / Coordinate frame:\n"
        "    原点为系统质心；x 轴由 m1 指向 m2；\n"
        "    m1 位于 (-mu*r, 0)，m2 位于 ((1-mu)*r, 0)，mu = m2/(m1+m2)。\n"
        "    Origin at the barycenter, x axis from m1 to m2,\n"
        "    m1 at (-mu*r, 0), m2 at ((1-mu)*r, 0).\n\n"
        "参数 / Parameters:\n"
        "    m1, m2 : 质量，千克，> 0\n"
        "    r      : 两天体间距，米，> 0\n"
        "    point  : 1~5\n\n"
        "返回 / Returns:\n"
        "    tuple(x, y)，单位米(m)"
    },
    {
        "multi_body_gravity", multi_body_gravity, METH_VARARGS,
        "multi_body_gravity(bodies) -> tuple\n\n"
        "计算作用在第一个天体上的引力合力（其余天体的引力和）。\n"
        "Net gravitational force acting on the first body.\n\n"
        "参数 / Parameters:\n"
        "    bodies : 序列（list / tuple 均可），元素为 (mass, x, y)\n"
        "             sequence (list or tuple) of (mass, x, y) triples\n"
        "             mass 千克(kg)，x/y 米(m)\n\n"
        "返回 / Returns:\n"
        "    tuple(fx, fy)，合力分量，单位牛顿(N) / force components in N\n\n"
        "示例 / Example:\n"
        "    multi_body_gravity([(5.972e24, 0, 0), (7.342e22, 3.84e8, 0)])\n"
        "    # 地球受到的月球引力，方向 +x"
    },
    {
        "planet_information", planet_information, METH_VARARGS,
        "planet_information(name) -> str\n\n"
        "查询内置星球参数（中英双语）。英文名不区分大小写，允许首尾空格。\n"
        "Query built-in planet data (bilingual). English names are case-insensitive.\n\n"
        "参数 / Parameters:\n"
        "    name : str，星球名称\n"
        "           水星/金星/地球/火星/木星/土星/天王星/海王星/月球/太阳\n"
        "           Mercury/Venus/Earth/Mars/Jupiter/Saturn/Uranus/Neptune/Moon/Sun\n\n"
        "返回 / Returns:\n"
        "    str，半径、质量、表面重力、逃逸速度、轨道半长轴、公转周期、\n"
        "         自转周期、大气层高度、海洋深度（均为 SI 单位）"
    },
    {
        "ptmation", planet_information, METH_VARARGS,
        "ptmation(name) -> str\n\n"
        "planet_information 的别名，参数与返回值完全相同。\n"
        "Alias of planet_information."
    },
    {
        "update_information", update_information, METH_VARARGS,
        "update_information(version) -> str\n\n"
        "查询指定版本的更新说明（中英双语）。\n"
        "Query release notes for a version (bilingual).\n\n"
        "参数 / Parameters:\n"
        "    version : str，如 '1.6.1'、'1.6.0'、'1.0.0'\n\n"
        "返回 / Returns:\n"
        "    str，该版本更新说明；版本不存在时抛 ValueError"
    },
    {NULL, NULL, 0, NULL}
};

/* ========== 模块定义 / Module definition ========== */

static struct PyModuleDef kepler_module = {
    PyModuleDef_HEAD_INIT,
    "oiiaio_web_kepler",
    "轨道力学计算器 / Orbital Mechanics Calculator\n\n"
    "提供引力、轨道速度、霍曼转移、开普勒定律、拉格朗日点、多体引力、"
    "星球参数查询等功能。\n"
    "Provides gravity, orbital velocity, Hohmann transfer, Kepler's laws, "
    "Lagrange points, multi-body gravity, and planet data queries.\n\n"
    "所有物理量使用国际单位制（SI）。\n"
    "All quantities use SI units.",
    -1,
    KeplerMethods,
    NULL, NULL, NULL, NULL
};

PyMODINIT_FUNC PyInit_oiiaio_web_kepler(void) {
    PyObject *m = PyModule_Create(&kepler_module);
    PyObject *g;
    PyObject *all;
    if (m == NULL) return NULL;

    if (PyModule_AddStringConstant(m, "__version__", KEPLER_VERSION) < 0) goto fail;

    g = PyFloat_FromDouble(G_CONST);
    if (g == NULL) goto fail;
    if (PyModule_AddObject(m, "G", g) < 0) {
        Py_DECREF(g);
        goto fail;
    }

    all = Py_BuildValue("[sssssssssssss]",
                        "compute_gravity", "orbital_velocity",
                        "hohmann_transfer", "hohmann",
                        "kepler_third_law", "orbital_eccentricity",
                        "apsis_distances", "lagrange_point",
                        "multi_body_gravity", "planet_information",
                        "ptmation", "update_information", "G");
    if (all == NULL) goto fail;
    if (PyModule_AddObject(m, "__all__", all) < 0) {
        Py_DECREF(all);
        goto fail;
    }
    return m;

fail:
    Py_DECREF(m);
    return NULL;
}
