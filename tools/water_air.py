#!/usr/bin/env python3
"""Water's property rows (data/liquids.json, water's `solvent`) and air's (data/walls.json's `air`), computed from open
sources (Stage 675, docs/TDD_675_WATER_AND_AIR.md; GAME_SPEC §6, §11).

Water, saturated liquid, by the releases of the International Association for the Properties of Water and Steam, which
allow publication in whole or in part with attribution:
  the density, the heat capacity and the expansion   IAPWS-IF97 (R7-97(2012)), region 1, eq. (7)
  the saturation pressure                            the same, region 4, eq. (30)
  the viscosity                                      the IAPWS Formulation 2008 (R12-08), eqs. (10) to (12)
  the thermal conductivity                           the IAPWS Formulation 2011 (R15-11), eqs. (15) to (25), its
                                                     industrial form (section 3)
Air, dry, an ideal gas at 1 atm:
  the viscosity and the thermal conductivity         Lemmon and Jacobsen 2004 (Int. J. Thermophys. 25, 21), eqs. (1) to (6)
  the heat capacity                                  NASA Glenn's coefficients (McBride, Zehe and Gordon 2002, NASA
                                                     TP-2002-211556) of nitrogen and oxygen, argon's 5/2 R

At the temperatures the game has read its rows at since Stages 45 and 53, rounded.

  tools/water_air.py              check: the data's rows are these (ctest water_air_rows); exit 1 where not
  tools/water_air.py --write      write them into the data
  tools/water_air.py --self-test  each source's own values for checking a program, and a row changed is found
"""
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIQUIDS = ROOT / "data" / "liquids.json"
WALLS = ROOT / "data" / "walls.json"
KELVIN = (250, 300, 350, 400, 450, 500, 600, 800, 1000)
CELSIUS = (0.01, 2, 7, 12, 17, 22, 27, 32, 37, 47, 67, 87, 100.0, 127, 147)
DIGITS = {"rho": 4, "cp": 4, "k": 4, "alpha": 4, "nu": 4, "pr": 4, "beta": 3}  # significant figures

R = 461.526  # J/(kg K), eq. (1)
# IF97's Table 2: (I, J, n)
REGION_1 = (
	(0, -2, 0.14632971213167), (0, -1, -0.84548187169114), (0, 0, -0.37563603672040e1),
	(0, 1, 0.33855169168385e1), (0, 2, -0.95791963387872), (0, 3, 0.15772038513228),
	(0, 4, -0.16616417199501e-1), (0, 5, 0.81214629983568e-3), (1, -9, 0.28319080123804e-3),
	(1, -7, -0.60706301565874e-3), (1, -1, -0.18990068218419e-1), (1, 0, -0.32529748770505e-1),
	(1, 1, -0.21841717175414e-1), (1, 3, -0.52838357969930e-4), (2, -3, -0.47184321073267e-3),
	(2, 0, -0.30001780793026e-3), (2, 1, 0.47661393906987e-4), (2, 3, -0.44141845330846e-5),
	(2, 17, -0.72694996297594e-15), (3, -4, -0.31679644845054e-4), (3, 0, -0.28270797985312e-5),
	(3, 6, -0.85205128120103e-9), (4, -5, -0.22425281908000e-5), (4, -2, -0.65171222895601e-6),
	(4, 10, -0.14341729937924e-12), (5, -8, -0.40516996860117e-6), (8, -11, -0.12734301741641e-8),
	(8, -6, -0.17424871230634e-9), (21, -29, -0.68762131295531e-18), (23, -31, 0.14478307828521e-19),
	(29, -38, 0.26335781662795e-22), (30, -39, -0.11947622640071e-22), (31, -40, 0.18228094581404e-23),
	(32, -41, -0.93537087292458e-25),
)
# IF97's Table 34
SATURATION = (0.11670521452767e4, -0.72421316703206e6, -0.17073846940092e2, 0.12020824702470e5, -0.32325550322333e7,
	0.14915108613530e2, -0.48232657361591e4, 0.40511340542057e6, -0.23855557567849, 0.65017534844798e3)
