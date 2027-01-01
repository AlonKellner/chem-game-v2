// (Stage 1810) How loud a sound is, sone: ISO 532-1:2017's method for sounds that change in time (Zwicker's), a free field. Its
// tables and its steps as MoSQITo 1.2.1 has them (github.com/Eomys/MoSQITo, Apache License 2.0), which checks itself against the
// standard's own signals; test_loudness.cpp holds this to the standard's definition (1 kHz at 40 dB is 1 sone) and to MoSQITo's numbers.
// For the tests alone: the game does not use it.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace iso532 {

// each third octave's filter (25 Hz to 12.5 kHz at 48 kHz): three second-order parts, each by what its a1 and a2 are off -2 and 1
constexpr std::array<std::array<double, 6>, 28> FILTER = { {
	{ -0.00067026, 0.000659453, -0.000375071, 0.000361926, -0.000306523, 0.000297634 },
	{ -0.000847258, 0.000830131, -0.000476448, 0.000455616, -0.000388773, 0.000374685 },
	{ -0.0010721, 0.00104496, -0.000606567, 0.000573553, -0.000494004, 0.000471677 },
	{ -0.00135836, 0.00131535, -0.000774327, 0.000722007, -0.000629154, 0.000593771 },
	{ -0.0017238, 0.00165564, -0.00099178, 0.000908866, -0.000803529, 0.000747455 },
	{ -0.00219188, 0.00208388, -0.00127545, 0.00114406, -0.00102976, 0.0009409 },
	{ -0.00279386, 0.00262274, -0.00164828, 0.00144006, -0.0013252, 0.00118438 },
	{ -0.00357182, 0.00330071, -0.00214252, 0.00181258, -0.00171397, 0.00149082 },
	{ -0.00458305, 0.00415355, -0.00280413, 0.00228135, -0.00223006, 0.00187646 },
	{ -0.00590655, 0.00522622, -0.00369947, 0.00287118, -0.00292205, 0.00236178 },
	{ -0.00765243, 0.00657493, -0.0049254, 0.00361318, -0.00386007, 0.0029724 },
	{ -0.0100023, 0.0082961, -0.00663788, 0.00455999, -0.00515982, 0.00375306 },
	{ -0.013123, 0.010422, -0.00902274, 0.00573132, -0.00694543, 0.00471734 },
	{ -0.0173693, 0.0130947, -0.0124176, 0.00720526, -0.00946002, 0.00593145 },
	{ -0.0231934, 0.0164308, -0.0173009, 0.00904761, -0.0130358, 0.00744926 },
	{ -0.0313292, 0.020637, -0.0244342, 0.0113731, -0.0182108, 0.00936778 },
	{ -0.0428261, 0.0259325, -0.0349619, 0.0143046, -0.0257855, 0.0117912 },
	{ -0.0591733, 0.0325054, -0.0506072, 0.0179513, -0.0369401, 0.0148094 },
	{ -0.0826348, 0.0405894, -0.0740348, 0.0224476, -0.0534977, 0.0185371 },
	{ -0.117018, 0.0508116, -0.109516, 0.0281387, -0.0785097, 0.0232872 },
	{ -0.167714, 0.0637872, -0.163378, 0.0353729, -0.116419, 0.0293723 },
	{ -0.242528, 0.0798576, -0.245161, 0.044337, -0.173972, 0.0370015 },
	{ -0.353142, 0.099633, -0.369163, 0.0553535, -0.261399, 0.0465428 },
	{ -0.516316, 0.124177, -0.555473, 0.0689403, -0.393998, 0.0586715 },
	{ -0.756635, 0.155023, -0.834281, 0.0858123, -0.594547, 0.074396 },
	{ -1.10165, 0.191713, -1.23939, 0.105243, -0.891666, 0.0940354 },
	{ -1.58477, 0.239049, -1.80505, 0.128794, -1.325, 0.121333 },
	{ -2.5063, 0.142308, -2.19464, 0.27647, -1.90231, 0.147304 },
} };
constexpr std::array<double, 28> GAIN = { 4.30764e-11, 8.5934e-11, 1.71424e-10, 3.41944e-10, 6.82035e-10, 1.36026e-09, 2.71261e-09, 5.4087e-09, 1.07826e-08, 2.1491e-08, 4.28228e-08, 8.54316e-08, 1.70009e-07, 3.38215e-07, 6.7199e-07, 1.33531e-06, 2.65172e-06, 5.25477e-06, 1.0378e-05, 2.0487e-05, 4.05198e-05, 7.97914e-05, 0.000156511, 0.000304954, 0.000599157, 0.00116544, 0.00227488, 0.00391006 };
constexpr std::array<double, 8> RAP = { 45.0, 55.0, 65.0, 71.0, 80.0, 90.0, 100.0, 120.0 };
constexpr std::array<std::array<double, 11>, 8> DLL = { {
	{ -32.0, -24.0, -16.0, -10.0, -5.0, 0.0, -7.0, -3.0, 0.0, -2.0, 0.0 },
	{ -29.0, -22.0, -15.0, -10.0, -4.0, 0.0, -7.0, -2.0, 0.0, -2.0, 0.0 },
	{ -27.0, -19.0, -14.0, -9.0, -4.0, 0.0, -6.0, -2.0, 0.0, -2.0, 0.0 },
	{ -25.0, -17.0, -12.0, -9.0, -3.0, 0.0, -5.0, -2.0, 0.0, -2.0, 0.0 },
	{ -23.0, -16.0, -11.0, -7.0, -3.0, 0.0, -4.0, -1.0, 0.0, -1.0, 0.0 },
	{ -20.0, -14.0, -10.0, -6.0, -3.0, 0.0, -4.0, -1.0, 0.0, -1.0, 0.0 },
	{ -18.0, -12.0, -9.0, -6.0, -2.0, 0.0, -3.0, -1.0, 0.0, -1.0, 0.0 },
	{ -15.0, -10.0, -8.0, -4.0, -2.0, 0.0, -3.0, -1.0, 0.0, -1.0, 0.0 },
} };
constexpr std::array<double, 20> LTQ = { 30.0, 18.0, 12.0, 8.0, 7.0, 6.0, 5.0, 4.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0 };
constexpr std::array<double, 20> A0 = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.5, -1.6, -3.2, -5.4, -5.6, -4.0, -1.5, 2.0, 5.0, 12.0 };
constexpr std::array<double, 20> DCB = { -0.25, -0.6, -0.8, -0.8, -0.5, 0.0, 0.5, 1.1, 1.5, 1.7, 1.8, 1.8, 1.7, 1.6, 1.4, 1.2, 0.8, 0.5, 0.0, -0.5 };
constexpr std::array<double, 21> ZUP = { 0.9, 1.8, 2.8, 3.5, 4.4, 5.4, 6.6, 7.9, 9.2, 10.6, 12.3, 13.8, 15.2, 16.7, 18.1, 19.3, 20.6, 21.8, 22.7, 23.6, 24.0 };
constexpr std::array<double, 18> RNS = { 21.5, 18.0, 15.1, 11.5, 9.0, 6.1, 4.4, 3.1, 2.13, 1.36, 0.82, 0.42, 0.3, 0.22, 0.15, 0.1, 0.035, 0.0 };
constexpr std::array<std::array<double, 8>, 18> USL = { {
	{ 13.0, 8.2, 6.3, 5.5, 5.5, 5.5, 5.5, 5.5 },
	{ 9.0, 7.5, 6.0, 5.1, 4.5, 4.5, 4.5, 4.5 },
	{ 7.8, 6.7, 5.6, 4.9, 4.4, 3.9, 3.9, 3.9 },
	{ 6.2, 5.4, 4.6, 4.0, 3.5, 3.2, 3.2, 3.2 },
	{ 4.5, 3.8, 3.6, 3.2, 2.9, 2.7, 2.7, 2.7 },
	{ 3.7, 3.0, 2.8, 2.35, 2.2, 2.2, 2.2, 2.2 },
	{ 2.9, 2.3, 2.1, 1.9, 1.8, 1.7, 1.7, 1.7 },
	{ 2.4, 1.7, 1.5, 1.35, 1.3, 1.3, 1.3, 1.3 },
	{ 1.95, 1.45, 1.3, 1.15, 1.1, 1.1, 1.1, 1.1 },
	{ 1.5, 1.2, 0.94, 0.86, 0.82, 0.82, 0.82, 0.82 },
	{ 0.72, 0.67, 0.64, 0.63, 0.62, 0.62, 0.62, 0.62 },
	{ 0.59, 0.53, 0.51, 0.5, 0.42, 0.42, 0.42, 0.42 },
	{ 0.4, 0.33, 0.26, 0.24, 0.24, 0.22, 0.22, 0.22 },
	{ 0.27, 0.21, 0.2, 0.18, 0.17, 0.17, 0.17, 0.17 },
	{ 0.16, 0.15, 0.14, 0.12, 0.11, 0.11, 0.11, 0.11 },
	{ 0.12, 0.11, 0.1, 0.08, 0.08, 0.08, 0.08, 0.08 },
	{ 0.09, 0.08, 0.07, 0.06, 0.06, 0.06, 0.06, 0.05 },
	{ 0.06, 0.05, 0.03, 0.02, 0.02, 0.02, 0.02, 0.02 },
} };

