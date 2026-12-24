// (Stage 1045, GAME_SPEC §7 "Reactions on an overlap"; docs/TDD_1045_REACTIONS_ON_THE_OVERLAP.md)
#include "chem/overlap.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace chem {

namespace {

constexpr size_t SIDE = 4, POINTS = 2 * SIDE; // (4 in all miss the limit of 15 %, 8 are off by 6 % at worst)
constexpr double SPAN = 3.0; // a front's half width read, in 2 sqrt(D t) of the faster: past it an error function is flat to 1e-5
constexpr double PI = 3.14159265358979323846, ROOT_PI = 1.7724538509055160273;

// erfc(x), x >= 0, to 1.5e-7 (Abramowitz and Stegun 1964, 7.1.26)
double erfc_of(double x) {
	const double t = 1.0 / (1.0 + 0.3275911 * x);
	return t * (0.254829592 + t * (-0.284496736 + t * (1.421413741 + t * (-1.453152027 + t * 1.061405429)))) * exp(-x * x);
}

// half of erfc's integral from nought to x: what lies between a front and x of a species that crossed it
double crossed_to(double x) {
	return 0.5 * (x * erfc_of(x) + (1.0 - exp(-x * x)) / ROOT_PI);
}

struct Profile { // one species' with no reaction, a unit of its step: the mean over each point's interval, so the points hold all that crossed
	std::array<double, POINTS> of_lower{}; // the lower layer's share there
	double into_upper = 0.0, into_lower = 0.0; // the mean over each layer of what came from the other
	double top = 0.0, foot = 0.0; // far above and far below the front

	// the two far values that give the layers their means, what the front has used put back
	void far(double mean_upper, double mean_lower) {
		const double apart = 1.0 - into_upper - into_lower;
		top = std::max((mean_upper * (1.0 - into_lower) - mean_lower * into_upper) / apart, 0.0);
		foot = std::max((mean_lower * (1.0 - into_upper) - mean_upper * into_lower) / apart, 0.0);
	}
	double at(size_t i) const { return top + (foot - top) * of_lower[i]; }
};

// what a closed batch of a and b (in extents) has used after a dose: exact. b a catalyst: it stays
double used(double a, double b, double dose, bool stays) {
	if (!(a > 0.0) || !(b > 0.0)) {
		return 0.0;
	}
	if (stays) {
		return -a * expm1(-b * dose);
	}
	const double more = std::max(a, b), less = std::min(a, b), d = more - less;
	if (d * dose < 1e-9) {
		return a * b * dose / (1.0 + 0.5 * (a + b) * dose);
	}
	const double e = expm1(-d * dose);
	return -more * less * e / (more - less * (1.0 + e));
}

} // namespace

OverlapRead read_overlap(const Overlap &o) {
	OverlapRead read;
	const double faster = std::max(o.d_a, o.d_b);
	if (!(o.age > 0.0) || !(faster > 0.0) || !(o.upper > 0.0) || !(o.lower > 0.0) || !(o.reach > 0.0)) {
		return read;
	}
	// a front's path, 2 sqrt(pi D t), is no longer than the layers' middles are apart (Stage 909): nor is its width
	const double age = std::min(o.age, o.reach * o.reach / (4.0 * PI * faster));
	const double wide = SPAN * 2.0 * std::sqrt(faster * age), up = std::min(wide, o.upper), down = std::min(wide, o.lower);
	const double du = up / static_cast<double>(SIDE), dl = down / static_cast<double>(SIDE);
	Profile a, b;
	const auto shape = [&](Profile &p, double d) {
		const double width = 2.0 * std::sqrt(std::max(d, 1e-6 * faster) * age);
		double above = 0.0, below = 0.0;
		for (size_t i = 0; i < SIDE; ++i) {
			const double to = static_cast<double>(i) + 1.0;
			const double more = crossed_to(to * du / width) * width, less = crossed_to(to * dl / width) * width;
			p.of_lower[i] = (more - above) / du;
			p.of_lower[SIDE + i] = 1.0 - (less - below) / dl;
			above = more;
			below = less;
		}
		p.into_upper = above / o.upper;
		p.into_lower = below / o.lower;
	};
	shape(a, o.d_a);
	shape(b, o.d_b);
	const bool a_stays = !(o.nu_a > 0.0), b_stays = !(o.nu_b > 0.0);
	const double per_a = a_stays ? 1.0 : 1.0 / o.nu_a, per_b = b_stays ? 1.0 : 1.0 / o.nu_b; // (in extents)
	const auto step = [&](size_t i) { return i < SIDE ? du : dl; };
	std::array<double, POINTS> x{};
	// the far values are the layers' own, what the front used in each put back
	const double upper = std::max(o.reacted_upper, 0.0), lower = std::max(o.reacted_lower, 0.0);
	a.far(o.a_upper + std::max(o.nu_a, 0.0) * upper / o.upper, o.a_lower + std::max(o.nu_a, 0.0) * lower / o.lower);
	b.far(o.b_upper + std::max(o.nu_b, 0.0) * upper / o.upper, o.b_lower + std::max(o.nu_b, 0.0) * lower / o.lower);
	// the dose that has used `reacted` at the points from..to: what is used grows ever slower with it, so Newton from the
	// slow end rises to it and never past
	const auto dosed = [&](size_t from, size_t to, double reacted) {
		double slow = 0.0, most = 0.0;
		for (size_t i = from; i < to; ++i) {
			const double u = a.at(i) * per_a, v = b.at(i) * per_b;
			slow += u * v * step(i);
			most += (b_stays ? u : a_stays ? v : std::min(u, v)) * step(i);
		}
		if (!(slow > 0.0) || !(reacted > 0.0)) {
			return;
		}
		const double wanted = std::min(reacted, 0.999 * most);
		double dose = wanted / slow;
		for (int n = 0; n < 40; ++n) {
			double sum = 0.0, slope = 0.0;
			for (size_t i = from; i < to; ++i) {
				const double u = a.at(i) * per_a, v = b.at(i) * per_b;
				x[i] = a_stays ? used(v, u, dose, true) : used(u, v, dose, b_stays);
				sum += x[i] * step(i);
				slope += (a_stays ? u : u - x[i]) * (b_stays ? v : v - x[i]) * step(i);
			}
			if (wanted - sum <= 1e-6 * wanted || !(slope > 0.0)) {
				break;
			}
			dose += (wanted - sum) / slope;
		}
	};
	dosed(0, SIDE, upper);
	dosed(SIDE, POINTS, lower);
	const auto side = [&](size_t from, double depth, double front, double far_a, double far_b, double &share, double &in_front) {
		const double h = front / static_cast<double>(SIDE), rest = depth - front;
		double sa = 0.0, sb = 0.0, both = 0.0;
		for (size_t i = from; i < from + SIDE; ++i) {
			const double u = std::max(a.at(i) - (a_stays ? 0.0 : o.nu_a * x[i]), 0.0), v = std::max(b.at(i) - (b_stays ? 0.0 : o.nu_b * x[i]), 0.0);
			sa += u * h;
			sb += v * h;
			both += u * v * h;
		}
		const double all = both + far_a * far_b * rest, mixed = (sa + far_a * rest) * (sb + far_b * rest) / depth;
		if (all > 0.0 && mixed > 0.0) {
			share = all / mixed;
			in_front = both / all;
		}
	};
	side(0, o.upper, up, a.top, b.top, read.upper, read.front_upper);
	side(SIDE, o.lower, down, a.foot, b.foot, read.lower, read.front_lower);
	return read;
}

} // namespace chem