# the viscosity's Tables 1 and 2: H_i, (i, j): H_ij
VISCOSITY_0 = (1.67752, 2.20462, 0.6366564, -0.241605)
VISCOSITY_1 = {(0, 0): 5.20094e-1, (1, 0): 8.50895e-2, (2, 0): -1.08374, (3, 0): -2.89555e-1, (0, 1): 2.22531e-1, (1, 1): 9.99115e-1,
	(2, 1): 1.88797, (3, 1): 1.26613, (5, 1): 1.20573e-1, (0, 2): -2.81378e-1, (1, 2): -9.06851e-1, (2, 2): -7.72479e-1,
	(3, 2): -4.89837e-1, (4, 2): -2.57040e-1, (0, 3): 1.61913e-1, (1, 3): 2.57399e-1, (0, 4): -3.25372e-2, (3, 4): 6.98452e-2,
	(4, 5): 8.72102e-3, (3, 6): -4.35673e-3, (5, 6): -5.93264e-4}
# the conductivity's Tables 1, 2 and 6
CONDUCTIVITY_0 = (2.443221e-3, 1.323095e-2, 6.770357e-3, -3.454586e-3, 4.096266e-4)
CONDUCTIVITY_1 = (
	(1.60397357, -0.646013523, 0.111443906, 0.102997357, -0.0504123634, 0.00609859258),
	(2.33771842, -2.78843778, 1.53616167, -0.463045512, 0.0832827019, -0.00719201245),
	(2.19650529, -4.54580785, 3.55777244, -1.40944978, 0.275418278, -0.0205938816),
	(-1.21051378, 1.60812989, -0.621178141, 0.0716373224, 0.0, 0.0),
	(-2.7203370, 4.57586331, -3.18369245, 1.1168348, -0.19268305, 0.012913842),
)
REFERENCE = (  # Table 6's columns, each with the reduced density it goes to
	(0.310559006, (6.53786807199516, -5.61149954923348, 3.39624167361325, -2.27492629730878, 10.2631854662709, 1.97815050331519)),
	(0.776397516, (6.52717759281799, -6.30816983387575, 8.08379285492595, -9.82240510197603, 12.1358413791395, -5.54349664571295)),
	(1.242236025, (5.35500529896124, -3.96415689925446, 8.91990208918795, -12.0338729505790, 9.19494865194302, -2.16866274479712)),
	(1.863354037, (1.55225959906681, 0.464621290821181, 8.93237374861479, -11.0321960061126, 6.16780999933360, -0.965458722086812)),
	(math.inf, (1.11999926419994, 0.595748562571649, 9.88952565078920, -10.3255051147040, 4.66861294457414, -0.503243546373828)),
)
T_STAR, RHO_STAR, P_STAR = 647.096, 322.0, 22.064e6


def saturation_pressure(kelvin):
	"""Pa, IF97's eqs. (29b) and (30)."""
	n = (0.0, *SATURATION)
	t = kelvin + n[9] / (kelvin - n[10])
	a = t * t + n[1] * t + n[2]
	b = n[3] * t * t + n[4] * t + n[5]
	c = n[6] * t * t + n[7] * t + n[8]
	return 1e6 * (2.0 * c / (-b + math.sqrt(b * b - 4.0 * a * c))) ** 4


