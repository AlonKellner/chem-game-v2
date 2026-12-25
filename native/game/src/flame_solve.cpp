// A flame's fields solved (GAME_SPEC §12.5, A flame's fields; Stage 313): the solver chem_flamegen runs at build time
// (Stage 481: apart from the ladders' reading, lab/flame_field.cpp; given its data, so its source is a rung's key).
#include "lab/flame_solve.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <thread>
#include <type_traits>

namespace lab::flame_field {

namespace {

namespace pm = chem::portable;
constexpr double PI = 3.14159265358979323846;

// (Stage 635) a rung's rows shared out over threads: each row's cells computed as one thread alone computes them, in the
// same order, so a rung's bits are the same at any count (a column's free rung, solved before the floors that need its
// height, has the machine to itself). A run waits for every share; a thread spins a little, then sleeps on its round.
class Pool {
public:
	explicit Pool(int threads) {
		for (int t = 1; t < threads; ++t) {
			workers_.emplace_back([this, t] { work(t); });
		}
	}
	~Pool() {
		stop_.store(true, std::memory_order_release);
		round_.fetch_add(1, std::memory_order_acq_rel);
		round_.notify_all();
		for (std::thread &w : workers_) {
			w.join();
		}
	}
	Pool(const Pool &) = delete;
	Pool &operator=(const Pool &) = delete;
	// f(from, to) over [a, b): each thread a run of rows of its own
	template <class F> void run(int a, int b, F &&f) {
		if (workers_.empty() || b - a < 2) {
			f(a, b);
			return;
		}
		using G = std::remove_reference_t<F>;
		call_ = [](void *of, int from, int to) { (*static_cast<G *>(of))(from, to); };
		of_ = const_cast<void *>(static_cast<const void *>(&f));
		a_ = a;
		b_ = b;
		left_.store(static_cast<int>(workers_.size()), std::memory_order_relaxed);
		round_.fetch_add(1, std::memory_order_acq_rel);
		round_.notify_all();
		share(0);
		for (int spins = 0;; ++spins) {
			const int left = left_.load(std::memory_order_acquire);
			if (left == 0) {
				break;
			}
			if (spins > SPINS) {
				left_.wait(left, std::memory_order_acquire);
			}
		}
	}

private:
	static constexpr int SPINS = 4000;
	void share(int t) const {
		const long n = static_cast<long>(workers_.size()) + 1, len = b_ - a_;
		const int from = a_ + static_cast<int>(len * t / n), to = a_ + static_cast<int>(len * (t + 1) / n);
		if (from < to) {
			call_(of_, from, to);
		}
	}
	void work(int t) {
		unsigned seen = 0;
		for (;;) {
			unsigned now = round_.load(std::memory_order_acquire);
			for (int spins = 0; now == seen; ++spins) {
				if (spins > SPINS) {
					round_.wait(seen, std::memory_order_acquire);
				}
				now = round_.load(std::memory_order_acquire);
			}
			seen = now;
			if (stop_.load(std::memory_order_acquire)) {
				return;
			}
			share(t);
			left_.fetch_sub(1, std::memory_order_acq_rel);
			left_.notify_one();
		}
	}
	std::vector<std::thread> workers_;
	std::atomic<unsigned> round_{ 0 };
	std::atomic<int> left_{ 0 };
	std::atomic<bool> stop_{ false };
	void (*call_)(void *, int, int) = nullptr;
	void *of_ = nullptr;
	int a_ = 0, b_ = 0;
};

double smooth(double x) {
	x = std::clamp(x, 0.0, 1.0);
	return x * x * (3.0 - 2.0 * x);
}

} // namespace

double quench_share(const Data &d, double from_wall_m) { return smooth(from_wall_m / d.quench_m); }

std::vector<double> seen_columns(const std::vector<double> &f, int Nr, int Nz, double h, const std::vector<unsigned char> *solid, bool through) {
	std::vector<double> col(f.size(), 0.0);
	const int fine = 4;
	const auto at = [&f, Nz](int i, int j) { return f[static_cast<size_t>(i * Nz + j)]; };
	for (int j = 0; j < Nz; ++j) {
		for (int ix = 0; ix < Nr; ++ix) {
			const double x = (ix + 0.5) * h;
			double sum = 0.0;
			bool met = false;
			for (int y = 0; y < 2 * fine * Nr; ++y) {
				const double yy = (y + 0.5) * h / fine, r = std::sqrt(x * x + yy * yy);
				const double fi = r / h - 0.5;
				if (fi > Nr - 1) {
					break;
				}
				if (solid != nullptr && (*solid)[static_cast<size_t>(static_cast<int>(r / h) * Nz + j)] != 0) {
					met = true; // (in the body: none of it, and the far half hidden)
					continue;
				}
				const int i = std::max(0, static_cast<int>(std::floor(fi)));
				const double fx = std::clamp(fi - i, 0.0, 1.0);
				const double v = i + 1 < Nr ? (1.0 - fx) * at(i, j) + fx * at(i + 1, j) : at(i, j);
				sum += v * h / fine;
			}
			col[static_cast<size_t>(ix * Nz + j)] = met && !through ? sum : 2.0 * sum; // (a power of two: the free column's bits as they were)
		}
	}
	return col;
}

double sinc_pi(double x) {
	const double a = PI * x;
	return std::abs(a) < 1e-4 ? 1.0 - a * a / 6.0 : pm::sin(a) / a;
}

double read_grid(const std::array<float, GRID> &grid, int c, double across, double up) {
	const double fx = std::clamp(std::abs(across) * GRID_X - 0.5, 0.0, static_cast<double>(GRID_X - 1));
	const double fz = std::clamp(up * GRID_Z - 0.5, 0.0, static_cast<double>(GRID_Z - 1));
	if (std::abs(across) > 1.0 || up < 0.0 || up > 1.0) {
		return 0.0;
	}
	const int i = std::min(static_cast<int>(fx), GRID_X - 2), j = std::min(static_cast<int>(fz), GRID_Z - 2);
	const double ax = fx - i, az = fz - j;
	const auto cell = [&grid, c](int x, int z) { return static_cast<double>(grid[static_cast<size_t>((z * GRID_X + x) * CHANNELS + c)]); };
	return (1 - ax) * ((1 - az) * cell(i, j) + az * cell(i, j + 1)) + ax * ((1 - az) * cell(i + 1, j) + az * cell(i + 1, j + 1));
}


namespace {

// (Stage 1293, GAME_SPEC §12.5 "A flame's fields") what glows by heat, one law: an emitter's density times the
// Boltzmann factor of its light (Wien's ratio for its line's or band's upper level, exp(-hc / (lambda k T))) at the gas's
// temperature, over its value at 2000 K; the soot's at 0.6 um (Stage 313), the burner's stream's (a salt carried in it)
// at sodium's 589 nm, each metal's own lines weighed by its own levels where the lab draws it (lab/flame.hpp). Its box
// reaches where its column passes GLOW_BOX of its most (data/simplifications.json "flame_salt_edge")
constexpr double SOOT_UM = 0.6, GLOW_UM = 0.589, GLOW_BOX = 1e-5, GLOW_SIDE = 0.6;
double thermal(double density, double um, double kelvin) {
	return density * pm::exp(14387.77 / um / 2000.0 - 14387.77 / um / kelvin);
}

// (Stage 1293) its side as real salt flames are photographed (data/flame.json "salt_edge", docs/TDD_1332_GLARE.md §5): a
// row's columns past where they fall to GLOW_SIDE of its most, outward, fall `per_m` decades a metre from there, a
// profile of three numbers (its most, where it falls to that share, its rate) in place of the solver's own fall; its
// cycle's harmonics there taken down with it where it is the less, never raised
void glow_side(std::vector<double> &col, std::vector<std::vector<double>> &waves, int nr, int nz, double h, double per_m) {
	for (int j = 0; j < nz; ++j) {
		const auto at = [&](int i) -> double & { return col[static_cast<size_t>(i * nz + j)]; };
		double most = 0.0;
		for (int i = 0; i < nr; ++i) {
			most = std::max(most, at(i));
		}
		int side = -1; // the last cell, outward, at or over GLOW_SIDE of its most
		for (int i = nr - 1; i >= 0 && most > 0.0; --i) {
			if (at(i) >= GLOW_SIDE * most) {
				side = i;
				break;
			}
		}
		if (side < 0 || side + 1 >= nr) {
			continue;
		}
		// where it crosses GLOW_SIDE of its most, between that cell's middle and the next's, by its logarithm
		const double a = at(side), b = at(side + 1), edge = GLOW_SIDE * most;
		const double cross = (side + 0.5) * h + (b > 0.0 && a > b ? h * pm::log(a / edge) / pm::log(a / b) : 0.0);
		for (int i = side + 1; i < nr; ++i) {
			const double was = at(i);
			at(i) = edge * pm::exp(-per_m * ((i + 0.5) * h - cross) * 2.302585092994046);
			const double down = was > at(i) ? at(i) / was : 1.0;
			for (std::vector<double> &w : waves) {
				if (!w.empty()) {
					w[static_cast<size_t>(i * nz + j)] *= down;
				}
			}
		}
	}
}

// ---- the solver: an axisymmetric buoyant jet at low Mach number (GAME_SPEC §12.5)
// u the radial speed at the radial faces, w the axial at the axial faces, the mixture fraction Z, the soot Y and the
// pressure at the centres; r across from the axis, z up from the burner. Each step: Z and Y carried by MacCormack's
// semi-Lagrangian step (limited), Z diffused, soot formed and burnt (Stage 535: at measured flames' rates); the density from Z, and the expansion that its
// diffusion made (the flow's divergence); the speeds carried the same way, viscous, buoyant; then Dodd and Ferrante's
// projection: a Poisson equation of a constant coefficient, solved directly (a cosine transform of the fourth kind up
// the domain, open at its top; a tridiagonal solve across it, open at its side).
class Solver {
public:
	Solver(const Data &data, const Stream &s, const Body &body, int threads) : st(s), d(data), floored(body.gap_m > 0.0 && body.half_m <= 0.0), narrow(body.gap_m > 0.0 && body.half_m > 0.0), pool(threads) {
		const double floor_m = body.gap_m;
		zst = st.stoichiometric_z();
		R0 = st.bore_radius_m;
		h = R0 / d.cells;
		Nr = static_cast<int>((floored || narrow ? d.floor_across : d.across) * d.cells + 0.5);
		// twice Roper's height of the stream (its volume flow, the air it needs a volume of it)
		const double area = PI * R0 * R0, q = st.speed_m_s * area;
		const double air_need = std::max((1.0 / std::max(zst, 1e-6) - 1.0) * (d.air_m / st.molar_mass) * (st.kelvin / d.air_k), 1e-3);
		const double roper = 1330.0 * q * (d.air_k / st.kelvin) / pm::log(1.0 + 1.0 / air_need);
		Nz = static_cast<int>(std::clamp(2.0 * roper / R0, d.least_high, d.most_high) * d.cells + 0.5);
		if (floored) {
			Nz = std::max(static_cast<int>(floor_m / h + 0.5), 4); // (Stage 320) the wall across its top at the floor
		}
		if (narrow) {
			// (Stage 648) a body narrower than the flame's spread: the domain open at its top, over the body's bottom by
			// some bore radii, the gas passing up beside it
			gap = floor_m, half = body.half_m, gauze = body.gauze, shape = body;
			const double widest = std::max(half, body.rim_m); // (inbox question 116: as drawn, its rim the widest)
			const int beside = static_cast<int>((widest / R0 + body.side) * d.cells + 0.5); // (its gas past its side, then up)
			Nr = gauze.wire_m > 0.0 ? std::max(Nr, beside) : std::min(Nr, beside);
			Nz = std::max(static_cast<int>(std::max(body.top_m, floor_m) / h + 0.5), static_cast<int>(floor_m / h + 0.5) + static_cast<int>(body.over * d.cells + 0.5));
		}
		Z.assign(static_cast<size_t>(Nr * Nz), 0.0);
		Y = Z;
		p = Z;
		p_old = Z;
		rho.assign(Z.size(), 1.0);
		u.assign(static_cast<size_t>((Nr + 1) * Nz), 0.0);
		w.assign(static_cast<size_t>(Nr * (Nz + 1)), 0.0);
		rc.resize(static_cast<size_t>(Nr));
		rf.resize(static_cast<size_t>(Nr + 1));
		for (int i = 0; i < Nr; ++i) {
			rc[static_cast<size_t>(i)] = (i + 0.5) * h;
		}
		for (int i = 0; i <= Nr; ++i) {
			rf[static_cast<size_t>(i)] = i * h;
		}
		// up the domain: open at its top, a cosine transform of the fourth kind (nought past the top); (Stage 320) closed by
		// a floor, of the second (no flux through it)
		cosines.resize(static_cast<size_t>(Nz * Nz));
		lambda.resize(static_cast<size_t>(Nz));
		for (int k = 0; k < Nz; ++k) {
			const double wave = floored ? static_cast<double>(k) : k + 0.5;
			for (int j = 0; j < Nz; ++j) {
				cosines[static_cast<size_t>(k * Nz + j)] = std::sqrt((floored && k == 0 ? 1.0 : 2.0) / Nz) * pm::cos(PI * wave * (j + 0.5) / Nz);
			}
			lambda[static_cast<size_t>(k)] = -(2.0 - 2.0 * pm::cos(PI * wave / Nz)) / (h * h);
		}
		solid.assign(static_cast<size_t>(Nr * Nz), 0);
		for (int i = 0; i < Nr && narrow; ++i) {
			for (int j = 0; j < Nz; ++j) {
				solid[static_cast<size_t>(i * Nz + j)] = rc[static_cast<size_t>(i)] < shape.half_at((j + 0.5) * h - gap) ? 1 : 0;
			}
		}
		for (int i = 0; i < Nr; ++i) {
			for (int j = 0; j <= Nz; ++j) {
				W(i, j) = inlet_w(rc[static_cast<size_t>(i)]);
			}
		}
		stop_faces(u, w);
	}
	// (Stage 648) the body: its cells, and the faces of any of them, hold no speed
	bool in_body(int i, int j) const { return narrow && i >= 0 && i < Nr && j >= 0 && j < Nz && solid[static_cast<size_t>(i * Nz + j)] != 0; }
	void stop_faces(std::vector<double> &uu, std::vector<double> &ww) const {
		if (!narrow) {
			return;
		}
		for (int i = 0; i <= Nr; ++i) {
			for (int j = 0; j < Nz; ++j) {
				if (in_body(i, j) || in_body(i - 1, j)) {
					uu[static_cast<size_t>(i * Nz + j)] = 0.0;
				}
			}
		}
		for (int i = 0; i < Nr; ++i) {
			for (int j = 0; j <= Nz; ++j) {
				if (in_body(i, j) || in_body(i, j - 1)) {
					ww[static_cast<size_t>(i * (Nz + 1) + j)] = 0.0;
				}
			}
		}
	}
	// (Stage 648) its distance to the body (m): under it its bottom, beside it its side, at its corner both; (inbox
	// question 116) its side sloping out to its rim as drawn, over its rim its rim's top
	double from_body(double r, double z) const {
		const double up = z - gap, tall = shape.tall_m > 0.0 ? shape.tall_m : 1e9, rim = shape.rim_m > 0.0 ? shape.rim_m : half;
		if (up <= 0.0) { // (under it: its bottom, or its bottom's corner)
			const double beside = r - half;
			return beside > 0.0 ? std::sqrt(up * up + beside * beside) : -up;
		}
		if (up >= tall) { // (over its rim: its rim's top, or its rim's corner)
			const double past = r - rim, over = up - tall;
			return past > 0.0 ? std::sqrt(past * past + over * over) : over;
		}
		// beside it: from its sloping side, normal to it
		const double slope = (rim - half) / tall;
		return (r - shape.half_at(up)) / std::sqrt(1.0 + slope * slope);
	}
	// what of its light lives at a cell: none in the body, faded within its quench layer of it (and of a gauze, both sides)
	double body_lives(int i, int j) const {
		if (in_body(i, j)) {
			return 0.0;
		}
		const double r = rc[static_cast<size_t>(i)], z = (j + 0.5) * h;
		double l = quench_share(d, std::max(from_body(r, z), 0.0));
		if (gauze.wire_m > 0.0 && r >= half) {
			l *= quench_share(d, std::abs(z - gap));
		}
		return l;
	}
	// a body's cells take their fluid neighbours' mean, so what is carried or diffused past its face sees the gas there
	void fill_body(std::vector<double> &f) const {
		if (!narrow) {
			return;
		}
		for (int i = 0; i < Nr; ++i) {
			for (int j = 0; j < Nz; ++j) {
				if (!in_body(i, j)) {
					continue;
				}
				double sum = 0.0;
				int n = 0;
				const int di[4] = { 1, -1, 0, 0 }, dj[4] = { 0, 0, 1, -1 };
				for (int q = 0; q < 4; ++q) {
					const int a = i + di[q], b = j + dj[q];
					if (a >= 0 && a < Nr && b >= 0 && b < Nz && !in_body(a, b)) {
						sum += c(f, a, b);
						++n;
					}
				}
				if (n > 0) {
					f[static_cast<size_t>(i * Nz + j)] = sum / n;
				}
			}
		}
	}
	// (Stage 648) a gauze: a layer at the body's bottom beside it, the pressure it takes by the speed through it (its K at
	// that speed and the gas's viscosity there), the step's loss taken implicitly in the speed
	void through_gauze(std::vector<double> &ww, const std::vector<double> &kelvins, double dt) const {
		if (!narrow || !(gauze.wire_m > 0.0)) {
			return;
		}
		const int j = static_cast<int>(gap / h + 0.5);
		if (j <= 0 || j >= Nz) {
			return;
		}
		for (int i = 0; i < Nr; ++i) {
			if (rc[static_cast<size_t>(i)] < half) {
				continue;
			}
			double &v = ww[static_cast<size_t>(i * (Nz + 1) + j)];
			const double nu = d.nu * grows(0.5 * (kelvins[static_cast<size_t>(i * Nz + j)] + kelvins[static_cast<size_t>(i * Nz + j - 1)]));
			v /= 1.0 + dt * gauze.loss(std::abs(v), nu) * std::abs(v) / (2.0 * h);
		}
	}

