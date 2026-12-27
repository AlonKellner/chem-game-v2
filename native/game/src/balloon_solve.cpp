// A balloon's rubber simulated (GAME_SPEC §13 "A balloon's shape", Stage 1429; lab/balloon_solve.hpp). Through the core's
// own math (chem::portable) and in a fixed order: the build's shapes are the same bits on every machine that makes them.
#include "lab/balloon_solve.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lab::balloon::solve {

namespace pm = chem::portable;

namespace {
constexpr double PI = std::numbers::pi;

// Chebyshev's terms at x in [-1, 1]
template <size_t N>
void chebyshev(double x, std::array<double, N> &t) {
	t[0] = 1.0;
	if (N > 1) {
		t[1] = x;
	}
	for (size_t k = 2; k < N; ++k) {
		t[k] = 2.0 * x * t[k - 1] - t[k - 2];
	}
}

// least squares by the normal equations, Gauss's elimination with partial pivoting (a fixed order)
template <size_t N>
std::array<double, N> least_squares(const std::vector<double> &u, const std::vector<double> &v) {
	std::array<std::array<double, N + 1>, N> a{};
	std::array<double, N> t{};
	for (size_t i = 0; i < u.size(); ++i) {
		chebyshev(2.0 * u[i] - 1.0, t);
		for (size_t j = 0; j < N; ++j) {
			for (size_t k = 0; k < N; ++k) {
				a[j][k] += t[j] * t[k];
			}
			a[j][N] += t[j] * v[i];
		}
	}
	for (size_t c = 0; c < N; ++c) {
		size_t p = c;
		for (size_t r = c + 1; r < N; ++r) {
			p = std::fabs(a[r][c]) > std::fabs(a[p][c]) ? r : p;
		}
		std::swap(a[c], a[p]);
		for (size_t r = c + 1; r < N; ++r) {
			const double f = a[r][c] / a[c][c];
			for (size_t k = c; k <= N; ++k) {
				a[r][k] -= f * a[c][k];
			}
		}
	}
	std::array<double, N> x{};
	for (size_t c = N; c-- > 0;) {
		double s = a[c][N];
		for (size_t k = c + 1; k < N; ++k) {
			s -= a[c][k] * x[k];
		}
		x[c] = s / a[c][c];
	}
	return x;
}

template <size_t N>
double series(const double *c, double u) {
	std::array<double, N> t{};
	chebyshev(2.0 * u - 1.0, t);
	double s = 0.0;
	for (size_t k = 0; k < N; ++k) {
		s += c[k] * t[k];
	}
	return s;
}

// the rest shape's places along its meridian: SEGMENTS pieces of equal rest length from its top to its opening's rim
struct Mesh {
	double length = 0.0, piece = 0.0;
	std::vector<double> s, r0, y0, rm, area; // each node's rest length along, radius and height; each piece's middle radius and rest area
};
Mesh mesh_of(const Rest &rest) {
	Mesh m;
	m.length = rest.radius * (PI - pm::asin(std::min(rest.neck / rest.radius, 1.0)));
	m.piece = m.length / SEGMENTS;
	for (int i = 0; i <= SEGMENTS; ++i) {
		const double s = m.piece * i, a = s / rest.radius;
		m.s.push_back(s);
		m.r0.push_back(rest.radius * pm::sin(a));
		m.y0.push_back(rest.radius * (1.0 - pm::cos(a)));
	}
	for (int k = 0; k < SEGMENTS; ++k) {
		const double rm = rest.radius * pm::sin((m.s[static_cast<size_t>(k)] + 0.5 * m.piece) / rest.radius);
		m.rm.push_back(rm);
		m.area.push_back(2.0 * PI * rm * m.piece);
	}
	return m;
}

// the shell's state: its nodes' r (its top's 0, its rim's the mouth's) and y (its top's 0): x holds r_1 .. r_{N-1}, then
// y_1 .. y_N
constexpr int N = SEGMENTS;
constexpr int DOF = 2 * N - 1;
inline double r_at(const std::vector<double> &x, int i, double mouth) {
	return i == 0 ? 0.0 : i == N ? mouth : x[static_cast<size_t>(i - 1)];
}
inline double y_at(const std::vector<double> &x, int i) {
	return i == 0 ? 0.0 : x[static_cast<size_t>(N - 1 + i - 1)];
}
inline int r_index(int i) {
	return i >= 1 && i <= N - 1 ? i - 1 : -1;
}
inline int y_index(int i) {
	return i >= 1 ? N - 1 + i - 1 : -1;
}

bool within(const Rubber &rubber, double l1, double l2) {
	return l1 > 0.0 && l2 > 0.0 && l1 * l1 + l2 * l2 + 1.0 / (l1 * l1 * l2 * l2) - 3.0 < rubber.jm;
}

double energy_w(const Rubber &rubber, double l1, double l2) {
	const double i1 = l1 * l1 + l2 * l2 + 1.0 / (l1 * l1 * l2 * l2);
	const double i2 = l1 * l1 * l2 * l2 + 1.0 / (l1 * l1) + 1.0 / (l2 * l2);
	return -rubber.c1 * rubber.jm * pm::log(1.0 - (i1 - 3.0) / rubber.jm) + rubber.c2 * pm::log(i2 / 3.0);
}

// its strain energy (Pa cm^3) and volume (cm^3), and their gradients in x; false past the law's limit anywhere
bool evaluate(const Rubber &rubber, const Rest &rest, const Mesh &m, double mouth, const std::vector<double> &x, double &e, double &v, std::vector<double> &ge, std::vector<double> &gv) {
	e = v = 0.0;
	ge.assign(DOF, 0.0);
	gv.assign(DOF, 0.0);
	const auto add = [](std::vector<double> &g, int at, double d) {
		if (at >= 0) {
			g[static_cast<size_t>(at)] += d;
		}
	};
	for (int k = 0; k < N; ++k) {
		const double ra = r_at(x, k, mouth), rb = r_at(x, k + 1, mouth), ya = y_at(x, k), yb = y_at(x, k + 1);
		const double dr = rb - ra, dy = yb - ya, len = std::sqrt(dr * dr + dy * dy);
		const double l1 = len / m.piece, l2 = 0.5 * (ra + rb) / m.rm[static_cast<size_t>(k)];
		if (!within(rubber, l1, l2)) {
			return false;
		}
		const double a = rest.thickness * m.area[static_cast<size_t>(k)];
		e += a * energy_w(rubber, l1, l2);
		const double d1 = a * w1(rubber, l1, l2) / (len * m.piece), d2 = a * w1(rubber, l2, l1) * 0.5 / m.rm[static_cast<size_t>(k)];
		add(ge, r_index(k), -d1 * dr + d2);
		add(ge, r_index(k + 1), d1 * dr + d2);
		add(ge, y_index(k), -d1 * dy);
		add(ge, y_index(k + 1), d1 * dy);
		const double q = PI / 3.0 * (ra * ra + ra * rb + rb * rb);
		v += q * dy;
		add(gv, r_index(k), PI / 3.0 * (2.0 * ra + rb) * dy);
		add(gv, r_index(k + 1), PI / 3.0 * (ra + 2.0 * rb) * dy);
		add(gv, y_index(k), -q);
		add(gv, y_index(k + 1), q);
	}
	return true;
}

// Gauss's elimination with partial pivoting of a dense system (a fixed order); false where it is singular
bool solve_dense(std::vector<double> &a, std::vector<double> &b, int n) {
	for (int c = 0; c < n; ++c) {
		int p = c;
		for (int r = c + 1; r < n; ++r) {
			p = std::fabs(a[static_cast<size_t>(r * n + c)]) > std::fabs(a[static_cast<size_t>(p * n + c)]) ? r : p;
		}
		if (!(std::fabs(a[static_cast<size_t>(p * n + c)]) > 0.0)) {
			return false;
		}
		if (p != c) {
			for (int k = 0; k < n; ++k) {
				std::swap(a[static_cast<size_t>(c * n + k)], a[static_cast<size_t>(p * n + k)]);
			}
			std::swap(b[static_cast<size_t>(c)], b[static_cast<size_t>(p)]);
		}
		const double pivot = a[static_cast<size_t>(c * n + c)];
		for (int r = c + 1; r < n; ++r) {
			const double f = a[static_cast<size_t>(r * n + c)] / pivot;
			if (f == 0.0) {
				continue;
			}
			for (int k = c; k < n; ++k) {
				a[static_cast<size_t>(r * n + k)] -= f * a[static_cast<size_t>(c * n + k)];
			}
			b[static_cast<size_t>(r)] -= f * b[static_cast<size_t>(c)];
		}
	}
	for (int c = n - 1; c >= 0; --c) {
		double s = b[static_cast<size_t>(c)];
		for (int k = c + 1; k < n; ++k) {
			s -= a[static_cast<size_t>(c * n + k)] * b[static_cast<size_t>(k)];
		}
		b[static_cast<size_t>(c)] = s / a[static_cast<size_t>(c * n + c)];
	}
	return true;
}

Solved solved_of(const Rubber &rubber, const Mesh &m, double mouth, const std::vector<double> &x, double pressure, double v) {
	Solved out;
	out.ok = true;
	out.pressure = pressure;
	out.ml = v;
	out.rim = mouth;
	out.height = y_at(x, N);
	std::vector<double> seg_l1(N), seg_l2(N);
	for (int k = 0; k < N; ++k) {
		const double ra = r_at(x, k, mouth), rb = r_at(x, k + 1, mouth);
		seg_l1[static_cast<size_t>(k)] = pm::hypot(rb - ra, y_at(x, k + 1) - y_at(x, k)) / m.piece;
		seg_l2[static_cast<size_t>(k)] = 0.5 * (ra + rb) / m.rm[static_cast<size_t>(k)];
	}
	for (int i = 0; i <= N; ++i) {
		out.r.push_back(r_at(x, i, mouth));
		out.y.push_back(y_at(x, i));
		const size_t a = static_cast<size_t>(std::max(i - 1, 0)), b = static_cast<size_t>(std::min(i, N - 1));
		out.l1.push_back(0.5 * (seg_l1[a] + seg_l1[b]));
		out.l2.push_back(i == 0 ? seg_l1[0] : i == N ? mouth / m.r0[static_cast<size_t>(N)] : out.r.back() / m.r0[static_cast<size_t>(i)]);
	}
	out.top = out.l2.front();
	(void)rubber;
	return out;
}

} // namespace