def liquid(kelvin, pascal):
	"""Region 1: the density (kg/m^3), cp and cv (J/(kg K)), the expansion (1/K), the density's slope with pressure."""
	pi, tau = pascal / 16.53e6, 1386.0 / kelvin
	x, y = 7.1 - pi, tau - 1.222
	g_p = sum(-n * i * x ** (i - 1) * y ** j for i, j, n in REGION_1 if i)
	g_pp = sum(n * i * (i - 1) * x ** (i - 2) * y ** j for i, j, n in REGION_1 if i > 1)
	g_tt = sum(n * x ** i * j * (j - 1) * y ** (j - 2) for i, j, n in REGION_1)
	g_pt = sum(-n * i * x ** (i - 1) * j * y ** (j - 1) for i, j, n in REGION_1 if i)
	v = R * kelvin / pascal * pi * g_p
	cp = -R * tau * tau * g_tt
	cv = cp + R * (g_p - tau * g_pt) ** 2 / g_pp
	return 1.0 / v, cp, cv, (1.0 - tau * g_pt / g_p) / kelvin, -g_pp / g_p / 16.53e6 / v


def viscosity(kelvin, rho):
	"""Pa s; the critical enhancement is nought off the critical point (the release's section 2.8)."""
	t, d = kelvin / T_STAR, rho / RHO_STAR
	return 1e-6 * 100.0 * math.sqrt(t) / sum(h / t ** i for i, h in enumerate(VISCOSITY_0)) \
		* math.exp(d * sum(h * (1.0 / t - 1.0) ** i * (d - 1.0) ** j for (i, j), h in VISCOSITY_1.items()))


def background_conductivity(kelvin, rho):
	"""W/(m K), eqs. (16) and (17): but for the critical enhancement."""
	t, d = kelvin / T_STAR, rho / RHO_STAR
	return 1e-3 * math.sqrt(t) / sum(c / t ** k for k, c in enumerate(CONDUCTIVITY_0)) \
		* math.exp(d * sum((1.0 / t - 1.0) ** i * sum(c * (d - 1.0) ** j for j, c in enumerate(row)) for i, row in enumerate(CONDUCTIVITY_1)))


def enhancement(kelvin, rho, cp, cv, rho_p, mu):
	"""W/(m K), eqs. (18) to (25)."""
	t, d = kelvin / T_STAR, rho / RHO_STAR
	zeta_r = 1.0 / sum(a * d ** i for i, a in enumerate(next(c for most, c in REFERENCE if d <= most)))
	chi = max(0.0, d * (rho_p * P_STAR / RHO_STAR - zeta_r * 1.5 / t))
	y = 0.13 * (chi / 0.06) ** (0.630 / 1.239) / 0.40
	if y < 1.2e-7:
		return 0.0
	kappa = cp / cv
	z = 2.0 / (math.pi * y) * ((1.0 - 1.0 / kappa) * math.atan(y) + y / kappa - (1.0 - math.exp(-1.0 / (1.0 / y + y * y / (3.0 * d * d)))))
	return 1e-3 * 177.8514 * d * (cp / R) * t / (mu * 1e6) * z


def figures(value, n):
	return float(f"{value:.{n - 1}e}")


def row(celsius):
	kelvin = celsius + 273.15
	rho, cp, cv, beta, rho_p = liquid(kelvin, saturation_pressure(kelvin))
	mu = viscosity(kelvin, rho)
	k = background_conductivity(kelvin, rho) + enhancement(kelvin, rho, cp, cv, rho_p, mu)
	exact = {"rho": rho, "cp": cp, "k": k, "alpha": k / (rho * cp), "nu": mu / rho, "pr": mu * cp / k, "beta": beta}
	return {"celsius": celsius, **{name: figures(v, DIGITS[name]) for name, v in exact.items()}}


def rows():
	return [row(c) for c in CELSIUS]