	const Stream st;
	const Data &d;
	const bool floored; // (Stage 320) a wall across its top
	const bool narrow; // (Stage 648) a body over it narrower than its spread
	double gap = 0.0, half = 0.0;
	Gauze gauze;
	Body shape; // (inbox question 116: the body as drawn)
	std::vector<unsigned char> solid;
	mutable Pool pool; // (Stage 635)
	// each of [a, b)'s rows, f(i), over the pool
	template <class F> void rows(int a, int b, F &&f) const {
		pool.run(a, b, [&f](int from, int to) {
			for (int i = from; i < to; ++i) {
				f(i);
			}
		});
	}
	double zst = 0.0, R0 = 0.0, h = 0.0;
	int Nr = 0, Nz = 0;
	std::vector<double> Z, Y, p, p_old, rho, u, w, rc, rf, cosines, lambda;

	double &U(int i, int j) { return u[static_cast<size_t>(i * Nz + j)]; }
	double &W(int i, int j) { return w[static_cast<size_t>(i * (Nz + 1) + j)]; }
	double c(const std::vector<double> &f, int i, int j) const { return f[static_cast<size_t>(i * Nz + j)]; }

	double inlet_w(double r) const {
		if (r < R0) {
			return 2.0 * st.speed_m_s * (1.0 - (r / R0) * (r / R0));
		}
		return r < R0 + h ? 0.0 : st.coflow_m_s >= 0.0 ? st.coflow_m_s : d.coflow; // the bore's rim, then the air drawn up past it
	}
	double inlet_z(double r) const { return r < R0 ? 1.0 : 0.0; }
	// Burke and Schumann's temperature: linear in Z from the air to the stoichiometric and on to the stream, the corner
	// smoothed (a hyperbola)
	double temperature(double z) const {
		const double lo = d.air_k + (st.adiabatic_k - d.air_k) * z / zst;
		const double hi = st.adiabatic_k - (st.adiabatic_k - st.kelvin) * (z - zst) / (1.0 - zst);
		const double s = d.corner * (st.adiabatic_k - d.air_k), dd = lo - hi;
		return 0.5 * (lo + hi) - 0.5 * std::sqrt(dd * dd + s * s);
	}
	// over the room's air's
	double density(double z) const {
		const double m = 1.0 / (z / st.molar_mass + (1.0 - z) / d.air_m);
		return (d.air_k / temperature(z)) * (m / d.air_m);
	}
	double grows(double k) const { return pm::pow(k / d.air_k, d.exponent); }

