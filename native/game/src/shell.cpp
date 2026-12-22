// A glass vessel's own modes (GAME_SPEC §13.22, Stage 745): a thin shell of revolution by conical finite elements.
// Each element's displacements for n waves round it: u along its meridian and w normal to it as cos n theta, v round
// it as sin n theta; u and v linear along it, w a cubic (Hermite: w and its slope at each end). Love's strains:
//   e_s = u',  e_t = (c u + s w + n v) / r,  g = v' - c v / r - n u / r,
//   k_s = -w'',  k_t = -c w' / r + n^2 w / r^2 + s n v / r^2,  t = (2 / r) (n (w' - c w / r) + s (v' - c v / r)),
// c and s the meridian's cosine with the radius and with the axis. Stiffness from Eh / (1 - nu^2) on the membrane's,
// Eh^3 / 12 (1 - nu^2) on the bending's; mass the glass's rho h on all three and a liquid's on w. The lowest modes by
// subspace iteration (K's Cholesky, M-orthogonal, Rayleigh-Ritz), all in plain arithmetic: the table is the same
// wherever it is made again.
#include "lab/shell.hpp"

#include "chem/math.hpp"
#include "lab/glass_modes_data.hpp"
#include "lab/glassware.hpp"
#include "lab/sound.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace lab::shell {

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr int DOF = 4; // a node's: its radial and axial displacement, v, and w's slope
constexpr int BAND = 2 * DOF; // an element joins two nodes: nothing further from the diagonal

struct Dense { // row-major, n x n
	int n = 0;
	std::vector<double> a;
	explicit Dense(int size) : n(size), a(static_cast<size_t>(size) * static_cast<size_t>(size), 0.0) {}
	double &at(int i, int j) { return a[static_cast<size_t>(i) * static_cast<size_t>(n) + static_cast<size_t>(j)]; }
	double at(int i, int j) const { return a[static_cast<size_t>(i) * static_cast<size_t>(n) + static_cast<size_t>(j)]; }
};

// an element's stiffness and mass over the global dofs of its two nodes (8 x 8)
void element(const Node &a, const Node &b, int n, const Material &g, double ke[8][8], double me[8][8]) {
	const double dr = b.r - a.r, dz = b.z - a.z, len = std::sqrt(dr * dr + dz * dz);
	const double c = dr / len, s = dz / len, nn = static_cast<double>(n);
	const double h = 0.5 * (a.h + b.h), wet = 0.5 * (a.wet + b.wet);
	const double nu = g.poisson, em = g.young_pa * h / (1.0 - nu * nu), db = g.young_pa * h * h * h / (12.0 * (1.0 - nu * nu));
	const double xs[4] = {0.0694318442029737, 0.3300094782075719, 0.6699905217924281, 0.9305681557970263};
	const double ws[4] = {0.1739274225687269, 0.3260725774312731, 0.3260725774312731, 0.1739274225687269};
	double kl[8][8] = {}, ml[8][8] = {};
	for (int q = 0; q < 4; ++q) {
		const double x = xs[q], r = a.r + dr * x, wt = ws[q] * len * r;
		// local dofs: u1 v1 w1 b1 u2 v2 w2 b2
		const double n1 = 1.0 - x, n2 = x, d1 = -1.0 / len, d2 = 1.0 / len;
		const double h1 = 1.0 - 3.0 * x * x + 2.0 * x * x * x, h2 = len * (x - 2.0 * x * x + x * x * x);
		const double h3 = 3.0 * x * x - 2.0 * x * x * x, h4 = len * (-x * x + x * x * x);
		const double g1 = (-6.0 * x + 6.0 * x * x) / len, g2 = 1.0 - 4.0 * x + 3.0 * x * x, g3 = (6.0 * x - 6.0 * x * x) / len, g4 = -2.0 * x + 3.0 * x * x;
		const double f1 = (-6.0 + 12.0 * x) / (len * len), f2 = (-4.0 + 6.0 * x) / len, f3 = (6.0 - 12.0 * x) / (len * len), f2b = (-2.0 + 6.0 * x) / len;
		double U[8] = {n1, 0, 0, 0, n2, 0, 0, 0}, Ud[8] = {d1, 0, 0, 0, d2, 0, 0, 0};
		double V[8] = {0, n1, 0, 0, 0, n2, 0, 0}, Vd[8] = {0, d1, 0, 0, 0, d2, 0, 0};
		double W[8] = {0, 0, h1, h2, 0, 0, h3, h4}, Wd[8] = {0, 0, g1, g2, 0, 0, g3, g4}, Wdd[8] = {0, 0, f1, f2, 0, 0, f3, f2b};
		double B[6][8];
		for (int k = 0; k < 8; ++k) {
			B[0][k] = Ud[k];
			B[1][k] = (c * U[k] + s * W[k] + nn * V[k]) / r;
			B[2][k] = Vd[k] - c * V[k] / r - nn * U[k] / r;
			B[3][k] = -Wdd[k];
			B[4][k] = -c * Wd[k] / r + nn * nn * W[k] / (r * r) + s * nn * V[k] / (r * r);
			B[5][k] = 2.0 / r * (nn * (Wd[k] - c * W[k] / r) + s * (Vd[k] - c * V[k] / r));
		}
		const double C[3][3] = {{1.0, nu, 0.0}, {nu, 1.0, 0.0}, {0.0, 0.0, 0.5 * (1.0 - nu)}};
		for (int i = 0; i < 8; ++i) {
			for (int j = 0; j < 8; ++j) {
				double sum = 0.0;
				for (int p = 0; p < 3; ++p) {
					for (int t = 0; t < 3; ++t) {
						sum += em * B[p][i] * C[p][t] * B[t][j] + db * B[3 + p][i] * C[p][t] * B[3 + t][j];
					}
				}
				kl[i][j] += wt * sum;
				ml[i][j] += wt * (g.kg_m3 * h * (U[i] * U[j] + V[i] * V[j] + W[i] * W[j]) + wet * W[i] * W[j]);
			}
		}
	}
	// local = T global: u = c R + s Z, w = s R - c Z (each node: R, Z, v, slope)
	double T[8][8] = {};
	for (int e = 0; e < 2; ++e) {
		const int o = 4 * e;
		T[o + 0][o + 0] = c;
		T[o + 0][o + 1] = s;
		T[o + 1][o + 2] = 1.0;
		T[o + 2][o + 0] = s;
		T[o + 2][o + 1] = -c;
		T[o + 3][o + 3] = 1.0;
	}
	for (int i = 0; i < 8; ++i) {
		for (int j = 0; j < 8; ++j) {
			double k = 0.0, m = 0.0;
			for (int p = 0; p < 8; ++p) {
				for (int t = 0; t < 8; ++t) {
					k += T[p][i] * kl[p][t] * T[t][j];
					m += T[p][i] * ml[p][t] * T[t][j];
				}
			}
			ke[i][j] = k;
			me[i][j] = m;
		}
	}
}

