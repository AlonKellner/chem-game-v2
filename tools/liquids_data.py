#!/usr/bin/env python3
"""Stage 108: each liquid's own properties (data/liquids.json) from the measured tables in docs/DATA_SOURCES.md
("Other liquids (Stage 108)"), and the fits this stage makes of them. Run from the repository's root:

    python3 -I tools/liquids_data.py            # prints the rows and the fits' errors
    python3 -I tools/liquids_data.py --write    # writes data/liquids.json (water's rows moved from data/solutions.json)

What is fitted here (each documented in docs/DATA_SOURCES.md):
- a liquid's density at 1 atm in Kell's form, (n0 + n1 t + n2 t^2 + n3 t^3) / (1 + b t), b = 0: a cubic in t (C) fitted by
  least squares to the reference equation of state's values (smooth, so that a sealed vessel's Newton steps in
  temperature keep their slope and curvature);
- its rows for convection and conduction in water's columns: rho (the fit), cp (the measured Cp(l) table over the molar
  mass, read between its points and held past its ends), k (the reference correlation's 0.1 MPa values), nu = mu / rho,
  alpha = k / (rho cp), Pr = nu / alpha, beta = -(1 / rho) d rho / dT (the fit's);
- (Stage 99, docs/DATA_SOURCES.md "Each liquid's own, the rest (Stage 99)") its isothermal compressibility at 1 atm in
  Kell's form, a cubic in t fitted to the reference equation of state's values (mercury's Holman and ten Seldam's
  Eq. 59, a quadratic in T, as it is); its surface tension's terms as its source prints them; mercury's density a
  polynomial of the fifth degree in t fitted to Holman and ten Seldam's Eqs. 6 to 9.
"""
import json
import math
import os
import sys

# ---- measured tables (docs/DATA_SOURCES.md, "Other liquids (Stage 108)")

