#!/usr/bin/env python3
"""Pink rock salt's diffuse reflectance (Stage 1805, GAME_SPEC §12): data/optics/pink_rock_salt.csv, made ahead.

The salt is table salt's white grains (the game's row, 0.85 at every wavelength) holding a trace of hematite, one
Fe2O3 to 12,000 NaCl (data/species.json). Its hematite's absorption is a measured one: USGS splib07a Record 12536,
'Hematite.02+Quartz.98 GDS76', Beckman, AREF: 2 wt% of hematite GDS27 in pure crystal quartz under 250 um. By Kubelka
and Munk, F(R) = (1 - R)^2 / 2R = K/S; a dilute absorber in a white matrix adds to K in proportion to its mass share,
and S is the matrix's: the mixture's F less its matrix's, over 0.02, is hematite's F by mass share in that matrix.
In the salt, at the salt's mass share, F grows also by the salt's grains' scattering being weaker than the quartz's:
S of packed grains goes as 1/D (lab::mie::grain_transport, 1.5 phi t / D), so by D_salt / D_quartz, the quartz's
taken at its stated bound, 250 um (the least the two give). The matrix's own F taken as the salt's (0.85): 0 or the
mixture's least F instead moves no row by more than 0.003.

  python3 -I tools/pink_salt_table.py DIR > data/optics/pink_rock_salt.csv
DIR holds splib07a_Hematite.02+Quartz.98_GDS76_BECKa_AREF.txt and splib07a_Wavelengths_BECK_Beckman_0.2-3.0_microns.txt
(the ScienceBase ASCII release, ASCIIdata_splib07a.zip).
"""
import math
import os
import sys

WHITE = 0.85  # data/optics/media.json: sodium_chloride's row
NACL, FE2O3, PER = 58.443, 159.69, 12000  # g/mol; NaCl per Fe2O3 (data/species.json pink_rock_salt)
MIXED = 0.02  # GDS76's hematite, by mass
QUARTZ_UM = 250.0  # GDS76's quartz: "less than 250 um grain sizes"
SALT_G, SALT_GRAINS, SALT_DENSITY = 6.5, 5720, 2.17  # the pink salt puzzles' heap (data/puzzles/pink_*.json), its grains; g/cm3


def column(path):
	with open(path) as f:
		return [float(x) for x in f.read().split("\n")[1:] if x.strip()]


def f_of(r):
	return (1.0 - r) ** 2 / (2.0 * r)


def r_of(f):
	return 1.0 + f - math.sqrt(f * (f + 2.0))


def main(folder):
	nm = [x * 1000.0 for x in column(os.path.join(folder, "splib07a_Wavelengths_BECK_Beckman_0.2-3.0_microns.txt"))]
	mix = column(os.path.join(folder, "splib07a_Hematite.02+Quartz.98_GDS76_BECKa_AREF.txt"))
	assert len(nm) == len(mix)
	share = FE2O3 / (PER * NACL + FE2O3)
	grain_um = (6.0 * SALT_G / SALT_GRAINS / SALT_DENSITY / math.pi) ** (1.0 / 3.0) * 1e4
	weaker = grain_um / QUARTZ_UM
	print("# Pink rock salt: its diffuse reflectance, a fraction, every 10 nm (Stage 1805), made by tools/pink_salt_table.py.")
	print("# Table salt's white grains (0.85) with hematite at %.3g of its mass (one Fe2O3 to 12,000 NaCl), by Kubelka and Munk:" % share)
	print("# F = (1 - R)^2 / 2R grows by hematite's own F in a white matrix, measured: USGS Spectral Library Version 7 (Kokaly")
	print("# et al. 2017, doi:10.3133/ds1035; data doi:10.5066/F7RR1WDJ; public domain), splib07a Record 12536, 'Hematite.02+Quartz.98")
	print("# GDS76', Beckman, AREF: 2 wt% hematite GDS27 in pure crystal quartz under 250 um; times the salt's share over 0.02 and the")
	print("# salt's grains' weaker scattering, S as 1/D: %.0f um (the pink salt puzzles' 6.5 g in 5720 grains) over 250 um, %.2f." % (grain_um, weaker))
	print("# Each row the library's channels straight between, at its wavelength.")
	print("nm,reflectance")
	for w in range(380, 781, 10):
		j = next(i for i in range(1, len(nm)) if nm[i] >= w)
		a, b = mix[j - 1], mix[j]
		assert a > 0.0 and b > 0.0, "a deleted channel at %d nm" % w
		r = a + (b - a) * (w - nm[j - 1]) / (nm[j] - nm[j - 1])
		own = max(f_of(r) - f_of(WHITE), 0.0) / MIXED
		print("%d,%.5f" % (w, r_of(f_of(WHITE) + share * own * weaker)))


if __name__ == "__main__":
	main(sys.argv[1])