// a in place into its Cholesky factor L (lower), false where not positive definite; `band`: how far from the diagonal
// anything lies (its factor keeps the band)
bool cholesky(Dense &a, int band) {
	for (int j = 0; j < a.n; ++j) {
		double d = a.at(j, j);
		for (int k = std::max(0, j - band); k < j; ++k) {
			d -= a.at(j, k) * a.at(j, k);
		}
		if (!(d > 0.0)) {
			return false;
		}
		const double l = std::sqrt(d);
		a.at(j, j) = l;
		for (int i = j + 1; i < a.n && i <= j + band; ++i) {
			double v = a.at(i, j);
			for (int k = std::max(0, i - band); k < j; ++k) {
				v -= a.at(i, k) * a.at(j, k);
			}
			a.at(i, j) = v / l;
		}
		for (int i = 0; i < j; ++i) {
			a.at(i, j) = 0.0;
		}
	}
	return true;
}

// x = (L L^T)^-1 b
void solve(const Dense &l, std::vector<double> &x, int band) {
	for (int i = 0; i < l.n; ++i) {
		double v = x[static_cast<size_t>(i)];
		for (int k = std::max(0, i - band); k < i; ++k) {
			v -= l.at(i, k) * x[static_cast<size_t>(k)];
		}
		x[static_cast<size_t>(i)] = v / l.at(i, i);
	}
	for (int i = l.n - 1; i >= 0; --i) {
		double v = x[static_cast<size_t>(i)];
		for (int k = i + 1; k < l.n && k <= i + band; ++k) {
			v -= l.at(k, i) * x[static_cast<size_t>(k)];
		}
		x[static_cast<size_t>(i)] = v / l.at(i, i);
	}
}

