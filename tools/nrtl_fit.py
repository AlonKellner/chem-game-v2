#!/usr/bin/env python3
"""Stage 108 (docs/DATA_SOURCES.md, "Other liquids" and "Liquids that mix"): the vapours' rows calibrated to measured
vapour pressures, and each pair of liquids' NRTL parameters fitted to measured isobaric vapour-liquid equilibria with
the game's own vapour pressures (constant heat capacities, GAME_SPEC §4.1, §8). Pure Python; run from the repository's
root:

    python3 -I tools/nrtl_fit.py

It prints the vapours' fitted rows and each pair's tau_ab, tau_ba, alpha with its errors; the numbers in
data/species.json and data/liquids.json are these, rounded.
"""
import math

R = 8.314462618
T0 = 298.15
PSTD = 1e5

# measured isobaric T (K), x and y of the first liquid named; read 2026-11-28 (docs/DATA_SOURCES.md, Liquids that mix)
MEASURED = {
    "kamihama_2012": [(368.18, 0.018, 0.18), (360.5, 0.079, 0.418), (359.7, 0.09, 0.441), (357.27, 0.147, 0.51), (355.38, 0.244, 0.567), (354.55, 0.311, 0.589), (354.11, 0.353, 0.604), (353.45, 0.425, 0.627), (352.96, 0.488, 0.652), (352.39, 0.57, 0.688), (352.11, 0.616, 0.713), (351.82, 0.67, 0.736), (351.64, 0.711, 0.76), (351.37, 0.802, 0.819), (351.3, 0.835, 0.844), (351.27, 0.869, 0.873), (351.26, 0.901, 0.9), (351.26, 0.914, 0.912), (351.27, 0.922, 0.92), (351.29, 0.94, 0.937), (351.35, 0.972, 0.969)],
    "reinders_1947": [(368.25, 0.008, 0.138), (363.25, 0.016, 0.277), (355.25, 0.033, 0.479), (349.35, 0.052, 0.604), (345.35, 0.072, 0.675), (342.65, 0.094, 0.719), (340.75, 0.117, 0.738), (338.15, 0.171, 0.776), (336.45, 0.237, 0.8), (335.15, 0.318, 0.822), (334.15, 0.42, 0.839), (333.05, 0.554, 0.863), (331.35, 0.736, 0.909)],
    "ku_tu_2005": [(351.44, 0, 0), (348.91, 0.044, 0.129), (346.65, 0.085, 0.232), (344.53, 0.132, 0.325), (342.69, 0.175, 0.403), (341.17, 0.227, 0.463), (339.81, 0.276, 0.517), (338.39, 0.328, 0.571), (337.32, 0.38, 0.609), (336.24, 0.433, 0.651), (335.37, 0.481, 0.685), (334.51, 0.538, 0.719), (333.78, 0.586, 0.749), (333.06, 0.639, 0.777), (332.43, 0.688, 0.803), (331.81, 0.745, 0.835), (331.2, 0.796, 0.867), (330.66, 0.849, 0.898), (330.17, 0.901, 0.929), (329.69, 0.951, 0.965), (329.26, 1, 1)],
    "li_2018": [(348.85, 0.9973, 0.8973), (347.55, 0.989, 0.8431), (346.55, 0.9742, 0.796), (344.75, 0.9499, 0.723), (342.75, 0.9119, 0.652), (341.45, 0.8775, 0.5942), (340.05, 0.828, 0.5361), (339.35, 0.7849, 0.5084), (338.55, 0.6917, 0.4763), (338.35, 0.6425, 0.4742), (337.95, 0.5693, 0.4668), (337.85, 0.5401, 0.4564), (337.65, 0.4345, 0.4482), (337.75, 0.3227, 0.4457), (337.85, 0.2734, 0.453), (338.75, 0.1393, 0.468), (340.55, 0.0648, 0.4281), (342.15, 0.0526, 0.4052), (345.75, 0.0352, 0.3595), (347.65, 0.0303, 0.316), (348.65, 0.0245, 0.287), (350.15, 0.0192, 0.2332), (351.35, 0.0157, 0.2066), (352.75, 0.0144, 0.1341), (353.45, 0.0102, 0.0688)],
    "zhao_2006": [(347.42, 0.02, 0.222), (338.37, 0.202, 0.402), (338.08, 0.442, 0.418), (338.25, 0.56, 0.451), (338.55, 0.722, 0.489), (339.06, 0.788, 0.486), (340.08, 0.829, 0.55), (341.46, 0.882, 0.625), (342.31, 0.906, 0.658), (344.26, 0.933, 0.703), (345.48, 0.949, 0.75), (348.47, 0.972, 0.818), (348.56, 0.978, 0.877), (350.5, 0.99, 0.947)],
    "mejia_2008": [(351.37, 0, 0), (345.05, 0.024, 0.199), (339.48, 0.053, 0.349), (334.38, 0.099, 0.474), (331.43, 0.144, 0.539), (329.52, 0.191, 0.58), (328.01, 0.246, 0.614), (327.05, 0.296, 0.634), (326.4, 0.345, 0.65), (325.85, 0.399, 0.664), (325.39, 0.453, 0.678), (325.05, 0.501, 0.688), (324.8, 0.552, 0.699), (324.57, 0.609, 0.712), (324.38, 0.659, 0.725), (324.28, 0.714, 0.741), (324.28, 0.768, 0.762), (324.33, 0.823, 0.79), (324.65, 0.879, 0.83), (325.36, 0.935, 0.887), (326.11, 0.969, 0.938), (327.16, 1, 1)],
}

