// (Stage 1045) What a front between two layers reacts: a fine grid against today's two mixed cells and against the overlap's closed forms.
// c++ -std=c++20 -O2 overlap_reference.cpp -o overlap_reference && ./overlap_reference     (docs/TDD_1045_REACTIONS_ON_THE_OVERLAP.md)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

namespace {
constexpr double PI = 3.14159265358979323846, T_END = 0.0025; // the layers one deep, D of order one: the front 0.1 wide at its end

struct Case {
	double a0, b0, da, db;
	int m, n; // orders
	double k;
};

// a cell's own reaction over dt: exact for (1, 1); for (2, 1) backward Euler in its extent, by Newton from nought, which rises to it
double reacted(const Case &c, double a, double b, double dt) {
	const double hi = std::min(a, b);
	if (!(hi > 0.0)) {
		return 0.0;
	}
	if (c.m == 1 && c.n == 1) { // exact
		const double d = a - b, x = c.k * dt;
		if (std::fabs(d) * x < 1e-9) {
			return a * b * x / (1.0 + 0.5 * (a + b) * x);
		}
		const double e = std::expm1(-d * x); // (b falls as e^-dx where a is the more)
		return d > 0.0 ? -a * b * e / (a - b * (1.0 + e)) : -a * b * std::expm1(d * x) / (b - a * std::exp(d * x));
	}
	double x = 0.0;
	const double q = c.k * dt;
	for (int i = 0; i < 200; ++i) {
		const double u = a - x, v = b - x, step = (q * u * u * v - x) / (1.0 + q * (2.0 * u * v + u * u));
		x = std::min(x + step, hi);
		if (std::fabs(step) <= 1e-13 * x) {
			break;
		}
	}
	return x;
}

double reference(const Case &c, int half, int steps) {
	const int n = 2 * half;
	std::vector<double> face(n + 1), a(n), b(n), lo(n), di(n), up(n), w(n);
	const double s = 7.0; // the grading: finest at the front
	for (int i = 0; i <= n; ++i) {
		const double u = static_cast<double>(i - half) / half;
		face[i] = std::sinh(s * u) / std::sinh(s);
	}
	for (int i = 0; i < n; ++i) {
		a[i] = i >= half ? c.a0 : 0.0;
		b[i] = i < half ? c.b0 : 0.0;
	}
	const auto spread = [&](std::vector<double> &q, double d, double dt) { // backward Euler, the ends closed
		for (int i = 0; i < n; ++i) {
			const double h = face[i + 1] - face[i];
			lo[i] = i > 0 ? d * dt / (h * 0.5 * (face[i + 1] - face[i - 1])) : 0.0;
			up[i] = i < n - 1 ? d * dt / (h * 0.5 * (face[i + 2] - face[i])) : 0.0;
			di[i] = 1.0 + lo[i] + up[i];
		}
		w[0] = up[0] / di[0];
		q[0] /= di[0];
		for (int i = 1; i < n; ++i) {
			const double m = di[i] - lo[i] * w[i - 1];
			w[i] = up[i] / m;
			q[i] = (q[i] + lo[i] * q[i - 1]) / m;
		}
		for (int i = n - 2; i >= 0; --i) {
			q[i] += w[i] * q[i + 1];
		}
	};
	double sum = 0.0, t = 0.0;
	const auto react = [&](double dt) {
		for (int i = 0; i < n; ++i) {
			const double x = reacted(c, a[i], b[i], dt);
			a[i] = std::max(a[i] - x, 0.0);
			b[i] = std::max(b[i] - x, 0.0);
			sum += x * (face[i + 1] - face[i]);
		}
	};
	for (int j = 1; j <= steps; ++j) { // times as the square: the front's width goes evenly
		const double to = T_END * std::pow(static_cast<double>(j) / steps, 2), dt = to - t;
		react(0.5 * dt);
		spread(a, c.da, dt);
		spread(b, c.db, dt);
		react(0.5 * dt);
		t = to;
	}
	return sum;
}

double today(const Case &c, double depth, int steps) {
	double at = c.a0, bt = 0.0, ab = 0.0, bb = c.b0, sum = 0.0, t = 0.0;
	for (int j = 1; j <= steps; ++j) {
		const double to = T_END * std::pow(static_cast<double>(j) / steps, 2), dt = to - t, root = std::sqrt(to) - std::sqrt(t);
		const double ma = (at - ab) * std::sqrt(c.da / PI) * root, mb = (bb - bt) * std::sqrt(c.db / PI) * root; // 909's flux over the step
		at -= ma / depth;
		ab += ma / depth;
		bb -= mb / depth;
		bt += mb / depth;
		const double x = reacted(c, at, bt, dt), y = reacted(c, ab, bb, dt);
		at -= x, bt -= x, ab -= y, bb -= y;
		sum += (x + y) * depth;
		t = to;
	}
	return sum;
}

// the instant front's rate times sqrt t: where the two fluxes to it are equal
double instant(const Case &c) {
	double lo = -6.0 * std::sqrt(std::max(c.da, c.db)), hi = -lo;
	const auto fa = [&](double e) { return c.a0 * std::sqrt(c.da / PI) * std::exp(-e * e / c.da) / std::erfc(e / std::sqrt(c.da)); };
	const auto fb = [&](double e) { return c.b0 * std::sqrt(c.db / PI) * std::exp(-e * e / c.db) / std::erfc(-e / std::sqrt(c.db)); };
	for (int i = 0; i < 100; ++i) {
		const double mid = 0.5 * (lo + hi);
		(fa(mid) < fb(mid) ? lo : hi) = mid;
	}
	return fa(0.5 * (lo + hi));
}

// the overlap's integral over sqrt t, of the undepleted profiles
double overlap(const Case &c) {
	if (c.m == 1 && c.n == 1) {
		return c.a0 * c.b0 * std::sqrt((c.da + c.db) / PI);
	}
	double sum = 0.0;
	const double w = 12.0 * std::sqrt(std::max(c.da, c.db));
	const int n = 20000;
	for (int i = 0; i < n; ++i) {
		const double z = -w + 2.0 * w * (i + 0.5) / n;
		sum += std::pow(0.5 * c.a0 * std::erfc(-z / (2.0 * std::sqrt(c.da))), c.m) * std::pow(0.5 * c.b0 * std::erfc(z / (2.0 * std::sqrt(c.db))), c.n);
	}
	return sum * 2.0 * w / n;
}

double on_overlap(const Case &c, double p) {
	const double s = c.k * overlap(c), f = instant(c);
	const int n = 5000;
	double sum = 0.0;
	for (int i = 0; i < n; ++i) {
		const double root = std::sqrt(T_END) * (i + 0.5) / n; // over sqrt t, dt = 2 root d root
		const double slow = s * root, fast = f / root;
		sum += std::pow(std::pow(slow, -p) + std::pow(fast, -p), -1.0 / p) * 2.0 * root * std::sqrt(T_END) / n;
	}
	return sum;
}
} // namespace