double w1(const Rubber &rubber, double l1, double l2) {
	const double i1 = l1 * l1 + l2 * l2 + 1.0 / (l1 * l1 * l2 * l2);
	const double i2 = l1 * l1 * l2 * l2 + 1.0 / (l1 * l1) + 1.0 / (l2 * l2);
	const double a = rubber.c1 / (1.0 - (i1 - 3.0) / rubber.jm), b = rubber.c2 / i2;
	return a * (2.0 * l1 - 2.0 / (l1 * l1 * l1 * l2 * l2)) + b * (2.0 * l1 * l2 * l2 - 2.0 / (l1 * l1 * l1));
}

double sphere_pressure(const Rubber &rubber, double delta, double stretch) {
	// W'(l) along the sphere's stretch is W1 + W2, which are equal there
	return delta * 2.0 * w1(rubber, stretch, stretch) / (stretch * stretch);
}

Solved rest_state(const Rest &rest) {
	Solved out;
	const Mesh m = mesh_of(rest);
	out.ok = true;
	out.r = m.r0;
	out.y = m.y0;
	out.l1.assign(static_cast<size_t>(N) + 1, 1.0);
	out.l2.assign(static_cast<size_t>(N) + 1, 1.0);
	out.rim = m.r0.back();
	out.height = m.y0.back();
	out.ml = volume_of(out.r, out.y);
	return out;
}

