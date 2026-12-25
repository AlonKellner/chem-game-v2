// (Stage 1275) The eye's glare of the light past the display's white (GAME_SPEC §12.5 "A light past the display's
// white"): CIE 135/1999's total glare equation (its eq. 8; quoted in full by van den Berg et al. 2013, Z Med Phys 23,
// appendix) as a sum of Gaussians, each blurred on a pyramid (a GPU's form, should a pass of it be built), the reference.
#include "lab/optics_scene.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace lab {

namespace {

size_t ix(int x, int y, int w) {
	return static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x);
}

constexpr double PI = 3.14159265358979323846;
// (simplifications.json "glare_eye") the eye's: age 25, pigmentation 0.5 (a fair eye's), a person at the bench half a
// metre from what is shown at its own scale
constexpr double AGE = 25.0, PIGMENT = 0.5, EYE_CM = 50.0;

double cie_total(double theta) {
	const double a = chem::portable::pow(AGE / 70.0, 4.0);
	const auto r = [](double t, double c) { return 1.0 + (t / c) * (t / c); };
	const auto p15 = [](double x) { return x * std::sqrt(x); };
	return (1.0 - 0.08 * a) * (9.2e6 / p15(r(theta, 0.0046)) + 1.5e5 / p15(r(theta, 0.045))) +
		   (1.0 + 1.6 * a) * (400.0 / r(theta, 0.1) + 3e-8 * theta * theta + PIGMENT * (1300.0 / p15(r(theta, 0.1)) + 0.8 / std::sqrt(r(theta, 0.1)))) + 0.0025 * PIGMENT;
}

// the Gaussians' widths (pixels; a ratio of the square root of 2) and their weights, fitted by least squares (in the
// equation's own share at each radius, the weights none negative) to the equation times a pixel's solid angle, at
// radii of 1 pixel to `reach`
struct Fit {
	std::vector<double> sigma, weight;
};

Fit fit(double deg_per_px, double reach) {
	Fit f;
	for (double s = 0.5; s < 2.0 * reach; s *= 1.4142135623730951) {
		f.sigma.push_back(s);
	}
	const size_t k = f.sigma.size();
	std::vector<double> rs;
	for (double r = 1.0; r <= reach; r *= 1.05) {
		rs.push_back(r);
	}
	const double omega = (deg_per_px * PI / 180.0) * (deg_per_px * PI / 180.0);
	// the normal equations of the shares' misfit
	std::vector<double> ata(k * k, 0.0), atb(k, 0.0);
	for (const double r : rs) {
		const double want = cie_total(r * deg_per_px) * omega;
		std::vector<double> row(k);
		for (size_t i = 0; i < k; ++i) {
			const double s = f.sigma[i];
			row[i] = chem::portable::exp(-r * r / (2.0 * s * s)) / (2.0 * PI * s * s) / want;
		}
		for (size_t i = 0; i < k; ++i) {
			atb[i] += row[i];
			for (size_t j = 0; j < k; ++j) {
				ata[i * k + j] += row[i] * row[j];
			}
		}
	}
	// coordinate descent, each weight kept none negative
	f.weight.assign(k, 0.0);
	for (int sweep = 0; sweep < 4000; ++sweep) {
		double moved = 0.0;
		for (size_t i = 0; i < k; ++i) {
			double g = atb[i];
			for (size_t j = 0; j < k; ++j) {
				g -= ata[i * k + j] * f.weight[j];
			}
			const double now = std::max(0.0, f.weight[i] + g / ata[i * k + i]);
			moved = std::max(moved, std::abs(now - f.weight[i]) * f.sigma[i] * f.sigma[i]);
			f.weight[i] = now;
		}
		if (moved < 1e-12) {
			break;
		}
	}
	return f;
}

// one channel blurred by a Gaussian of `sigma` pixels (none outside the picture), separably, its kernel to 4 sigma
std::vector<double> blur(const std::vector<double> &in, int w, int h, double sigma) {
	const int reach = std::max(1, static_cast<int>(4.0 * sigma + 0.5));
	std::vector<double> kernel(static_cast<size_t>(2 * reach + 1));
	double sum = 0.0;
	for (int d = -reach; d <= reach; ++d) {
		kernel[static_cast<size_t>(d + reach)] = chem::portable::exp(-d * d / (2.0 * sigma * sigma));
		sum += kernel[static_cast<size_t>(d + reach)];
	}
	for (double &v : kernel) {
		v /= sum;
	}
	std::vector<double> across(in.size(), 0.0), out(in.size(), 0.0);
	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			const double v = in[ix(x, y, w)];
			if (v == 0.0) {
				continue;
			}
			for (int d = std::max(-reach, -x); d <= std::min(reach, w - 1 - x); ++d) {
				across[ix(x + d, y, w)] += v * kernel[static_cast<size_t>(d + reach)];
			}
		}
	}
	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			const double v = across[ix(x, y, w)];
			if (v == 0.0) {
				continue;
			}
			for (int d = std::max(-reach, -y); d <= std::min(reach, h - 1 - y); ++d) {
				out[ix(x, y + d, w)] += v * kernel[static_cast<size_t>(d + reach)];
			}
		}
	}
	return out;
}

} // namespace

