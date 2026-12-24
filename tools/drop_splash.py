#!/usr/bin/env python3
"""A drop's splash's shapes (Stage 1186, GAME_SPEC §11 Drops, A splash): data/splash.json made from the sources'
constants. The crater: Bisighini, Cossali, Tropea and Roisman 2010's two ordinary differential equations (a sphere of
radius a, its centre z below the surface, in drop diameters; time in D/U) as Jain et al. 2019 (eqs. 3, 4) and the
authors' ILASS 2010 abstract (eqs. 1a, 1b) give them, from their initial conditions at tau = 2 (a = a0 + 0.17 tau,
z = -a0 + 0.27 tau); before it the depth 0.44 tau. The jet's heights: read off Fig. 4a (clean water) of
arXiv 2603.15896 (a 2.55 mm drop). --check: the file is what this makes."""
import json
import math
import pathlib
import sys

OUT = pathlib.Path(__file__).resolve().parent.parent / "data" / "splash.json"
A0 = 0.79  # Wang et al. 2023's fit (arXiv 2302.02728)
D = 4.57e-3  # the burette's drop the shapes are solved for, m (docs/TDD_1087 §2.1)
NU = 1.0e-6  # water, m2/s
SIGMA = 0.072  # water, N/m
RHO = 1000.0
G = 9.80665
FALLS_CM = (1, 2, 5, 10, 20)
SAMPLES = 8
# Fig. 4a's points for clean water, read by eye (+-0.2): [Fr, H_J / D]; the origin declared
JET = [[0, 0], [75, 0.8], [147, 3.0], [183, 3.75], [219, 4.05], [287, 6.0], [355, 5.9], [418, 6.45], [478, 7.2]]


def crater(fr, we, re):
    """(tau, depth, half width) in diameters from the model's start to its greatest depth"""
    def rate(y):
        a, da, z, dz = y
        return (da,
                -1.5 * da * da / a - 2 / (a * a * we) - z / (a * fr) + 1.75 * dz * dz / a - 4 * da / (a * a * re),
                dz,
                -3 * da * dz / a - 4.5 * dz * dz / a - 2 / fr - 12 * dz / (a * a * re))

    y, tau, h = [A0 + 0.34, 0.17, -A0 + 0.54, 0.27], 2.0, 1.0e-3
    path = [(tau, y[0] + y[2], math.sqrt(y[0] ** 2 - y[2] ** 2))]
    while True:
        k1 = rate(y)
        k2 = rate([v + h / 2 * k for v, k in zip(y, k1)])
        k3 = rate([v + h / 2 * k for v, k in zip(y, k2)])
        k4 = rate([v + h * k for v, k in zip(y, k3)])
        y = [v + h / 6 * (p + 2 * q + 2 * r + s) for v, p, q, r, s in zip(y, k1, k2, k3, k4)]
        tau += h
        depth = y[0] + y[2]
        if depth < path[-1][1] or tau > 60:
            return path
        path.append((tau, depth, math.sqrt(max(y[0] ** 2 - y[2] ** 2, 0.0))))


def shape(path, tau):
    if tau < 2.0:  # the early stage: as deep as 0.44 tau, opening from the drop's own half width
        return 0.44 * tau, 0.5 + (path[0][2] - 0.5) * math.sqrt(tau / 2.0)
    i = min(int(round((tau - 2.0) / 1.0e-3)), len(path) - 1)
    return path[i][1], path[i][2]


def made():
    rows = []
    for cm in FALLS_CM:
        u = math.sqrt(2 * G * cm / 100)
        fr, we, re = u * u / (G * D), RHO * u * u * D / SIGMA, u * D / NU
        path = crater(fr, we, re)
        tau_max = path[-1][0]
        depth, half = zip(*(shape(path, tau_max * k / SAMPLES) for k in range(SAMPLES + 1)))
        rows.append({"fr": round(fr, 2), "tau_max": round(tau_max, 3), "depth": [round(v, 3) for v in depth],
                     "half": [round(v, 3) for v in half]})
    return {
        "format": "chem-splash/1",
        "note": "A drop's splash (GAME_SPEC §11 Drops; Stage 1186), made by tools/drop_splash.py (never by hand). craters: at each Froude number U^2/(g D), Bisighini's crater from the landing to its greatest depth at tau_max (tau = t U / D), its depth and half width in drop diameters at even shares of tau_max. jet: [Fr, the Worthington jet's height in drop diameters]. jet_least_we: no jet under it. ring_s: how long the whole splash is seen. times: every length is drawn at so many times the law's, so that it is seen. Sources: docs/DATA_SOURCES.md.",
        "craters": rows,
        "jet": JET,
        "jet_least_we": 5,
        "ring_s": 0.18,
        "times": 2,
    }


def text():
    return json.dumps(made(), ensure_ascii=False, indent="\t") + "\n"


if __name__ == "__main__":
    if "--check" in sys.argv:
        if not OUT.exists() or json.loads(OUT.read_text()) != made():
            sys.exit("data/splash.json is not what tools/drop_splash.py makes")
    else:
        OUT.write_text(text())