Solved settle(const Rubber &rubber, const Rest &rest, double mouth, double ml, const Solved &from) {
	const Mesh m = mesh_of(rest);
	if (!from.ok || from.r.size() != static_cast<size_t>(N) + 1) {
		return Solved{};
	}
	// the guess: its nodes, its rim moved to the mouth (the move shared along its lower half)
	std::vector<double> x(DOF, 0.0);
	const double moved = mouth - from.r.back();
	for (int i = 1; i <= N; ++i) {
		const double share = std::max(0.0, 2.0 * static_cast<double>(i) / N - 1.0);
		if (i < N) {
			x[static_cast<size_t>(r_index(i))] = from.r[static_cast<size_t>(i)] + moved * share * share;
		}
		x[static_cast<size_t>(y_index(i))] = from.y[static_cast<size_t>(i)];
	}
	const bool held = ml > 0.0; // (none: at no pressure, its volume what it comes to)
	double p = held ? from.pressure : 0.0;
	const int n = held ? DOF + 1 : DOF;
	double e = 0.0, v = 0.0;
	std::vector<double> ge, gv, ge2, gv2;
	if (!evaluate(rubber, rest, m, mouth, x, e, v, ge, gv)) {
		return Solved{};
	}
	// how far from balance: the force's (over the rest's scale) and the volume's
	const double force_scale = rest.thickness * rubber.c1 * m.piece;
	const auto residual = [&](const std::vector<double> &g, const std::vector<double> &gvol, double vol, double pr) {
		double s = 0.0;
		for (int i = 0; i < DOF; ++i) {
			const double f = (g[static_cast<size_t>(i)] - pr * gvol[static_cast<size_t>(i)]) / force_scale;
			s += f * f;
		}
		if (held) {
			const double f = vol / ml - 1.0;
			s += f * f;
		}
		return std::sqrt(s);
	};
	double res = residual(ge, gv, v, p);
	for (int round = 0; round < 200; ++round) {
		if (res < 1e-11) {
			return solved_of(rubber, m, mouth, x, p, v);
		}
		// the Lagrangian's Hessian by differences of its gradient, the nodes three apart moved at once (a node's gradient
		// is its pieces', its neighbours' alone)
		std::vector<double> a(static_cast<size_t>(n * n), 0.0), b(static_cast<size_t>(n), 0.0);
		for (int colour = 0; colour < 3; ++colour) {
			for (int which = 0; which < 2; ++which) {
				std::vector<double> xt = x;
				std::vector<int> moved_at(static_cast<size_t>(N) + 1, -1);
				for (int i = 1; i <= N; ++i) {
					const int at = which == 0 ? r_index(i) : y_index(i);
					if (i % 3 == colour && at >= 0) {
						xt[static_cast<size_t>(at)] += 1e-7 * rest.radius;
						moved_at[static_cast<size_t>(i)] = at;
					}
				}
				double e2 = 0.0, v2 = 0.0;
				if (!evaluate(rubber, rest, m, mouth, xt, e2, v2, ge2, gv2)) {
					return Solved{};
				}
				for (int i = 1; i <= N; ++i) {
					for (int d = 0; d < 2; ++d) {
						const int row = d == 0 ? r_index(i) : y_index(i);
						if (row < 0) {
							continue;
						}
						// the node moved of this colour beside it (or itself)
						for (int j = std::max(i - 1, 1); j <= std::min(i + 1, N); ++j) {
							const int col = moved_at[static_cast<size_t>(j)];
							if (col >= 0) {
								const double dl = (ge2[static_cast<size_t>(row)] - p * gv2[static_cast<size_t>(row)] - ge[static_cast<size_t>(row)] + p * gv[static_cast<size_t>(row)]) / (1e-7 * rest.radius);
								a[static_cast<size_t>(row * n + col)] = dl;
							}
						}
					}
				}
			}
		}
		for (int i = 0; i < DOF; ++i) {
			b[static_cast<size_t>(i)] = -(ge[static_cast<size_t>(i)] - p * gv[static_cast<size_t>(i)]);
			if (held) {
				a[static_cast<size_t>(i * n + DOF)] = -gv[static_cast<size_t>(i)];
				a[static_cast<size_t>(DOF * n + i)] = gv[static_cast<size_t>(i)];
			}
		}
		if (held) {
			b[static_cast<size_t>(DOF)] = ml - v;
		}
		if (!solve_dense(a, b, n)) {
			return Solved{};
		}
		// a step halved until it lessens what is out of balance
		double step = 1.0;
		bool better = false;
		for (int half = 0; half < 40 && !better; ++half, step *= 0.5) {
			std::vector<double> xt = x;
			for (int i = 0; i < DOF; ++i) {
				xt[static_cast<size_t>(i)] += step * b[static_cast<size_t>(i)];
			}
			const double pt = held ? p + step * b[static_cast<size_t>(DOF)] : 0.0;
			double e2 = 0.0, v2 = 0.0;
			if (evaluate(rubber, rest, m, mouth, xt, e2, v2, ge2, gv2)) {
				const double r2 = residual(ge2, gv2, v2, pt);
				if (r2 < res) {
					x = xt;
					p = pt;
					e = e2;
					v = v2;
					ge = ge2;
					gv = gv2;
					res = r2;
					better = true;
				}
			}
		}
		if (!better) {
			return res < 1e-8 ? solved_of(rubber, m, mouth, x, p, v) : Solved{};
		}
	}
	return Solved{};
}