	double scalar(const std::vector<double> &f, double r, double z, double below) const {
		if (z < 0.0) {
			return below;
		}
		r = std::abs(r);
		const double fx0 = r / h - 0.5;
		if (fx0 > Nr - 1) {
			return 0.0;
		}
		const double x = std::clamp(fx0, 0.0, static_cast<double>(Nr - 1)), y = std::clamp(z / h - 0.5, 0.0, static_cast<double>(Nz - 1));
		const int i = std::min(static_cast<int>(x), Nr - 2), j = std::min(static_cast<int>(y), Nz - 2);
		const double fx = x - i, fy = y - j;
		return (1 - fx) * ((1 - fy) * c(f, i, j) + fy * c(f, i, j + 1)) + fx * ((1 - fy) * c(f, i + 1, j) + fy * c(f, i + 1, j + 1));
	}
	double radial(const std::vector<double> &uu, double r, double z) const {
		const double sign = r < 0.0 ? -1.0 : 1.0;
		r = std::abs(r);
		const double x = std::min(r / h, static_cast<double>(Nr)), y = std::clamp(z / h - 0.5, 0.0, static_cast<double>(Nz - 1));
		const int i = std::min(static_cast<int>(x), Nr - 1), j = std::min(static_cast<int>(y), Nz - 2);
		const double fx = x - i, fy = y - j;
		const auto at = [&](int a, int b) { return uu[static_cast<size_t>(a * Nz + b)]; };
		return sign * ((1 - fx) * ((1 - fy) * at(i, j) + fy * at(i, j + 1)) + fx * ((1 - fy) * at(i + 1, j) + fy * at(i + 1, j + 1)));
	}
	double axial(const std::vector<double> &ww, double r, double z) const {
		r = std::abs(r);
		if (z < 0.0) {
			return inlet_w(r);
		}
		const double x = std::clamp(r / h - 0.5, 0.0, static_cast<double>(Nr - 1)), y = std::min(z / h, static_cast<double>(Nz));
		const int i = std::min(static_cast<int>(x), Nr - 2), j = std::min(static_cast<int>(y), Nz - 1);
		const double fx = x - i, fy = y - j;
		const auto at = [&](int a, int b) { return ww[static_cast<size_t>(a * (Nz + 1) + b)]; };
		return (1 - fx) * ((1 - fy) * at(i, j) + fy * at(i, j + 1)) + fx * ((1 - fy) * at(i + 1, j) + fy * at(i + 1, j + 1));
	}
	// where the fluid at (r, z) was dt ago (the midpoint's speed)
	void back(double r, double z, double dt, double &r0, double &z0) const {
		const double a = radial(u, r, z), b = axial(w, r, z);
		const double rm = r - 0.5 * dt * a, zm = z - 0.5 * dt * b;
		r0 = r - dt * radial(u, rm, zm);
		z0 = z - dt * axial(w, rm, zm);
	}
	static double limited(double first, double old, double v) {
		const double lo = std::min(first, old) - std::abs(first - old), hi = std::max(first, old) + std::abs(first - old);
		return (v < lo || v > hi) ? first : v;
	}
	// (Stage 635) where each cell's centre came from (dt) and goes to (-dt): the same for every scalar carried in a step
	std::vector<double> from_r, from_z, to_r, to_z;
	void departures(double dt) {
		from_r.resize(Z.size());
		from_z.resize(Z.size());
		to_r.resize(Z.size());
		to_z.resize(Z.size());
		rows(0, Nr, [&](int i) {
			for (int j = 0; j < Nz; ++j) {
				const size_t k = static_cast<size_t>(i * Nz + j);
				back(rc[static_cast<size_t>(i)], (j + 0.5) * h, dt, from_r[k], from_z[k]);
				back(rc[static_cast<size_t>(i)], (j + 0.5) * h, -dt, to_r[k], to_z[k]);
			}
		});
	}
	void carry(std::vector<double> &f, bool stream) const {
		std::vector<double> ahead(f.size()), out(f.size());
		rows(0, Nr, [&](int i) {
			for (int j = 0; j < Nz; ++j) {
				const size_t k = static_cast<size_t>(i * Nz + j);
				const double r0 = from_r[k], z0 = from_z[k];
				ahead[k] = scalar(f, r0, z0, stream ? inlet_z(std::abs(r0)) : 0.0);
			}
		});
		rows(0, Nr, [&](int i) {
			for (int j = 0; j < Nz; ++j) {
				const size_t k = static_cast<size_t>(i * Nz + j);
				const double r0 = to_r[k], z0 = to_z[k];
				const double again = scalar(ahead, r0, z0, stream ? inlet_z(std::abs(r0)) : 0.0);
				const double v = ahead[k] + 0.5 * (f[k] - again);
				// (Stage 535) the soot's never past what was there: in slow gas by the burner its overshoots grew without end
				out[k] = stream ? limited(ahead[k], f[k], v) : std::clamp(v, std::min(ahead[k], f[k]), std::max(ahead[k], f[k]));
			}
		});
		f = std::move(out);
	}
	double diffusivity(double z) const { return st.diffusivity * grows(temperature(z)); }
	double air_density() const { return 101325.0 * d.air_m * 1e-3 / (8.314462618 * d.air_k); } // kg/m^3
	// (Stage 535) how rich a mixture is for its soot: its mixture fraction, of the pure fuel's, over the stoichiometric
	double richness(double z) const { return z * st.fuel * (st.oxygen_per_fuel + st.air_oxygen) / st.air_oxygen; }
	// its soot's temperature there: a real diffusion flame's, measured (Norton et al. 1993), its rise by its fuel's
	// adiabatic one; past the measured points down to its stream's. (Burke and Schumann's, the flow's, is hotter where it
	// is rich: no fuel cracks in it, nothing radiates.) Never over the flow's: the measured flame's was pure fuel, and a
	// stream with air in it, too rich to burn by itself, is cold where it is as rich as that one was hot
	double soot_kelvin(double z) const { return std::min(measured_kelvin(z), temperature(z)); }
	// and beside a cold wall (its burner's rim, a floor over it) between the two: half way at the distance it goes out at,
	// all its own at twice that
	double soot_kelvin(double z, int i, int j) const {
		const double from_wall = std::min((j + 0.5) * h, floored ? (Nz - (j + 0.5)) * h : narrow ? std::max(from_body(rc[static_cast<size_t>(i)], (j + 0.5) * h), 0.0) : 2.0 * d.quench_m);
		return d.air_k + (soot_kelvin(z) - d.air_k) * quench_share(d, 0.5 * from_wall);
	}
	double measured_kelvin(double z) const {
		const double psi = richness(z), of = (st.adiabatic_k - d.air_k) / (d.methane.adiabatic_k - d.air_k);
		const std::vector<double> &x = d.state_phi, &y = d.state_k;
		double x0 = 0.0, y0 = d.air_k;
		for (size_t n = 0; n < x.size(); ++n) {
			const double here = d.air_k + (y[n] - d.air_k) * of;
			if (psi < x[n]) {
				return y0 + (here - y0) * (psi - x0) / (x[n] - x0);
			}
			x0 = x[n], y0 = here;
		}
		const double pure = richness(1.0);
		return pure > x0 ? y0 + (std::min(st.kelvin, y0) - y0) * std::min((psi - x0) / (pure - x0), 1.0) : y0;
	}
	// the cubic that is nought at `at`'s first and last, one at its middle and level there; nought outside (the paper's)
	static double hump(double x, const std::array<double, 3> &at) {
		if (!(x > at[0] && x < at[2])) {
			return 0.0;
		}
		const double q = (at[1] - at[0]) * (at[1] - at[2]), a = -(2.0 * at[1] - at[0] - at[2]) / (q * q), b = 1.0 / q - a * at[1];
		return std::max((x - at[0]) * (x - at[2]) * (a * x + b), 0.0);
	}
	// a mixture's scalar dissipation at a cell, 2 D |grad Z|^2 (1/s)
	double dissipation(const std::vector<double> &f, int i, int j) const {
		const double z = c(f, i, j);
		const double zr = ((i + 1 < Nr ? c(f, i + 1, j) : 0.0) - (i > 0 ? c(f, i - 1, j) : z)) / (2.0 * h);
		const double zz = ((j + 1 < Nz ? c(f, i, j + 1) : z) - (j > 0 ? c(f, i, j - 1) : 2.0 * inlet_z(rc[static_cast<size_t>(i)]) - z)) / (2.0 * h);
		return 2.0 * diffusivity(z) * (zr * zr + zz * zz);
	}
	// (Stage 535) its flicker damped away, to the steady flame under it: the speeds drawn to their own slow mean (a
	// measurement's flame held still by its coflow; Akervik et al.'s selective frequency damping)
	void steadied(double dt) {
		if (slow_u.empty()) {
			slow_u = u;
			slow_w = w;
		}
		const auto draw = [this, dt](std::vector<double> &v, std::vector<double> &slow) {
			for (size_t k = 0; k < v.size(); ++k) {
				const double off = v[k] - slow[k];
				v[k] -= dt * d.steady_damp * off;
				slow[k] += dt * d.steady_mean * off;
			}
		};
		draw(u, slow_u);
		draw(w, slow_w);
	}
	std::vector<double> slow_u, slow_w;