// a small symmetric a's eigenvalues (ascending) and vectors (columns of v), by cyclic Jacobi rotations
void jacobi(Dense a, std::vector<double> &values, Dense &v) {
	const int n = a.n;
	for (int i = 0; i < n; ++i) {
		for (int j = 0; j < n; ++j) {
			v.at(i, j) = i == j ? 1.0 : 0.0;
		}
	}
	for (int sweep = 0; sweep < 100; ++sweep) {
		double off = 0.0;
		for (int i = 0; i < n; ++i) {
			for (int j = i + 1; j < n; ++j) {
				off += a.at(i, j) * a.at(i, j);
			}
		}
		if (off < 1e-30) {
			break;
		}
		for (int p = 0; p < n; ++p) {
			for (int q = p + 1; q < n; ++q) {
				if (a.at(p, q) == 0.0) {
					continue;
				}
				const double theta = (a.at(q, q) - a.at(p, p)) / (2.0 * a.at(p, q));
				const double t = (theta >= 0.0 ? 1.0 : -1.0) / (std::abs(theta) + std::sqrt(theta * theta + 1.0));
				const double co = 1.0 / std::sqrt(t * t + 1.0), si = t * co;
				for (int k = 0; k < n; ++k) {
					const double kp = a.at(k, p), kq = a.at(k, q);
					a.at(k, p) = co * kp - si * kq;
					a.at(k, q) = si * kp + co * kq;
				}
				for (int k = 0; k < n; ++k) {
					const double pk = a.at(p, k), qk = a.at(q, k);
					a.at(p, k) = co * pk - si * qk;
					a.at(q, k) = si * pk + co * qk;
				}
				for (int k = 0; k < n; ++k) {
					const double kp = v.at(k, p), kq = v.at(k, q);
					v.at(k, p) = co * kp - si * kq;
					v.at(k, q) = si * kp + co * kq;
				}
			}
		}
	}
	values.assign(static_cast<size_t>(n), 0.0);
	for (int i = 0; i < n; ++i) {
		values[static_cast<size_t>(i)] = a.at(i, i);
	}
	// sorted ascending, the vectors with them
	for (int i = 0; i < n; ++i) {
		int m = i;
		for (int j = i + 1; j < n; ++j) {
			m = values[static_cast<size_t>(j)] < values[static_cast<size_t>(m)] ? j : m;
		}
		if (m != i) {
			std::swap(values[static_cast<size_t>(i)], values[static_cast<size_t>(m)]);
			for (int k = 0; k < n; ++k) {
				std::swap(v.at(k, i), v.at(k, m));
			}
		}
	}
}

} // namespace