# the liquids' measured rows (hf kJ/mol, s0, cp J/mol K) and NIST WebBook's Antoine rows (log10 P/bar = A - B/(T + C))
LIQUIDS = {
    "ethanol": {"liquid": (-277.0, 160.1, 112.25), "gas": (-234.7, 280.64, 65.20), "antoine": (5.37229, 1670.409, -40.191), "range": (273.15, 351.7)},
    "acetone": {"liquid": (-249.4, 199.8, 126.6), "gas": (-218.5, 294.96, 75.02), "antoine": (4.42448, 1312.253, -32.445), "range": (259.16, 330.0)},
    "cyclohexane": {"liquid": (-156.2, 204.35, 156.2), "gas": (-123.1, 298.78, 105.34), "antoine": (3.96988, 1203.526, -50.287), "range": (293.06, 354.73)},
}
WATER = (-285.83, 69.95, 75.375, -241.826, 188.835, 33.59)  # data/species.json's water and steam


# ---- (Stage 99) mercury's and dodecane's vapours (docs/DATA_SOURCES.md, "Mercury, a liquid of its own" and "Dodecane")

def mercury_p(kelvin):
    """Huber, Laesecke and Friend 2006 (NISTIR 6643, Eq. 4 and Table 3): mercury's vapour pressure, Pa"""
    a = (-4.57618368, -1.40726277, 2.36263541, -31.0889985, 58.0183959, -27.6304546)
    e = (1.0, 1.89, 2.0, 8.0, 8.5, 9.0)
    tc, pc = 1764.0, 167.0e6
    tau = 1.0 - kelvin / tc
    return pc * math.exp(tc / kelvin * sum(ai * tau ** ei for ai, ei in zip(a, e)))


# the liquid's rows (hf kJ/mol, s0, cp J/mol K) and its vapour pressure: an equation, or points (K, Pa)
VAPOURS = {
    # NIST-JANAF's Hg(cr,l); the equation from 0 C to its boiling point
    "mercury": {"liquid": (0.0, 76.028, 27.978), "equation": mercury_p, "range": (273.15, 629.77)},
    # NIST WebBook: Prosen and Rossini 1945, Finke et al. 1954 (S and Cp); Lemmon and Huber 2004's saturation pressures
    # (CoolProp 8.1.0), 0 to 216 C
    "dodecane": {"liquid": (-352.1, 490.66, 375.93),
                 "points": [(273.15, 1.75532), (283.15, 4.7188), (293.15, 11.6841), (298.15, 17.8782), (303.15, 26.8868), (313.15, 57.9455),
                            (323.15, 117.749), (333.15, 226.939), (353.15, 733.712), (373.15, 2026.88), (393.15, 4916.1), (413.15, 10699.5),
                            (433.15, 21267.5), (453.15, 39168.4), (473.15, 67635.1), (489.15, 100624.0)]},
}


# ---- (Stage 565) the fuels: docs/DATA_SOURCES.md, "Fuels (Stage 565)". Each liquid's row at 298.15 K and its vapour
# pressure from NIST WebBook's Antoine rows, each over its own range, joined where they meet: a cartridge's propane and
# butane from -20 C to 60 C, the alcohols from 0 C (or their rows' first) to their boiling points

