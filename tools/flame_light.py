#!/usr/bin/env python3
"""A flame's light from measured spectra (Stage 498, docs/TDD_498_FLAME_LIGHT.md; GAME_SPEC §12.5).

What glows in a flame, each as energy a nanometre from 380 to 780 nm, made from its source's constants and written
to data/optics: CH*'s A-X bands (flame_ch.csv), C2*'s Swan bands (flame_c2.csv) and CO2*'s continuum (flame_co2.csv); and (Stage 535) its soot's glow (flame_soot.csv).
data/optics/media.json's emitters mix them. Run ahead, never during play.

  python3 -I tools/flame_light.py --write      # the tables made again
  python3 -I tools/flame_light.py --check      # (ctest flame_light_source) the files are what the constants make
  python3 -I tools/flame_light.py --self-test  # (ctest flame_light_source_self_test) the check fires

Each table's sum is 1 over the band its share is told by: CH*'s and CO2*'s 418 to 442 nm (about CH*'s 431 nm head),
C2*'s 500 to 518 nm (its bands of no change of v, the 516.5 nm head).
"""
import argparse
import math
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OPTICS = os.path.join(ROOT, "data", "optics")
NM = range(380, 781)
HC_K = 1.438777  # the second radiation constant, cm K
AIR = 1.00028  # air's refractive index in the visible
FWHM = 1.0  # nm: the tables' own spacing

GAS_K = 2000.0  # the flame's gas: C2*'s rotation (Chandra Sekharan, TU Delft, Table 1: 1920 to 2055 K at phi 1.15 to 1.35)
C2_VIB_K = 3000.0  # C2*'s vibration (his Fig. 50: 3050 to 2770 K at phi 1.15 to 1.35)
CH_VIB_K = 4600.0  # CH*'s vibration (Carinhana et al., J. Braz. Chem. Soc. 19, 1326, 2008)

# CO + O -> CO2*: photons a second a nanometre, k0 exp(-Ea / T) (Raposo et al. 2021, Table S.1): nm, k0, Ea (K)
CO2 = [
	(377.0, 3.53459, 1613), (386.1, 3.20335, 1510), (395.2, 2.92706, 1430), (404.3, 2.63952, 1345), (413.4, 2.39025, 1277),
	(422.4, 2.1758, 1226), (431.4, 2.00511, 1185), (440.4, 1.84448, 1156), (449.3, 1.69486, 1124), (458.2, 1.56894, 1102),
	(467.1, 1.45586, 1086), (476.0, 1.3652, 1085), (484.8, 1.28711, 1088), (493.6, 1.19877, 1088), (502.4, 1.10672, 1071),
	(511.2, 1.03169, 1072), (519.9, 0.96387, 1081), (528.6, 0.90746, 1094), (537.2, 0.85035, 1099), (545.9, 0.7827, 1088),
	(554.5, 0.72513, 1085), (563.0, 0.68523, 1103), (571.6, 0.6414, 1108), (580.1, 0.59852, 1113), (588.6, 0.5561, 1107),
	(597.0, 0.52241, 1114), (605.5, 0.49115, 1119), (613.9, 0.46575, 1139), (622.2, 0.43867, 1141), (630.6, 0.4147, 1153),
	(638.9, 0.39047, 1156), (647.1, 0.36891, 1162), (655.4, 0.35011, 1170), (663.6, 0.33244, 1179), (671.8, 0.31695, 1198),
	(679.9, 0.30222, 1216), (688.0, 0.28921, 1240), (696.1, 0.27912, 1272),
]

