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

// (Stage 1332) the pass's pyramid in one dimension (its steps are each a row's and a column's, so a light's veil about
// it is the product of two of these): what a level alone, weighted 1, gives at d pixels from a light of 1 at the finest,
// the mean over where the light lies in its level's pixel (each level a half of the one under it, taken by 1, 3, 3 and 1
// eighths of the four under a pixel, the bilinear taking up's reverse; blurred by the Gaussian's taps; taken up again
// bilinearly, none outside)
constexpr int LINE = 8192;
constexpr double FIELD_DEG = 30.0; // (Stage 1332) how far from a light its veil is drawn

std::vector<double> taps(double sigma, int reach) {
	std::vector<double> t(static_cast<size_t>(reach + 1));
	double sum = 0.0;
	for (int d = -reach; d <= reach; ++d) {
		sum += chem::portable::exp(-d * d / (2.0 * sigma * sigma));
	}
	for (int d = 0; d <= reach; ++d) {
		t[static_cast<size_t>(d)] = chem::portable::exp(-d * d / (2.0 * sigma * sigma)) / sum;
	}
	return t;
}

std::vector<double> level_line(int level, bool fine) {
	const std::vector<double> t = fine ? taps(OpticsGlare::FINE, OpticsGlare::FINE_REACH) : taps(OpticsGlare::SIGMA, OpticsGlare::REACH);
	const int reach = static_cast<int>(t.size()) - 1;
	std::vector<double> mean(LINE, 0.0);
	const int places = std::min(1 << level, 32), step = (1 << level) / places;
	for (int p = 0; p < places; ++p) {
		const int at = LINE / 2 + p * step;
		std::vector<std::vector<double>> d(1, std::vector<double>(LINE, 0.0));
		d[0][static_cast<size_t>(at)] = 1.0;
		for (int l = 1; l <= level; ++l) {
			const std::vector<double> &under = d.back();
			std::vector<double> next((under.size() + 1) / 2, 0.0);
			const auto at_under = [&](int i) { return i >= 0 && i < static_cast<int>(under.size()) ? under[static_cast<size_t>(i)] : 0.0; };
			for (int i = 0; i < static_cast<int>(next.size()); ++i) {
				next[static_cast<size_t>(i)] = (at_under(2 * i - 1) + 3.0 * at_under(2 * i) + 3.0 * at_under(2 * i + 1) + at_under(2 * i + 2)) / 8.0;
			}
			d.push_back(next);
		}
		const std::vector<double> &top = d.back();
		std::vector<double> u(top.size(), 0.0);
		for (int i = 0; i < static_cast<int>(top.size()); ++i) {
			for (int k = -reach; k <= reach; ++k) {
				const int j = i + k;
				if (j >= 0 && j < static_cast<int>(top.size())) {
					u[static_cast<size_t>(i)] += top[static_cast<size_t>(j)] * t[static_cast<size_t>(k < 0 ? -k : k)];
				}
			}
		}
		for (int l = level - 1; l >= 0; --l) {
			std::vector<double> fine_u(d[static_cast<size_t>(l)].size(), 0.0);
			for (int x = 0; x < static_cast<int>(fine_u.size()); ++x) {
				const double f = (x + 0.5) * 0.5 - 0.5;
				const int x0 = static_cast<int>(f + 1.0) - 1;
				const double tx = f - x0;
				const auto at_u = [&](int i) { return i >= 0 && i < static_cast<int>(u.size()) ? u[static_cast<size_t>(i)] : 0.0; };
				fine_u[static_cast<size_t>(x)] = (1.0 - tx) * at_u(x0) + tx * at_u(x0 + 1);
			}
			u = fine_u;
		}
		for (int i = 0; i < LINE; ++i) {
			const int k = i - at + LINE / 2;
			if (k >= 0 && k < LINE) {
				mean[static_cast<size_t>(k)] += u[static_cast<size_t>(i)] / places;
			}
		}
	}
	return mean;
}

// each level's line, and the finest's narrower Gaussian's last (made once)
const std::vector<std::vector<double>> &lines() {
	static const std::vector<std::vector<double>> all = [] {
		std::vector<std::vector<double>> l;
		for (int k = 0; k < OpticsGlare::MOST; ++k) {
			l.push_back(level_line(k, false));
		}
		l.push_back(level_line(0, true));
		return l;
	}();
	return all;
}

} // namespace