int main() {
	const auto make = [](double b0, double da, int m, double tau) {
		Case c{ 1.0, b0, da, 1.0, m, 1, 0.0 };
		c.k = tau / (T_END * std::pow(std::max(1.0, b0), m));
		return c;
	};
	struct Out {
		std::string check, table;
		double worst[2] = { 0.0, 0.0 };
	};
	std::vector<Out> outs(8);
	std::vector<std::thread> threads;
	for (int w = 0; w < 4; ++w) {
		threads.emplace_back([&, w] {
			for (int i = w; i < 8; i += 4) {
				Out &out = outs[static_cast<size_t>(i)];
				const int m = i < 4 ? 1 : 2;
				const double b0 = i & 2 ? 10.0 : 1.0, da = i & 1 ? 3.0 : 1.0;
				char line[240];
				const Case slow = make(b0, da, m, 0.01), fast = make(b0, da, m, 1e5), mid = make(b0, da, m, 10.0);
				const double s = reference(slow, 800, 4000), f = reference(fast, 800, 4000), g = reference(mid, 800, 4000), g2 = reference(mid, 1600, 8000);
				std::snprintf(line, sizeof line, "order %d,1  B0 %4.0f  Da %1.0f: halved moves %+.4f, slow %.4f, fast %.4f\n", m, b0, da, g2 / g - 1.0,
						s / (slow.k * overlap(slow) * std::pow(T_END, 1.5) / 1.5), f / (2.0 * instant(fast) * std::sqrt(T_END)));
				out.check = line;
				for (double tau : { 0.01, 0.1, 1.0, 10.0, 100.0, 1000.0 }) {
					const Case c = make(b0, da, m, tau);
					const double r = reference(c, 800, 4000), p1 = on_overlap(c, 1.0) / r, p2 = on_overlap(c, 2.0) / r;
					out.worst[0] = std::max(out.worst[0], std::fabs(p1 - 1.0));
					out.worst[1] = std::max(out.worst[1], std::fabs(p2 - 1.0));
					std::snprintf(line, sizeof line, "order %d,1  B0 %4.0f  Da %1.0f  tau %7.2f:  today %6.3f %6.3f   overlap %6.3f %6.3f\n", m, b0, da, tau, today(c, 1.0, 4000) / r,
							today(c, 4.0, 4000) / r, p1, p2);
					out.table += line;
				}
			}
		});
	}
	for (std::thread &t : threads) {
		t.join();
	}
	std::printf("the reference: its grid and steps halved at tau 10; tau 0.01 over the closed form; tau 1e5 over the instant front\n");
	double worst[2] = { 0.0, 0.0 };
	for (const Out &o : outs) {
		std::printf("%s", o.check.c_str());
	}
	std::printf("\nN over the reference's: today (layers 1 and 4 deep; the front 0.1), the overlap in series with p = 1, p = 2\n");
	for (const Out &o : outs) {
		std::printf("%s", o.table.c_str());
		worst[0] = std::max(worst[0], o.worst[0]);
		worst[1] = std::max(worst[1], o.worst[1]);
	}
	std::printf("\nthe worst: p = 1 off by %.3f, p = 2 by %.3f (the limit 0.15)\n", worst[0], worst[1]);
}
