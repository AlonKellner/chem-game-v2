#!/usr/bin/env python3
"""Stage 582 (GAME_SPEC §8 "A substance's phases", §10 "Each liquid's own"): the molten metals' own rows in
data/liquids.json, each from its source's own equations (docs/DATA_SOURCES.md, "Molten metals (Stage 582)"). Run from
the repository's root:

    python3 -I tools/molten_data.py            # prints the rows
    python3 -I tools/molten_data.py --write    # puts them into data/liquids.json by id, the rest of the file as it is

Each liquid's density is its source's line in T, written in Kell's form in t (C) exactly (no fit); its viscosity its
source's equation at the rows; its isothermal compressibility from what was measured, the adiabatic one by the speed of
sound and the thermodynamic identity kappa_T = 1 / (rho u^2) + T alpha^2 / (rho c_p), a cubic in t fitted to it; its
surface tension its source's line, sigma = A - B T, as a (1 - T / tc) with tc = A / B where the line is nought; its
pairs with the molecular liquids mercury's (`pairs_of`).
(tools/liquids_data.py writes the other liquids' rows from their tables; it predates the hand-kept keys of Stages 130,
427 and 560, so this one edits the file in place.)
"""
import json
import math
import sys

K0 = 273.15


def lead():
    # OECD/NEA, Handbook on Lead-bismuth Eutectic Alloy and Lead Properties (2015 ed., NEA No. 7268), Table 2.19.1
    tm = 600.612  # ITS-90's fixed point (the handbook: 600.6 K)
    return {
        "id": "molten_lead", "molar_mass": 207.2, "tm": tm, "high": 1000.0,
        "rho": (11441.0, 1.2795, 0.0),  # rho = a - b (T - t0), kg/m3: 11441 - 1.2795 T (601 to 1900 K, 1 %)
        "mu": lambda T: 4.55e-4 * math.exp(1069.0 / T),  # Pa s (601 to 1500 K, 5 %)
        "cp": lambda T: 176.2 - 4.923e-2 * T + 1.544e-5 * T * T - 1.524e6 / (T * T),  # J/kg/K (601 to 1300 K, 5 %)
        "k": lambda T: 9.2 + 0.011 * T,  # W/m/K (601 to 1400 K, 15 %)
        "u": lambda T: 1953.0 - 0.246 * T,  # m/s, sound (601 to 2000 K, 2 %)
        "sigma": (525.9e-3, 0.113e-3),  # N/m: 525.9 - 0.113 T mN/m (601 to 1300 K, 4 %)
    }


def zinc():
    # Assael et al. 2012, J. Phys. Chem. Ref. Data 41, 033101, Eqs. 1 and 2, Tables 2 and 5; the rest as cited
    tm = 692.677
    return {
        "id": "molten_zinc", "molar_mass": 65.38, "tm": tm, "high": 1100.0,
        "rho": (6559.0, 0.884, tm),  # kg/m3 (692 to 910 K, 0.7 %)
        "mu": lambda T: 1e-3 * 10.0 ** (-0.3291 + 631.12 / T),  # Pa s (695 to 1100 K, 9.3 %)
        "cp": lambda T: 31.380 / 65.38e-3,  # NIST-JANAF Zn(l): 31.380 J/mol/K
        "k": lambda T: 9.592 + 0.05760 * T,  # W/m/K: Iida and Guthrie 2015, Table 17.11 (692 to 873 K), a line through it
        "u": lambda T: 3082.0 - 0.337 * T,  # m/s: Blairs 2007
        "sigma": (789e-3 + 0.21e-3 * 693.0, 0.21e-3),  # N/m: Mills and Su 2006, 789 - 0.21 (T - 693) mN/m
    }