std::vector<Mode> modes(const std::vector<Node> &meridian, int n, int count, int base_node, const Material &glass) {
	std::vector<Mode> out;
	const int nodes = static_cast<int>(meridian.size());
	if (nodes < 3 || n < 0 || n == 1 || count < 1) {
		return out;
	}
	// its first node held where it lies on the axis: n >= 2, nothing there moves; (Stage 832) n 0, it moves along the
	// axis alone (no radius, no turn, no slope there)
	const bool held = meridian.front().r < 1e-9;
	std::vector<int> index(static_cast<size_t>(nodes * DOF), 0);
	int size = 0;
	for (int k = 0; k < nodes * DOF; ++k) {
		const bool fixed = held && k < DOF && (n >= 2 || k != 1);
		index[static_cast<size_t>(k)] = fixed ? -1 : size++;
	}
	Dense K(size), M(size);
	for (int e = 0; e + 1 < nodes; ++e) {
		double ke[8][8], me[8][8];
		element(meridian[static_cast<size_t>(e)], meridian[static_cast<size_t>(e) + 1], n, glass, ke, me);
		for (int i = 0; i < 8; ++i) {
			const int gi = index[static_cast<size_t>(e * DOF + i)];
			if (gi < 0) {
				continue;
			}
			for (int j = 0; j < 8; ++j) {
				const int gj = index[static_cast<size_t>(e * DOF + j)];
				if (gj < 0) {
					continue;
				}
				K.at(gi, gj) += ke[i][j];
				M.at(gi, gj) += me[i][j];
			}
		}
	}
	// (Stage 832) n 0: free, it moves along its axis and turns about it whole (two motions of no stiffness): K is shifted
	// by its mass at (2 pi 10 Hz)^2 to be factored, the Ritz problem's K not; those two passed over below
	const int rigid = n == 0 ? 2 : 0, want = count + rigid;
	Dense L = K;
	if (rigid > 0) {
		const double shift = (2.0 * PI * 10.0) * (2.0 * PI * 10.0);
		for (size_t k = 0; k < L.a.size(); ++k) {
			L.a[k] += shift * M.a[k];
		}
	}
	if (!cholesky(L, BAND)) {
		return out;
	}
	// subspace iteration: X <- K^-1 M X, M-orthogonalised by the Ritz problem each round
	const int p = std::min(size, std::max(2 * want, want + 4));
	std::vector<std::vector<double>> X(static_cast<size_t>(p), std::vector<double>(static_cast<size_t>(size)));
	for (int j = 0; j < p; ++j) {
		for (int i = 0; i < size; ++i) {
			X[static_cast<size_t>(j)][static_cast<size_t>(i)] = 1.0 + static_cast<double>((i * (j + 3) + 7 * j) % 17) / 17.0;
		}
	}
	std::vector<double> values, last(static_cast<size_t>(p), 0.0);
	const auto product = [&](const Dense &A, const std::vector<double> &x) {
		std::vector<double> y(static_cast<size_t>(size), 0.0);
		for (int i = 0; i < size; ++i) {
			double v = 0.0;
			for (int k = std::max(0, i - BAND); k < size && k <= i + BAND; ++k) {
				v += A.at(i, k) * x[static_cast<size_t>(k)];
			}
			y[static_cast<size_t>(i)] = v;
		}
		return y;
	};
	for (int round = 0; round < 200; ++round) {
		for (auto &x : X) {
			x = product(M, x);
			solve(L, x, BAND);
		}
		Dense kr(p), mr(p);
		std::vector<std::vector<double>> KX, MX;
		for (auto &x : X) {
			KX.push_back(product(K, x));
			MX.push_back(product(M, x));
		}
		for (int i = 0; i < p; ++i) {
			for (int j = 0; j < p; ++j) {
				double k = 0.0, m = 0.0;
				for (int t = 0; t < size; ++t) {
					k += X[static_cast<size_t>(i)][static_cast<size_t>(t)] * KX[static_cast<size_t>(j)][static_cast<size_t>(t)];
					m += X[static_cast<size_t>(i)][static_cast<size_t>(t)] * MX[static_cast<size_t>(j)][static_cast<size_t>(t)];
				}
				kr.at(i, j) = k;
				mr.at(i, j) = m;
			}
		}
		// the small generalised problem through mr's Cholesky
		Dense lm = mr;
		if (!cholesky(lm, p)) {
			return out;
		}
		Dense a(p), linv(p);
		for (int j = 0; j < p; ++j) { // linv = lm^-1, column by column
			std::vector<double> e(static_cast<size_t>(p), 0.0);
			e[static_cast<size_t>(j)] = 1.0;
			for (int i = 0; i < p; ++i) {
				double v = e[static_cast<size_t>(i)];
				for (int k = 0; k < i; ++k) {
					v -= lm.at(i, k) * e[static_cast<size_t>(k)];
				}
				e[static_cast<size_t>(i)] = v / lm.at(i, i);
			}
			for (int i = 0; i < p; ++i) {
				linv.at(i, j) = e[static_cast<size_t>(i)];
			}
		}
		for (int i = 0; i < p; ++i) {
			for (int j = 0; j < p; ++j) {
				double v = 0.0;
				for (int k = 0; k < p; ++k) {
					for (int t = 0; t < p; ++t) {
						v += linv.at(i, k) * kr.at(k, t) * linv.at(j, t);
					}
				}
				a.at(i, j) = v;
			}
		}
		for (int i = 0; i < p; ++i) { // (symmetric against rounding)
			for (int j = i + 1; j < p; ++j) {
				const double m = 0.5 * (a.at(i, j) + a.at(j, i));
				a.at(i, j) = a.at(j, i) = m;
			}
		}
		Dense q(p);
		jacobi(a, values, q);
		// X <- X linv^T q
		std::vector<std::vector<double>> Y(static_cast<size_t>(p), std::vector<double>(static_cast<size_t>(size), 0.0));
		for (int j = 0; j < p; ++j) {
			for (int k = 0; k < p; ++k) {
				double w = 0.0;
				for (int t = 0; t < p; ++t) {
					w += linv.at(t, k) * q.at(t, j);
				}
				if (w == 0.0) {
					continue;
				}
				for (int i = 0; i < size; ++i) {
					Y[static_cast<size_t>(j)][static_cast<size_t>(i)] += w * X[static_cast<size_t>(k)][static_cast<size_t>(i)];
				}
			}
		}
		X = Y;
		bool settled = round > 2;
		const double scale = std::abs(values[static_cast<size_t>(std::min(want, p) - 1)]);
		for (int j = 0; j < want && j < p; ++j) {
			settled = settled && std::abs(values[static_cast<size_t>(j)] - last[static_cast<size_t>(j)]) <= 1e-12 * std::max(std::abs(values[static_cast<size_t>(j)]), 1e-6 * scale);
		}
		last = values;
		if (settled) {
			break;
		}
	}
	const int brim = nodes - 1;
	// (Stage 832) its straight fall along the axis (every node's axial dof 1): its mass, and each mode's share of it
	std::vector<double> fall(static_cast<size_t>(size), 0.0), mfall(static_cast<size_t>(size), 0.0);
	for (int k = 0; k < nodes; ++k) {
		const int at = index[static_cast<size_t>(k * DOF + 1)];
		if (at >= 0) {
			fall[static_cast<size_t>(at)] = 1.0;
		}
	}
	double whole = 0.0;
	for (int i = 0; i < size; ++i) {
		for (int k = std::max(0, i - BAND); k < size && k <= i + BAND; ++k) {
			mfall[static_cast<size_t>(i)] += M.at(i, k) * fall[static_cast<size_t>(k)];
		}
		whole += fall[static_cast<size_t>(i)] * mfall[static_cast<size_t>(i)];
	}
	for (int j = 0; j < p && static_cast<int>(out.size()) < count; ++j) {
		Mode m;
		m.hz = std::sqrt(std::max(values[static_cast<size_t>(j)], 0.0)) / (2.0 * PI);
		if (j < rigid) {
			continue; // (it moving and turning whole)
		}
		if (n == 0) { // its effective mass in the fall, (x M r)^2 / (x M x), over the whole's
			double xm = 0.0, xmx = 0.0;
			for (int i = 0; i < size; ++i) {
				xm += X[static_cast<size_t>(j)][static_cast<size_t>(i)] * mfall[static_cast<size_t>(i)];
				double mx = 0.0;
				for (int k = std::max(0, i - BAND); k < size && k <= i + BAND; ++k) {
					mx += M.at(i, k) * X[static_cast<size_t>(j)][static_cast<size_t>(k)];
				}
				xmx += X[static_cast<size_t>(j)][static_cast<size_t>(i)] * mx;
			}
			m.share = whole > 0.0 && xmx > 0.0 ? xm * xm / xmx / whole : 0.0;
		}
		const auto swing = [&](int node) {
			const int r0 = index[static_cast<size_t>(node * DOF)], z0 = index[static_cast<size_t>(node * DOF + 1)];
			const double r = r0 >= 0 ? X[static_cast<size_t>(j)][static_cast<size_t>(r0)] : 0.0, z = z0 >= 0 ? X[static_cast<size_t>(j)][static_cast<size_t>(z0)] : 0.0;
			return std::sqrt(r * r + z * z);
		};
		double most = 0.0;
		for (int k = 0; k < nodes; ++k) {
			most = std::max(most, swing(k));
		}
		m.base = most > 0.0 ? swing(std::clamp(base_node, 0, brim)) / most : 0.0;
		m.brim = most > 0.0 ? swing(brim) / most : 0.0;
		out.push_back(m);
	}
	return out;
}

