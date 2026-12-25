// The plumes' reader (T-SMELL-6, Stage 813; GAME_SPEC §12.5 "A mouth's gas at a point"; lab/gas_share.hpp).
#include "lab/gas_share.hpp"

#include "chem/math.hpp"
#include "lab/shimmer.hpp"
#include "lab/shimmer_data.hpp"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <cmath>

namespace lab::gas_share {

namespace pm = chem::portable;

namespace {

constexpr double PI = 3.14159265358979323846;

// smoothly nought at one: (1 - t^2)^2, its slope nought at both ends
double window(double t) {
	if (!(t < 1.0)) {
		return 0.0;
	}
	const double u = 1.0 - t * t;
	return u * u;
}

// (the room's dispersal) a weak source's steady near field in a still room's eddies: c = Q / (4 pi K r), its mouth's
// own gas at its mouth (Q / (Q + 4 pi K r)), giving way to the room's mean over `decay`
double dispersed(const Emitter &e, double r) {
	const Constants &c = constants();
	if (!(e.out_m3_s > 0.0) || !(c.eddy_m2_s > 0.0) || !(c.decay_m > 0.0)) {
		return 0.0;
	}
	return e.out_m3_s / (e.out_m3_s + 4.0 * PI * c.eddy_m2_s * r) * pm::exp(-r / c.decay_m) * window(r / (c.reach * c.decay_m));
}

// (the plume) the mean plume of what it sends (lab::plume, Heskestad's: a conserved share carried as its heat is),
// its axis up from its mouth or down from its foot: what leaves a second over the flux it is carried in there, the
// share's Gaussian as wide as the temperature's, the flux the speed's; faded where it is slower than the room's draughts
double plumed(const Emitter &e, double x, double y) {
	if (!(e.out_m3_s > 0.0) || e.plume_w == 0.0 || !(e.room_k > 0.0)) {
		return 0.0;
	}
	const bool rises = e.plume_w > 0.0;
	const double from_y = rises ? e.y : e.foot_y, from_x = rises ? e.x : e.foot_x;
	const double along = rises ? y - from_y : from_y - y;
	if (!(along > 0.0) || (!rises && y < e.floor_y)) {
		return 0.0;
	}
	const plume::Plume p{ std::fabs(e.plume_w), e.room_k };
	const double zeta0 = plume::zeta_for_radius(p, std::max(rises ? e.radius_m : e.foot_radius_m, 1e-4));
	if (!(zeta0 > 0.0)) {
		return 0.0;
	}
	const plume::Slice s = plume::at(p, zeta0 + along);
	const double b = plume::constants().ratio * s.radius_m, r = s.radius_m;
	const double speed = std::fabs(s.speed_m_s), draught = shimmer::constants().draught_m_s;
	if (!(r > 0.0) || !(speed > 0.0)) {
		return 0.0;
	}
	const double carried = PI * speed * r * r * b * b / (r * r + b * b);
	const double axis = std::min(1.0, e.out_m3_s / carried);
	const double across = (x - from_x) / r;
	const double fade = std::clamp(speed / draught - 1.0, 0.0, 1.0);
	return axis * pm::exp(-across * across) * fade;
}

} // namespace

const Constants &constants() {
	static const Constants c = [] {
		Constants o;
		const nlohmann::json j = nlohmann::json::parse(shimmer::SHIMMER_JSON).at("reader");
		o.eddy_m2_s = j.at("eddy_m2_s").get<double>();
		o.air_changes_h = j.at("air_changes_h").get<double>();
		o.decay_m = o.air_changes_h > 0.0 ? std::sqrt(o.eddy_m2_s / (o.air_changes_h / 3600.0)) : 0.0;
		o.reach = j.at("reach").get<double>();
		return o;
	}();
	return c;
}

double share(const Emitter &e, double x, double y) {
	const double r = pm::hypot(x - e.x, y - e.y);
	return std::clamp(std::max(dispersed(e, r), plumed(e, x, y)), 0.0, 1.0);
}

double pool_share(const Emitter &e, double x, double y) {
	if (!(e.pool_share > 0.0) || !(e.pool_radius_m > 0.0) || !(e.pool_depth_m > 0.0) || y < e.floor_y) {
		return 0.0;
	}
	// (its layer: its share to its radius, falling off over its depth beyond it and above it)
	const double out = std::max(std::fabs(x - e.pool_x) - e.pool_radius_m, 0.0) / std::max(e.pool_depth_m, 1e-3);
	const double up = (y - e.floor_y) / e.pool_depth_m;
	return std::clamp(e.pool_share * pm::exp(-out * out - up * up), 0.0, 1.0);
}

void fractions_at(std::span<const double> room, std::span<const Emitter> emitters, double x, double y, double radius_m, std::vector<double> &out) {
	out.assign(room.begin(), room.end());
	// (a disc's mean: its centre and six about it at two thirds of its radius, equal weights; the point alone at none)
	constexpr int AROUND = 6;
	const int n = radius_m > 0.0 ? AROUND + 1 : 1;
	for (int k = 0; k < n; ++k) {
		const double a = 2.0 * PI * static_cast<double>(k - 1) / AROUND;
		const double px = k == 0 ? x : x + (2.0 / 3.0) * radius_m * pm::cos(a), py = k == 0 ? y : y + (2.0 / 3.0) * radius_m * pm::sin(a);
		for (const Emitter &e : emitters) {
			const double s = share(e, px, py), sp = pool_share(e, px, py);
			for (const auto &[species, ex] : e.excess) {
				if (s > 0.0 && species >= 0 && static_cast<size_t>(species) < out.size()) {
					out[static_cast<size_t>(species)] += s * ex / n;
				}
			}
			for (const auto &[species, ex] : e.pool_excess) {
				if (sp > 0.0 && species >= 0 && static_cast<size_t>(species) < out.size()) {
					out[static_cast<size_t>(species)] += sp * ex / n;
				}
			}
		}
	}
	for (double &f : out) {
		f = std::clamp(f, 0.0, 1.0);
	}
}

} // namespace lab::gas_share
