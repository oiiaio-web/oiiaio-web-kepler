"""
oiiaio-web-kepler 1.6.1 回归测试
运行：python -m unittest discover -s tests -v
（需先 pip install . ；或设置 TI_PATH 指向 oiiaio_web_kepler.pyd 所在目录）
"""
import math
import os
import sys
import unittest

_ti = os.environ.get("TI_PATH")
if _ti and _ti not in sys.path:
    sys.path.insert(0, _ti)

import oiiaio_web_kepler as k

G = 6.67430e-11


class TestMeta(unittest.TestCase):
    def test_version(self):
        self.assertEqual(k.__version__, "1.6.1")

    def test_all_exports(self):
        for name in k.__all__:
            self.assertTrue(hasattr(k, name), name)

    def test_g_constant(self):
        self.assertAlmostEqual(k.G, 6.67430e-11, delta=1e-20)

    def test_update_info_has_161(self):
        self.assertIn("1.6.1", k.update_information("1.6.1"))
        with self.assertRaises(ValueError):
            k.update_information("9.9.9")


class TestGravity(unittest.TestCase):
    def test_gravity(self):
        # 地球对 1000 kg 物体
        self.assertAlmostEqual(k.compute_gravity(5.972e24, 1000, 6371000),
                               9819.97, delta=0.05)

    def test_gravity_rejects(self):
        with self.assertRaises(ValueError):
            k.compute_gravity(1, 1, 0)
        with self.assertRaises(ValueError):
            k.compute_gravity(-1, 1, 1)
        with self.assertRaises(ValueError):
            k.compute_gravity(float("nan"), 1, 1)

    def test_orbital_velocity(self):
        v = k.orbital_velocity(5.972e24, 6800000)
        self.assertAlmostEqual(v, 7656.11, delta=0.05)
        self.assertAlmostEqual(v, math.sqrt(G * 5.972e24 / 6800000), delta=1e-9)


class TestHohmann(unittest.TestCase):
    R1 = 6371000 + 200000
    R2 = 42164000
    MU = 3.986004418e14

    def _ref(self):
        a = (self.R1 + self.R2) / 2
        dv1 = math.sqrt(self.MU * (2 / self.R1 - 1 / a)) - math.sqrt(self.MU / self.R1)
        dv2 = math.sqrt(self.MU / self.R2) - math.sqrt(self.MU * (2 / self.R2 - 1 / a))
        return dv1, dv2, abs(dv1) + abs(dv2), math.pi * math.sqrt(a ** 3 / self.MU)

    def test_numeric_mode_python312_plus(self):
        """回归：Python 3.12+ 下数字模式曾抛 SystemError。"""
        dv1, dv2, tot, tt = k.hohmann_transfer(self.R1, self.R2, self.MU)
        rdv1, rdv2, rtot, rtt = self._ref()
        self.assertAlmostEqual(dv1, rdv1, delta=1e-6)
        self.assertAlmostEqual(dv2, rdv2, delta=1e-6)
        self.assertAlmostEqual(tot, rtot, delta=1e-6)
        self.assertAlmostEqual(tt, rtt, delta=1e-3)

    def test_alias(self):
        self.assertEqual(k.hohmann(self.R1, self.R2, self.MU),
                         k.hohmann_transfer(self.R1, self.R2, self.MU))

    def test_planet_mode_heliocentric(self):
        """回归：曾经把星球半径当轨道半径，结果无物理意义。"""
        dv1, dv2, tot, tt = k.hohmann_transfer("Earth", "Mars")
        a1, a2 = 1.49598e11, 2.27939e11
        mu = G * 1.989e30
        a = (a1 + a2) / 2
        self.assertAlmostEqual(dv1, math.sqrt(mu * (2 / a1 - 1 / a)) - math.sqrt(mu / a1),
                               delta=1e-3)
        self.assertAlmostEqual(tot, 5594.4, delta=0.5)      # m/s
        self.assertAlmostEqual(tt / 86400, 258.8, delta=0.2)  # 天

    def test_planet_mode_chinese_matches_english(self):
        self.assertAlmostEqual(k.hohmann_transfer("地球", "火星")[2],
                               k.hohmann_transfer("Earth", "Mars")[2], delta=1e-9)

    def test_moon_transfer(self):
        dv1, dv2, tot, tt = k.hohmann_transfer("Earth", "Moon")
        mu = G * 5.972e24
        a = (6371000 + 3.844e8) / 2
        self.assertAlmostEqual(dv1, math.sqrt(mu * (2 / 6371000 - 1 / a)) - math.sqrt(mu / 6371000),
                               delta=1e-3)
        self.assertAlmostEqual(tt, math.pi * math.sqrt(a ** 3 / mu), delta=1.0)

    def test_invalid(self):
        with self.assertRaises(ValueError):
            k.hohmann_transfer(-1, 2, 3)
        with self.assertRaises(ValueError):
            k.hohmann_transfer("Earth", "Pluto")
        with self.assertRaises(ValueError):
            k.hohmann_transfer("Earth", "Sun")
        with self.assertRaises(ValueError):
            k.hohmann_transfer("Moon", "Earth")
        with self.assertRaises(TypeError):
            k.hohmann_transfer("Earth", 1.0)
        with self.assertRaises(TypeError):
            k.hohmann_transfer(1.0)

    def test_same_planet(self):
        self.assertEqual(k.hohmann_transfer("Earth", "Earth"), (0.0, 0.0, 0.0, 0.0))