std::vector<Node> meridian(const glass::Vessel &vessel, int elements, double level_cm, double rho, int n, int *base_node) {
	// the outside's chain, sampled finely, then cut at equal lengths
	std::vector<glass::Point> fine;
	for (const glass::Piece &p : vessel.outside) {
		const int steps = p.arc ? 24 : 8;
		for (int k = fine.empty() ? 0 : 1; k <= steps; ++k) {
			fine.push_back(p.at(static_cast<double>(k) / steps));
		}
	}
	std::vector<double> along(fine.size(), 0.0);
	for (size_t k = 1; k < fine.size(); ++k) {
		const double dr = fine[k].r - fine[k - 1].r, dy = fine[k].y - fine[k - 1].y;
		along[k] = along[k - 1] + std::sqrt(dr * dr + dy * dy);
	}
	std::vector<Node> out;
	if (fine.size() < 2 || !(along.back() > 0.0) || elements < 2) {
		return out;
	}
	size_t k = 1;
	int base = -1;
	for (int e = 0; e <= elements; ++e) {
		const double at = along.back() * static_cast<double>(e) / elements;
		while (k + 1 < fine.size() && along[k] < at) {
			++k;
		}
		const double span = along[k] - along[k - 1], t = span > 0.0 ? std::clamp((at - along[k - 1]) / span, 0.0, 1.0) : 0.0;
		const double r = fine[k - 1].r + t * (fine[k].r - fine[k - 1].r), y = fine[k - 1].y + t * (fine[k].y - fine[k - 1].y);
		Node node;
		node.r = e == 0 ? 0.0 : r * 1e-2;
		node.z = y * 1e-2;
		const bool on_floor = y < vessel.floor;
		node.h = (on_floor ? vessel.floor : vessel.wall) * 1e-2;
		// (Stage 832) n 0: the floor's drum moves the liquid over it, Lamb's clamped disc in a liquid (0.6689 rho a, a its
		// radius), no more than the liquid's depth; the wall's as n 1's
		const double depth = (level_cm - y) * 1e-2, disc = 0.6689 * vessel.radius_inside(vessel.floor) * 1e-2;
		node.wet = rho > 0.0 && y < level_cm ? (n > 0 ? rho * node.r / static_cast<double>(n) : rho * (on_floor ? std::min(disc, depth) : node.r)) : 0.0;
		if (base < 0 && !on_floor) {
			base = e;
		}
		out.push_back(node);
	}
	if (base_node != nullptr) {
		*base_node = std::max(base, 0);
	}
	return out;
}

