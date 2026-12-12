# Stage 382: data/optics/iodine_vapour.csv from Saiz-Lopez et al. 2004's supplement (295 K, 760 Torr, 4 cm-1).
# Each nanometre from 380 to 750: the mean of the table's points in [nm - 0.5, nm + 0.5) as decadic L/mol/cm,
# eps = sigma N_A / (1000 ln 10). Past 750 nm (design): 750's value falling as from 740 to 750 nm, by e-folds.
import sys, math, xlrd
N_A = 6.02214076e23
book = xlrd.open_workbook(sys.argv[1])
sh = book.sheet_by_index(0)
pts = []
for r in range(sh.nrows):
	v = sh.row_values(r)
	if isinstance(v[0], float) and isinstance(v[1], float):
		pts.append((v[0], v[1]))
pts.sort()
def eps(sigma):
	return sigma * N_A / (1000.0 * math.log(10.0))
rows = {}
for nm in range(380, 751):
	seg = [s for w, s in pts if nm - 0.5 <= w < nm + 0.5]
	if not seg:
		# a lone point at the edge (750 has only [749.5, 750])
		seg = [s for w, s in pts if abs(w - nm) <= 0.5]
	rows[nm] = eps(sum(seg) / len(seg))
# the tail: the mean of 741..750 falling at the rate from the mean of 731..740 to it, per 10 nm
a = sum(rows[n] for n in range(731, 741)) / 10.0
b = sum(rows[n] for n in range(741, 751)) / 10.0
rate = math.log(b / a) / 10.0
for nm in range(751, 781):
	rows[nm] = b * (780 - nm) / 30.0
peak = max(rows, key=lambda n: rows[n])
print("# peak", peak, rows[peak], "sigma", rows[peak] * 1000 * math.log(10) / N_A, "tail rate", rate, file=sys.stderr)
for n in (400, 450, 500, 533, 550, 600, 650, 700, 750, 780):
	print("#", n, rows[n], file=sys.stderr)
out = open(sys.argv[2], "w")
out.write("# Iodine vapour, I2 (g): its molar absorptivity, decadic, L/mol/cm (Stage 382).\n")
out.write("# Saiz-Lopez, Saunders, Joseph, Ashworth and Plane 2004 (Atmos. Chem. Phys. 4, 1443), its supplement's absolute\n")
out.write("# cross-section at 295 K and 760 Torr (Fourier transform, 4 cm-1): each nanometre the mean of its points within half\n")
out.write("# a nanometre, eps = sigma N_A / (1000 ln 10) (1109 L/mol/cm is their 4.24e-18 cm2 at 533.0 nm). Design: past 750 nm,\n")
out.write("# the mean of 741-750 nm falling in a line to nought at 780 nm (the table's last tens are its noise).\n")
for nm in range(380, 781):
	out.write(f"{nm},{rows[nm]:.4g}\n")
out.close()