# C2's d3Pi_g and a3Pi_u: a level's term, its rotation B and D (cm-1) (Brooke et al. 2013, Tables 2 and 3)
SWAN_UPPER = [
	(19378.46833, 1.7455648, 6.8203e-6), (21132.14979, 1.7254068, 7.0202e-6), (22848.3971, 1.704476, 7.281e-6),
	(24524.2219, 1.681467, 7.502e-6), (26155.0539, 1.656891, 7.681e-6), (27735.6812, 1.630278, 8.733e-6),
	(29259.3610, 1.599907, 9.064e-6), (30717.9213, 1.565926, 9.780e-6),
]
SWAN_LOWER = [
	(0.0, 1.6240458, 6.4515e-6), (1618.02331, 1.6074247, 6.4433e-6), (3212.72927, 1.5907495, 6.4530e-6),
	(4784.1038, 1.573971, 6.377e-6), (6332.1379, 1.557173, 6.449e-6), (7856.8251, 1.540145, 6.353e-6),
	(9358.1689, 1.523474, 6.151e-6), (10836.1483, 1.50895, 3.41e-6), (12290.8297, 1.488368, 4.648e-6),
]
# their Einstein coefficients, s^-1, v' down and v'' across (its Table 7)
SWAN_A = [
	(7.626e6, 2.815e6, 2.811e5, 4.386e3, 1.830e2, 2.641e1, 4.709e-1, 1.616e-1, 4.647e-2),
	(2.135e6, 3.427e6, 4.074e6, 6.452e5, 9.222e3, 1.341e3, 9.819e1, 7.970e0, 3.257e-1),
	(3.833e5, 2.746e6, 1.272e6, 4.433e6, 9.730e5, 9.006e3, 4.910e3, 1.818e2, 5.525e1),
	(5.588e4, 8.279e5, 2.564e6, 3.279e5, 4.337e6, 1.201e6, 2.624e3, 1.430e4, 7.755e1),
	(7.225e3, 1.709e5, 1.171e6, 2.057e6, 2.796e4, 4.082e6, 1.211e6, 1.463e3, 2.886e4),
	(8.589e2, 2.885e4, 3.212e5, 1.355e6, 1.496e6, 1.131e4, 3.582e6, 1.228e6, 3.360e4),
	(9.554e1, 4.284e3, 6.785e4, 4.745e5, 1.385e6, 1.019e6, 6.585e4, 3.648e6, 9.982e5),
	(1.006e1, 5.771e2, 1.220e4, 1.216e5, 6.015e5, 1.306e6, 6.220e5, 1.047e5, 3.561e6),
]

# CH's A2Delta and X2Pi (Huber and Herzberg, NIST WebBook), cm-1: Te, we, wexe, Be, alpha_e, De
CH_UPPER = (23189.8, 2930.7, 96.65, 14.934, 0.697, 1.54e-3)
CH_LOWER = (0.0, 2858.5, 63.02, 14.457, 0.534, 1.45e-3)
# its bands of no change of v against the first's (design: the 2-2 band's share in Nori's spectrum, TDD 498 §3)
CH_A = (1.0, 0.86, 0.72)


def spread(lines):
	"""Lines (cm-1, energy) as energy a nanometre at 1 nm, each a Gaussian of FWHM."""
	out = [0.0] * len(NM)
	sigma = FWHM / 2.0 / math.sqrt(2.0 * math.log(2.0))
	for nu, energy in lines:
		nm = 1e7 / nu / AIR
		at = int(round(nm)) - 380
		for k in range(max(at - 4, 0), min(at + 5, len(out))):
			out[k] += energy * math.exp(-0.5 * ((380 + k - nm) / sigma) ** 2)
	return out


def over(table, first, last):
	return sum(table[first - 380:last - 380 + 1])


def co2():
	energy = [(nm, k0 * math.exp(-ea / GAS_K) / nm) for nm, k0, ea in CO2]
	out = []
	for nm in NM:
		if nm >= energy[-1][0]:  # past the table, as it falls over its last eight rows
			(a, ea), (b, eb) = energy[-8], energy[-1]
			out.append(eb * math.exp(math.log(eb / ea) / (b - a) * (nm - b)))
			continue
		i = max(j for j, (at, _) in enumerate(energy) if at <= nm)
		(a, ea), (b, eb) = energy[i], energy[i + 1]
		out.append(ea + (eb - ea) * (nm - a) / (b - a))
	whole = over(out, 418, 442)
	return [v / whole for v in out]


def c2(vib=C2_VIB_K):
	lines = []
	for v, (term, b, d) in enumerate(SWAN_UPPER):
		pop = math.exp(-HC_K * (term - SWAN_UPPER[0][0]) / vib)
		level = [b * j * (j + 1) - d * (j * (j + 1)) ** 2 for j in range(140)]
		share = [(2 * j + 1) * math.exp(-HC_K * f / GAS_K) if j > 0 else 0.0 for j, f in enumerate(level)]
		whole = sum(share)
		for w, (low, bl, dl) in enumerate(SWAN_LOWER):
			for j in range(1, 140):
				for k, strength in ((j - 1, j / (2 * j + 1)), (j + 1, (j + 1) / (2 * j + 1))):  # its R and P lines
					if k > 0:
						nu = term + level[j] - low - bl * k * (k + 1) + dl * (k * (k + 1)) ** 2
						lines.append((nu, pop * share[j] / whole * SWAN_A[v][w] * strength * nu))
	out = spread(lines)
	whole = over(out, 500, 518)
	return [v / whole for v in out]