# air: Lemmon and Jacobsen's Tables I to IV
AIR_TC, AIR_RHO_C, AIR_M = 132.6312, 10.4477, 28.9586  # K, mol/dm^3, g/mol
AIR_EPSILON, AIR_SIGMA = 103.3, 0.360  # K, nm
COLLISION = (0.431, -0.4623, 0.08406, 0.005341, -0.00331)
AIR_VISCOSITY = ((10.72, 0.2, 1, 0), (1.122, 0.05, 4, 0), (0.002019, 2.4, 9, 0), (-8.876, 0.6, 1, 1), (-0.02916, 3.6, 8, 1))
AIR_CONDUCTIVITY_0 = (1.308, (1.405, -1.1), (-1.036, -0.3))
AIR_CONDUCTIVITY = ((8.743, 0.1, 1, 0), (14.76, 0.0, 2, 0), (-16.62, 0.5, 3, 2), (3.793, 2.7, 7, 2), (-6.142, 0.3, 7, 2), (-0.3778, 1.3, 11, 2))
# NASA Glenn's, 200 to 1000 K: cp / R = sum a_i T^(i - 2), i from 0
NASA = {"N2": (2.210371497e4, -381.846182, 6.08273836, -8.53091441e-3, 1.384646189e-5, -9.62579362e-9, 2.519705809e-12),
	"O2": (-3.42556342e4, 484.700097, 1.119010961, 4.29388924e-3, -6.83630052e-7, -2.0233727e-9, 1.039040018e-12)}
AIR_OF = {"N2": 0.7812, "O2": 0.2096}  # by amount, the rest argon (the paper's air)
GAS = 8.314462618  # J/(mol K)
ATM = 101325.0


def residual(terms, tau, delta):
	return sum(n * tau ** t * delta ** d * (math.exp(-delta ** l) if l else 1.0) for n, t, d, l in terms)


def air_viscosity(kelvin, mol_dm3):
	"""uPa s"""
	ln_t = math.log(kelvin / AIR_EPSILON)
	omega = math.exp(sum(b * ln_t ** i for i, b in enumerate(COLLISION)))
	return 0.0266958 * math.sqrt(AIR_M * kelvin) / (AIR_SIGMA ** 2 * omega) + residual(AIR_VISCOSITY, AIR_TC / kelvin, mol_dm3 / AIR_RHO_C)


def air_conductivity(kelvin, mol_dm3):
	"""mW/(m K); the critical enhancement is nought far above the critical point"""
	tau = AIR_TC / kelvin
	first, *more = AIR_CONDUCTIVITY_0
	return first * air_viscosity(kelvin, 0.0) + sum(n * tau ** t for n, t in more) + residual(AIR_CONDUCTIVITY, tau, mol_dm3 / AIR_RHO_C)


def air_cp(kelvin):
	"""J/(kg K)"""
	of = {gas: sum(a * kelvin ** (i - 2) for i, a in enumerate(c)) for gas, c in NASA.items()}
	return (sum(x * of[gas] for gas, x in AIR_OF.items()) + (1.0 - sum(AIR_OF.values())) * 2.5) * GAS / (1e-3 * AIR_M)


def air_row(kelvin):
	moles = ATM / (GAS * kelvin)  # mol/m^3
	rho, cp = moles * 1e-3 * AIR_M, air_cp(kelvin)
	mu, k = 1e-6 * air_viscosity(kelvin, 1e-3 * moles), 1e-3 * air_conductivity(kelvin, 1e-3 * moles)
	exact = {"rho": rho, "cp": cp, "nu": mu / rho, "k": k, "alpha": k / (rho * cp), "pr": mu * cp / k}
	return {"kelvin": kelvin, **{name: figures(v, DIGITS[name]) for name, v in exact.items()}}


def air_rows():
	return [air_row(k) for k in KELVIN]


def number(v):
	return str(int(v)) if v == int(v) and v >= 100 else repr(v)


def line(r):
	return "{" + ", ".join(f'"{k}": {number(v) if k != next(iter(r)) else json.dumps(v)}' for k, v in r.items()) + "}"


def block(name, made):
	"""A table's text in its file: its name, a row a line; and what finds it there."""
	first = next(iter(made[0]))
	found = re.compile(r'(\t+)"' + name + r'": \[\n\t+\{"' + first + r'": ' + re.escape(json.dumps(made[0][first])) + r',.*?\n\1\]', re.S)
	return found, lambda tabs: f'{tabs}"{name}": [\n' + ",\n".join(f"{tabs}\t{line(r)}" for r in made) + f"\n{tabs}]"