class TestKeplerLaw(unittest.TestCase):
    def test_exact(self):
        self.assertIn("✅", k.kepler_third_law(1.0, 1.0, 4.0, 8.0))

    def test_obviously_wrong(self):
        self.assertIn("❌", k.kepler_third_law(1.0, 1.0, 4.0, 9.0))

    def test_real_planet_data_passes(self):
        """回归：真实地球/火星数据曾因绝对容限 1e-6 被判失败。"""
        msg = k.kepler_third_law(1.496e11, 3.1558e7, 2.279e11, 5.9354e7)
        self.assertIn("✅", msg)

    def test_custom_tolerance(self):
        msg = k.kepler_third_law(1.496e11, 3.1558e7, 2.279e11, 5.9354e7, 1e-4)
        self.assertIn("❌", msg)

    def test_invalid(self):
        with self.assertRaises(ValueError):
            k.kepler_third_law(0, 1, 1, 1)
        with self.assertRaises(ValueError):
            k.kepler_third_law(1, 1, 1, 1)


class TestEccentricity(unittest.TestCase):
    MU = G * 5.972e24

    def test_round_trip(self):
        for e, a in ((0.0, 7.0e6), (0.3, 8.0e6), (0.7, 1.0e7), (1.5, 1.0e7)):
            rp = a * (1 - e) if e < 1 else a * 0.5
            v = (math.sqrt(self.MU * (2 / rp - 1 / a)) if e < 1
                 else math.sqrt(self.MU * (2 / rp + 1 / abs(a))))
            self.assertAlmostEqual(k.orbital_eccentricity(v, rp, self.MU), e, delta=1e-9)

    def test_radial(self):
        # 纯径向运动：e = 1
        self.assertAlmostEqual(k.orbital_eccentricity(11000, 7e6, self.MU, 11000), 1.0, delta=1e-9)

    def test_invalid(self):
        with self.assertRaises(ValueError):
            k.orbital_eccentricity(1000, 7e6, self.MU, 2000)   # 径向速度 > 总速度
        with self.assertRaises(ValueError):
            k.orbital_eccentricity(-1, 7e6, self.MU)


class TestApsis(unittest.TestCase):
    def test_values(self):
        self.assertEqual(k.apsis_distances(1.0e7, 0.25), (7.5e6, 1.25e7))

    def test_negative_e_rejected(self):
        """回归：曾接受 e<0 并返回互换后的近远点。"""
        with self.assertRaises(ValueError):
            k.apsis_distances(7e6, -0.5)

    def test_parabolic_rejected(self):
        with self.assertRaises(ValueError):
            k.apsis_distances(7e6, 1.0)