def ch():
	def vib(c, v):
		return c[1] * (v + 0.5) - c[2] * (v + 0.5) ** 2

	lines = []
	for v, a in enumerate(CH_A):
		up, low = CH_UPPER[3] - CH_UPPER[4] * (v + 0.5), CH_LOWER[3] - CH_LOWER[4] * (v + 0.5)
		origin = CH_UPPER[0] + vib(CH_UPPER, v) - vib(CH_LOWER, v)
		pop = math.exp(-HC_K * (vib(CH_UPPER, v) - vib(CH_UPPER, 0)) / CH_VIB_K)
		level = {n: up * n * (n + 1) - CH_UPPER[5] * (n * (n + 1)) ** 2 for n in range(2, 45)}
		share = {n: (2 * n + 1) * math.exp(-HC_K * f / GAS_K) for n, f in level.items()}
		whole = sum(share.values())
		for n, f in level.items():
			# Hoenl and London's strengths, a Delta state to a Pi, by the upper level: its R, Q and P lines
			r = (n + 2) * (n + 1) / (2 * n * (2 * n + 1))
			q = (n + 2) * (n - 1) / (2 * n * (n + 1))
			p = (n - 1) * n / (2 * (n + 1) * (2 * n + 1))
			for k, strength in ((n - 1, r), (n, q), (n + 1, p)):
				nu = origin + f - low * k * (k + 1) + CH_LOWER[5] * (k * (k + 1)) ** 2
				lines.append((nu, pop * a * share[n] / whole * strength * nu))
	out = spread(lines)
	whole = over(out, 418, 442)
	return [v / whole for v in out]


SOOT_K = 1874.0  # where a methane flame's soot is most: 50 mm up NIST's 7.78 cm/s flame, 3.5 mm out; Santoro's temperature there (Stage 535)


def soot():
	"""Soot too thin to hide itself: Planck's law at its temperature by how much it takes in, as 1 / the wavelength."""
	out = [(nm / 600.0) ** -6 / (math.exp(1e7 * HC_K / nm / SOOT_K) - 1.0) for nm in NM]
	whole = sum(out)
	return [v / whole for v in out]


TABLES = {
	"flame_ch.csv": (ch, "CH*'s A-X bands in a flame: energy a nm, its sum 1 over 418 to 442 nm. Huber and Herzberg's constants (NIST WebBook), 4600 K and 2000 K"),
	"flame_c2.csv": (c2, "C2*'s Swan bands in a flame: energy a nm, its sum 1 over 500 to 518 nm. Brooke et al. 2013, 3000 K and 2000 K"),
	"flame_co2.csv": (co2, "CO2*'s continuum (CO + O) at 2000 K: energy a nm, its sum 1 over 418 to 442 nm. Raposo et al. 2021, Table S.1"),
	"flame_soot.csv": (soot, "Soot's glow at 1874 K, thin: energy a nm, its sum 1 over 380 to 780 nm. Planck's law over the wavelength", 535),
}


def text(name):
	make, what, *stage = TABLES[name]
	rows = "".join(f"{nm},{value:.5e}\n" for nm, value in zip(NM, make()))
	return f"# {what} (tools/flame_light.py, Stage {stage[0] if stage else 498})\n{rows}"


def read(name):
	with open(os.path.join(OPTICS, name), encoding="utf-8") as f:
		return f.read()


def check(files=None):
	return [f"data/optics/{n} is not what its constants make: python3 -I tools/flame_light.py --write" for n in TABLES if (files or {}).get(n, None) != text(n)]


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--write", action="store_true")
	parser.add_argument("--check", action="store_true")
	parser.add_argument("--self-test", action="store_true")
	args = parser.parse_args()
	if args.write:
		for name in TABLES:
			with open(os.path.join(OPTICS, name), "w", encoding="utf-8") as f:
				f.write(text(name))
		return
	files = {name: read(name) for name in TABLES}
	errors = check(files)
	if args.self_test:
		assert not errors, "the repository itself must pass first"
		moved = dict(files)
		moved["flame_c2.csv"] = moved["flame_c2.csv"].replace("516,", "516,9", 1)
		assert check(moved) == [e for e in check({}) if "flame_c2" in e], "a moved number not found, or another file blamed"
		print("flame light: the check fires on a moved number")
		return
	for e in errors:
		print(e)
	raise SystemExit(1 if errors else 0)


if __name__ == "__main__":
	main()
