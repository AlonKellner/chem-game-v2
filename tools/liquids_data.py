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
  alpha = k / (rho cp), Pr = nu / alpha, beta = -(1 / rho) d rho / dT (the fit's).
"""
import json
import math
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
    },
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
     "source": "the mutual solubilities at 298 K (IUPAC SDS-37's best: x 1.2e-5 and 3.7e-4); they separate: until layers of liquids, a cell holding both mixes them ideally"},
]


def between(table, x):
    """read a table between its points, held past its ends"""
    if x <= table[0][0]:
        return table[0][1]
    for (x0, y0), (x1, y1) in zip(table, table[1:]):
        if x <= x1:
            return y0 + (y1 - y0) * (x - x0) / (x1 - x0)
    return table[-1][1]


def cubic_fit(points):
    """least squares of rho (kg/m3) = n0 + n1 t + n2 t^2 + n3 t^3"""
    rows = [[t ** k for k in range(4)] for t, _ in points]
    ys = [rho * 1000.0 for _, rho in points]
    a = [[sum(r[i] * r[j] for r in rows) for j in range(4)] for i in range(4)]
    b = [sum(r[i] * y for r, y in zip(rows, ys)) for i in range(4)]
    m = [a[i] + [b[i]] for i in range(4)]
    for c in range(4):
        p = max(range(c, 4), key=lambda r: abs(m[r][c]))
        m[c], m[p] = m[p], m[c]
        for r in range(4):
            if r != c:
                f = m[r][c] / m[c][c]
                m[r] = [m[r][k] - f * m[c][k] for k in range(5)]
    return [m[i][4] / m[i][i] for i in range(4)]


def build(name, d):
    n = cubic_fit(d["density"])
    rho = lambda t: n[0] + t * (n[1] + t * (n[2] + t * n[3]))
    drho = lambda t: n[1] + t * (2.0 * n[2] + t * 3.0 * n[3])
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
                     "nu": float("%.4g" % nu), "pr": round(nu / alpha, 3), "beta": float("%.4g" % (-drho(t) / r))})
    entry = {
        "id": name,
        "density": {"source": "a cubic in t fitted to the reference equation of state's densities at 1 atm (tools/liquids_data.py)",
                    "numerator": [float("%.10g" % v) for v in n] + [0.0, 0.0], "b": 0.0, "celsius": [lo, hi]},
        "viscosity": [{"celsius": t, "mpa_s": v} for t, v in d["viscosity"]],
        "solvent": rows,
    }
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
            if isinstance(l[k], list):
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
        out.append(entry)
        print("%s: density fit %s, worst %.4f %% over %g to %g C" % (name, entry["density"]["numerator"][:4], 100 * worst,
                                                                       d["density"][0][0], d["density"][-1][0]))
        for r in entry["solvent"]:
            print("   ", r)
    if "--write" in sys.argv:
        # water's rows as they were in data/solutions.json before Stage 108 (git show 709dd1a:data/solutions.json)
        import subprocess
        solutions = json.loads(subprocess.run(["git", "show", "709dd1a:data/solutions.json"], capture_output=True, text=True, check=True).stdout)
        water = {"id": "water",
                 "note": "viscosity: water's at 0.5 MPa (the liquid to 150 C), mPa s, by rising temperature, read between points in "
                         "its logarithm, held beyond the ends. solvent: saturated liquid water's properties by temperature (Lienhard, "
                         "A Heat Transfer Textbook 6.00, Table A.3: rho kg/m3, cp J/kg K, k W/m K, alpha and nu m2/s, Pr, beta 1/K), "
                         "read between rows, held beyond the ends: its density, for what floats on what (a column's layers, GAME_SPEC "
                         "§6), its conduction, and boiling's bubbles (§11)."}
        for key in ("density", "compressibility", "viscosity", "solvent"):
            water[key] = solutions[key]
        doc = {
            "format": "chem-liquids/1",
            "note": "Each liquid's own properties (GAME_SPEC §10, Stage 108): pairs, two liquids that mix otherwise than ideally (NRTL: ln gamma of each from tau_ab, tau_ba and alpha, held at every temperature; a pair not listed mixes ideally; splits: they separate where they meet). Liquids: its density at 1 atm in Kell's form (t in C; "
                    "beyond its range, its value and slope at the end), its compressibility (water's alone: every liquid "
                    "gives as water does until Stage 99), its viscosity by temperature, and its rows for convection and "
                    "conduction. Water first: a liquid with no entry, and every solute, grows and flows as water does. "
                    "Water's rows are Stage 47's, 65's, 67's and 88's, moved here from data/solutions.json unchanged.",
            "liquids": [water] + out,
            "pairs": PAIRS,
        }
        with open("data/liquids.json", "w") as f:
            f.write(compact(doc))
        print("wrote data/liquids.json")


if __name__ == "__main__":
    main()