def tables():
	return ((LIQUIDS, "solvent", rows()), (WALLS, "air", air_rows()))


def differs(text, name, made):
	"""Why the file's table is not the one made; "" where it is."""
	found, _ = block(name, made)
	at = found.findall(text)
	if len(at) != 1:
		return f"{len(at)} tables '{name}' that begin as this one, not one"
	held = json.loads("{" + found.search(text).group(0) + "}")[name]
	for a, b in zip(held, made):
		if a != b:
			return f"'{name}' at {next(iter(b.values()))}: {a}, not {b}"
	return "" if len(held) == len(made) else f"'{name}' has {len(held)} rows, not {len(made)}"


def near(value, want, within=1e-6):
	assert abs(value / want - 1.0) < within, (value, want)


def self_test():
	near(saturation_pressure(300.0), 0.353658941e4)  # IF97's Table 35
	near(saturation_pressure(500.0), 0.263889776e7)
	for kelvin, pascal, v, cp in ((300.0, 3e6, 0.100215168e-2, 4173.01218), (300.0, 80e6, 0.971180894e-3, 4010.08987), (500.0, 3e6, 0.120241800e-2, 4655.80682)):
		rho, got, *_ = liquid(kelvin, pascal)  # its Table 5
		near(1.0 / rho, v)
		near(got, cp)
	rho, cp, cv, beta, rho_p = liquid(300.0, 3e6)  # the slopes against the densities either side
	near(beta, -(liquid(300.01, 3e6)[0] - liquid(299.99, 3e6)[0]) / 0.02 / rho, 1e-5)
	near(rho_p, (liquid(300.0, 3.001e6)[0] - liquid(300.0, 2.999e6)[0]) / 2e3, 1e-5)
	near(cp - cv, 300.0 * beta ** 2 / rho_p, 1e-5)
	for kelvin, rho, mu in ((298.15, 998, 889.735100), (298.15, 1200, 1437.649467), (373.15, 1000, 307.883622), (1173.15, 400, 64.154608)):
		near(viscosity(kelvin, rho) * 1e6, mu)  # the viscosity's own
	for kelvin, rho, k in ((298.15, 998, 607.712868), (298.15, 1200, 799.038144)):
		near(background_conductivity(kelvin, rho) * 1e3, k)  # the conductivity's Table 4
	for kelvin, rho, mu, k in ((100.0, 0.0, 7.09559, 9.35902), (300.0, 0.0, 18.5230, 26.3529), (300.0, 5.0, 21.3241, 32.6062)):
		near(air_viscosity(kelvin, rho), mu, 5e-6)  # Lemmon and Jacobsen's Table V, off the critical point
		near(air_conductivity(kelvin, rho), k, 5e-6)
	for path, name, made in tables():
		text = path.read_text(encoding="utf-8")
		assert differs(text, name, made) == "", differs(text, name, made)
		found, _ = block(name, made)
		row_text = line(made[3])
		assert text.count(row_text) == 1
		changed = text.replace(row_text, line({**made[3], "k": made[3]["k"] * 1.01}))
		assert "at " in differs(changed, name, made), "a row changed by hand is not found"
	print("water_air self-test: ok")


def main():
	if "--self-test" in sys.argv:
		self_test()
		return 0
	bad = 0
	for path, name, made in tables():
		text = path.read_text(encoding="utf-8")
		found, written = block(name, made)
		if "--write" in sys.argv:
			assert len(found.findall(text)) == 1, f"{path}: no one table '{name}'"
			path.write_text(found.sub(lambda m: written(m.group(1)), text), encoding="utf-8")
		elif why := differs(text, name, made):
			print(f"{path.relative_to(ROOT)}: {why}: tools/water_air.py --write")
			bad = 1
	return bad


if __name__ == "__main__":
	sys.exit(main())