LIQUIDS = {
    "ethanol": {
        "molar_mass": 46.0684,
        # Schroeder, Penoncello and Schroeder 2014's EOS at 0.101325 MPa (CoolProp 8.1.0; checked against REFPROP's
        # values printed by Sotiriadou et al. 2023), g/cm3
        "density": [(0, 0.80641), (10, 0.79794), (20, 0.78942), (25, 0.78513), (30, 0.78082), (40, 0.77209), (50, 0.76319),
                    (60, 0.75405), (70, 0.74463), (75, 0.73978), (78, 0.73683)],
        # Sotiriadou et al. 2023's 0.1 MPa correlation, Eq. 13, mPa s
        "viscosity": [(0, 1.7813), (10, 1.4502), (20, 1.1921), (25, 1.0844), (30, 0.9884), (40, 0.8258), (50, 0.6947),
                      (60, 0.5880), (70, 0.5006), (75, 0.4629), (78.42, 0.4390)],
        # Assael et al. 2013's 0.101 MPa line, Eq. 13: 242.73 - 0.2545 T mW/m/K (275 to 340 K; beyond, its line)
        "conductivity": lambda t: (242.73 - 0.2545 * (t + 273.15)) * 1e-3,
        # Wilhoit et al. 1985, Table 16: Cp(l), J/mol/K by K
        "cp": [(270, 102.73), (280, 105.78), (290, 109.19), (298.15, 112.25), (300, 112.98), (310, 117.16), (320, 121.7),
               (330, 126.6), (340, 131.9), (350, 137.6)],
        "rows": [0, 10, 20, 25, 30, 40, 50, 60, 70, 75, 78],
        # (Stage 99) Schroeder et al. 2014's EOS at 0.101325 MPa (CoolProp 8.1.0): kappa_T, 1/Pa
        "compressibility": [(0, 9.86538e-10), (10, 1.05343e-09), (20, 1.12582e-09), (25, 1.16443e-09), (30, 1.20489e-09),
                            (40, 1.29219e-09), (50, 1.38974e-09), (60, 1.50021e-09), (70, 1.62708e-09), (78, 1.74345e-09)],
        # (Stage 99) Mulero, Cachadina and Parra 2012: sigma = sum a (1 - T / Tc)^n, N/m
        "tension": {"tc_k": 513.9, "terms": [[0.05, 0.952]]},
    },
    "acetone": {
        "molar_mass": 58.0791,
        # Lemmon and Span 2006's EOS at 0.101325 MPa (CoolProp; checked against Sotiriadou et al. 2025's REFPROP values)
        "density": [(0, 0.81218), (10, 0.80129), (20, 0.79027), (25, 0.78470), (30, 0.77909), (40, 0.76771), (50, 0.75612),
                    (55, 0.75023), (56, 0.74904)],
        # Sotiriadou et al. 2025's reference correlation at those densities, mPa s
        "viscosity": [(0, 0.3985), (10, 0.3590), (20, 0.3251), (25, 0.3098), (30, 0.2955), (40, 0.2694), (50, 0.2463),
                      (55, 0.2356), (56, 0.2336)],
        # Sotiriadou et al. 2025's thermal conductivity correlation (lambda0 + delta) at those densities, W/m/K
        "conductivity_rows": [(0, 0.16685), (10, 0.16304), (20, 0.15913), (25, 0.15714), (30, 0.15513), (40, 0.15104),
                              (50, 0.14688), (55, 0.14478), (56, 0.14436)],
        # Wilhoit et al. 1985, Table 82
        "cp": [(250, 119.7), (260, 120.6), (270, 121.8), (280, 123.3), (290, 125.0), (298.15, 126.6), (300, 127.0), (310, 129.0),
               (320, 132.0)],
        "rows": [0, 10, 20, 25, 30, 40, 50, 55, 56],
        # (Stage 99) Lemmon and Span 2006's EOS at 0.101325 MPa (CoolProp 8.1.0)
        "compressibility": [(0, 1.03725e-09), (10, 1.13299e-09), (20, 1.24097e-09), (25, 1.30024e-09), (30, 1.36347e-09),
                            (40, 1.50334e-09), (50, 1.66421e-09), (56, 1.77269e-09)],
        "tension": {"tc_k": 508.1, "terms": [[0.0633, 1.16]]},
    },
    "cyclohexane": {
        "molar_mass": 84.1595,
        # Zhou et al. 2014's EOS and Tariq et al. 2014's viscosity, NIST WebBook's isobar at 0.101325 MPa
        "density": [(6.71, 0.79110), (10, 0.78803), (15, 0.78337), (20, 0.77868), (25, 0.77397), (30, 0.76923), (40, 0.75968),
                    (50, 0.75002), (60, 0.74023), (70, 0.73029), (75, 0.72526), (80, 0.72019), (80.71, 0.71946)],
        "viscosity": [(6.71, 1.2522), (10, 1.1728), (15, 1.0656), (20, 0.97251), (25, 0.89119), (30, 0.81983), (40, 0.70111),
                      (50, 0.60689), (60, 0.53057), (70, 0.46760), (75, 0.44009), (80, 0.41482), (80.71, 0.41137)],
        # Koutian et al. 2017, NIST WebBook's isobar, W/m/K by K
        "conductivity_k": [(280, 0.12405), (290, 0.12068), (300, 0.11761), (310, 0.11482), (320, 0.11228), (330, 0.10996),
                           (340, 0.10783), (350, 0.10587), (353.86, 0.10516)],
        # Zhou et al. 2014's EOS, Cp(l) J/mol/K by K
        "cp": [(280, 149.36), (285, 151.30), (290, 153.24), (295, 155.21), (300, 157.18), (310, 161.15), (320, 165.16),
               (330, 169.21), (340, 173.30), (350, 177.45), (353.86, 179.07)],
        "rows": [6.71, 10, 15, 20, 25, 30, 40, 50, 60, 70, 75, 80],
        # (Stage 99) Zhou et al. 2014's EOS at 0.101325 MPa (CoolProp 8.1.0)
        "compressibility": [(6.71, 9.71914e-10), (10, 9.97746e-10), (20, 1.08213e-09), (25, 1.12794e-09), (30, 1.17638e-09),
                            (40, 1.28195e-09), (50, 1.40058e-09), (60, 1.53435e-09), (70, 1.68576e-09), (80, 1.85791e-09)],
        "tension": {"tc_k": 553.64, "terms": [[0.06485, 1.263]]},
        "dissolves": False,
    },
}


