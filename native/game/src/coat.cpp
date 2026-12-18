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
			if (c.ring != k || !((kind == Kind::Film ? c.g : c.cm3) > 0.0)) {
				continue;
			}
			const double area = std::max(c.outside ? r.outside_cm2 : r.inside_cm2, 1e-6);
			if (kind == Kind::Film) {
				out.covered = film_depth(c.g / area * 1e4);
				out.size = FILM_CM;
				out.stop = 1.0 - chem::portable::exp(-FILM_ASLANT * out.covered);
				out.mean_stop = 1.0 - chem::portable::exp(-out.covered);
			} else if (kind == Kind::Drops) {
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

double film_depth(double g_m2) {
	return std::clamp(SOOT_M2_G * g_m2, 0.0, FILM_DEPTH);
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

void place_block(std::vector<float> &b, const Placed &p) {
	const auto f = [](double v) { return static_cast<float>(v); };
	b[4] = f(p.axis_x);
	b[5] = f(p.foot_y);
	b[6] = f(p.px_cm);
	b[8] = f(p.pivot_x);
	b[9] = f(p.pivot_y);
	b[10] = f(p.cos_turn);
	b[11] = f(p.sin_turn);
}

constexpr size_t HEAD = static_cast<size_t>(HEAD_VECS) * 4, RING = static_cast<size_t>(RING_VECS) * 4;

// whether a block's head (all but its rings) can be told from another's
static bool head_apart(const std::vector<float> &was, const std::vector<float> &now, double px_cm) {
	for (size_t k = 0; k < HEAD; ++k) {
		if (k == EDGE ? std::fabs(static_cast<double>(now[k]) - static_cast<double>(was[k])) * px_cm >= HELD_PX || (now[k] > 0.0f) != (was[k] > 0.0f) : now[k] != was[k]) {
			return true;
		}
	}
	return false;
}

// and how far a ring is from what it was, in shares of what can be told (1: it can be)
static double ring_moved(const float *was, const float *now, float kind, double px_cm) {
	constexpr double ALL = 1.0e30;
	if (!std::equal(was, was + 4, now)) {
		return ALL;
	}
	const auto apart = [&](size_t k) { return std::fabs(static_cast<double>(now[k]) - static_cast<double>(was[k])); };
	// the cube root of the light through it, as lightness is
	const auto through = [](double stopped) { return chem::portable::cbrt(std::clamp(1.0 - stopped, 0.0, 1.0)); };
	const double size = std::max(HELD_SIZE * static_cast<double>(was[4]), HELD_PX / std::max(px_cm, 1.0e-12));
	// (Stage 538) a film is seen by what it stops alone, aslant and straight, told as a mist's is: a black one's depth (5)
	// may grow unseen
	if (kind > 2.5f) {
		return (now[5] > 0.0f) != (was[5] > 0.0f) ? ALL : std::max(std::fabs(through(static_cast<double>(now[6])) - through(static_cast<double>(was[6]))), std::fabs(through(static_cast<double>(now[7])) - through(static_cast<double>(was[7])))) / HELD_LIGHT;
	}
	if (kind > 1.5f) {
		// (Stage 568) Frost: by the light through its mean, and by how far its crystals' arms reach (FROST_ARM_SHARE of its layer).
		// Its optical depth told by a hundredth, as a share is, had each ring drawn anew every few steps of the lab, at a third
		// of what can be told, and every ray that crosses it traced again
		const double reach = std::max(HELD_SIZE * static_cast<double>(was[4]), HELD_PX / (FROST_ARM_SHARE * std::max(px_cm, 1.0e-12)));
		return (now[5] > 0.0f) != (was[5] > 0.0f) ? ALL : std::max(apart(4) / std::max(reach, 1.0e-30), std::fabs(through(static_cast<double>(now[7])) - through(static_cast<double>(was[7]))) / HELD_LIGHT);
	}
	// (Stage 441) Drops all under half a pixel are drawn as their mean, what they cover times what they stop of it (the pass's
	// coat_drops): as larger drops that stop less each cover more of the glass, that moves by less than either
	if (static_cast<double>(std::max(was[4], now[4])) * px_cm < MIST_PX) {
		const auto mist = [&](const float *ring) { return through(static_cast<double>(ring[5]) * static_cast<double>(ring[6])); };
		return (now[5] > 0.0f) != (was[5] > 0.0f) ? ALL : std::fabs(mist(now) - mist(was)) / HELD_LIGHT;
	}
	return std::max({ apart(4) / std::max(size, 1.0e-30), apart(5) / HELD_SHARE, apart(6) / HELD_SHARE, apart(7) / HELD_SHARE });
}

std::vector<float> held(const std::vector<float> &was, std::vector<float> now, double px_cm) {
	if (was.size() != now.size() || now.size() < HEAD || head_apart(was, now, px_cm)) {
		return now;
	}
	std::copy(was.begin(), was.begin() + static_cast<std::ptrdiff_t>(HEAD), now.begin());
	// (Stage 568) where one ring can be told, those half as far are drawn anew with it: rings that grow alike, each in its own
	// step, had the rays through the whole coat traced again at each
	const auto moved = [&](size_t at) { return ring_moved(&was[at], &now[at], now[0], px_cm); };
	double most = 0.0;
	for (size_t at = HEAD; at + RING <= now.size(); at += RING) {
		most = std::max(most, moved(at));
	}
	for (size_t at = HEAD; at + RING <= now.size(); at += RING) {
		if (most <= 1.0 || moved(at) <= 0.5) {
			std::copy(was.begin() + static_cast<std::ptrdiff_t>(at), was.begin() + static_cast<std::ptrdiff_t>(at + RING), now.begin() + static_cast<std::ptrdiff_t>(at));
		}
	}
	return now;
}

std::vector<float> taken(const std::vector<float> &was, std::vector<float> now, double px_cm, double screen_ms, double &taken_ms) {
	std::vector<float> drawn = held(was, std::move(now), px_cm);
	if (drawn == was) {
		return drawn;
	}
	const bool another = was.size() != drawn.size() || was.size() < HEAD || !std::equal(was.begin(), was.begin() + static_cast<std::ptrdiff_t>(HEAD), drawn.begin());
	if (!another && screen_ms - taken_ms < TAKEN_EVERY_MS) {
		return was;
	}
	taken_ms = screen_ms;
	return drawn;
}

bool changed(const std::vector<float> &was, const std::vector<float> &now, double &from, double &to) {
	if (was.size() != now.size() || now.size() < HEAD || !std::equal(now.begin(), now.begin() + static_cast<std::ptrdiff_t>(HEAD), was.begin()) || now[10] != 1.0f || now[11] != 0.0f) {
		return false;
	}
	from = 1.0e30;
	to = -1.0e30;
	const size_t rings = (now.size() - HEAD) / RING;
	const auto middle = [&](size_t k) { return 0.5 * (static_cast<double>(now[HEAD + k * RING]) + static_cast<double>(now[HEAD + k * RING + 1])); };
	for (size_t k = 0; k < rings; ++k) {
		const float *a = &was[HEAD + k * RING], *b = &now[HEAD + k * RING];
		if (std::equal(a, a + RING, b)) {
			continue;
		}
		if (!std::equal(a, a + 4, b)) {
			return false;
		}
		const double past = 2.0 * static_cast<double>(std::max(a[4], b[4]));
		from = std::min(from, (k > 0 ? middle(k - 1) : static_cast<double>(b[0])) - past);
		to = std::max(to, (k + 1 < rings ? middle(k + 1) : static_cast<double>(b[1])) + past);
	}
	return to > from;
}

bool heights(const std::vector<float> &b, double &lo, double &hi) {
	lo = 1.0e30;
	hi = -1.0e30;
	const size_t rings = b.size() > HEAD ? (b.size() - HEAD) / RING : 0;
	const auto ring = [&](size_t k) { return &b[HEAD + k * RING]; };
	const auto middle = [&](size_t k) { return 0.5 * (static_cast<double>(ring(k)[0]) + static_cast<double>(ring(k)[1])); };
	for (size_t k = 0; k < rings; ++k) {
		if (!(ring(k)[4] > 0.0f && ring(k)[5] > 0.0f)) {
			continue;
		}
		// (what lies on a ring passes to its neighbours' middles, coat_face; and a drop there reaches its radius past it)
		const double wide = static_cast<double>(ring(k)[4]);
		// (to the far ends of its neighbours: a box that stands as the drops grow)
		lo = std::min(lo, k > 0 ? std::min(static_cast<double>(ring(k - 1)[0]), middle(k - 1) - wide) : static_cast<double>(ring(k)[0]));
		hi = std::max(hi, k + 1 < rings ? std::max(static_cast<double>(ring(k + 1)[1]), middle(k + 1) + wide) : static_cast<double>(ring(k)[1]));
	}
	lo = std::max(lo, static_cast<double>(b[7]));
	if (hi > lo) {
		return true;
	}
	lo = hi = 0.0;
	return false;
}

std::vector<float> block(const Texture &t, const Placed &p) {
	std::vector<float> b(static_cast<size_t>(HEAD_VECS + RING_VECS * static_cast<int>(t.rings.size())) * 4, 0.0f);
	const auto f = [](double v) { return static_cast<float>(v); };
	b[0] = static_cast<float>(static_cast<int>(t.kind));
	b[1] = static_cast<float>(t.rings.size());
	b[2] = static_cast<float>(t.seed);
	b[3] = t.outside ? 1.0f : -1.0f;
	b[7] = f(t.above);
	place_block(b, p);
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