def piecewise(rows):
    """an equation from Antoine rows (lo, hi, A, B, C), each read over its own range, the first that holds"""
    def p(kelvin):
        for lo, hi, a, b, c in rows:
            if lo - 1e-9 <= kelvin <= hi + 1e-9:
                return antoine(a, b, c, kelvin)
        raise ValueError(kelvin)
    return p


def propane_liquid_s0():
    """Kemp and Egan 1938's 171.0 J/mol K at its boiling point (231.1 K), carried to 298.15 K by the saturated liquid's
    Cp: theirs 98.28 at 230 K, then NIST WebBook's fluid tables' at 270 to 298.15 K, joined straight"""
    pts = [(230.0, 98.28), (270.0, 108.92), (275.0, 110.55), (280.0, 112.30), (285.0, 114.18), (290.0, 116.21), (295.0, 118.40), (298.15, 119.89)]
    s, n = 171.0, 2000
    for i in range(n):
        t = 231.1 + (T0 - 231.1) * (i + 0.5) / n
        for (t1, c1), (t2, c2) in zip(pts, pts[1:]):
            if t1 <= t <= t2:
                s += (c1 + (c2 - c1) * (t - t1) / (t2 - t1)) / t * (T0 - 231.1) / n
                break
    return s


FUELS = {
    # hf: the gas's (Pittam and Pilcher 1972) less the heat of vaporisation at 298.15 K (the fluid tables', 14.80); Cp the
    # fluid tables' at 298.15 K; Rips 1963 below 277.6 K, Helgeson and Sage 1967 above
    "propane": {"liquid": (-104.7 - 14.80, propane_liquid_s0(), 119.89),
                "equation": piecewise([(230.6, 277.6, 3.98292, 819.296, -24.417), (277.6, 360.8, 4.53678, 1149.36, 24.906)]), "range": (253.15, 333.15)},
    # the gas's (Pittam and Pilcher 1972) less 21.01; S Aston and Messerly 1940's (extrapolated to 298 K), Cp the fluid
    # tables'; Aston and Messerly below 272.7 K, Das, Reed et al. 1973 above
    "butane": {"liquid": (-125.6 - 21.01, 231.0, 141.86),
               "equation": piecewise([(195.11, 272.7, 3.85002, 909.65, -36.146), (272.7, 425.0, 4.35576, 1175.581, -2.071)]), "range": (253.15, 333.15)},
    # Chao and Rossini 1965; S and Cp Carlson and Westrum 1971; Ambrose and Sprake 1970 to its boiling point
    "methanol": {"liquid": (-239.5, 127.19, 81.13), "equation": piecewise([(288.1, 356.83, 5.20409, 1581.341, -33.50)]), "range": (288.1, 337.8)},
    # Chao and Rossini 1965; S and Cp Andon, Counsell et al. 1963; Biddiscombe, Collerson et al. 1963 to its boiling point,
    # the one row NIST gives near a room's temperature
    "isopropanol": {"liquid": (-317.0, 180.58, 154.43), "equation": piecewise([(329.92, 362.41, 4.8610, 1357.427, -75.814)]), "range": (329.92, 355.5)},
}


def calibrate_to(d, steps=120):
    """the vapour's hf, s0 and cp by least squares in ln p against the liquid's vapour pressure, the liquid's held"""
    hl, sl, cl = d["liquid"]
    if "points" in d:
        pts = d["points"]
    else:
        lo, hi = d["range"]
        pts = [(lo + (hi - lo) * i / steps, d["equation"](lo + (hi - lo) * i / steps)) for i in range(steps + 1)]
    rows = [[-1 / (R * t), 1 / R, math.log(t / T0) / R - (t - T0) / (R * t)] for t, _ in pts]
    ys = [math.log(p / PSTD) for _, p in pts]
    a = [[sum(r[i] * r[j] for r in rows) for j in range(3)] + [sum(r[i] * y for r, y in zip(rows, ys))] for i in range(3)]
    dh, ds, dc = solve(a, 3)
    row = (hl, sl, cl, hl + dh / 1e3, sl + ds, cl + dc)
    return row, max(abs(game_p(row, t) / p - 1.0) for t, p in pts)