# ---- (Stage 99) mercury (docs/DATA_SOURCES.md, "Mercury, a liquid of its own (Stage 99)")

def mercury_density(t):
    """Holman and ten Seldam 1994, Eqs. 6 to 9: g/cm3 at t C (253 to 573 K), from Cook's 13545.854 kg/m3 at 293.150 K and
    Beattie's secant expansion from 273.15 K as Ambrose refitted it (ITS-90)"""
    secant = lambda k: 182.3887e-6 - 1.01689e-8 * k + 2.2231e-11 * k ** 2 + 1.5558e-14 * k ** 3
    at0 = 13545.854 * (1.0 + secant(293.15) * 20.0)  # their Eq. 9: 13595.08
    return at0 / (1.0 + secant(t + 273.15) * t) / 1000.0


def mercury_viscosity(t):
    """Assael et al. 2012, Eq. 2 and Table 5: log10(eta / mPa s) = -0.2561 + 132.29 / T (234 to 600 K)"""
    return 10.0 ** (-0.2561 + 132.29 / (t + 273.15))


# ---- (Stage 99) dodecane (docs/DATA_SOURCES.md, "Dodecane (Stage 99)"): Lemmon and Huber 2004's equation of state and
# Huber, Laesecke and Perkins 2004's viscosity and thermal conductivity at 0.101325 MPa (CoolProp 8.1.0)
DODECANE = [  # t C, rho kg/m3, kappa_T 1/Pa, mu mPa s, k W/m/K, cp J/mol/K
    (0, 764.344, 8.42540e-10, 2.26936, 0.14149, 364.085), (10, 756.870, 9.00365e-10, 1.81467, 0.13897, 368.924),
    (20, 749.437, 9.62579e-10, 1.48853, 0.13651, 374.119), (25, 745.731, 9.95481e-10, 1.35886, 0.13530, 376.833),
    (30, 742.031, 1.02967e-09, 1.24621, 0.13411, 379.618), (40, 734.642, 1.10218e-09, 1.06098, 0.13176, 385.380),
    (50, 727.257, 1.18075e-09, 0.91600, 0.12945, 391.364), (60, 719.864, 1.26610e-09, 0.80022, 0.12719, 397.537),
    (80, 705.013, 1.46059e-09, 0.62843, 0.12279, 410.336), (100, 689.999, 1.69405e-09, 0.50830, 0.11850, 423.585),
    (120, 674.731, 1.97798e-09, 0.42014, 0.11432, 437.142), (140, 659.110, 2.32854e-09, 0.35279, 0.11023, 450.911),
    (160, 643.024, 2.76903e-09, 0.29956, 0.10619, 464.834), (180, 626.343, 3.33421e-09, 0.25624, 0.10222, 478.893),
    (200, 608.905, 4.07806e-09, 0.22008, 0.09827, 493.120), (216, 594.270, 4.85920e-09, 0.19503, 0.09514, 504.680),
]
LIQUIDS["dodecane"] = {
    "molar_mass": 170.33484,
    "density": [(r[0], r[1] / 1000.0) for r in DODECANE],
    "density_degree": 5,
    "viscosity": [(r[0], r[3]) for r in DODECANE],
    "conductivity_rows": [(r[0], r[4]) for r in DODECANE],
    "cp": [(r[0] + 273.15, r[5]) for r in DODECANE],
    "rows": [r[0] for r in DODECANE],
    "compressibility": [(r[0], r[2]) for r in DODECANE],
    "compressibility_degree": 5,
    # Mulero, Cachadina and Parra 2012
    "tension": {"tc_k": 658.1, "terms": [[0.0154, 4.18], [0.048, 1.17]]},
    "dissolves": False,
}

