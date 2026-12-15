// A coat on a vessel's glass drawn as a texture (GAME_SPEC §11 "Deposits", Stage 441): lab/coat.hpp.
#include "lab/coat.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>

namespace lab::coat {

Texture of(const glass::Vessel &g, const std::vector<walls::Ring> &rings, const std::vector<print::Coat> &coats, Kind kind, uint32_t seed,
		double above, double index, double clear) {
	Texture t;
	t.kind = kind;
	t.outside = coats.empty() || coats.front().outside;
	t.seed = (seed ^ (t.outside ? 0u : 0x9E3779u)) & 0xFFFFFFu; // (a float holds it exactly; its inside's not its outside's)
	t.index = index;
	t.clear = clear;
	t.above = t.outside ? 0.0 : std::max(above, 0.0);
	double cos_theta = 1.0;
	for (const print::Coat &c : coats) {
		cos_theta = c.liquid ? c.cos_theta : cos_theta;
	}
	t.sin_theta = std::sqrt(std::max(1.0 - cos_theta * cos_theta, 0.0));
	t.eps = walls::dew_coverage(cos_theta);
	const auto radius = [&](double y) { return std::max(t.outside ? g.radius_outside(y) : g.radius_inside(y), 0.0); };
	for (size_t k = 0; k < rings.size(); ++k) {
		const walls::Ring &r = rings[k];
		Ring out;
		out.from = r.floor ? 0.0 : r.from;
		out.to = std::max(r.to, out.from + 1e-6);
		out.r_from = radius(out.from);
		out.r_to = radius(out.to);
		for (const print::Coat &c : coats) {
			if (c.ring != k || !(c.cm3 > 0.0)) {
				continue;
			}
			const double area = std::max(c.outside ? r.outside_cm2 : r.inside_cm2, 1e-6);
			if (kind == Kind::Drops) {
				// (as print::deposit's drops were: their depth, the share covered, their mean radius, what one stops)
				const double h = c.cm3 / area;
				const double covered = t.eps * (1.0 - chem::portable::exp(-h / print::DEW_FILM_CM));
				if (covered > 0.0) {
					out.covered = covered;
					out.size = walls::dew_radius_m(h * 0.01, cos_theta) * 100.0 * t.eps / covered;
					out.stop = print::DEW_STOP_BEAD + (print::DEW_STOP_MIST - print::DEW_STOP_BEAD) * print::DEW_MIST_CM / (print::DEW_MIST_CM + out.size);
				}
			} else {
				const double g_m2 = c.cm3 * ICE_G_CM3 / area * 1e4;
				out.size = frost_layer_cm(g_m2);
				out.covered = frost_tau(g_m2);
				out.mean_stop = frost_stop(out.size, out.covered);
			}
		}
		t.rings.push_back(out);
	}
	return t;
}

double frost_layer_cm(double g_m2) {
	return g_m2 > 0.0 ? FROST_LAYER_CM * std::sqrt(g_m2) : 0.0;
}

double frost_tau(double g_m2) {
	return g_m2 > 0.0 ? 1.5 * (g_m2 * 1e-4) / (ICE_G_CM3 * FROST_GRAIN_CM) : 0.0;
}

double frost_stop(double layer_cm, double tau) {
	if (!(layer_cm > 0.0) || !(tau > 0.0)) {
		return 0.0;
	}
	// (its octave's cell: the layer from one to two of them; the shader's floor(log2))
	double cell = FROST_BASE_CM;
	while (cell * 2.0 <= layer_cm) {
		cell *= 2.0;
	}
	const double f = layer_cm > FROST_BASE_CM ? std::clamp(chem::portable::log(layer_cm / cell) / chem::portable::log(2.0), 0.0, 1.0) : 0.0, arm = FROST_ARM_SHARE * layer_cm / cell;
	const double c = 1.0 - chem::portable::exp(-(0.25 + 0.75 * (1.0 - f)) * FROST_AREA * arm * arm);
	const double on = tau * std::min(FROST_GAIN, 1.0 / std::max(c, 1e-6)), off = c < 1.0 ? std::max(tau - c * on, 0.0) / (1.0 - c) : 0.0;
	return c * (1.0 - chem::portable::exp(-on)) + (1.0 - c) * (1.0 - chem::portable::exp(-off));
}

std::vector<float> block(const Texture &t, const Placed &p) {
	std::vector<float> b(static_cast<size_t>(HEAD_VECS + RING_VECS * static_cast<int>(t.rings.size())) * 4, 0.0f);
	const auto f = [](double v) { return static_cast<float>(v); };
	b[0] = static_cast<float>(static_cast<int>(t.kind));
	b[1] = static_cast<float>(t.rings.size());
	b[2] = static_cast<float>(t.seed);
	b[3] = t.outside ? 1.0f : -1.0f;
	b[4] = f(p.axis_x);
	b[5] = f(p.foot_y);
	b[6] = f(p.px_cm);
	b[7] = f(t.above);
	b[8] = f(p.pivot_x);
	b[9] = f(p.pivot_y);
	b[10] = f(p.cos_turn);
	b[11] = f(p.sin_turn);
	b[12] = f(t.index);
	b[13] = f(t.clear);
	b[14] = f(t.sin_theta);
	b[15] = f(t.eps);
	for (size_t k = 0; k < t.rings.size(); ++k) {
		const Ring &r = t.rings[k];
		float *at = &b[(HEAD_VECS + RING_VECS * k) * 4];
		at[0] = f(r.from);
		at[1] = f(r.to);
		at[2] = f(r.r_from);
		at[3] = f(r.r_to);
		at[4] = f(r.size);
		at[5] = f(r.covered);
		at[6] = f(r.stop);
		at[7] = f(r.mean_stop);
	}
	return b;
}

void move_block(std::vector<float> &b, float scale, float ox, float oy) {
	if (b.size() < static_cast<size_t>(HEAD_VECS) * 4) {
		return;
	}
	b[4] = ox + scale * b[4];
	b[5] = oy + scale * b[5];
	b[6] = scale * b[6];
	b[8] = ox + scale * b[8];
	b[9] = oy + scale * b[9];
}

} // namespace lab::coat