	void step(double dt) {
		fill_body(Z);
		fill_body(Y);
		departures(dt);
		carry(Z, true);
		for (double &v : Z) {
			v = std::clamp(v, 0.0, 1.0);
		}
		carry(Y, false);
		std::vector<double> carried(Z.size());
		for (size_t k = 0; k < Z.size(); ++k) {
			carried[k] = density(Z[k]);
		}
		std::vector<double> next = Z;
		rows(0, Nr, [&](int i) {
			for (int j = 0; j < Nz; ++j) {
				const double m = c(Z, i, j);
				if (in_body(i, j)) {
					next[static_cast<size_t>(i * Nz + j)] = m;
					continue;
				}
				const double e = in_body(i + 1, j) ? m : i + 1 < Nr ? c(Z, i + 1, j) : 0.0, wv = i > 0 ? c(Z, i - 1, j) : m;
				const double n = in_body(i, j + 1) ? m : j + 1 < Nz ? c(Z, i, j + 1) : m, s = j > 0 ? c(Z, i, j - 1) : 2.0 * inlet_z(rc[static_cast<size_t>(i)]) - m;
				const double lap = (rf[static_cast<size_t>(i + 1)] * (e - m) - rf[static_cast<size_t>(i)] * (m - wv)) / (rc[static_cast<size_t>(i)] * h * h) + (n - 2.0 * m + s) / (h * h);
				next[static_cast<size_t>(i * Nz + j)] = std::clamp(m + dt * diffusivity(m) * lap, 0.0, 1.0);
			}
		});
		Z = std::move(next);
		// (Stage 535) soot by Lautenberger et al.'s rates: formed and burnt, each a kg/(m^3 s) by its mixture (a multiple of
		// the stoichiometric) and its temperature; none where the mixture is strained faster than soot grows, nor beside
		// the burner's cold rim or a cold floor
		rows(0, Nr, [&](int i) {
			for (int j = 0; j < Nz; ++j) {
				const size_t k = static_cast<size_t>(i * Nz + j);
				const double psi = richness(Z[k]);
				if (Y[k] <= 0.0 && (psi <= d.soot_form_phi[0] || psi >= d.soot_form_phi[2])) {
					Y[k] = 0.0; // (the carrying's undershoot: kept, it would grow)
					continue;
				}
				const double t = soot_kelvin(Z[k], i, j), strained = st.fuel * st.fuel * dissipation(Z, i, j) / d.soot_strain; // (of the pure fuel's mixture fraction)
				const double forms = st.soot_rate * hump(psi, d.soot_form_phi) * hump(t, d.soot_form_k) / (1.0 + strained * strained);
				const double burns = d.soot_burn * hump(psi, d.soot_burn_phi) * d.soot_burn_per_k * std::max(t - d.soot_burn_from, 0.0);
				Y[k] = std::clamp(Y[k] + dt * (forms - burns) / (air_density() * carried[k]), 0.0, 1.0);
			}
		});
		std::vector<double> expands(Z.size());
		for (size_t k = 0; k < Z.size(); ++k) {
			rho[k] = density(Z[k]);
			expands[k] = -(rho[k] - carried[k]) / (rho[k] * dt);
		}
		rows(0, Nr, [&](int i) {
			for (int j = 0; j < Nz; ++j) {
				// (left off where the gas leaves: its open top; Stage 320: under a floor, its open side)
				expands[static_cast<size_t>(i * Nz + j)] *= floored ? std::clamp((Nr - 1 - i) / (d.sponge * Nr), 0.0, 1.0) : std::clamp((Nz - 1 - j) / (d.sponge * Nz), 0.0, 1.0);
			}
		});
		// the speeds carried
		std::vector<double> un(u.size(), 0.0), wn(w.size(), 0.0);
		{
			std::vector<double> ua(u.size(), 0.0), wa(w.size(), 0.0);
			rows(1, Nr + 1, [&](int i) {
				for (int j = 0; j < Nz; ++j) {
					double r0 = 0.0, z0 = 0.0;
					back(rf[static_cast<size_t>(i)], (j + 0.5) * h, dt, r0, z0);
					ua[static_cast<size_t>(i * Nz + j)] = radial(u, r0, z0);
				}
			});
			rows(0, Nr, [&](int i) {
				for (int j = 1; j <= Nz; ++j) {
					double r0 = 0.0, z0 = 0.0;
					back(rc[static_cast<size_t>(i)], j * h, dt, r0, z0);
					wa[static_cast<size_t>(i * (Nz + 1) + j)] = axial(w, r0, z0);
				}
				wa[static_cast<size_t>(i * (Nz + 1))] = inlet_w(rc[static_cast<size_t>(i)]);
			});
			rows(1, Nr + 1, [&](int i) {
				for (int j = 0; j < Nz; ++j) {
					double r0 = 0.0, z0 = 0.0;
					back(rf[static_cast<size_t>(i)], (j + 0.5) * h, -dt, r0, z0);
					const size_t k = static_cast<size_t>(i * Nz + j);
					un[k] = limited(ua[k], u[k], ua[k] + 0.5 * (u[k] - radial(ua, r0, z0)));
				}
			});
			rows(0, Nr, [&](int i) {
				for (int j = 1; j <= Nz; ++j) {
					double r0 = 0.0, z0 = 0.0;
					back(rc[static_cast<size_t>(i)], j * h, -dt, r0, z0);
					const size_t k = static_cast<size_t>(i * (Nz + 1) + j);
					wn[k] = limited(wa[k], w[k], wa[k] + 0.5 * (w[k] - axial(wa, r0, z0)));
				}
			});
		}
		for (int i = 0; i < Nr; ++i) {
			wn[static_cast<size_t>(i * (Nz + 1))] = inlet_w(rc[static_cast<size_t>(i)]);
		}
		for (int j = 0; j < Nz; ++j) {
			un[static_cast<size_t>(j)] = 0.0; // the axis
		}
		// viscous and buoyant
		const std::vector<double> us = un, ws = wn;
		std::vector<double> kelvins(Z.size()); // (Stage 635) each cell's once a step
		for (size_t k = 0; k < Z.size(); ++k) {
			kelvins[k] = temperature(Z[k]);
		}
		const auto tk = [&](int i, int j) { return kelvins[static_cast<size_t>(i * Nz + j)]; };
		rows(1, Nr, [&](int i) {
			for (int j = 0; j < Nz; ++j) {
				const auto at = [&](int a, int b) { return us[static_cast<size_t>(a * Nz + b)]; };
				const double m = at(i, j), e = at(i + 1, j), wv = at(i - 1, j);
				const double n = j + 1 < Nz ? at(i, j + 1) : (floored ? -m : m), s = j > 0 ? at(i, j - 1) : -m; // (a floor: no slip)
				const double r = rf[static_cast<size_t>(i)];
				const double lap = (rc[static_cast<size_t>(i)] * (e - m) - rc[static_cast<size_t>(i - 1)] * (m - wv)) / (r * h * h) + (n - 2.0 * m + s) / (h * h) - m / (r * r);
				un[static_cast<size_t>(i * Nz + j)] = m + dt * d.nu * grows(0.5 * (tk(i, j) + tk(i - 1, j))) * lap;
			}
		});
		for (int j = 0; j < Nz; ++j) {
			un[static_cast<size_t>(Nr * Nz + j)] = un[static_cast<size_t>((Nr - 1) * Nz + j)]; // open at its side
		}
		rows(0, Nr, [&](int i) {
			for (int j = 1; j < Nz; ++j) {
				const auto at = [&](int a, int b) { return ws[static_cast<size_t>(a * (Nz + 1) + b)]; };
				const double m = at(i, j);
				const double e = i + 1 < Nr ? at(i + 1, j) : m, wv = i > 0 ? at(i - 1, j) : m;
				const double lap = (rf[static_cast<size_t>(i + 1)] * (e - m) - rf[static_cast<size_t>(i)] * (m - wv)) / (rc[static_cast<size_t>(i)] * h * h) + (at(i, j + 1) - 2.0 * m + at(i, j - 1)) / (h * h);
				const double rho_f = 0.5 * (c(rho, i, j) + c(rho, i, j - 1));
				wn[static_cast<size_t>(i * (Nz + 1) + j)] = m + dt * (d.nu * grows(0.5 * (tk(i, j) + tk(i, j - 1))) * lap + d.gravity * (1.0 - rho_f) / rho_f);
			}
			// open at its top: nothing comes in; (Stage 320) a floor: nothing goes through
			wn[static_cast<size_t>(i * (Nz + 1) + Nz)] = floored ? 0.0 : std::max(wn[static_cast<size_t>(i * (Nz + 1) + Nz - 1)], 0.0);
		});
		through_gauze(wn, kelvins, dt);
		stop_faces(un, wn);
		project(un, wn, expands, dt);
		stop_faces(un, wn);
		u = std::move(un);
		w = std::move(wn);
	}