MERCURY_ROWS = [-20, 0, 20, 25, 40, 60, 80, 100, 150, 200, 250, 300]
LIQUIDS["mercury"] = {
    "molar_mass": 200.592,
    "density": [(t, mercury_density(t)) for t in range(-20, 301, 10)],
    "density_degree": 5,
    "viscosity": [(t, float("%.5g" % mercury_viscosity(t))) for t in MERCURY_ROWS],
    # Ho, Powell and Liley 1972, p. 364: the liquid's recommended values, W/m/K by K
    "conductivity_k": [(234.288, 6.97), (250, 7.32), (273.2, 7.82), (298.2, 8.30), (300, 8.34), (323.2, 8.74), (350, 9.15),
                       (373.2, 9.47), (400, 9.84), (473.2, 10.7), (500, 11.0), (573.2, 11.7), (600, 12.0)],
    # NIST-JANAF, Hg(cr,l): Cp, J/mol/K by K
    "cp": [(234.29, 28.476), (250, 28.351), (298.15, 27.978), (300, 27.963), (350, 27.639), (400, 27.414), (450, 27.267),
           (500, 27.175), (600, 27.139)],
    "rows": MERCURY_ROWS,
    # Holman and ten Seldam 1994, Eq. 59 (293 to 323 K): kappa = 2.7018e-5 + 41.909e-9 T + 7.52e-12 T^2, 1/MPa
    "compressibility": [(t, (2.7018e-5 + 41.909e-9 * (t + 273.15) + 7.52e-12 * (t + 273.15) ** 2) * 1e-6) for t in (20, 25, 30, 35, 40, 45, 50)],
    # Jasper 1972, Table 60: gamma = 490.6 - 0.2049 t mN/m (t in C), as a (1 - T / tc) with tc where the line is nought
    "compressibility_degree": 2,
    "tension": {"tc_k": round(273.15 + 490.6 / 0.2049, 3), "terms": [[round((490.6 + 0.2049 * 273.15) * 1e-3, 7), 1.0]]},
    "dissolves": False,
    # (Stage 100) on borosilicate glass (Corning 7740) at 25 C, the equilibrium angle (advancing 133, receding 134):
    # Schwartz and Ellison, NASA CR-54708 (1966), Table XI
    "contact_glass_deg": 133.5,
}