double optics_eye_deg_per_px(double px_per_cm) {
	return px_per_cm > 0.0 ? 1.0 / px_per_cm / EYE_CM * 180.0 / PI : 0.0;
}

std::vector<double> optics_glare_veil(const std::vector<double> &rgb, int w, int h, double deg_per_px) {
	std::vector<double> veil(rgb.size(), 0.0);
	if (w <= 0 || h <= 0 || deg_per_px <= 0.0 || rgb.size() != static_cast<size_t>(w) * static_cast<size_t>(h) * 3) {
		return veil;
	}
	// the light past the display's white: past its brightest channel's 1, the colour scaled to it is shown, the rest is
	// its excess
	std::vector<double> excess[3];
	bool any = false;
	for (int c = 0; c < 3; ++c) {
		excess[c].assign(ix(0, h, w), 0.0);
	}
	for (size_t i = 0; i < ix(0, h, w); ++i) {
		const double b = std::max({ rgb[3 * i], rgb[3 * i + 1], rgb[3 * i + 2] });
		if (b > 1.0) {
			any = true;
			for (int c = 0; c < 3; ++c) {
				excess[c][i] = rgb[3 * i + static_cast<size_t>(c)] * (1.0 - 1.0 / b);
			}
		}
	}
	if (!any) {
		return veil;
	}
	const Fit f = fit(deg_per_px, std::sqrt(static_cast<double>(w) * w + static_cast<double>(h) * h));
	for (size_t k = 0; k < f.sigma.size(); ++k) {
		if (f.weight[k] <= 0.0) {
			continue;
		}
		// (a pyramid: a wide Gaussian on the picture taken down by a power of two, `down`, its pixels' means, its width
		// there 2 to 4 of them, less the spread the taking down and the bilinear taking up add)
		const double s = f.sigma[k];
		int down = 1;
		while (s / (2.0 * down) >= 2.0) {
			down *= 2;
		}
		const int lw = (w + down - 1) / down, lh = (h + down - 1) / down;
		const double spread = down > 1 ? (static_cast<double>(down) * down - 1.0) / 12.0 + static_cast<double>(down) * down / 6.0 : 0.0;
		const double ls = std::sqrt(std::max(s * s - spread, 0.25 * down * down)) / down;
		for (int c = 0; c < 3; ++c) {
			std::vector<double> small(ix(0, lh, lw), 0.0);
			for (int y = 0; y < h; ++y) {
				for (int x = 0; x < w; ++x) {
					small[ix(x / down, y / down, lw)] += excess[c][ix(x, y, w)];
				}
			}
			const std::vector<double> b = blur(small, lw, lh, ls);
			// taken up again (bilinear between the small pixels' middles; none outside), a small pixel's sum spread over its
			// down x down pixels
			const double share = f.weight[k] / (static_cast<double>(down) * down);
			for (int y = 0; y < h; ++y) {
				const double fy = (y + 0.5) / down - 0.5;
				const int y0 = static_cast<int>(fy + 1.0) - 1;
				const double ty = fy - y0;
				for (int x = 0; x < w; ++x) {
					const double fx = (x + 0.5) / down - 0.5;
					const int x0 = static_cast<int>(fx + 1.0) - 1;
					const double tx = fx - x0;
					const auto at = [&](int i, int j) { return i >= 0 && j >= 0 && i < lw && j < lh ? b[ix(i, j, lw)] : 0.0; };
					const double v = (1.0 - ty) * ((1.0 - tx) * at(x0, y0) + tx * at(x0 + 1, y0)) + ty * ((1.0 - tx) * at(x0, y0 + 1) + tx * at(x0 + 1, y0 + 1));
					veil[3 * ix(x, y, w) + static_cast<size_t>(c)] += share * v;
				}
			}
		}
	}
	return veil;
}

} // namespace lab
