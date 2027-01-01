#!/usr/bin/env python3
"""Quartz sand's diffuse reflectance (Stage 1811, GAME_SPEC §12): data/optics/quartz_sand.csv, made ahead.

The game's sand is quartz (SiO2), its grains' colour a measured sand's: USGS splib07a Record 9302, 'Quartz GDS74 Sand
Ottawa', Beckman, AREF, "Pure commercial quartz sand" (the library's description). Each row is the library's channels
straight between, at its wavelength. Stage 1753's Grand Isle dune sand, a tan beach sand, drew the heap too dark (the
user, 2026-12-31); the pick among five measured sands was the Ottawa sand (the user's word of 2027-01-01, left to us;
the Judge: the sand everyone knows from a sandbox).

  python3 -I tools/quartz_sand_table.py DIR > data/optics/quartz_sand.csv
DIR holds splib07a_Quartz_GDS74_Sand_Ottawa_BECKc_AREF.txt and splib07a_Wavelengths_BECK_Beckman_0.2-3.0_microns.txt
(the ScienceBase ASCII release, ASCIIdata_splib07a.zip).
"""
import os
import sys


def column(path):
	with open(path) as f:
		return [float(x) for x in f.read().split("\n")[1:] if x.strip()]


def main(folder):
	nm = [x * 1000.0 for x in column(os.path.join(folder, "splib07a_Wavelengths_BECK_Beckman_0.2-3.0_microns.txt"))]
	sand = column(os.path.join(folder, "splib07a_Quartz_GDS74_Sand_Ottawa_BECKc_AREF.txt"))
	assert len(nm) == len(sand)
	print("# Sand, a pure commercial quartz sand (Ottawa): its diffuse reflectance, a fraction, every 10 nm (quartz's, Stage 1811),")
	print("# made by tools/quartz_sand_table.py. USGS Spectral Library Version 7, splib07a Record 9302, 'Quartz GDS74 Sand Ottawa',")
	print("# Beckman spectrometer (BECKc), AREF (absolute reflectance), 0.2-3.0 um (Kokaly et al. 2017, USGS Data Series 1035,")
	print("# doi:10.3133/ds1035; data doi:10.5066/F7RR1WDJ; public domain): \"Pure commercial quartz sand\". Each row the library's")
	print("# channels straight between, at its wavelength.")
	print("nm,reflectance")
	for w in range(380, 781, 10):
		j = next(i for i in range(1, len(nm)) if nm[i] >= w)
		a, b = sand[j - 1], sand[j]
		assert a > 0.0 and b > 0.0, "a deleted channel at %d nm" % w
		print("%d,%.5f" % (w, a + (b - a) * (w - nm[j - 1]) / (nm[j] - nm[j - 1])))


if __name__ == "__main__":
	main(sys.argv[1])