	void project(std::vector<double> &un, std::vector<double> &wn, const std::vector<double> &expands, double dt) {
		const double rho0 = *std::min_element(rho.begin(), rho.end());
		std::vector<double> guess(p.size());
		for (size_t k = 0; k < p.size(); ++k) {
			guess[k] = 2.0 * p[k] - p_old[k];
		}
		// a pressure with its ghosts: nought at the open side's face and the top's; the floor's speeds are given
		const auto at = [&](const std::vector<double> &q, int i, int j) -> double {
			if (i >= Nr) {
				return -q[static_cast<size_t>((Nr - 1) * Nz + j)];
			}
			if (j >= Nz) {
				return floored ? q[static_cast<size_t>(i * Nz + Nz - 1)] : -q[static_cast<size_t>(i * Nz + Nz - 1)]; // (a floor: no flux)
			}
			return q[static_cast<size_t>(i * Nz + std::max(j, 0))];
		};
		const auto rho_at = [&](int a, int b) { return rho[static_cast<size_t>(std::min(a, Nr - 1) * Nz + std::clamp(b, 0, Nz - 1))]; };
		std::vector<double> rhs(p.size());
		rows(0, Nr, [&](int i) {
			const double r_in = rf[static_cast<size_t>(i)], r_out = rf[static_cast<size_t>(i + 1)], r_c = rc[static_cast<size_t>(i)];
			for (int j = 0; j < Nz; ++j) {
				const double div = (r_out * un[static_cast<size_t>((i + 1) * Nz + j)] - r_in * un[static_cast<size_t>(i * Nz + j)]) / (r_c * h) +
								   (wn[static_cast<size_t>(i * (Nz + 1) + j + 1)] - wn[static_cast<size_t>(i * (Nz + 1) + j)]) / h;
				const double fe = r_out * (1.0 - rho0 / (0.5 * (rho_at(i, j) + rho_at(i + 1, j)))) * (at(guess, i + 1, j) - at(guess, i, j)) / h;
				const double fw = i > 0 ? r_in * (1.0 - rho0 / (0.5 * (rho_at(i, j) + rho_at(i - 1, j)))) * (at(guess, i, j) - at(guess, i - 1, j)) / h : 0.0;
				const double fn = (1.0 - rho0 / (0.5 * (rho_at(i, j) + rho_at(i, j + 1)))) * (at(guess, i, j + 1) - at(guess, i, j)) / h;
				const double fs = j > 0 ? (1.0 - rho0 / (0.5 * (rho_at(i, j) + rho_at(i, j - 1)))) * (at(guess, i, j) - at(guess, i, j - 1)) / h : 0.0;
				rhs[static_cast<size_t>(i * Nz + j)] = rho0 / dt * (div - expands[static_cast<size_t>(i * Nz + j)]) + (fe - fw) / (r_c * h) + (fn - fs) / h;
			}
		});
		p_old = p;
		p = poisson(rhs);
		rows(1, Nr + 1, [&](int i) {
			for (int j = 0; j < Nz; ++j) {
				const double r = i < Nr ? 0.5 * (c(rho, i, j) + c(rho, i - 1, j)) : c(rho, i - 1, j);
				const double gp = (at(p, i, j) - at(p, i - 1, j)) / h, gg = (at(guess, i, j) - at(guess, i - 1, j)) / h;
				un[static_cast<size_t>(i * Nz + j)] -= dt * (gp / rho0 + (1.0 / r - 1.0 / rho0) * gg);
			}
		});
		rows(0, Nr, [&](int i) {
			for (int j = 1; j <= (floored ? Nz - 1 : Nz); ++j) { // (a floor's face stays none)
				const double r = j < Nz ? 0.5 * (c(rho, i, j) + c(rho, i, j - 1)) : c(rho, i, j - 1);
				const double gp = (at(p, i, j) - at(p, i, j - 1)) / h, gg = (at(guess, i, j) - at(guess, i, j - 1)) / h;
				wn[static_cast<size_t>(i * (Nz + 1) + j)] -= dt * (gp / rho0 + (1.0 / r - 1.0 / rho0) * gg);
			}
		});
	}

	// (Stage 635) ROWS rows' cosine transforms, four modes at a time: each mode's sum in j's order, as one at a time (the
	// same bits), each cosine read once for every row
	template <int ROWS> void forward(const double *f, double *modes) const {
		int k = 0;
		for (; k + 4 <= Nz; k += 4) {
			const double *c0 = &cosines[static_cast<size_t>(k * Nz)], *c1 = c0 + Nz, *c2 = c1 + Nz, *c3 = c2 + Nz;
			double s[ROWS][4] = {};
			for (int j = 0; j < Nz; ++j) {
				for (int r = 0; r < ROWS; ++r) {
					const double v = f[r * Nz + j];
					s[r][0] += c0[j] * v;
					s[r][1] += c1[j] * v;
					s[r][2] += c2[j] * v;
					s[r][3] += c3[j] * v;
				}
			}
			for (int r = 0; r < ROWS; ++r) {
				for (int m = 0; m < 4; ++m) {
					modes[r * Nz + k + m] = s[r][m];
				}
			}
		}
		for (; k < Nz; ++k) {
			const double *cs = &cosines[static_cast<size_t>(k * Nz)];
			double s[ROWS] = {};
			for (int j = 0; j < Nz; ++j) {
				for (int r = 0; r < ROWS; ++r) {
					s[r] += cs[j] * f[r * Nz + j];
				}
			}
			for (int r = 0; r < ROWS; ++r) {
				modes[r * Nz + k] = s[r];
			}
		}
	}
	std::vector<double> poisson(const std::vector<double> &f) const {
		std::vector<double> modes(f.size()), x(f.size()), out(f.size(), 0.0);
		rows(0, Nr / 2, [&](int pair) { forward<2>(&f[static_cast<size_t>(2 * pair * Nz)], &modes[static_cast<size_t>(2 * pair * Nz)]); });
		if (Nr % 2 != 0) {
			forward<1>(&f[static_cast<size_t>((Nr - 1) * Nz)], &modes[static_cast<size_t>((Nr - 1) * Nz)]);
		}
		pool.run(0, Nz, [&](int from, int to) {
			std::vector<double> a(static_cast<size_t>(Nr)), b(a.size()), cc(a.size()), dd(a.size());
			for (int k = from; k < to; ++k) {
				solve_across(k, modes, x, a, b, cc, dd);
			}
		});
		// back up the domain: each point's modes in k's order, as one at a time
		rows(0, Nr, [&](int i) {
			double *o = &out[static_cast<size_t>(i * Nz)];
			const double *xi = &x[static_cast<size_t>(i * Nz)];
			int k = 0;
			for (; k + 4 <= Nz; k += 4) {
				const double v0 = xi[k], v1 = xi[k + 1], v2 = xi[k + 2], v3 = xi[k + 3];
				const double *c0 = &cosines[static_cast<size_t>(k * Nz)], *c1 = c0 + Nz, *c2 = c1 + Nz, *c3 = c2 + Nz;
				for (int j = 0; j < Nz; ++j) {
					o[j] = (((o[j] + c0[j] * v0) + c1[j] * v1) + c2[j] * v2) + c3[j] * v3;
				}
			}
			for (; k < Nz; ++k) {
				const double v = xi[k];
				const double *cs = &cosines[static_cast<size_t>(k * Nz)];
				for (int j = 0; j < Nz; ++j) {
					o[j] += cs[j] * v;
				}
			}
		});
		return out;
	}
	// a mode's tridiagonal solve across the domain
	void solve_across(int k, const std::vector<double> &modes, std::vector<double> &x, std::vector<double> &a, std::vector<double> &b, std::vector<double> &cc, std::vector<double> &dd) const {
		for (int i = 0; i < Nr; ++i) {
			const size_t n = static_cast<size_t>(i);
			const double e = rf[n + 1] / (rc[n] * h * h), wv = rf[n] / (rc[n] * h * h);
			a[n] = wv;
			cc[n] = i + 1 < Nr ? e : 0.0;
			b[n] = -e - wv + lambda[static_cast<size_t>(k)] - (i + 1 < Nr ? 0.0 : e); // open: the ghost its negative
			dd[n] = modes[static_cast<size_t>(i * Nz + k)];
		}
		for (size_t n = 1; n < a.size(); ++n) {
			const double m = a[n] / b[n - 1];
			b[n] -= m * cc[n - 1];
			dd[n] -= m * dd[n - 1];
		}
		x[static_cast<size_t>((Nr - 1) * Nz + k)] = dd.back() / b.back();
		for (int i = Nr - 2; i >= 0; --i) {
			x[static_cast<size_t>(i * Nz + k)] = (dd[static_cast<size_t>(i)] - cc[static_cast<size_t>(i)] * x[static_cast<size_t>((i + 1) * Nz + k)]) / b[static_cast<size_t>(i)];
		}
	}

	// (Stage 488) the longest step its explicit diffusion and viscosity are stable at, where they are greatest (its
	// flame's sheet, at its adiabatic temperature): h^2 / 4 of the greater, by nine tenths. A bore's cells of a third of a
	// millimetre or less (a small jet, a wick) are past it at the flow's own step.
	double most_diffusive_dt() const {
		const double hottest = grows(std::max(st.adiabatic_k, st.kelvin));
		return 0.9 * h * h / (4.0 * std::max(st.diffusivity, d.nu) * hottest);
	}

	double fastest() const {
		double m = 0.1;
		for (double v : u) {
			m = std::max(m, std::abs(v));
		}
		for (double v : w) {
			m = std::max(m, std::abs(v));
		}
		return m;
	}