# NRTL, each pair fitted by tools/nrtl_fit.py to measured isobaric VLE with this table's own vapour pressures
# (docs/DATA_SOURCES.md, "Liquids that mix (Stage 108)"): tau_ab, tau_ba, alpha; held at every temperature
PAIRS = [
    {"id": "ethanol_water", "a": "ethanol", "b": "water", "tau_ab": 0.1133, "tau_ba": 1.6817, "alpha": 0.4027,
     "source": "Kamihama et al. 2012 at 101.3 kPa (21 points): T rms 0.09 K, y rms 0.0015; azeotrope x 0.887 at 351.30 K"},
    {"id": "acetone_water", "a": "acetone", "b": "water", "tau_ab": 0.5392, "tau_ba": 1.5128, "alpha": 0.2302,
     "source": "Reinders and de Minjer 1947 at 101.33 kPa (13 points, x to 0.736): T rms 1.0 K, y rms 0.020"},
    {"id": "acetone_ethanol", "a": "acetone", "b": "ethanol", "tau_ab": 0.0738, "tau_ba": 0.5250, "alpha": 0.3,
     "source": "Ku and Tu 2005 at 101.32 kPa (19 points): T rms 0.42 K, y rms 0.007"},
    {"id": "ethanol_cyclohexane", "a": "ethanol", "b": "cyclohexane", "tau_ab": 1.4040, "tau_ba": 2.3067, "alpha": 0.4583,
     "source": "Li et al. 2018 (x >= 0.03) and Zhao et al. 2006 at 101.3 kPa, held stable (one liquid at every share): Zhao's T rms 0.81 K; azeotrope x 0.445 at 337.64 K"},
    {"id": "acetone_cyclohexane", "a": "acetone", "b": "cyclohexane", "tau_ab": 0.9632, "tau_ba": 1.0293, "alpha": 0.4125,
     "source": "Mejia et al. 2008 at 94 kPa (20 points): T rms 0.16 K, y rms 0.0024; azeotrope x 0.757 at 324.47 K"},
    {"id": "water_cyclohexane", "a": "water", "b": "cyclohexane", "tau_ab": 9.5609, "tau_ba": 6.5071, "alpha": 0.2, "splits": True,
     "source": "the mutual solubilities at 298 K (IUPAC SDS-37's best: x 1.2e-5 and 3.7e-4)"},
    # (Stage 99) the pairs with dodecane and with mercury, each from its two solubilities at 298 K (tools/nrtl_fit.py's
    # SPLITS; docs/DATA_SOURCES.md, "Liquids that do not mix (Stage 99)")
    {"id": "water_dodecane", "a": "water", "b": "dodecane", "tau_ab": 19.9194, "tau_ba": 7.0666, "alpha": 0.2, "splits": True,
     "source": "IUPAC-NIST SDS 81 part 10 (Shaw et al. 2006): dodecane in water x 4.0e-10, water in dodecane x 6.1e-4, at 298.2 K"},
    {"id": "mercury_water", "a": "mercury", "b": "water", "tau_ab": 17.4918, "tau_ba": 15.9911, "alpha": 0.1, "splits": True,
     "source": "IUPAC SDS-29 (Clever 1987): mercury in water x 5.42e-9 at 298.15 K; water in mercury never measured, a part in 1e9 here"},
    {"id": "mercury_cyclohexane", "a": "mercury", "b": "cyclohexane", "tau_ab": 17.0484, "tau_ba": 10.4693, "alpha": 0.1, "splits": True,
     "source": "IUPAC SDS-29, Table 1: mercury in cyclohexane x 12.8e-7 at 298.15 K; cyclohexane in mercury a part in 1e9 here"},
    {"id": "mercury_dodecane", "a": "mercury", "b": "dodecane", "tau_ab": 17.0456, "tau_ba": 10.2458, "alpha": 0.1, "splits": True,
     "source": "IUPAC SDS-29's equation for mercury in the normal alkanes, 9.48e-6 mol/kg at 298.15 K, at dodecane's molar mass: x 1.6e-6; dodecane in mercury a part in 1e9 here"},
    {"id": "mercury_ethanol", "a": "mercury", "b": "ethanol", "tau_ab": 17.1512, "tau_ba": 12.6264, "alpha": 0.1, "splits": True,
     "source": "between IUPAC SDS-29's mercury in methanol (x 11.4e-8) and in 2-propanol (20.4e-8) at 298.15 K: x 1.5e-7 (in ethanol never measured); ethanol in mercury a part in 1e9 here"},
    {"id": "mercury_acetone", "a": "mercury", "b": "acetone", "tau_ab": 17.1512, "tau_ba": 12.6264, "alpha": 0.1, "splits": True,
     "source": "Gallup 2018: mercury in acetone, a mass ratio of 5.2e-7 at 293.15 K, x 1.5e-7; acetone in mercury a part in 1e9 here"},
]


def between(table, x):
    """read a table between its points, held past its ends"""
    if x <= table[0][0]:
        return table[0][1]
    for (x0, y0), (x1, y1) in zip(table, table[1:]):
        if x <= x1:
            return y0 + (y1 - y0) * (x - x0) / (x1 - x0)
    return table[-1][1]


def cubic_fit(points, degree=3, scale=1000.0):
    """least squares of rho (kg/m3) = n0 + n1 t + n2 t^2 + n3 t^3 (Stage 99: of any degree to 5, of anything by t, t
    scaled by its span in the solve)"""
    n = degree + 1
    span = (max(abs(t) for t, _ in points) or 1.0) if degree > 3 else 1.0  # (a cubic as Stage 108 solved it)
    rows = [[(t / span) ** k for k in range(n)] for t, _ in points]
    ys = [rho * scale for _, rho in points]
    a = [[sum(r[i] * r[j] for r in rows) for j in range(n)] for i in range(n)]
    b = [sum(r[i] * y for r, y in zip(rows, ys)) for i in range(n)]
    m = [a[i] + [b[i]] for i in range(n)]
    for c in range(n):
        p = max(range(c, n), key=lambda r: abs(m[r][c]))
        m[c], m[p] = m[p], m[c]
        for r in range(n):
            if r != c:
                f = m[r][c] / m[c][c]
                m[r] = [m[r][k] - f * m[c][k] for k in range(n + 1)]
    return [m[i][n] / m[i][i] / span ** i for i in range(n)]