namespace {

// the profile drawn from its few numbers at the shares `at` of its length (sorted, from 0 to 1): its meridian's angle
// integrated along it (the midpoint's, SUBSTEPS to each part), then its rim moved onto the mouth (the miss shared along it
// by the square of the share)
constexpr int SUBSTEPS = 16;
void draw(const Shape &shape, double mouth, const std::vector<double> &at, std::vector<double> &r, std::vector<double> &y, std::vector<double> &thinned, int substeps) {
	const double length = shape[0];
	r.assign(at.size(), 0.0);
	y.assign(at.size(), 0.0);
	thinned.assign(at.size(), 1.0);
	double rr = 0.0, yy = 0.0, was = 0.0;
	for (size_t i = 0; i < at.size(); ++i) {
		const double h = (at[i] - was) / substeps;
		for (int k = 0; k < substeps; ++k) {
			const double phi = series<PHI_TERMS>(&shape[1], was + (k + 0.5) * h);
			rr += length * h * pm::cos(phi);
			yy += length * h * pm::sin(phi);
		}
		was = at[i];
		r[i] = rr;
		y[i] = yy;
		thinned[i] = series<THIN_TERMS>(&shape[1 + PHI_TERMS], at[i]);
	}
	const double miss = mouth - r.back();
	for (size_t i = 0; i < at.size(); ++i) {
		r[i] += miss * at[i] * at[i];
	}
}

} // namespace

