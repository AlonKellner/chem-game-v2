// Stage 1346, a measurement (not a gate): where the screen pass's per-pixel scatter over a flat flame comes from. The
// scene of test_flame.cpp's "no grain" test at its last load (potassium 2e-6 mol, sodium 3.3e-8, each faded by nine
// steps), one pixel in the glow's middle. Its bands as a batch reads them (16, cut where the glow spikes), each read
// at 64 points across it: its mean, its middle (the fixed estimate's point), and its spread, weighted by its share of
// the light's energy; split by pieces within one whole nanometre (a line's own, Stage 498) and the rest.
#include "lab/colour.hpp"
#include "lab/flame.hpp"
#include "lab/optics_scene.hpp"

#include "chem/optics.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {
double share_at(const lab::OpticsScene &scene, double nm) {
	double a = 0.0, b = 1.0;
	for (int it = 0; it < 40; ++it) {
		const double m = 0.5 * (a + b);
		(lab::optics_share_nm(scene, m) < nm ? a : b) = m;
	}
	return 0.5 * (a + b);
}
} // namespace

TEST_CASE("measure: the per-pixel scatter of a flat flame's batch, piece by piece (Stage 1346)") {
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	for (const auto &[el, whole] : { std::pair<const char *, double>{ "K", 2e-6 }, { "Na", 3.3e-8 } }) {
		const double mol = std::exp(std::round(std::log(whole) / 0.05 - 9) * 0.05);
		const std::array<double, 401> g = lab::flame::glow({ { el, mol } }, 2200.15);
		const std::vector<std::pair<double, double>> cut = lab::flame::spikes({ { el, mol } }, 2200.15);
		lab::OpticsBody cone;
		cone.shape = lab::OpticsBody::Cone;
		cone.x = 400.0f;
		cone.y = 200.0f;
		cone.w = 140.0f;
		cone.h = 240.0f;
		cone.light = "flame_mantle";
		cone.kelvin = 2200.15;
		cone.id = 5;
		cone.glow_add = &g;
		cone.glow_spikes = &cut;
		lab::OpticsScene scene;
		lab::optics_compose(scene, room, { cone });
		const int x = 470, y = 352;
		std::vector<double> u;
		std::string cuts;
		for (const auto &[from, to] : cut) {
			u.push_back(share_at(scene, from));
			u.push_back(share_at(scene, to));
			char b[64];
			std::snprintf(b, sizeof b, " [%.0f,%.0f]", from, to);
			cuts += b;
		}
		for (int k = 1; k < 16; ++k) {
			u.push_back(k / 16.0);
		}
		u.push_back(0.0);
		u.push_back(1.0);
		std::sort(u.begin(), u.end());
		u.erase(std::unique(u.begin(), u.end(), [](double a, double b) { return b - a < 1e-12; }), u.end());
		constexpr int T = 64;
		double var_line = 0.0, var_rest = 0.0, bias_line = 0.0, bias_rest = 0.0, total = 0.0;
		std::vector<double> batch(T, 0.0);
		std::string worst;
		double worst_sd = 0.0;
		for (size_t i = 0; i + 1 < u.size(); ++i) {
			const double u0 = u[i], u1 = u[i + 1], w = u1 - u0;
			const double n0 = lab::optics_share_nm(scene, u0), n1 = lab::optics_share_nm(scene, u1);
			const bool line = std::floor(n0 + 1e-3) == std::floor(n1 - 1e-3) || n1 - n0 <= 1.0 + 1e-3;
			double s = 0.0, s2 = 0.0;
			for (int t = 0; t < T; ++t) {
				const double v = lab::optics_band(scene, x, y, u0, u1, (t + 0.5) / T);
				s += v;
				s2 += v * v;
				batch[static_cast<size_t>(t)] += w * v;
			}
			const double mean = s / T, sd = std::sqrt(std::max(s2 / T - mean * mean, 0.0)), mid = lab::optics_band(scene, x, y, u0, u1, 0.5);
			total += w * mean;
			(line ? var_line : var_rest) += (w * sd) * (w * sd);
			(line ? bias_line : bias_rest) += w * (mid - mean);
			if (w * sd > worst_sd) {
				worst_sd = w * sd;
				char b[200];
				std::snprintf(b, sizeof b, "%.2f-%.2f nm (%s): mean %.4g, middle %.4g, spread %.4g, weighted %.3g", n0, n1, line ? "within a nm" : "wide", mean, mid, sd, w * sd);
				worst = b;
			}
		}
		double bm = 0.0, b2 = 0.0;
		for (const double v : batch) {
			bm += v / T;
			b2 += v * v / T;
		}
		MESSAGE(el << ": cuts" << cuts << "; the pixel's light " << total << " (a multiple of the room's, energy-weighted)");
		MESSAGE(el << ": spread of one point a piece, weighted, within a nm " << std::sqrt(var_line) << ", the rest " << std::sqrt(var_rest) << "; middle less mean, within a nm " << bias_line << ", the rest " << bias_rest
				   << "; a batch with one offset for all pieces: spread " << std::sqrt(std::max(b2 - bm * bm, 0.0)) << " of " << bm);
		MESSAGE(el << ": the piece of most spread " << worst);
	}
}