def aluminium():
    # Assael et al. 2006, J. Phys. Chem. Ref. Data 35, 285, Eqs. 1 and 19; Leitner et al. 2017, Metall. Mater. Trans. A
    # 48, 3036, Table I
    tm = 933.473
    return {
        "id": "molten_aluminium", "molar_mass": 26.9815385, "tm": tm, "high": 1300.0,
        "rho": (2377.23, 0.311, 933.47),  # kg/m3 (933 to 1190 K, 0.7 %)
        "mu": lambda T: 1e-3 * 10.0 ** (-0.7324 + 803.49 / T),  # Pa s (933 to 1270 K, 13.7 %)
        "cp": lambda T: 31.751 / 26.9815385e-3,  # NIST-JANAF Al(l): 31.751 J/mol/K
        "k": lambda T: 33.9 + 7.892e-2 * T - 2.099e-5 * T * T,  # W/m/K: Leitner (Tm to 1491 K)
        "u": lambda T: 5122.0 - 0.474 * T,  # m/s: Blairs 2007
        "sigma": (993e-3, 0.127e-3),  # N/m: Leitner, 993 - 0.127 T mN/m (Tm to 1550 K)
    }


METALS = [lead(), zinc(), aluminium()]


def density(m, T):
    a, b, t0 = m["rho"]
    return a - b * (T - t0)


def kappa_t(m, T):
    """isothermal compressibility, 1/Pa: the adiabatic one by the speed of sound, and T alpha^2 / (rho c_p)"""
    rho, u, cp = density(m, T), m["u"](T), m["cp"](T)
    alpha = m["rho"][1] / rho
    return 1.0 / (rho * u * u) + T * alpha * alpha / (rho * cp)


def cubic(points):
    """least squares of y = c0 + c1 t + c2 t^2 + c3 t^3, t scaled by its span in the solve"""
    span = max(abs(t) for t, _ in points)
    rows = [[(t / span) ** k for k in range(4)] for t, _ in points]
    a = [[sum(r[i] * r[j] for r in rows) for j in range(4)] + [sum(r[i] * y for r, (_, y) in zip(rows, points))] for i in range(4)]
    for c in range(4):
        p = max(range(c, 4), key=lambda r: abs(a[r][c]))
        a[c], a[p] = a[p], a[c]
        for r in range(4):
            if r != c:
                f = a[r][c] / a[c][c]
                a[r] = [a[r][k] - f * a[c][k] for k in range(5)]
    return [a[i][4] / a[i][i] / span ** i for i in range(4)]