class TestLagrange(unittest.TestCase):
    M1, M2, R = 5.972e24, 7.342e22, 3.84e8

    def _mu(self):
        return self.M2 / (self.M1 + self.M2)

    def _residual(self, x):
        mu = self._mu()
        x1 = -mu * self.R
        x2 = (1 - mu) * self.R
        d1 = x - x1
        d2 = x - x2
        return (-self.M1 * d1 / abs(d1) ** 3
                - self.M2 * d2 / abs(d2) ** 3
                + x * (self.M1 + self.M2) / self.R ** 3)

    def test_colinear_roots_are_equilibria(self):
        for p in (1, 2, 3):
            x, y = k.lagrange_point(self.M1, self.M2, self.R, p)
            self.assertEqual(y, 0.0)
            scale = (self.M1 + self.M2) / self.R ** 2
            self.assertLess(abs(self._residual(x)) / scale, 1e-10, f"L{p} 未收敛")

    def test_l4_l5_equilateral(self):
        mu = self._mu()
        for p in (4, 5):
            x, y = k.lagrange_point(self.M1, self.M2, self.R, p)
            self.assertAlmostEqual(x, self.R * (0.5 - mu), delta=1e-6)
            self.assertAlmostEqual(math.hypot(x + mu * self.R, y), self.R, delta=1e-3)
            self.assertAlmostEqual(math.hypot(x - (1 - mu) * self.R, y), self.R, delta=1e-3)
            self.assertGreater(y, 0) if p == 4 else self.assertLess(y, 0)

    def test_known_earth_moon_l1(self):
        x, _ = k.lagrange_point(self.M1, self.M2, self.R, 1)
        # 文献值：距地球约 32.1 万公里（质心系约 +321,000 km）
        self.assertAlmostEqual(x / 1e3, 321386.5, delta=50.0)

    def test_extreme_mass_ratio_roots_distinct(self):
        """回归：m2 > m1 时牛顿法会跳到别的区间，导致 L1 与 L3 返回同一点。"""
        m1, m2, r = 1e20, 9e20, 1e9
        pts = {p: k.lagrange_point(m1, m2, r, p)[0] for p in (1, 2, 3)}
        self.assertEqual(len(set(pts.values())), 3, pts)
        mu = m2 / (m1 + m2)
        x1, x2 = -mu * r, (1 - mu) * r
        self.assertTrue(x1 < pts[1] < x2)     # L1 在两天体之间
        self.assertGreater(pts[2], x2)        # L2 在 m2 外侧
        self.assertLess(pts[3], x1)           # L3 在 m1 外侧
        for p, x in pts.items():
            self.assertLess(abs(self._residual_of(m1, m2, r, x)) /
                            ((m1 + m2) / r ** 2), 1e-12, f"L{p} 未收敛")

    @staticmethod
    def _residual_of(m1, m2, r, x):
        mu = m2 / (m1 + m2)
        d1 = x + mu * r
        d2 = x - (1 - mu) * r
        return (-m1 * d1 / abs(d1) ** 3 - m2 * d2 / abs(d2) ** 3
                + x * (m1 + m2) / r ** 3)

    def test_invalid(self):
        with self.assertRaises(ValueError):
            k.lagrange_point(1e24, 1e22, 1e8, 0)
        with self.assertRaises(ValueError):
            k.lagrange_point(0, 1e22, 1e8, 1)


class TestMultiBody(unittest.TestCase):
    BODIES = [(5.972e24, 0.0, 0.0), (7.342e22, 3.84e8, 0.0)]

    def test_two_body(self):
        fx, fy = k.multi_body_gravity(self.BODIES)
        self.assertAlmostEqual(fx, G * 5.972e24 * 7.342e22 / 3.84e8 ** 2, delta=1e8)
        self.assertEqual(fy, 0.0)

    def test_order_changes_sign(self):
        """回归：结果曾随列表顺序翻转（因为语义不明确）；现在是"作用在天体0"。"""
        fx1, _ = k.multi_body_gravity(self.BODIES)
        fx2, _ = k.multi_body_gravity(list(reversed(self.BODIES)))
        self.assertAlmostEqual(fx1, -fx2, delta=1e8)

    def test_accepts_lists_tuples_generators(self):
        """回归：曾只接受 list，且 list 元素传入 list 会抛 SystemError。"""
        ref = k.multi_body_gravity(self.BODIES)
        self.assertEqual(k.multi_body_gravity([list(b) for b in self.BODIES]), ref)
        self.assertEqual(k.multi_body_gravity(tuple(self.BODIES)), ref)
        self.assertEqual(k.multi_body_gravity(b for b in self.BODIES), ref)

    def test_bad_input_raises_not_systemerror(self):
        with self.assertRaises(ValueError):
            k.multi_body_gravity([(1, 2), (3, 4, 5)])
        with self.assertRaises(TypeError):
            k.multi_body_gravity([("x", 0, 0), (1, 1, 1)])
        with self.assertRaises(TypeError):
            k.multi_body_gravity(42)

    def test_empty_and_single(self):
        self.assertEqual(k.multi_body_gravity([]), (0.0, 0.0))
        self.assertEqual(k.multi_body_gravity([(1e24, 0, 0)]), (0.0, 0.0))


class TestPlanetInfo(unittest.TestCase):
    def test_chinese_and_english(self):
        self.assertIn("地球", k.planet_information("地球"))
        self.assertIn("Earth", k.planet_information("Earth"))

    def test_case_insensitive_and_trimmed(self):
        """回归：大小写/空格不匹配曾直接报错。"""
        self.assertIn("Mars", k.planet_information("  mars  "))
        self.assertIn("地球", k.planet_information(" 地球 "))

    def test_alias(self):
        self.assertEqual(k.ptmation("Mars"), k.planet_information("Mars"))

    def test_contains_semi_major_axis(self):
        text = k.planet_information("Earth")
        self.assertIn("轨道半长轴", text)
        self.assertIn("Semi-major Axis", text)

    def test_unknown(self):
        with self.assertRaises(ValueError):
            k.planet_information("Pluto")
        with self.assertRaises(ValueError):
            k.planet_information("")


if __name__ == "__main__":
    unittest.main(verbosity=2)