	// what each channel emits at a cell, a volume's worth: the mantle by its sheet and its scalar dissipation (its light
	// the chemiluminescence of what burns there), the hot gas by how much lighter it is than the air, and what glows by
	// heat by one law (Stage 1293, thermal): the soot by its density and its share, the burner's stream (a salt in it) by
	// its density and its share of the gas (its mixture fraction)
	void emits(std::vector<double> &mantle, std::vector<double> &soot, std::vector<double> &hot, std::vector<double> &glow) const {
		rows(0, Nr, [&](int i) {
			for (int j = 0; j < Nz; ++j) {
				const size_t k = static_cast<size_t>(i * Nz + j);
				const double z = Z[k];
				const double ln = pm::log(std::max(st.phi(z), 1e-9)) / d.sheet;
				// (Stage 320) within a cold floor's quench layer no flame lives: its light faded to nothing at the wall
				const double lives = floored ? quench_share(d, (Nz - (j + 0.5)) * h) : narrow ? body_lives(i, j) : 1.0;
				mantle[k] = lives * pm::exp(-ln * ln) * dissipation(Z, i, j);
				const double t = soot_kelvin(z, i, j);
				soot[k] = thermal(lives * rho[k] * Y[k], SOOT_UM, t);
				hot[k] = 1.0 - rho[k];
				glow[k] = thermal(lives * rho[k] * z, GLOW_UM, t);
			}
		});
	}
};

// Abel's projection of a cell field: the column through each cell's x (m of path times the field). (Stage 648, inbox
// question 116) A line of sight that meets a body over the flame is seen to the body alone: its near half, from the body's
// face to the eye (what is behind the body is hidden by it; what is in it is none of the flame's)
// `through`: its hot gas, which bends the light of the wall behind on all of its way past the body, both halves
std::vector<double> projected(const Solver &s, const std::vector<double> &f, bool through = false) {
	return seen_columns(f, s.Nr, s.Nz, s.h, s.narrow ? &s.solid : nullptr, through);
}

} // namespace

double Stream::stoichiometric_z() const {
	return air_oxygen / (oxygen_per_fuel * fuel - oxygen + air_oxygen);
}

double Stream::phi(double z) const {
	return oxygen_per_fuel * z * fuel / std::max(z * oxygen + (1.0 - z) * air_oxygen, 1e-12);
}

double flame_speed(const Data &d, double phi) {
	return flame_speed(d.methane, phi);
}

double flame_speed(const Fuel &f, double phi) {
	if (f.speed_phi.size() != 3 || !(phi < f.rich_limit)) {
		return 0.0;
	}
	// ln S a parabola in phi through the three measured points
	const double x0 = f.speed_phi[0], x1 = f.speed_phi[1], x2 = f.speed_phi[2];
	const double y0 = pm::log(f.speed_cm_s[0]), y1 = pm::log(f.speed_cm_s[1]), y2 = pm::log(f.speed_cm_s[2]);
	const double l0 = (phi - x1) * (phi - x2) / ((x0 - x1) * (x0 - x2)), l1 = (phi - x0) * (phi - x2) / ((x1 - x0) * (x1 - x2)), l2 = (phi - x0) * (phi - x1) / ((x2 - x0) * (x2 - x1));
	return pm::exp(l0 * y0 + l1 * y1 + l2 * y2) * 0.01;
}

Stream bunsen(const Data &d, double valve) {
	Data::Burner b;
	b.fuel = d.methane;
	b.bore_mm = d.bore_mm, b.gas_ml_min = d.gas_ml_min, b.least = d.least, b.primary_air = d.primary_air;
	return gas_burner(d, b, valve);
}

Stream gas_burner(const Data &d, const Data::Burner &b, double valve) {
	const Fuel &f = b.fuel;
	Stream s;
	s.air_oxygen = d.air_o;
	s.bore_radius_m = 0.5 * b.bore_mm * 1e-3;
	const double area = PI * s.bore_radius_m * s.bore_radius_m;
	const double gas = b.gas_ml_min * 1e-6 / 60.0 * (b.least + (1.0 - b.least) * std::clamp(valve, 0.0, 1.0)); // m^3/s
	const double alpha = b.primary_air * std::clamp(valve, 0.0, 1.0); // its primary air, a share of the stoichiometric
	const double air_mol = alpha * f.air_mol_per_mol; // a mol of its fuel's
	const double mass = f.molar_mass + air_mol * d.air_m;
	s.fuel = f.molar_mass / mass;
	s.oxygen = air_mol * d.air_m * d.air_o / mass;
	s.molar_mass = mass / (1.0 + air_mol);
	s.oxygen_per_fuel = f.oxygen_per_fuel;
	s.adiabatic_k = f.adiabatic_k;
	s.diffusivity = f.diffusivity;
	s.kelvin = d.air_k;
	s.cold_speed_m_s = gas * (1.0 + air_mol) / area;
	s.speed_m_s = s.cold_speed_m_s;
	const double phi = alpha > 0.0 ? 1.0 / alpha : 1e9;
	if (phi < f.rich_limit) {
		// its inner cone burns it at once to the products Burke and Schumann's rich branch gives it (as pure fuel's
		// mixture fraction its own fuel's share), which leave as hot as that, as fast as they expand
		const double z0 = d.air_o / (f.oxygen_per_fuel + d.air_o);
		s.kelvin = f.adiabatic_k - (f.adiabatic_k - d.air_k) * (s.fuel - z0) / (1.0 - z0);
		s.speed_m_s = s.cold_speed_m_s * s.kelvin / d.air_k;
		s.flame_speed_m_s = flame_speed(f, phi);
		s.cone_light = smooth((f.rich_limit - phi) / f.cone_fade);
	}
	// (Stage 535) its soot by how much of its stream is fuel (the paper's rule), none once its inner cone burns it all: a
	// flame premixed under its rich limit makes none
	s.soot_rate = f.soot_rate * s.fuel * (1.0 - s.cone_light);
	return s;
}

Stream jet(const Data &d, double bore_m, double kg_s) {
	const Fuel &f = d.methane;
	Stream s;
	s.air_oxygen = d.air_o;
	s.bore_radius_m = 0.5 * bore_m;
	s.fuel = 1.0;
	s.oxygen = 0.0;
	s.molar_mass = f.molar_mass;
	s.oxygen_per_fuel = f.oxygen_per_fuel;
	s.adiabatic_k = f.adiabatic_k;
	s.soot_rate = f.soot_rate; // (pure fuel)
	s.diffusivity = f.diffusivity;
	s.kelvin = d.air_k;
	const double density = 101325.0 * f.molar_mass * 1e-3 / (8.314462618 * d.air_k); // kg/m^3
	s.cold_speed_m_s = std::max(kg_s, 0.0) / (density * PI * s.bore_radius_m * s.bore_radius_m);
	s.speed_m_s = s.cold_speed_m_s;
	return s;
}

Stream soot_check(const Data &d, double gas_ml_s) {
	const double density = 101325.0 * d.methane.molar_mass * 1e-3 / (8.314462618 * d.air_k);
	Stream s = jet(d, d.soot_check_bore_mm * 1e-3, gas_ml_s * 1e-6 * density);
	s.steady = true;
	for (const SootCheck &c : d.soot_checks) {
		if (c.ml_s == gas_ml_s) {
			s.coflow_m_s = c.coflow_m_s;
		}
	}
	return s;
}

Stream spirit(const Data &d, double share) {
	const Fuel &f = d.ethanol;
	Stream s;
	s.air_oxygen = d.air_o;
	s.bore_radius_m = d.wick_radius;
	s.fuel = 1.0;
	s.oxygen = 0.0;
	s.molar_mass = f.molar_mass;
	s.oxygen_per_fuel = f.oxygen_per_fuel;
	s.adiabatic_k = f.adiabatic_k;
	s.soot_rate = f.soot_rate; // (pure fuel)
	s.diffusivity = f.diffusivity;
	s.kelvin = f.boils_k;
	const double vapour = 101325.0 * f.molar_mass * 1e-3 / (8.314462618 * f.boils_k); // kg/m^3
	s.speed_m_s = std::max(share, 0.0) * d.wick_kg_s / (vapour * PI * s.bore_radius_m * s.bore_radius_m);
	s.steady = d.spirit_steady; // (Stage 1014)
	return s;
}

double Gauze::loss(double speed_m_s, double nu_m2_s) const {
	if (!(wire_m > 0.0) || !(mesh_m > wire_m)) {
		return 0.0;
	}
	const double open = (mesh_m - wire_m) / mesh_m, area = open * open;
	const double re = std::max(speed_m_s * wire_m / nu_m2_s, 1e-6);
	return (1.0 - area * area) / (area * area) * (a * pm::pow(re, -p) + b);
}

Rung solve(const Data &d, const Stream &s, double param, double floor_m, int threads) {
	Body b;
	b.gap_m = floor_m;
	return solve(d, s, param, b, threads);
}

Rung solve(const Data &d, const Stream &s, double param, const Body &body, int threads) {
	const double floor_m = body.gap_m;
	Solver sv(d, s, body, threads);
	Rung out;
	out.param = param;
	std::vector<double> mantle(sv.Z.size(), 0.0), soot = mantle, hot = mantle, glow = mantle, sum_m = mantle, sum_s = mantle, sum_h = mantle, sum_g = mantle, sum_y = mantle, sum_rho = mantle, axis_z(static_cast<size_t>(sv.Nz), 0.0);
	std::vector<double> times, signal;
	// (Stage 314) its frames: each channel's field averaged over each FRAME_S of the time it is averaged over
	constexpr double FRAME_S = 0.002;
	struct Frame {
		double t = 0.0; // its middle
		std::vector<float> m, s, h, g;
	};
	std::vector<Frame> frames;
	std::vector<double> bin_m(sv.Z.size(), 0.0), bin_s = bin_m, bin_h = bin_m, bin_g = bin_m;
	double bin_from = d.settle, bin_time = 0.0;
	double t = 0.0;
	int means = 0, steps = 0;
	while (t < d.settle + d.average) {
		const double dt = std::min({ d.courant * sv.h / sv.fastest(), 2.0e-4, sv.most_diffusive_dt() });
		sv.step(dt);
		if (s.steady) {
			sv.steadied(dt);
		}
		t += dt;
		++steps;
		if (t < d.settle) {
			continue;
		}
		sv.emits(mantle, soot, hot, glow);
		double light = 0.0;
		for (size_t k = 0; k < mantle.size(); ++k) {
			sum_m[k] += mantle[k];
			sum_s[k] += soot[k];
			sum_h[k] += hot[k];
			sum_g[k] += glow[k];
			sum_y[k] += sv.rho[k] * sv.Y[k];
			sum_rho[k] += sv.rho[k];
			bin_m[k] += mantle[k] * dt;
			bin_s[k] += soot[k] * dt;
			bin_h[k] += hot[k] * dt;
			bin_g[k] += glow[k] * dt;
			light += (mantle[k] + soot[k]) * sv.rc[k / static_cast<size_t>(sv.Nz)];
		}
		bin_time += dt;
		if (t >= bin_from + FRAME_S) {
			Frame f;
			f.t = bin_from + 0.5 * bin_time;
			f.m.resize(bin_m.size());
			f.s.resize(bin_m.size());
			f.h.resize(bin_m.size());
			f.g.resize(bin_m.size());
			for (size_t k = 0; k < bin_m.size(); ++k) {
				f.m[k] = static_cast<float>(bin_m[k] / bin_time);
				f.s[k] = static_cast<float>(bin_s[k] / bin_time);
				f.h[k] = static_cast<float>(bin_h[k] / bin_time);
				f.g[k] = static_cast<float>(bin_g[k] / bin_time);
			}
			frames.push_back(std::move(f));
			std::fill(bin_m.begin(), bin_m.end(), 0.0);
			std::fill(bin_s.begin(), bin_s.end(), 0.0);
			std::fill(bin_h.begin(), bin_h.end(), 0.0);
			std::fill(bin_g.begin(), bin_g.end(), 0.0);
			bin_from = t;
			bin_time = 0.0;
		}
		for (int j = 0; j < sv.Nz; ++j) {
			axis_z[static_cast<size_t>(j)] += sv.Z[static_cast<size_t>(j)];
		}
		++means;
		times.push_back(t);
		signal.push_back(light);
	}
	out.steps = steps;
	for (size_t k = 0; k < sum_m.size(); ++k) {
		sum_m[k] /= means;
		sum_s[k] /= means;
		sum_h[k] /= means;
		sum_g[k] /= means;
	}
	// (Stage 535) its soot as it is measured: its volume fraction in parts a million, the most anywhere and the most of any
	// height's, summed over its area (ppm cm^2), and the height it has a tenth of that by
	{
		const double ppm = sv.air_density() / d.soot_density * 1e6;
		std::vector<double> across(static_cast<size_t>(sv.Nz), 0.0);
		for (int i = 0; i < sv.Nr; ++i) {
			for (int j = 0; j < sv.Nz; ++j) {
				const double v = ppm * sum_y[static_cast<size_t>(i * sv.Nz + j)] / means;
				if (v > out.soot_ppm) {
					out.soot_ppm = v;
					out.soot_k = sv.soot_kelvin(sv.Z[static_cast<size_t>(i * sv.Nz + j)], i, j);
				}
				across[static_cast<size_t>(j)] += v * 2.0 * PI * sv.rc[static_cast<size_t>(i)] * sv.h * 1e4;
			}
		}
		out.soot_ppm_cm2 = *std::max_element(across.begin(), across.end());
		for (int j = sv.Nz; j-- > 0;) {
			out.soot_from_m = across[static_cast<size_t>(j)] >= 0.1 * out.soot_ppm_cm2 && out.soot_ppm_cm2 > 0.0 ? (j + 0.5) * sv.h : out.soot_from_m;
		}
	}
	// (Stage 538) its soot just under its floor, in rings a bore's radius wide: what that gas holds of it, by mass
	if (floor_m > 0.0) {
		std::array<double, UNDER> held{}, gas{};
		const int rows = std::clamp(static_cast<int>(sv.R0 / sv.h + 0.5), 1, sv.Nz);
		for (int i = 0; i < sv.Nr; ++i) {
			const int ring = static_cast<int>(sv.rc[static_cast<size_t>(i)] / sv.R0);
			const int top = sv.narrow ? std::clamp(static_cast<int>(floor_m / sv.h + 0.5), 1, sv.Nz) : sv.Nz;
			for (int j = std::max(top - rows, 0); j < top && ring < UNDER; ++j) {
				const auto k = static_cast<size_t>(i * sv.Nz + j);
				held[static_cast<size_t>(ring)] += std::max(sum_y[k], 0.0) * sv.rc[static_cast<size_t>(i)];
				gas[static_cast<size_t>(ring)] += sum_rho[k] * sv.rc[static_cast<size_t>(i)];
			}
		}
		for (size_t r = 0; r < out.soot_under.size(); ++r) {
			out.soot_under[r] = gas[r] > 0.0 ? static_cast<float>(held[r] / gas[r]) : 0.0f;
		}
	}
	// its flicker: the light's crossings of its mean, smoothed over 4 ms
	std::vector<double> cycle_ups;
	{
		std::vector<double> smoothed(signal.size());
		size_t lo = 0, hi = 0;
		double run = 0.0;
		for (size_t i = 0; i < signal.size(); ++i) {
			while (hi < signal.size() && times[hi] <= times[i] + 0.002) {
				run += signal[hi++];
			}
			while (times[lo] < times[i] - 0.002) {
				run -= signal[lo++];
			}
			smoothed[i] = run / static_cast<double>(hi - lo);
		}
		double mean = 0.0;
		for (double v : smoothed) {
			mean += v;
		}
		mean /= std::max<double>(1.0, static_cast<double>(smoothed.size()));
		double spread = 0.0;
		for (double v : smoothed) {
			spread = std::max(spread, std::abs(v - mean));
		}
		// (Stage 488) a rise counted only once the light has been half its deviation under its mean since the last: a
		// strong second harmonic's crossings near the mean are not a cycle's (they read a lazy flame at twice its rate)
		double deviation = 0.0;
		for (double v : smoothed) {
			deviation += (v - mean) * (v - mean);
		}
		deviation = std::sqrt(deviation / std::max<double>(1.0, static_cast<double>(smoothed.size())));
		std::vector<double> ups;
		bool armed = false;
		for (size_t i = 1; i < smoothed.size(); ++i) {
			armed = armed || smoothed[i] < mean - 0.5 * deviation;
			if (armed && smoothed[i - 1] < mean && smoothed[i] >= mean) {
				ups.push_back(times[i]);
				armed = false;
			}
		}
		out.flicker_hz = ups.size() > 2 && spread > 0.02 * mean ? static_cast<double>(ups.size() - 1) / (ups.back() - ups.front()) : 0.0;
		cycle_ups = ups;
	}
	// (Stage 314) its cycle's harmonics: each frame's phase its share of the way from the rise before it to the next
	// (each cycle 0 to 1, however long), each harmonic the integral over its whole cycles of the field times its cosine
	// and sine, by each frame's share of its cycle, over the cycles; each corrected for the frame's own averaging
	// (sinc(pi n FRAME_S / its cycle))
	constexpr int MOST = 8; // (the study's: what the first n of these hold)
	std::vector<std::vector<double>> wave_m(2 * MOST), wave_s(2 * MOST), wave_h(2 * MOST), wave_g(2 * MOST);
	std::vector<double> frame_phase(frames.size(), -1.0), frame_weight(frames.size(), 0.0);
	if (out.flicker_hz > 0.0) {
		for (size_t f = 0; f < frames.size(); ++f) {
			const double ft = frames[f].t;
			const auto after = std::upper_bound(cycle_ups.begin(), cycle_ups.end(), ft);
			if (after == cycle_ups.begin() || after == cycle_ups.end()) {
				continue;
			}
			const double from = *(after - 1), to = *after;
			frame_phase[f] = (ft - from) / (to - from);
			frame_weight[f] = FRAME_S / (to - from);
		}
		const double cycles = static_cast<double>(cycle_ups.size() - 1);
		for (int n = 0; n < MOST; ++n) {
			for (int part = 0; part < 2; ++part) {
				std::vector<double> &wm = wave_m[static_cast<size_t>(2 * n + part)], &ws = wave_s[static_cast<size_t>(2 * n + part)], &wh = wave_h[static_cast<size_t>(2 * n + part)],
									&wg = wave_g[static_cast<size_t>(2 * n + part)];
				wm.assign(sum_m.size(), 0.0);
				ws.assign(sum_m.size(), 0.0);
				wh.assign(sum_m.size(), 0.0);
				wg.assign(sum_m.size(), 0.0);
				for (size_t f = 0; f < frames.size(); ++f) {
					if (frame_phase[f] < 0.0) {
						continue;
					}
					const double angle = 2.0 * PI * (n + 1) * frame_phase[f];
					const double w = 2.0 * frame_weight[f] / cycles / std::max(sinc_pi((n + 1) * frame_weight[f]), 0.5) * (part == 0 ? pm::cos(angle) : pm::sin(angle));
					for (size_t k = 0; k < wm.size(); ++k) {
						wm[k] += w * frames[f].m[k];
						ws[k] += w * frames[f].s[k];
						wh[k] += w * frames[f].h[k];
						wg[k] += w * frames[f].g[k];
					}
				}
			}
		}
		// what the first n hold of its light's fluctuation (its mantle's and soot's, by the cells' rings) over its cycles
		double whole = 0.0;
		std::vector<double> left(MOST, 0.0);
		for (size_t f = 0; f < frames.size(); ++f) {
			if (frame_phase[f] < 0.0) {
				continue;
			}
			std::vector<double> c(static_cast<size_t>(MOST), 0.0), sn(static_cast<size_t>(MOST), 0.0);
			for (int n = 0; n < MOST; ++n) {
				c[static_cast<size_t>(n)] = pm::cos(2.0 * PI * (n + 1) * frame_phase[f]);
				sn[static_cast<size_t>(n)] = pm::sin(2.0 * PI * (n + 1) * frame_phase[f]);
			}
			for (size_t k = 0; k < sum_m.size(); ++k) {
				const double ring = sv.rc[k / static_cast<size_t>(sv.Nz)];
				double v = frames[f].m[k] + frames[f].s[k] - sum_m[k] - sum_s[k];
				whole += v * v * ring * frame_weight[f];
				for (int n = 0; n < MOST; ++n) {
					v -= c[static_cast<size_t>(n)] * (wave_m[static_cast<size_t>(2 * n)][k] + wave_s[static_cast<size_t>(2 * n)][k]) + sn[static_cast<size_t>(n)] * (wave_m[static_cast<size_t>(2 * n + 1)][k] + wave_s[static_cast<size_t>(2 * n + 1)][k]);
					left[static_cast<size_t>(n)] += v * v * ring * frame_weight[f];
				}
			}
		}
		for (int n = 0; n < MOST; ++n) {
			out.captured.push_back(whole > 0.0 ? 1.0 - left[static_cast<size_t>(n)] / whole : 1.0);
		}
	}
	// (Stage 314) its cycle's harmonics: what of its fluctuation repeats, however much of it that is (the rest, which does
	// not, is not drawn). (Stage 488) Kept wherever it found one: whether it is drawn puffing is the reader's
	// (flame_field: `cycle_held`), as what it holds of its fluctuation says, not the solver's.
	const bool cycle = out.flicker_hz > 0.0 && out.captured.size() >= static_cast<size_t>(HARMONICS);
	frames.clear();
	for (int j = 0; j < sv.Nz; ++j) {
		if (axis_z[static_cast<size_t>(j)] / means > sv.zst) {
			out.stoichiometric_m = (j + 1) * sv.h;
		}
	}
	const std::vector<double> pm_ = projected(sv, sum_m), ps = projected(sv, sum_s), ph = projected(sv, sum_h, true);
	std::vector<double> pg = projected(sv, sum_g);
	std::vector<std::array<std::vector<double>, 4>> pw(static_cast<size_t>(WAVES)); // (Stage 314) each harmonic's columns
	std::vector<std::vector<double>> pw_g(static_cast<size_t>(WAVES));
	for (int w = 0; w < WAVES && cycle; ++w) {
		pw[static_cast<size_t>(w)] = { projected(sv, wave_m[static_cast<size_t>(w)]), projected(sv, wave_s[static_cast<size_t>(w)]), projected(sv, wave_h[static_cast<size_t>(w)], true), {} };
		pw_g[static_cast<size_t>(w)] = projected(sv, wave_g[static_cast<size_t>(w)]);
	}
	glow_side(pg, pw_g, sv.Nr, sv.Nz, sv.h, d.salt_edge_per_m); // (Stage 1293) its side as photographed
	for (int w = 0; w < WAVES && cycle; ++w) {
		pw[static_cast<size_t>(w)][3] = std::move(pw_g[static_cast<size_t>(w)]);
	}
	// the inner cone: where Poiseuille's profile's speed normal to the front is the flame's speed, from the rim in
	const int cone_n = 400;
	std::vector<double> front(static_cast<size_t>(cone_n + 1), 0.0); // its height at r = R0 (1 - k / n)
	const double R0 = s.bore_radius_m, thick = d.cone_mm * 1e-3;
	const bool cone = s.flame_speed_m_s > 0.0 && s.cone_light > 0.0;
	if (cone) {
		for (int k = 1; k <= cone_n; ++k) {
			const double r = R0 * (1.0 - (k - 0.5) / cone_n);
			const double speed = 2.0 * s.cold_speed_m_s * (1.0 - (r / R0) * (r / R0));
			const double q = speed / s.flame_speed_m_s;
			front[static_cast<size_t>(k)] = front[static_cast<size_t>(k - 1)] + std::sqrt(std::max(q * q - 1.0, 0.0)) * R0 / cone_n;
		}
	}
	const auto cone_at = [&](double r, double z) {
		// its light at (r, z): a shell of `thick` about the front, by its distance normal to it
		const double fk = std::clamp((1.0 - r / R0) * cone_n, 0.0, static_cast<double>(cone_n));
		const int k = std::min(static_cast<int>(fk), cone_n - 1);
		const double zf = front[static_cast<size_t>(k)] + (fk - k) * (front[static_cast<size_t>(k + 1)] - front[static_cast<size_t>(k)]);
		const double slope = (front[static_cast<size_t>(k + 1)] - front[static_cast<size_t>(k)]) * cone_n / R0;
		const double dn = (z - zf) / std::sqrt(1.0 + slope * slope) / thick;
		// (Stage 320) under a floor, faded to nothing within its quench layer of it, as the mantle
		const double lives = floor_m > 0.0 && (!sv.narrow || r < sv.half) ? quench_share(d, floor_m - z) : 1.0;
		return r > R0 ? 0.0 : lives * pm::exp(-dn * dn);
	};
	// its box: where any channel's column passes 1 % of its most, a tenth more; (Stage 1293) its burner stream's glow
	// where it passes GLOW_BOX of its most (a salt's light can be a thousand times the display's white: cut at 1 %, its
	// edge would be a step of ten whites)
	double most_m = 0.0, most_s = 0.0, most_h = 0.0, most_g = 0.0;
	for (size_t k = 0; k < pm_.size(); ++k) {
		most_m = std::max(most_m, pm_[k]);
		most_s = std::max(most_s, ps[k]);
		most_h = std::max(most_h, ph[k]);
		most_g = std::max(most_g, pg[k]);
	}
	// (Stage 648) its cone under a body no higher than the body's bottom, where its light ends: a slow flame's front would
	// stand far over it, its box empty but for its foot and its light drawn in a few of its rows
	double wide = R0, high = cone ? front.back() + 2.0 * thick : 0.0;
	if (sv.narrow) {
		high = std::min(high, floor_m);
	}
	for (int i = 0; i < sv.Nr; ++i) {
		for (int j = 0; j < sv.Nz; ++j) {
			const size_t k = static_cast<size_t>(i * sv.Nz + j);
			if (pm_[k] > 0.01 * most_m || ps[k] > 0.01 * most_s || pg[k] > GLOW_BOX * most_g) {
				wide = std::max(wide, (i + 1) * sv.h);
				high = std::max(high, (j + 1) * sv.h);
			}
		}
	}
	out.half_width_m = std::min(1.1 * wide, sv.Nr * sv.h);
	out.height_m = std::min(1.1 * high, sv.Nz * sv.h);
	if (floor_m > 0.0 && !sv.narrow) {
		out.height_m = floor_m; // (Stage 320) its box's top the floor (its wall within half a cell of it)
	}
	// each output cell the mean of 4 x 4 samples of the projections (bilinear between the solver's cells) and of the
	// cone's column (its shell integrated along the line of sight)
	const auto sample = [&](const std::vector<double> &col, double x, double z) {
		const double fx = std::clamp(x / sv.h - 0.5, 0.0, static_cast<double>(sv.Nr - 1)), fz = std::clamp(z / sv.h - 0.5, 0.0, static_cast<double>(sv.Nz - 1));
		const int i = std::min(static_cast<int>(fx), sv.Nr - 2), j = std::min(static_cast<int>(fz), sv.Nz - 2);
		const double ax = fx - i, az = fz - j;
		const auto at = [&](int a, int b) { return col[static_cast<size_t>(a * sv.Nz + b)]; };
		return (1 - ax) * ((1 - az) * at(i, j) + az * at(i, j + 1)) + ax * ((1 - az) * at(i + 1, j) + az * at(i + 1, j + 1));
	};
	const double cone_brightness = cone ? s.cone_light * s.flame_speed_m_s / 0.36 : 0.0;
	for (int gz = 0; gz < GRID_Z; ++gz) {
		for (int gx = 0; gx < GRID_X; ++gx) {
			double acc[CHANNELS] = { 0.0, 0.0, 0.0, 0.0, 0.0 };
			for (int a = 0; a < 4; ++a) {
				for (int b = 0; b < 4; ++b) {
					const double x = (gx + (a + 0.5) / 4.0) / GRID_X * out.half_width_m, z = (gz + (b + 0.5) / 4.0) / GRID_Z * out.height_m;
					acc[MANTLE] += sample(pm_, x, z);
					acc[SOOT] += sample(ps, x, z);
					acc[HOT] += sample(ph, x, z);
					acc[GLOW] += sample(pg, x, z);
					if (cone && x < R0 + thick) {
						double col = 0.0;
						const double dy = thick / 4.0;
						for (double y = 0.5 * dy; y * y + x * x < (R0 + thick) * (R0 + thick); y += dy) {
							col += cone_at(std::sqrt(x * x + y * y), z) * dy * 2.0;
						}
						acc[INNER] += col * cone_brightness;
					}
				}
			}
			for (int ch = 0; ch < CHANNELS; ++ch) {
				// (Stage 320) none under nought: the scheme's undershoot at a sharp edge (soot's, most under a floor) is no
				// light taken away
				out.mean[static_cast<size_t>((gz * GRID_X + gx) * CHANNELS + ch)] = static_cast<float>(std::max(acc[ch] / 16.0, 0.0));
			}
			for (int w = 0; w < WAVES && cycle; ++w) {
				// (Stage 314) its harmonics on the same grid (the inner cone stands still: none)
				double wacc[4] = { 0.0, 0.0, 0.0, 0.0 };
				for (int a = 0; a < 4; ++a) {
					for (int b = 0; b < 4; ++b) {
						const double x = (gx + (a + 0.5) / 4.0) / GRID_X * out.half_width_m, z = (gz + (b + 0.5) / 4.0) / GRID_Z * out.height_m;
						for (int c = 0; c < 4; ++c) {
							wacc[c] += sample(pw[static_cast<size_t>(w)][static_cast<size_t>(c)], x, z);
						}
					}
				}
				std::array<float, GRID> &g = out.wave[static_cast<size_t>(w)];
				g[static_cast<size_t>((gz * GRID_X + gx) * CHANNELS + MANTLE)] = static_cast<float>(wacc[0] / 16.0);
				g[static_cast<size_t>((gz * GRID_X + gx) * CHANNELS + SOOT)] = static_cast<float>(wacc[1] / 16.0);
				g[static_cast<size_t>((gz * GRID_X + gx) * CHANNELS + HOT)] = static_cast<float>(wacc[2] / 16.0);
				g[static_cast<size_t>((gz * GRID_X + gx) * CHANNELS + GLOW)] = static_cast<float>(wacc[3] / 16.0);
			}
		}
	}
	return out;
}

} // namespace lab::flame_field