# the pairs that split, each by its two measured solubilities at 298 K as mole fractions: b in the liquid rich in a,
# a in the liquid rich in b (docs/DATA_SOURCES.md, "Liquids that do not mix (Stage 99)"), and its alpha: 0.2, as
# water and cyclohexane's; 0.1 with mercury, where at 0.2 taus of 20 give NRTL a third liquid, half and half, under the
# two that are there (hull_over checks that there is none)
SPLITS = [
    ("water", "dodecane", 4.0e-10, 6.1e-4, 0.2),  # IUPAC-NIST SDS 81 part 10 (Shaw et al. 2006): water in dodecane; dodecane in water
    ("mercury", "water", 1.0e-9, 5.42e-9, 0.1),  # water in mercury a design value (never measured); mercury in water SDS-29's
    ("mercury", "cyclohexane", 1.0e-9, 12.8e-7, 0.1),  # SDS-29, Table 1
    ("mercury", "dodecane", 1.0e-9, 1.6e-6, 0.1),  # SDS-29's n-alkanes' equation at dodecane's molar mass
    ("mercury", "ethanol", 1.0e-9, 1.5e-7, 0.1),  # between SDS-29's methanol (11.4e-8) and 2-propanol (20.4e-8)
    ("mercury", "acetone", 1.0e-9, 1.5e-7, 0.1),  # Gallup 2018 at 293.15 K
]


def hull_over(xa, xb, t12, t21, alpha):
    """how far, at the least over every composition, one liquid's Gibbs energy of mixing lies over the two liquids'
    common tangent: under nought, NRTL has a liquid between the two that the pair's solubilities do not know"""
    ga, gb = gammas(xa, t12, t21, alpha), gammas(xb, t12, t21, alpha)
    mu1, mu2 = math.log(xa * ga[0]), math.log((1 - xb) * gb[1])
    least = 1e9
    for k in range(1, 4000):
        x = k / 4000.0
        g1, g2 = gammas(x, t12, t21, alpha)
        least = min(least, x * (math.log(x * g1) - mu1) + (1 - x) * (math.log((1 - x) * g2) - mu2))
    return least


def game_p(t, kelvin):
    """the game's vapour pressure from a liquid's and its vapour's rows, Pa"""
    hl, sl, cl, hg, sg, cg = t
    dh, ds, dc = (hg - hl) * 1e3, sg - sl, cg - cl
    return PSTD * math.exp(-(dh + dc * (kelvin - T0) - kelvin * (ds + dc * math.log(kelvin / T0))) / (R * kelvin))


def antoine(a, b, c, kelvin):
    return 1e5 * 10 ** (a - b / (kelvin + c))


def solve(m, n):
    """Gauss-Jordan on an n x (n + 1) matrix"""
    for c in range(n):
        p = max(range(c, n), key=lambda r: abs(m[r][c]))
        m[c], m[p] = m[p], m[c]
        for r in range(n):
            if r != c:
                f = m[r][c] / m[c][c]
                m[r] = [m[r][k] - f * m[c][k] for k in range(n + 1)]
    return [m[i][n] / m[i][i] for i in range(n)]


def calibrate(name, steps=60):
    """the vapour's hf, s0 and cp by least squares in ln p against its Antoine row, the liquid's held"""
    d = LIQUIDS[name]
    hl, sl, cl = d["liquid"]
    lo, hi = d["range"]
    rows, ys = [], []
    for i in range(steps + 1):
        t = lo + (hi - lo) * i / steps
        rows.append([-1 / (R * t), 1 / R, math.log(t / T0) / R - (t - T0) / (R * t)])
        ys.append(math.log(antoine(*d["antoine"], t) / PSTD))
    a = [[sum(r[i] * r[j] for r in rows) for j in range(3)] + [sum(r[i] * y for r, y in zip(rows, ys))] for i in range(3)]
    dh, ds, dc = solve(a, 3)
    return (hl, sl, cl, hl + dh / 1e3, sl + ds, cl + dc)


def gammas(x1, t12, t21, a):
    x2 = 1 - x1
    g12, g21 = math.exp(-a * t12), math.exp(-a * t21)
    l1 = x2 * x2 * (t21 * (g21 / (x1 + x2 * g21)) ** 2 + t12 * g12 / (x2 + x1 * g12) ** 2)
    l2 = x1 * x1 * (t12 * (g12 / (x2 + x1 * g12)) ** 2 + t21 * g21 / (x1 + x2 * g21) ** 2)
    return math.exp(l1), math.exp(l2)