def rows_of(m):
    lo = m["tm"] - K0
    hi = round(m["high"] - K0, 3)
    ts = [round(lo, 3)] + [t for t in range(int(lo // 50 + 1) * 50, int(hi) + 1, 50)]
    return ts + ([hi] if hi > ts[-1] else [])


def entry(m):
    a, b, t0 = m["rho"]
    lo, hi = round(m["tm"] - K0, 3), round(m["high"] - K0, 3)
    ts = rows_of(m)
    kpa = [(t, kappa_t(m, t + K0) * 1e3) for t in ts]  # 1/kPa
    k = cubic(kpa)
    worst = max(abs(sum(c * t ** j for j, c in enumerate(k)) / v - 1.0) for t, v in kpa)
    solvent = []
    for t in ts:
        T = t + K0
        rho, cp, kk, mu = density(m, T), m["cp"](T), m["k"](T), m["mu"](T)
        nu, alpha = mu / rho, kk / (rho * cp)
        solvent.append({"celsius": t, "rho": round(rho, 3), "cp": round(cp, 2), "k": round(kk, 4), "alpha": float("%.4g" % alpha),
                        "nu": float("%.4g" % nu), "pr": float("%.4g" % (nu / alpha)), "beta": float("%.4g" % (b / rho))})
    A, B = m["sigma"]
    return {
        "id": m["id"],
        "density": {"source": "its source's line in T, exactly (tools/molten_data.py)",
                    "numerator": [float("%.10g" % (a - b * (K0 - t0))), -b, 0.0, 0.0, 0.0, 0.0], "b": 0.0, "celsius": [lo, hi]},
        "compressibility": {"source": "1 / (rho u^2) + T alpha^2 / (rho c_p) from its sources, a cubic in t fitted to it (tools/molten_data.py)",
                            "numerator_per_kpa": [float("%.10g" % v) for v in k] + [0.0, 0.0], "b": 0.0, "celsius": [lo, hi]},
        "tension": {"tc_k": round(A / B, 3), "terms": [[round(A, 7), 1.0]]},
        "dissolves": False,
        "viscosity": [{"celsius": t, "mpa_s": float("%.5g" % (m["mu"](t + K0) * 1e3))} for t in ts],
        "solvent": solvent,
    }, worst


# (design) a molten metal and a molecular liquid take up none of each other: each in the other at exp(-TAU) of its
# activity, under a quantum (1e-12 mol) at a bench's amounts. With no pair the two would mix ideally, and a lump of
# aluminium in boiling water would go into it as a melt; with mercury's (its measured 5.4e-9 in water) a solid
# metal under water would still send a trace of melt into it, which none does
TAU = 40.0


def pairs_of(doc):
    """each molten metal with each liquid mercury splits from (the molecular liquids), apart at TAU both ways, NRTL's
    alpha mercury's"""
    out = []
    for m in METALS:
        for p in doc["pairs"]:
            if p["a"] == "mercury" and p.get("splits"):
                q = {"id": "%s_%s" % (m["id"], p["b"]), "a": m["id"], "b": p["b"], "tau_ab": TAU, "tau_ba": TAU, "alpha": p["alpha"],
                     "splits": True, "source": "a liquid metal and %s take up none of each other: under a quantum at a bench's amounts (design; none measured; tools/molten_data.py)" % p["b"]}
                out.append(q)
    return out


def put_pairs(text, made):
    """each made pair in data/liquids.json's "pairs", by id: in its place, or after the last; a pair a line"""
    one = lambda v: json.dumps(v, ensure_ascii=False)
    lines = text.split("\n")
    for e in made:
        doc = json.loads("\n".join(lines))
        ids = [p["id"] for p in doc["pairs"]]
        start = lines.index('\t"pairs": [')
        rows = [i for i in range(start + 1, len(lines)) if lines[i].startswith("\t\t{")][:len(ids)]
        if e["id"] in ids:
            n = ids.index(e["id"])
            lines[rows[n]] = "\t\t" + one(e) + ("," if lines[rows[n]].endswith(",") else "")
        else:
            last = rows[-1]
            if not lines[last].endswith(","):
                lines[last] += ","
            lines.insert(last + 1, "\t\t" + one(e))
    return "\n".join(lines)


def put(text, made):
    """each made entry in data/liquids.json's "liquids", by id: in its place, or after the last; a row of a table a line"""
    one = lambda v: json.dumps(v, ensure_ascii=False)
    doc = json.loads(text)
    lines = text.split("\n")
    for e in made:
        block = ["\t\t{"]
        keys = list(e.keys())
        for j, key in enumerate(keys):
            end = "," if j + 1 < len(keys) else ""
            if key in ("viscosity", "solvent"):
                block.append('\t\t\t"%s": [' % key)
                block += ["\t\t\t\t" + one(r) + ("," if i + 1 < len(e[key]) else "") for i, r in enumerate(e[key])]
                block.append("\t\t\t]" + end)
            else:
                block.append('\t\t\t"%s": %s%s' % (key, one(e[key]), end))
        block.append("\t\t}")
        ids = [l["id"] for l in doc["liquids"]]
        starts = [i for i, l in enumerate(lines) if l == "\t\t{"]
        ends = [i for i, l in enumerate(lines) if l in ("\t\t}", "\t\t},")]
        if e["id"] in ids:
            n = ids.index(e["id"])
            last = n + 1 == len(ids)
            block[-1] += "" if last else ","
            lines[starts[n]:ends[n] + 1] = block
        else:
            lines[ends[-1]] = "\t\t},"
            lines[ends[-1] + 1:ends[-1] + 1] = block
        text = "\n".join(lines)
        doc = json.loads(text)
    return text


def main():
    made = []
    for m in METALS:
        e, worst = entry(m)
        made.append(e)
        print("%s: rho %s; compressibility fit worst %.4f %%" % (e["id"], e["density"]["numerator"][:2], 100 * worst))
        for r in e["solvent"]:
            print("   ", r)
    if "--write" in sys.argv:
        with open("data/liquids.json") as f:
            text = f.read()
        text = put(text, made)
        text = put_pairs(text, pairs_of(json.loads(text)))
        with open("data/liquids.json", "w") as f:
            f.write(text)
        print("wrote data/liquids.json")


if __name__ == "__main__":
    main()