namespace {
lab::CieLab lab_of(const double rgb[3]) {
	return lab::to_lab(chem::optics::Xyz{ 0.4124564 * rgb[0] + 0.3575761 * rgb[1] + 0.1804375 * rgb[2], 0.2126729 * rgb[0] + 0.7151522 * rgb[1] + 0.0721750 * rgb[2],
			0.0193339 * rgb[0] + 0.1191920 * rgb[1] + 0.9503041 * rgb[2] });
}
} // namespace

TEST_CASE("measure: the grain of a flat flame in single and double precision, the load fading and held, and each pixel's state (Stage 1346)") {
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	for (const auto &[el, whole] : { std::pair<const char *, double>{ "K", 2e-6 }, { "Na", 3.3e-8 } }) {
		for (const bool single : { true, false }) {
			for (const bool fading : { true, false }) {
				lab::OpticsFrames frames(440, 340, 60, 24, 16.0, 1, single);
				double grain = 0.0;
				std::vector<std::array<double, 401>> glows(10);
				std::vector<std::vector<std::pair<double, double>>> cuts(10);
				lab::OpticsScene scene;
				for (int step = 0; step < 10; ++step) {
					const double mol = std::exp(std::round(std::log(whole) / 0.05 - (fading ? step : 9)) * 0.05);
					glows[static_cast<size_t>(step)] = lab::flame::glow({ { el, mol } }, 2200.15);
					cuts[static_cast<size_t>(step)] = lab::flame::spikes({ { el, mol } }, 2200.15);
					lab::OpticsBody cone;
					cone.shape = lab::OpticsBody::Cone;
					cone.x = 400.0f;
					cone.y = 200.0f;
					cone.w = 140.0f;
					cone.h = 240.0f;
					cone.light = "flame_mantle";
					cone.kelvin = 2200.15;
					cone.id = 5;
					cone.glow_add = &glows[static_cast<size_t>(step)];
					cone.glow_spikes = &cuts[static_cast<size_t>(step)];
					scene = lab::OpticsScene();
					lab::optics_compose(scene, room, { cone });
					for (int f = 0; f < 4; ++f) {
						frames.frame(scene);
					}
					for (int y = 341; step > 3 && y < 363; y += 2) {
						for (int x = 442; x < 498; x += 2) {
							double l[3], m[3], r[3];
							frames.colour(scene, x - 1, y, l);
							frames.colour(scene, x, y, m);
							frames.colour(scene, x + 1, y, r);
							const double beside[3] = { 0.5 * (l[0] + r[0]), 0.5 * (l[1] + r[1]), 0.5 * (l[2] + r[2]) };
							grain = std::max(grain, lab::eye_difference(lab_of(m), lab_of(beside)));
						}
					}
				}
				// each pixel's state at the end: its history's correction against its estimate, its points, its noise
				double d_rel_most = 0.0, d_rel_sum = 0.0, pts_least = 1e9, pts_most = 0.0, noise_most = 0.0, y_est = 0.0, y_spread = 0.0, y_mean = 0.0;
				int n = 0;
				std::vector<double> ys;
				for (int x = 442; x < 498; x += 2) {
					double hist[4], prox[4], aux[4], m[3];
					frames.state(x, 352, hist, prox, aux);
					frames.colour(scene, x, 352, m);
					const double py = 0.2126729 * prox[0] + 0.7151522 * prox[1] + 0.0721750 * prox[2];
					const double dy = 0.2126729 * hist[0] + 0.7151522 * hist[1] + 0.0721750 * hist[2];
					d_rel_most = std::max(d_rel_most, std::abs(dy / py));
					d_rel_sum += dy / py;
					pts_least = std::min(pts_least, hist[3]);
					pts_most = std::max(pts_most, hist[3]);
					noise_most = std::max(noise_most, aux[0]);
					y_est = py;
					const double my = 0.2126729 * m[0] + 0.7151522 * m[1] + 0.0721750 * m[2];
					ys.push_back(my);
					y_mean += my;
					++n;
				}
				y_mean /= n;
				for (const double v : ys) {
					y_spread = std::max(y_spread, std::abs(v / y_mean - 1.0));
				}
				MESSAGE(el << (single ? " single" : " double") << (fading ? ", fading" : ", held") << ": grain " << grain << "; the estimate's Y " << y_est << ", the history's correction at most " << d_rel_most
						   << " of it (mean " << d_rel_sum / n << "); points " << pts_least << " to " << pts_most << "; noise at most " << noise_most << "; shown Y apart from the row's mean at most " << y_spread);
			}
		}
		// est - prox in double for each n the batch may have, at a few offsets: a bias that moves with n
		{
			const double mol = std::exp(std::round(std::log(whole) / 0.05 - 9) * 0.05);
			const std::array<double, 401> g = lab::flame::glow({ { el, mol } }, 2200.15);
			const std::vector<std::pair<double, double>> cut = lab::flame::spikes({ { el, mol } }, 2200.15);
			(void)g;
			(void)cut;
		}
	}
}