std::vector<Mode> beam_modes(const glass::Vessel &vessel, int elements, double level_cm, double rho, int count, const Material &g) {
	std::vector<Mode> out;
	// its outline finely: each piece of glass's height span, its radius, its thickness and its length along the outline
	int base = 0;
	const std::vector<Node> fine = meridian(vessel, 400, 0.0, 0.0, 1, &base);
	if (fine.size() < 3 || elements < 2 || count < 1) {
		return out;
	}
	double lo = fine.front().z, hi = fine.front().z;
	for (const Node &n : fine) {
		lo = std::min(lo, n.z);
		hi = std::max(hi, n.z);
	}
	if (!(hi - lo > 0.0)) {
		return out;
	}
	const int nodes = elements + 1, size = 2 * nodes;
	const double len = (hi - lo) / elements;
	std::vector<double> mass(static_cast<size_t>(elements), 0.0);
	for (size_t k = 1; k < fine.size(); ++k) { // the glass: each piece's ring, shared among the slices it spans
		const Node &a = fine[k - 1], &b = fine[k];
		const double dr = b.r - a.r, dz = b.z - a.z, arc = std::sqrt(dr * dr + dz * dz);
		const double m = 2.0 * PI * 0.5 * (a.r + b.r) * 0.5 * (a.h + b.h) * arc * g.kg_m3;
		const double z0 = std::min(a.z, b.z), z1 = std::max(a.z, b.z);
		for (int e = 0; e < elements; ++e) {
			const double s0 = lo + e * len, s1 = s0 + len;
			const double share = z1 > z0 ? std::max(0.0, std::min(z1, s1) - std::max(z0, s0)) / (z1 - z0) : (z0 >= s0 && (z0 < s1 || e == elements - 1) ? 1.0 : 0.0);
			mass[static_cast<size_t>(e)] += m * share;
		}
	}
	const double level = lo + level_cm * 1e-2;
	Dense K(size), M(size);
	for (int e = 0; e < elements; ++e) {
		const double s0 = lo + e * len, mid = (s0 + 0.5 * len - lo) * 1e2; // (cm over its base)
		const double r = vessel.radius_outside(mid) * 1e-2, inside = vessel.radius_inside(mid) * 1e-2;
		// the liquid in this slice: its inside's disc, to the level
		const double wet = rho > 0.0 && inside > 0.0 ? std::max(0.0, std::min(level, s0 + len) - s0) : 0.0;
		const double per_m = (mass[static_cast<size_t>(e)] + rho * PI * inside * inside * wet) / len;
		// its ring's: pi (r^4 - r_in^4) / 4 (solid glass where it has no inside)
		const double ei = g.young_pa * PI * 0.25 * (r * r * r * r - inside * inside * inside * inside);
		const double L = len, k0 = ei / (L * L * L), m0 = per_m * L / 420.0;
		const double ke[4][4] = { { 12, 6 * L, -12, 6 * L }, { 6 * L, 4 * L * L, -6 * L, 2 * L * L }, { -12, -6 * L, 12, -6 * L }, { 6 * L, 2 * L * L, -6 * L, 4 * L * L } };
		const double me[4][4] = { { 156, 22 * L, 54, -13 * L }, { 22 * L, 4 * L * L, 13 * L, -3 * L * L }, { 54, 13 * L, 156, -22 * L }, { -13 * L, -3 * L * L, -22 * L, 4 * L * L } };
		for (int i = 0; i < 4; ++i) {
			for (int j = 0; j < 4; ++j) {
				K.at(2 * e + i, 2 * e + j) += k0 * ke[i][j];
				M.at(2 * e + i, 2 * e + j) += m0 * me[i][j];
			}
		}
	}
	// (Stage 832) its fall across its axis (every node's sideways dof 1): its mass, for each mode's share of it
	const Dense mass_of = M;
	std::vector<double> across(static_cast<size_t>(size), 0.0);
	double whole = 0.0;
	for (int i = 0; i < size; ++i) {
		for (int k = 0; k < size; k += 2) {
			across[static_cast<size_t>(i)] += mass_of.at(i, k);
		}
		whole += i % 2 == 0 ? across[static_cast<size_t>(i)] : 0.0;
	}
	// K x = w^2 M x as L^-1 K L^-T y = w^2 y, M = L L^T
	if (!cholesky(M, 3)) {
		return out;
	}
	const auto forward = [&](std::vector<double> &x) {
		for (int i = 0; i < size; ++i) {
			double v = x[static_cast<size_t>(i)];
			for (int k = std::max(0, i - 3); k < i; ++k) {
				v -= M.at(i, k) * x[static_cast<size_t>(k)];
			}
			x[static_cast<size_t>(i)] = v / M.at(i, i);
		}
	};
	Dense B(size), C(size);
	std::vector<double> col(static_cast<size_t>(size));
	for (int j = 0; j < size; ++j) {
		for (int i = 0; i < size; ++i) {
			col[static_cast<size_t>(i)] = K.at(i, j);
		}
		forward(col);
		for (int i = 0; i < size; ++i) {
			B.at(j, i) = col[static_cast<size_t>(i)]; // (B^T: its rows L^-1 K's columns)
		}
	}
	for (int j = 0; j < size; ++j) {
		for (int i = 0; i < size; ++i) {
			col[static_cast<size_t>(i)] = B.at(i, j);
		}
		forward(col);
		for (int i = 0; i < size; ++i) {
			C.at(i, j) = col[static_cast<size_t>(i)];
		}
	}
	for (int i = 0; i < size; ++i) { // (symmetric to rounding: made exactly so)
		for (int j = i + 1; j < size; ++j) {
			const double v = 0.5 * (C.at(i, j) + C.at(j, i));
			C.at(i, j) = C.at(j, i) = v;
		}
	}
	std::vector<double> values;
	Dense V(size);
	jacobi(C, values, V);
	for (int j = 2; j < size && static_cast<int>(out.size()) < count; ++j) { // (its first two: it moving and turning whole)
		std::vector<double> x(static_cast<size_t>(size));
		for (int i = 0; i < size; ++i) {
			x[static_cast<size_t>(i)] = V.at(i, j);
		}
		for (int i = size - 1; i >= 0; --i) { // x = L^-T y
			double v = x[static_cast<size_t>(i)];
			for (int k = i + 1; k < size && k <= i + 3; ++k) {
				v -= M.at(k, i) * x[static_cast<size_t>(k)];
			}
			x[static_cast<size_t>(i)] = v / M.at(i, i);
		}
		double most = 0.0;
		for (int i = 0; i < nodes; ++i) {
			most = std::max(most, std::abs(x[static_cast<size_t>(2 * i)]));
		}
		Mode m;
		m.hz = std::sqrt(std::max(values[static_cast<size_t>(j)], 0.0)) / (2.0 * PI);
		m.base = most > 0.0 ? std::abs(x[0]) / most : 0.0;
		m.brim = most > 0.0 ? std::abs(x[static_cast<size_t>(2 * (nodes - 1))]) / most : 0.0;
		double xm = 0.0, xmx = 0.0;
		for (int i = 0; i < size; ++i) {
			xm += x[static_cast<size_t>(i)] * across[static_cast<size_t>(i)];
			double mx = 0.0;
			for (int k = 0; k < size; ++k) {
				mx += mass_of.at(i, k) * x[static_cast<size_t>(k)];
			}
			xmx += x[static_cast<size_t>(i)] * mx;
		}
		m.share = whole > 0.0 && xmx > 0.0 ? xm * xm / xmx / whole : 0.0;
		out.push_back(m);
	}
	return out;
}