Shape fit(const Solved &solved, double mouth, double &worst) {
	Shape shape{};
	const size_t n = solved.r.size();
	std::vector<double> s(n, 0.0);
	for (size_t i = 1; i < n; ++i) {
		s[i] = s[i - 1] + pm::hypot(solved.r[i] - solved.r[i - 1], solved.y[i] - solved.y[i - 1]);
	}
	const double length = s[n - 1];
	// its meridian's angle at each piece's middle, and its thinning at each node, by the share of its length
	std::vector<double> u_mid, phi, u(n), thin(n);
	for (size_t i = 0; i + 1 < n; ++i) {
		u_mid.push_back(0.5 * (s[i] + s[i + 1]) / length);
		phi.push_back(pm::atan2(solved.y[i + 1] - solved.y[i], solved.r[i + 1] - solved.r[i]));
	}
	for (size_t i = 1; i < phi.size(); ++i) { // (unwrapped: a fold turns it past a half turn)
		while (phi[i] - phi[i - 1] > PI) {
			phi[i] -= 2.0 * PI;
		}
		while (phi[i] - phi[i - 1] < -PI) {
			phi[i] += 2.0 * PI;
		}
	}
	for (size_t i = 0; i < n; ++i) {
		u[i] = s[i] / length;
		thin[i] = 1.0 / (solved.l1[i] * solved.l2[i]);
	}
	const std::array<double, PHI_TERMS> a = least_squares<PHI_TERMS>(u_mid, phi);
	const std::array<double, THIN_TERMS> b = least_squares<THIN_TERMS>(u, thin);
	shape[0] = length;
	std::copy(a.begin(), a.end(), shape.begin() + 1);
	std::copy(b.begin(), b.end(), shape.begin() + 1 + PHI_TERMS);
	std::vector<double> r, y, t;
	draw(shape, mouth, u, r, y, t, SUBSTEPS);
	worst = 0.0;
	for (size_t i = 0; i < n; ++i) {
		worst = std::max(worst, pm::hypot(r[i] - solved.r[i], y[i] - solved.y[i]));
	}
	return shape;
}

void profile_of(const Shape &shape, double mouth, int n, std::vector<double> &r, std::vector<double> &y, std::vector<double> &thinned, int substeps) {
	std::vector<double> at(static_cast<size_t>(n) + 1);
	for (int j = 0; j <= n; ++j) {
		at[static_cast<size_t>(j)] = static_cast<double>(j) / n;
	}
	draw(shape, mouth, at, r, y, thinned, substeps);
}

double volume_of(const std::vector<double> &r, const std::vector<double> &y) {
	double v = 0.0;
	for (size_t i = 0; i + 1 < r.size(); ++i) {
		// each piece a frustum (signed by its way down)
		v += PI / 3.0 * (r[i] * r[i] + r[i] * r[i + 1] + r[i + 1] * r[i + 1]) * (y[i + 1] - y[i]);
	}
	return v;
}

Solved limp(const Solved &taut, double mouth, double k) {
	Solved out = taut;
	const size_t n = taut.r.size();
	for (size_t i = 0; i < n; ++i) {
		const double w = static_cast<double>(i) / static_cast<double>(n - 1);
		out.r[i] = k * taut.r[i] + (1.0 - k) * mouth * w;
		out.y[i] = k * taut.y[i];
	}
	out.height = out.y[n - 1];
	out.rim = out.r[n - 1];
	out.ml = volume_of(out.r, out.y);
	out.pressure = 0.0;
	return out;
}

} // namespace lab::balloon::solve