def build(name, d):
    n = cubic_fit(d["density"], d.get("density_degree", 3))
    n = n + [0.0] * (6 - len(n))
    rho = lambda t: sum(c * t ** k for k, c in enumerate(n))
    drho = lambda t: sum(k * c * t ** (k - 1) for k, c in enumerate(n) if k > 0)
    worst = max(abs(rho(t) / (r * 1000.0) - 1.0) for t, r in d["density"])
    lo, hi = d["density"][0][0], d["density"][-1][0]
    rows = []
    for t in d["rows"]:
        r = rho(t)
        cp = between(d["cp"], t + 273.15) / d["molar_mass"] * 1000.0  # J/kg/K
        if "conductivity" in d:
            k = d["conductivity"](t)
        elif "conductivity_rows" in d:
            k = between(d["conductivity_rows"], t)
        else:
            k = between(d["conductivity_k"], t + 273.15)
        mu = between(d["viscosity"], t) * 1e-3
        nu = mu / r
        alpha = k / (r * cp)
        rows.append({"celsius": t, "rho": round(r, 3), "cp": round(cp, 1), "k": round(k, 5), "alpha": float("%.4g" % alpha),
                     "nu": float("%.4g" % nu), "pr": round(nu / alpha, 3) if nu / alpha >= 1.0 else float("%.4g" % (nu / alpha)), "beta": float("%.4g" % (-drho(t) / r))})
    entry = {
        "id": name,
        "density": {"source": "a cubic in t fitted to the reference equation of state's densities at 1 atm (tools/liquids_data.py)" if "density_degree" not in d
                    else "a polynomial of degree %d in t fitted to its source's equation (tools/liquids_data.py)" % d["density_degree"],
                    "numerator": [float("%.10g" % v) for v in n], "b": 0.0, "celsius": [lo, hi]},
    }
    if "compressibility" in d:  # (Stage 99) 1/kPa, as water's is printed
        degree = d.get("compressibility_degree", 3)
        k = cubic_fit(d["compressibility"], degree, 1000.0)
        k = k + [0.0] * (6 - len(k))
        fit = lambda t: sum(c * t ** j for j, c in enumerate(k))
        entry["compressibility"] = {"source": "a cubic in t fitted to its source's isothermal compressibility at 1 atm (tools/liquids_data.py)",
                                    "numerator_per_kpa": [float("%.10g" % v) for v in k], "b": 0.0,
                                    "celsius": [d["compressibility"][0][0], d["compressibility"][-1][0]]}
        entry["compressibility_worst"] = max(abs(fit(t) / (v * 1000.0) - 1.0) for t, v in d["compressibility"])
    if "tension" in d:
        entry["tension"] = d["tension"]
    if not d.get("dissolves", True):
        entry["dissolves"] = False
    if "contact_glass_deg" in d:  # (Stage 100) its angle of contact with glass (none: it wets it, 0)
        entry["contact_glass_deg"] = d["contact_glass_deg"]
    entry["viscosity"] = [{"celsius": t, "mpa_s": v} for t, v in d["viscosity"]]
    entry["solvent"] = rows
    return entry, worst