double ring_hz(double radius_m, double thickness_m, int n, const Material &glass) {
	const double nn = static_cast<double>(n);
	return thickness_m / (radius_m * radius_m) * std::sqrt(glass.young_pa / (12.0 * glass.kg_m3 * (1.0 - glass.poisson * glass.poisson))) *
	       nn * (nn * nn - 1.0) / std::sqrt(nn * nn + 1.0) / (2.0 * PI);
}

std::string table_json() {
	constexpr int ELEMENTS = 48, MOST_N = 5, BEAM_ELEMENTS = 40;
	const double fills[5] = {0.0, 0.25, 0.5, 0.75, 1.0};
	std::string out = "{\n\t\"format\": \"chem-glass-modes/3\",\n\t\"note\": \"(Stage 745, GAME_SPEC 13.22) each glassware size's own modes, its outside a thin shell of revolution of "
	                  "borosilicate glass 3.3 solved by conical elements (lab/shell.hpp), n waves round it (n 1: Stage 781, the vessel bent whole as a beam, its k-th bending mode; n 0: Stage 832, the floor's drum and its axisymmetric kin, its two whole motions passed over), empty and with water to a quarter, half, three quarters "
	                  "and its brim of its inside height: each mode's Hz, its swing at the base's edge and at the brim, and (n 0 and 1) its share of the vessel's mass stopped short along or across its axis. Made by chem_tool glass-modes; never "
	                  "edited by hand.\",\n\t\"fills\": [0, 0.25, 0.5, 0.75, 1],\n\t\"vessels\": [";
	bool first_vessel = true;
	char buf[96];
	const sound::Data &d = sound::data();
	const Material glass{ d.glass_e_pa, d.glass_kg_m3, d.glass_poisson };
	for (const glass::Offer &offer : glass::offered()) {
		for (const double ml : offer.ml) {
			const glass::Vessel *v = glass::find(offer.kind, ml);
			if (v == nullptr) {
				continue;
			}
			out += first_vessel ? "\n" : ",\n";
			first_vessel = false;
			std::snprintf(buf, sizeof buf, "\t\t{\"kind\": \"%s\", \"ml\": %g, \"modes\": [", offer.kind.c_str(), ml);
			out += buf;
			// (Stage 832) its two lowest axisymmetric modes (n 0, k 1 and 2); (Stage 781) its beam's two lowest bending modes
			// (n 1, k 1 and 2); then its wall's lowest for n 2 to 5
			for (int entry = 0; entry < 4 + MOST_N - 1; ++entry) {
				const int n = entry < 2 ? 0 : entry < 4 ? 1 : entry - 2, k = entry < 4 ? entry % 2 + 1 : 1;
				std::string hz, base, brim, share;
				for (const double fill : fills) {
					int at = 0;
					const double level = v->floor + fill * (v->height - v->floor);
					Mode mode;
					if (n == 1) {
						const std::vector<Mode> found = beam_modes(*v, BEAM_ELEMENTS, fill > 0.0 ? level : 0.0, fill > 0.0 ? 1000.0 : 0.0, 2, glass);
						mode = static_cast<int>(found.size()) >= k ? found[static_cast<size_t>(k - 1)] : Mode{};
					} else {
						const std::vector<Node> m = meridian(*v, ELEMENTS, fill > 0.0 ? level : 0.0, fill > 0.0 ? 1000.0 : 0.0, n, &at);
						const std::vector<Mode> found = modes(m, n, n == 0 ? 2 : 1, at, glass);
						mode = static_cast<int>(found.size()) >= k ? found[static_cast<size_t>(k - 1)] : Mode{};
					}
					const char *sep = hz.empty() ? "" : ", ";
					std::snprintf(buf, sizeof buf, "%s%.5g", sep, mode.hz);
					hz += buf;
					std::snprintf(buf, sizeof buf, "%s%.3f", sep, mode.base);
					base += buf;
					std::snprintf(buf, sizeof buf, "%s%.3f", sep, mode.brim);
					brim += buf;
					std::snprintf(buf, sizeof buf, "%s%.4f", sep, mode.share);
					share += buf;
				}
				std::snprintf(buf, sizeof buf, "%s\n\t\t\t{\"n\": %d, \"k\": %d, ", entry == 0 ? "" : ",", n, k);
				out += buf;
				out += "\"hz\": [" + hz + "], \"base\": [" + base + "], \"brim\": [" + brim + "], \"share\": [" + share + "]}";
			}
			out += "]}";
		}
	}
	out += "\n\t]\n}\n";
	return out;
}

