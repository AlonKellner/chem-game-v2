// A solute's front down a column against Lamm's equation's own results (GAME_SPEC §6, Stage 546)
#include "chem/lamm.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;

// a sector cell from `top` to `foot` (m from the axis), the radius of each part's edges and middle
struct Sector {
	lamm::Path path;
	std::vector<double> edge, middle;
	Sector(double top, double foot, double s, double d, double rpm) {
		const double w = rpm * 2.0 * PI / 60.0, whole = 0.5 * (foot * foot - top * top), n = static_cast<double>(lamm::PARTS);
		path.volume = whole / n;
		const auto at = [&](double k) { return std::sqrt(top * top + 2.0 * whole * k / n); };
		for (size_t i = 0; i <= lamm::PARTS; ++i) {
			edge.push_back(at(static_cast<double>(i)));
		}
		for (size_t i = 0; i < lamm::PARTS; ++i) {
			middle.push_back(at(static_cast<double>(i) + 0.5));
		}
		for (size_t i = 0; i + 1 < lamm::PARTS; ++i) {
			path.across.push_back(edge[i + 1]);
			path.apart.push_back(middle[i + 1] - middle[i]);
			path.sigma.push_back(s * w * w * edge[i + 1] / d);
		}
	}
};

std::vector<double> even() { return std::vector<double>(lamm::PARTS, 1.0 / static_cast<double>(lamm::PARTS)); }

double sum_of(const std::vector<double> &v) {
	double sum = 0.0;
	for (const double x : v) {
		sum += x;
	}
	return sum;
}

} // namespace

TEST_CASE("a protein's front falls at s w^2 r, its plateau thins as the cell widens, and it spreads by its diffusion (Stage 546)") {
	const double s = 4.4e-13, d = 6.9e-11, top = 0.060, foot = 0.072, rpm = 60000.0, w = rpm * 2.0 * PI / 60.0;
	for (const double step : { 1.0, 60.0, 600.0 }) {
		CAPTURE(step);
		const Sector cell(top, foot, s, d, rpm);
		std::vector<double> share = even();
		double t = 0.0;
		const auto radius_at = [&](double part) { // where the concentration passes `part` of the plateau
			const double plateau = std::exp(-2.0 * s * w * w * t) / static_cast<double>(lamm::PARTS);
			for (size_t i = 1; i < share.size(); ++i) {
				if (share[i] >= part * plateau) {
					return cell.middle[i - 1] + (part * plateau - share[i - 1]) / (share[i] - share[i - 1]) * (cell.middle[i] - cell.middle[i - 1]);
				}
			}
			return 0.0;
		};
		const auto width = [&] { return (radius_at(0.75) - radius_at(0.25)) / (2.0 * 0.6744897501960817); };
		while (t < 2400.0 - 1e-9) {
			lamm::carry(share, cell.path, d, step);
			t += step;
		}
		const double r1 = radius_at(0.5), w1 = width(), t1 = t;
		// the plateau ahead of the front: c = c0 exp(-2 s w^2 t), Lamm's radial dilution
		double ahead = 0.0;
		for (size_t i = 0; i < share.size(); ++i) {
			ahead = cell.middle[i] < 0.5 * (r1 + foot) ? share[i] * static_cast<double>(lamm::PARTS) : ahead;
		}
		CHECK(ahead == doctest::Approx(std::exp(-2.0 * s * w * w * t)).epsilon(0.001));
		while (t < 4800.0 - 1e-9) {
			lamm::carry(share, cell.path, d, step);
			t += step;
		}
		const double r2 = radius_at(0.5), w2 = width();
		CHECK(std::log(r2 / r1) / (w * w * (t - t1)) == doctest::Approx(s).epsilon(0.005));
		// its width's square over e^(2 s w^2 t) rises by 2 D t' in the stretched time t' (the front's own frame)
		const double k = 2.0 * s * w * w;
		const double rise = (w2 * w2 * std::exp(-k * t) - w1 * w1 * std::exp(-k * t1)) * k / (2.0 * (std::exp(-k * t1) - std::exp(-k * t)));
		CHECK(rise == doctest::Approx(d).epsilon(0.05));
		CHECK(sum_of(share) == doctest::Approx(1.0).epsilon(1e-12));
	}
}

TEST_CASE("a protein's rest in a spun cell is ln c even in r^2, however long the step (Stage 546)") {
	const double s = 4.4e-13, d = 6.9e-11, rpm = 12000.0, w = rpm * 2.0 * PI / 60.0;
	for (const double step : { 600.0, 3.0e7 }) {
		CAPTURE(step);
		const Sector cell(0.069, 0.072, s, d, rpm);
		std::vector<double> share = even();
		for (double t = 0.0; t < 3.0e5; t += step) {
			lamm::carry(share, cell.path, d, step);
		}
		const double r0 = cell.middle.front(), r1 = cell.middle.back();
		CHECK(2.0 * std::log(share.back() / share.front()) / (r1 * r1 - r0 * r0) == doctest::Approx(s * w * w / d).epsilon(0.001));
	}
}

TEST_CASE("invariants: FR1 holds a front to its layers, and fires on a share under nought, a sum off one and a quantum too many moved (Stage 546)") {
	std::vector<double> share = even();
	const double half = 0.5 * static_cast<double>(lamm::PARTS);
	CHECK(lamm::check_FR1(share, { half, 2.0 * half }, { 1000, 1000 }).empty());
	CHECK(lamm::check_FR1(share, { half, 2.0 * half }, { 1002, 998 }).empty());
	CHECK(lamm::check_FR1(share, { half, 2.0 * half }, { 1003, 997 }).rfind("FR1: ", 0) == 0);
	share[3] *= 2.0;
	CHECK(lamm::check_FR1(share, { half, 2.0 * half }, { 1000, 1000 }).rfind("FR1: ", 0) == 0);
	share = even();
	share[3] = -share[3];
	CHECK(lamm::check_FR1(share, { half, 2.0 * half }, { 1000, 1000 }).rfind("FR1: ", 0) == 0);
	share.pop_back();
	CHECK_FALSE(lamm::check_FR1(share, { half, 2.0 * half }, { 1000, 1000 }).empty());
}