// the loudness under the curve of one moment's 21 core loudnesses, each falling off toward higher pitch by its slope
inline double under(const std::array<double, 21> &core) {
	double total = 0.0, n1 = 0.0, z1 = 0.0;
	size_t j = 17;
	for (size_t i = 0; i < 21; ++i) {
		const size_t steep = std::min<size_t>(i > 0 ? i - 1 : 0, 7);
		while (z1 < ZUP[i]) {
			double z2 = ZUP[i], n2 = core[i];
			if (n1 <= core[i]) {
				if (n1 < core[i]) {
					for (j = 0; j < 17 && RNS[j] > core[i];) {
						++j;
					}
				}
				total += n2 * (z2 - z1);
			} else {
				n2 = std::max(RNS[j], core[i]);
				z2 = z1 + (n1 - n2) / USL[j][steep];
				if (z2 > ZUP[i]) {
					z2 = ZUP[i];
					n2 = n1 - (z2 - z1) * USL[j][steep];
				}
				total += (z2 - z1) * (n1 + n2) / 2.0;
			}
			while (j < 17 && n2 <= RNS[j]) {
				++j;
			}
			z1 = z2;
			n1 = n2;
		}
	}
	return std::max(total, 0.0);
}

// the loudness every half millisecond of a sound in Pa at 48 kHz
inline std::vector<double> loudness(const std::vector<double> &pa) {
	constexpr size_t EVERY = 24, FINER = 24;
	const size_t count = (pa.size() + EVERY - 1) / EVERY;
	std::vector<std::array<double, 28>> level(count);
	for (size_t b = 0; b < 28; ++b) {
		const double hz = 1000.0 * std::pow(10.0, (static_cast<double>(b) - 16.0) / 10.0);
		const double fall = std::exp(-1.0 / (48000.0 * 2.0 / (3.0 * std::min(hz, 1000.0))));
		constexpr std::array<std::array<double, 3>, 3> UP = { { { 1.0, 2.0, 1.0 }, { 1.0, 0.0, -1.0 }, { 1.0, -2.0, 1.0 } } };
		std::array<std::array<double, 2>, 3> held{};
		std::array<double, 3> smooth{};
		for (size_t n = 0; n < pa.size(); ++n) {
			double x = pa[n];
			for (size_t k = 0; k < 3; ++k) {
				const double y = UP[k][0] * x + held[k][0];
				held[k][0] = UP[k][1] * x - (-2.0 - FILTER[b][2 * k]) * y + held[k][1];
				held[k][1] = UP[k][2] * x - (1.0 - FILTER[b][2 * k + 1]) * y;
				x = y;
			}
			x *= GAIN[b] * x * GAIN[b];
			for (double &s : smooth) {
				s += (1.0 - fall) * (x - s);
				x = s;
			}
			if (n % EVERY == 0) {
				level[n / EVERY][b] = 10.0 * std::log10((x + 1e-12) / 4e-10);
			}
		}
	}
	// each moment's core loudness in its 20 critical bands
	std::vector<std::array<double, 21>> core(count);
	for (size_t t = 0; t < count; ++t) {
		std::array<double, 3> low{};
		for (size_t b = 0; b < 11; ++b) {
			size_t r = 0;
			while (r < 7 && level[t][b] > RAP[r] - DLL[r][b]) {
				++r;
			}
			low[b < 6 ? 0 : b < 9 ? 1 : 2] += std::pow(10.0, (level[t][b] + DLL[r][b]) / 10.0);
		}
		for (size_t i = 0; i < 20; ++i) {
			double l = (i < 3 ? 10.0 * std::log10(low[i]) : level[t][i + 8]) - A0[i];
			if (l > LTQ[i]) {
				l -= DCB[i];
				core[t][i] = std::max(0.0635 * std::pow(10.0, 0.025 * LTQ[i]) * (std::pow(0.75 + 0.25 * std::pow(10.0, 0.1 * (l - LTQ[i])), 0.25) - 1.0), 0.0);
			}
		}
		core[t][0] *= std::min(0.4 + 0.32 * std::pow(core[t][0], 0.2), 1.0);
	}
	// the ear lets each band's go slowly: a short sound's faster than a long one's
	constexpr double SHORT = 0.005, LONG = 0.015, KEEP = 0.075, DT = 1.0 / (2000.0 * FINER);
	const double p = (KEEP + LONG) / (KEEP * SHORT), root = std::sqrt(p * p / 4.0 - 1.0 / (SHORT * KEEP));
	const double l1 = -p / 2.0 + root, l2 = -p / 2.0 - root, den = KEEP * (l1 - l2), e1 = std::exp(l1 * DT), e2 = std::exp(l2 * DT);
	const std::array<double, 6> B = { (e1 - e2) / den, ((KEEP * l2 + 1.0) * e1 - (KEEP * l1 + 1.0) * e2) / den, ((KEEP * l1 + 1.0) * e1 - (KEEP * l2 + 1.0) * e2) / den,
		(KEEP * l1 + 1.0) * (KEEP * l2 + 1.0) * (e1 - e2) / den, std::exp(-DT / LONG), std::exp(-DT / KEEP) };
	for (size_t i = 0; i < 20; ++i) {
		double uo = 0.0, u2 = 0.0;
		for (size_t t = 0; t < count; ++t) {
			const double from = core[t][i], to = t + 1 < count ? core[t + 1][i] : 0.0;
			for (size_t k = 0; k < FINER; ++k) {
				const double ui = from + (to - from) * static_cast<double>(k) / FINER, o = uo, w = u2;
				if (ui < o) {
					if (o > w) {
						uo = std::max(o * B[2] - w * B[3], ui);
						u2 = std::min(o * B[0] - w * B[1], uo);
					} else {
						u2 = uo = std::max(o * B[4], ui);
					}
				} else {
					uo = ui;
					u2 = std::abs(ui - o) < 1e-5 && uo <= w ? uo : (w - ui) * B[5] + ui;
				}
				core[t][i] = k == 0 ? uo : core[t][i];
			}
		}
	}
	// and a short sound is heard less loud than a long one: two smoothings, 3.5 ms and 70 ms
	std::vector<double> total(count), heard(count);
	for (size_t t = 0; t < count; ++t) {
		total[t] = under(core[t]);
	}
	for (const auto &[tau, share] : { std::array<double, 2>{ 0.0035, 0.47 }, std::array<double, 2>{ 0.070, 0.53 } }) {
		const double fall = std::exp(-DT / tau);
		double y = 0.0;
		for (size_t t = 0; t < count; ++t) {
			const double to = t + 1 < count ? total[t + 1] : 0.0;
			for (size_t k = 0; k < FINER; ++k) {
				y += (1.0 - fall) * (total[t] + (to - total[t]) * static_cast<double>(k) / FINER - y);
				heard[t] += k == 0 ? share * y : 0.0;
			}
		}
	}
	return heard;
}

} // namespace iso532