Wall wall(std::string_view kind, double nominal_ml, double fill, double rho) {
	static const nlohmann::json table = nlohmann::json::parse(GLASS_MODES_JSON);
	Wall out;
	const nlohmann::json &fills = table.at("fills");
	for (const nlohmann::json &v : table.at("vessels")) {
		if (v.at("kind").get<std::string>() != kind || std::abs(v.at("ml").get<double>() - nominal_ml) > 1e-9 * std::max(1.0, nominal_ml)) {
			continue;
		}
		const double f = std::clamp(fill, 0.0, 1.0);
		size_t k = 0;
		while (k + 2 < fills.size() && fills[k + 1].get<double>() < f) {
			++k;
		}
		const double f0 = fills[k].get<double>(), f1 = fills[k + 1].get<double>(), t = f1 > f0 ? std::clamp((f - f0) / (f1 - f0), 0.0, 1.0) : 0.0;
		// (Stage 781) its lowest, its beam's and its wall's, by their frequency dry; (Stage 832) its n 0 and 1 where a
		// straight stop rings them (not a turn about its axis)
		std::vector<const nlohmann::json *> modes;
		for (const nlohmann::json &m : v.at("modes")) {
			const int n = m.at("n").get<int>();
			if (m.at("hz")[0].get<double>() > 0.0 && (n >= 2 || m.at("share")[0].get<double>() >= 1e-4)) {
				modes.push_back(&m);
			}
		}
		std::stable_sort(modes.begin(), modes.end(), [](const nlohmann::json *a, const nlohmann::json *b) { return a->at("hz")[0].get<double>() < b->at("hz")[0].get<double>(); });
		for (size_t i = 0; i < out.hz.size() && i < modes.size(); ++i) {
			const nlohmann::json &m = *modes[i];
			const auto at = [&](const char *key) { return m.at(key)[k].get<double>() * (1.0 - t) + m.at(key)[k + 1].get<double>() * t; };
			const double dry = m.at("hz")[0].get<double>(), water = at("hz");
			// f^2 = K / (M + m_liquid): the water's added mass scaled by rho over water's
			const double added = water > 0.0 ? dry * dry / (water * water) - 1.0 : 0.0;
			out.hz[i] = dry > 0.0 ? dry / std::sqrt(1.0 + std::max(rho, 0.0) / 1000.0 * added) : 0.0;
			out.base[i] = at("base");
			out.brim[i] = at("brim");
			out.share[i] = at("share");
			out.n[i] = m.at("n").get<int>();
		}
		break;
	}
	return out;
}

} // namespace lab::shell