def compact(doc):
    """the file as data/solutions.json is written: a row of a table on a line of its own"""
    one = lambda v: json.dumps(v, ensure_ascii=False)
    out = ["{", '\t"format": %s,' % one(doc["format"]), '\t"note": %s,' % one(doc["note"]), '\t"liquids": [']
    for i, l in enumerate(doc["liquids"]):
        out.append("\t\t{")
        keys = list(l.keys())
        for j, k in enumerate(keys):
            end = "," if j + 1 < len(keys) else ""
            if isinstance(l[k], list) and k in ("viscosity", "solvent"):
                out.append('\t\t\t"%s": [' % k)
                for r, row in enumerate(l[k]):
                    out.append("\t\t\t\t" + one(row) + ("," if r + 1 < len(l[k]) else ""))
                out.append("\t\t\t]" + end)
            else:
                out.append('\t\t\t"%s": %s%s' % (k, one(l[k]), end))
        out.append("\t\t}" + ("," if i + 1 < len(doc["liquids"]) else ""))
    out.append("\t]" + ("," if "pairs" in doc else ""))
    if "pairs" in doc:
        out.append('\t"pairs": [')
        for r, row in enumerate(doc["pairs"]):
            out.append("\t\t" + one(row) + ("," if r + 1 < len(doc["pairs"]) else ""))
        out.append("\t]")
    out.append("}")
    return "\n".join(out) + "\n"


def main():
    out = []
    for name, d in LIQUIDS.items():
        entry, worst = build(name, d)
        k_worst = entry.pop("compressibility_worst", None)
        out.append(entry)
        print("%s: density fit %s, worst %.4f %% over %g to %g C" % (name, entry["density"]["numerator"], 100 * worst,
                                                                       d["density"][0][0], d["density"][-1][0]))
        if k_worst is not None:
            print("   compressibility fit %s, worst %.4f %%" % (entry["compressibility"]["numerator_per_kpa"][:4], 100 * k_worst))
        for r in entry["solvent"]:
            print("   ", r)
    if "--write" in sys.argv:
        # water's rows as they were in data/solutions.json before Stage 108 (git show 709dd1a:data/solutions.json)
        import subprocess
        solutions = json.loads(subprocess.run(["git", "show", "709dd1a:data/solutions.json"], capture_output=True, text=True, check=True).stdout)
        water = {"id": "water",
                 "note": "viscosity: water's at 0.5 MPa (the liquid to 150 C), mPa s, by rising temperature, read between points in "
                         "its logarithm, held beyond the ends. solvent: saturated liquid water's properties by temperature (by "
                         "the IAPWS releases, tools/water_air.py: rho kg/m3, cp J/kg K, k W/m K, alpha and nu m2/s, Pr, beta 1/K), "
                         "read between rows, held beyond the ends: its density, for what floats on what (a column's layers, GAME_SPEC "
                         "§6), its conduction, and boiling's bubbles (§11)."}
        for key in ("density", "compressibility", "viscosity", "solvent"):
            water[key] = solutions[key]
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import water_air
        water["solvent"] = water_air.rows()  # (Stage 675)
        doc = {
            "format": "chem-liquids/1",
            "note": "Each liquid's own properties (GAME_SPEC §10, Stage 108): pairs, two liquids that mix otherwise than ideally (NRTL: ln gamma of each from tau_ab, tau_ba and alpha, held at every temperature; a pair not listed mixes ideally; splits: they separate where they meet). Liquids: its density at 1 atm in Kell's form (t in C; "
                    "beyond its range, its value and slope at the end), its compressibility (Stage 99: each liquid's own, "
                    "in Kell's form, 1/kPa), its surface tension against its vapour (Stage 99: tension, the sum of a (1 - T / "
                    "tc_k)^n over its terms [a N/m, n]; water's is data/flow.json's), whether it holds what is dissolved "
                    "(Stage 99: dissolves, false for mercury and the oils: molality is per the liquids that do), its angle of contact with glass in degrees (Stage 100: contact_glass_deg; none: it wets glass, 0, as water does clean glass), its viscosity "
                    "by temperature, and its rows for convection and conduction. Water first: a liquid with no entry, and "
                    "every solute, grows and flows as water does. "
                    "Water's rows are Stage 47's, 65's, 67's and 88's, moved here from data/solutions.json unchanged.",
            "liquids": [water] + out,
            "pairs": PAIRS,
        }
        with open("data/liquids.json", "w") as f:
            f.write(compact(doc))
        print("wrote data/liquids.json")


if __name__ == "__main__":
    main()