def bubble(x1, p, t1, t2, pressure):
    g1, g2 = gammas(x1, *p)
    lo, hi = 230.0, 450.0
    for _ in range(80):
        m = 0.5 * (lo + hi)
        if x1 * g1 * game_p(t1, m) + (1 - x1) * g2 * game_p(t2, m) < pressure:
            lo = m
        else:
            hi = m
    t = 0.5 * (lo + hi)
    return t, x1 * g1 * game_p(t1, t) / pressure


def cost(p, data, t1, t2, pressure, stable=False):
    if not (0.05 <= p[2] <= 0.6):
        return 1e12
    s = 0.0
    for t, x, y in data:
        if 0 < x < 1:
            tm, ym = bubble(x, p, t1, t2, pressure)
            s += (tm - t) ** 2 + ((ym - y) / 0.01) ** 2
    if stable:  # one liquid at every share: its activity rising with its fraction
        prev, least = None, 1e9
        for i in range(1, 1000):
            a1 = (i / 1000) * gammas(i / 1000, *p)[0]
            if prev is not None:
                least = min(least, a1 - prev)
            prev = a1
        s += 1e12 * (1e-5 - least) ** 2 if least < 1e-5 else 0.0
    return s


def nelder(f, x0, iters=600):
    n = len(x0)
    pts = [list(x0)] + [[v + (0.5 if i < 2 and j == i else 0.05 if j == i else 0.0) for j, v in enumerate(x0)] for i in range(n)]
    vals = [f(p) for p in pts]
    for _ in range(iters):
        o = sorted(range(n + 1), key=lambda k: vals[k])
        pts, vals = [pts[k] for k in o], [vals[k] for k in o]
        c = [sum(pts[k][j] for k in range(n)) / n for j in range(n)]
        r = [c[j] + (c[j] - pts[-1][j]) for j in range(n)]
        fr = f(r)
        if fr < vals[0]:
            e = [c[j] + 2 * (c[j] - pts[-1][j]) for j in range(n)]
            fe = f(e)
            pts[-1], vals[-1] = (e, fe) if fe < fr else (r, fr)
        elif fr < vals[-2]:
            pts[-1], vals[-1] = r, fr
        else:
            k = [c[j] + 0.5 * (pts[-1][j] - c[j]) for j in range(n)]
            fk = f(k)
            if fk < vals[-1]:
                pts[-1], vals[-1] = k, fk
            else:
                for i in range(1, n + 1):
                    pts[i] = [pts[0][j] + 0.5 * (pts[i][j] - pts[0][j]) for j in range(n)]
                    vals[i] = f(pts[i])
    o = min(range(n + 1), key=lambda k: vals[k])
    return pts[o]


def lle(xa, xb, alpha):
    """a pair that splits: tau from its two phases' compositions (equal activities)"""
    def resid(p):
        ga, gb = gammas(xa, p[0], p[1], alpha), gammas(xb, p[0], p[1], alpha)
        r1 = math.log(xa * ga[0]) - math.log(xb * gb[0])
        r2 = math.log((1 - xa) * ga[1]) - math.log((1 - xb) * gb[1])
        return r1 * r1 + r2 * r2
    return nelder(lambda q: resid(q), [6.0, 4.0, alpha], 2000)[:2]


def bisect(f, lo, hi):
    for _ in range(80):
        mid = 0.5 * (lo + hi)
        if (f(lo) < 0) == (f(mid) < 0):
            lo = mid
        else:
            hi = mid
    return 0.5 * (lo + hi)


def lle2(xa, xb, alpha):
    """(Stage 99) a pair that splits: tau from its two liquids' compositions (a's mole fraction in each), by Newton's
    steps on the two equal activities from the dilute limits (tau_ab = -ln(1 - xa), tau_ba = -ln xb): a trace of a
    part in 10^9 is past what a simplex finds"""
    p = [-math.log(1 - xa), -math.log(xb)]
    def resid(q):
        ga, gb = gammas(xa, q[0], q[1], alpha), gammas(xb, q[0], q[1], alpha)
        return [math.log(xa * ga[0]) - math.log(xb * gb[0]), math.log((1 - xa) * ga[1]) - math.log((1 - xb) * gb[1])]
    for _ in range(60):
        r = resid(p)
        h = 1e-6
        j = [[(resid([p[0] + (h if k == 0 else 0), p[1] + (h if k == 1 else 0)])[i] - r[i]) / h for k in range(2)] for i in range(2)]
        det = j[0][0] * j[1][1] - j[0][1] * j[1][0]
        d0 = (r[0] * j[1][1] - r[1] * j[0][1]) / det
        d1 = (j[0][0] * r[1] - j[1][0] * r[0]) / det
        p = [p[0] - d0, p[1] - d1]
        if abs(d0) + abs(d1) < 1e-12:
            break
    return p