OpticsGlare optics_glare_fit(double deg_per_px, int w, int h) {
	OpticsGlare g;
	if (w <= 0 || h <= 0 || !(deg_per_px > 0.0)) {
		return g;
	}
	// (simplifications.json "display_glare") the veil drawn as far as the picture's diagonal or FIELD_DEG, the nearer:
	// levels until the coarsest's Gaussian reaches it in three of its widths
	const double reach = std::sqrt(static_cast<double>(w) * w + static_cast<double>(h) * h);
	const double field = std::min(reach, FIELD_DEG / deg_per_px);
	int levels = 1;
	while (levels < OpticsGlare::MOST && 3.0 * OpticsGlare::SIGMA * static_cast<double>(1 << (levels - 1)) < field) {
		++levels;
	}
	g.levels = levels;
	g.deg_per_px = deg_per_px;
	// the reference's veil of a light, its sum of Gaussians (fitted to the picture's diagonal, as it draws it), at radii
	// of 1 pixel to the field; each level's (and the finest's narrower Gaussian's) at the same radii along a row and along
	// a diagonal, in its share of it
	const Fit f = fit(deg_per_px, reach);
	const auto reference = [&](double r) {
		double sum = 0.0;
		for (size_t k = 0; k < f.sigma.size(); ++k) {
			sum += f.weight[k] * chem::portable::exp(-r * r / (2.0 * f.sigma[k] * f.sigma[k])) / (2.0 * PI * f.sigma[k] * f.sigma[k]);
		}
		return sum;
	};
	const std::vector<std::vector<double>> &line = lines();
	std::vector<int> basis;
	for (int k = 0; k < levels; ++k) {
		basis.push_back(k);
	}
	basis.push_back(OpticsGlare::MOST);
	const size_t n = basis.size();
	std::vector<double> ata(n * n, 0.0), atb(n, 0.0);
	for (double r = 1.0; r <= std::min(field, LINE / 2.0 - 1.0); r *= 1.1) {
		for (int diagonal = 0; diagonal < 2; ++diagonal) {
			const int dx = static_cast<int>(diagonal ? r / 1.4142135623730951 + 0.5 : r + 0.5), dy = diagonal ? dx : 0;
			const double want = reference(std::sqrt(static_cast<double>(dx) * dx + static_cast<double>(dy) * dy));
			if (!(want > 0.0) || dx < 1) {
				continue;
			}
			std::vector<double> row(n);
			for (size_t i = 0; i < n; ++i) {
				const std::vector<double> &l = line[static_cast<size_t>(basis[i] < OpticsGlare::MOST ? basis[i] : OpticsGlare::MOST)];
				row[i] = l[static_cast<size_t>(LINE / 2 + dx)] * l[static_cast<size_t>(LINE / 2 + dy)] / want;
			}
			for (size_t i = 0; i < n; ++i) {
				atb[i] += row[i];
				for (size_t j = 0; j < n; ++j) {
					ata[i * n + j] += row[i] * row[j];
				}
			}
		}
	}
	std::vector<double> wt(n, 0.0);
	for (int sweep = 0; sweep < 20000; ++sweep) {
		double moved = 0.0;
		for (size_t i = 0; i < n; ++i) {
			double g_i = atb[i];
			for (size_t j = 0; j < n; ++j) {
				g_i -= ata[i * n + j] * wt[j];
			}
			const double now = ata[i * n + i] > 0.0 ? std::max(0.0, wt[i] + g_i / ata[i * n + i]) : 0.0;
			moved = std::max(moved, std::abs(now - wt[i]));
			wt[i] = now;
		}
		if (moved < 1e-14) {
			break;
		}
	}
	for (size_t i = 0; i < n; ++i) {
		g.weight[basis[i]] = static_cast<float>(wt[i]);
	}
	return g;
}

void optics_glare_head(const OpticsGlare &glare, int w, int h, float head[OpticsGlare::HEAD]) {
	std::fill(head, head + OpticsGlare::HEAD, 0.0f);
	std::copy(glare.weight, glare.weight + OpticsGlare::MOST + 1, head);
	head[OpticsGlare::MOST + 1] = static_cast<float>(glare.levels);
	head[OpticsGlare::MOST + 2] = static_cast<float>(w);
	head[OpticsGlare::MOST + 3] = static_cast<float>(h);
	const std::vector<double> wide = taps(OpticsGlare::SIGMA, OpticsGlare::REACH), fine = taps(OpticsGlare::FINE, OpticsGlare::FINE_REACH);
	for (int d = 0; d <= OpticsGlare::REACH; ++d) {
		head[OpticsGlare::MOST + 4 + d] = static_cast<float>(wide[static_cast<size_t>(d)]);
	}
	for (int d = 0; d <= OpticsGlare::FINE_REACH; ++d) {
		head[OpticsGlare::MOST + 5 + OpticsGlare::REACH + d] = static_cast<float>(fine[static_cast<size_t>(d)]);
	}
}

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