def main():
    for name, d in FUELS.items():
        t, worst = calibrate_to(d)
        print("%s: liquid hf %.3f, s0 %.2f, cp %.2f; vapour hf %.3f kJ/mol, s0 %.2f, cp %.2f J/mol K; heat of vaporisation at 298 K %.2f kJ/mol; "
              "within %.2f %% of its rows" % (name, t[0], t[1], t[2], t[3], t[4], t[5], t[3] - t[0], 100 * worst))
    rows = {"water": WATER}
    for name in LIQUIDS:
        rows[name] = calibrate(name)
        t = rows[name]
        print("%s vapour: hf %.3f kJ/mol, s0 %.2f, cp %.2f J/mol K" % (name, t[3], t[4], t[5]))
    fits = [
        ("ethanol", "water", MEASURED["kamihama_2012"], 101300.0, (0.5, 1.5, 0.3), False),
        ("acetone", "water", MEASURED["reinders_1947"], 101330.0, (0.5, 1.5, 0.3), False),
        ("acetone", "ethanol", MEASURED["ku_tu_2005"], 101320.0, (0.5, 0.5, 0.3), False),
        ("ethanol", "cyclohexane", [r for r in MEASURED["li_2018"] if r[1] >= 0.03], 101300.0, (1.36, 2.31, 0.45), True),
        ("acetone", "cyclohexane", MEASURED["mejia_2008"], 94000.0, (1.0, 1.0, 0.3), False),
    ]
    for a, b, data, pressure, start, stable in fits:
        if a == "ethanol" and b == "cyclohexane":  # Li's and Zhao's together
            f = lambda p: cost(p, data, rows[a], rows[b], pressure, True) + cost(p, MEASURED["zhao_2006"], rows[a], rows[b], 101325.0)
        elif a == "acetone" and b == "ethanol":  # alpha held at 0.3: the free fit's 0.05 no better
            f = lambda p: cost([p[0], p[1], 0.3], data, rows[a], rows[b], pressure)
        else:
            f = lambda p: cost(p, data, rows[a], rows[b], pressure, stable)
        p = nelder(f, list(start))
        if a == "acetone" and b == "ethanol":
            p[2] = 0.3
        dt = [bubble(x, p, rows[a], rows[b], pressure)[0] - t for t, x, y in data if 0 < x < 1]
        print("%s + %s: tau_ab %.4f, tau_ba %.4f, alpha %.4f; T rms %.2f K" % (a, b, p[0], p[1], p[2], math.sqrt(sum(v * v for v in dt) / len(dt))))
    # water + cyclohexane: IUPAC SDS-37's mutual solubilities at 298 K
    t = lle(1 - 1.2e-5, 3.7e-4, 0.2)
    print("water + cyclohexane: tau_ab %.4f, tau_ba %.4f, alpha 0.2 (they split)" % (t[0], t[1]))
    # (Stage 99) mercury's and dodecane's vapours, and the pairs that split
    for name, d in VAPOURS.items():
        row, worst = calibrate_to(d)
        boils = bisect(lambda k: game_p(row, k) - 101325.0, 300.0, 700.0)
        print("%s vapour: hf %.3f kJ/mol, s0 %.3f, cp %.3f J/mol K; worst %.3f %%; boils at %.3f K" % (name, row[3], row[4], row[5], 100 * worst, boils))
    for a, b, b_in_a, a_in_b, alpha in [("water", "cyclohexane", 1.2e-5, 3.7e-4, 0.2)] + SPLITS:
        t = lle2(1 - b_in_a, a_in_b, alpha)
        ga, gb = gammas(1 - b_in_a, t[0], t[1], alpha), gammas(a_in_b, t[0], t[1], alpha)
        over = hull_over(1 - b_in_a, a_in_b, t[0], t[1], alpha)
        assert over > -1e-9, (a, b, over)
        print("%s + %s: tau_ab %.4f, tau_ba %.4f, alpha %.1f (they split); activities %.6f and %.6f, %.6f and %.6f; no liquid under their tangent" % (
            a, b, t[0], t[1], alpha, (1 - b_in_a) * ga[0], a_in_b * gb[0], b_in_a * ga[1], (1 - a_in_b) * gb[1]))


if __name__ == "__main__":
    main()
