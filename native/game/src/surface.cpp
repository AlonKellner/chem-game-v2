// A liquid's surface as a shape (GAME_SPEC §11, Stage 165): lab/surface.hpp.
#include "lab/surface.hpp"
#include "chem/math.hpp"

#include "lab/surface_data.hpp"

#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>

namespace lab::surface {

namespace {

constexpr double PI = 3.14159265358979323846;

// Gauss-Legendre, 4 points on [-1, 1]
constexpr double GX[4] = { -0.8611363115940526, -0.3399810435848563, 0.3399810435848563, 0.8611363115940526 };
constexpr double GW[4] = { 0.3478548451374538, 0.6521451548625461, 0.6521451548625461, 0.3478548451374538 };

// an inclination under this is none: the surface is level to its edge
constexpr double LEVEL = 1e-9;

constexpr double G = chem::STANDARD_GRAVITY; // m/s^2 (Stage 420: one constant)

// each liquid's advancing angle with dry glass, as its cosine, by its species' name
const std::map<std::string, double, std::less<>> &dry() {
	static const std::map<std::string, double, std::less<>> made = [] {
		std::map<std::string, double, std::less<>> out;
		const nlohmann::json j = nlohmann::json::parse(SURFACE_JSON);
		for (const auto &[name, degrees] : j.at("dry_glass_deg").items()) {
			out[name] = chem::portable::cos(degrees.get<double>() * PI / 180.0);
		}
		return out;
	}();
	return made;
}

// (Stage 350) Hu and Larson's coefficients of a sessile drop's evaporation: a theta^2 + b
struct Sessile {
	double angle_squared = 0.0, flat = 0.0;
};
const Sessile &sessile() {
	static const Sessile made = [] {
		const nlohmann::json j = nlohmann::json::parse(SURFACE_JSON).at("sessile_evaporation");
		return Sessile{ j.at("angle_squared").get<double>(), j.at("flat").get<double>() };
	}();
	return made;
}

} // namespace

double sessile_rate(double radius, double theta, double diffusivity, double excess) {
	if (!(radius > 0.0) || !(diffusivity > 0.0)) {
		return 0.0;
	}
	const double angle = std::min(std::max(theta, 0.0), 0.5 * PI);
	return PI * radius * diffusivity * excess * (sessile().angle_squared * angle * angle + sessile().flat);
}

double cap_angle(double radius, double height) {
	return radius > 0.0 && height > 0.0 ? 2.0 * chem::portable::atan(height / radius) : 0.0;
}

Liquid of(const chem::SpeciesTable &table, const chem::CellState &cell, double kelvin) {
	Liquid out;
	const double tension = chem::cell_liquid_tension(table, cell, kelvin);
	double density = 0.0;
	if (!(tension > 0.0) || !chem::liquid_density(table, cell, kelvin, density) || !(density > 0.0)) {
		return out;
	}
	out.length = std::sqrt(tension / (density * G)) * 100.0;
	out.wall_cos = std::min(std::max(chem::cell_liquid_wetting(table, cell, kelvin) / tension, -1.0), 1.0);
	// its angle with dry glass: each liquid's own, by its volume and its tension, as the core's mean of the wetted
	double pull = 0.0, whole = 0.0;
	const std::span<const chem::SpeciesDef> species = table.all_species();
	const std::vector<chem::LiquidDef> &liquids = table.solution().liquids;
	for (size_t i = cell.amount.first(); i < cell.amount.size() && i < species.size(); i = cell.amount.after(i)) {
		const chem::SpeciesDef &def = species[i];
		if (cell.amount[i] <= 0 || def.phase != chem::Phase::Liquid) {
			continue;
		}
		const double weight = static_cast<double>(cell.amount[i]) * chem::molar_volume_at(table, def, kelvin) * chem::liquid_tension(table, def.liquid, kelvin);
		const auto own = dry().find(def.id);
		// (water is liquid 0 and wets clean glass; the others are the table's, from liquid 1)
		const double wetted = def.liquid >= 1 && static_cast<size_t>(def.liquid) <= liquids.size() ? liquids[static_cast<size_t>(def.liquid) - 1].contact_cos : 1.0;
		pull += weight * (own != dry().end() ? own->second : wetted);
		whole += weight;
	}
	out.dry_cos = !table.solution().capillarity ? 0.0 : whole > 0.0 ? std::min(std::max(pull / whole, -1.0), 1.0) : out.wall_cos; // (Stage 370, V3: square to the glass)
	return out;
}

double edge_height(double length, double slope, double contact_cos) {
	const double psi = slope - chem::portable::acos(std::min(std::max(contact_cos, -1.0), 1.0));
	const double high = length * std::sqrt(std::max(2.0 * (1.0 - chem::portable::cos(psi)), 0.0));
	return psi < 0.0 ? -high : high;
}

double puddle(const Liquid &liquid) {
	return -edge_height(liquid.length, 0.0, liquid.dry_cos);
}

double Arc::radius() const {
	return height != 0.0 ? (width * width + height * height) / (2.0 * std::fabs(height)) : 0.0;
}

double Arc::over(double from_edge) const {
	if (height == 0.0 || from_edge >= width) {
		return 0.0;
	}
	const double r = radius(), u = width - std::max(from_edge, 0.0);
	const double high = r - std::sqrt(std::max(r * r - u * u, 0.0));
	return height < 0.0 ? -high : high;
}

// (u from where it meets the level: over = r - sqrt(r^2 - u^2), u from 0 to the width. With b the angle the arc
// turns through, sin b = w / r: the area r^2 (sin b - sin 2b / 4 - b / 2), b^3 / 6 - 7 b^5 / 120 for a small b, where
// the difference of the whole forms loses every digit: Stage 215, an edge nearly level spiked a volume by a tenth of
// a millilitre)
namespace {
constexpr double SMALL_TURN = 2e-2;
} // namespace

double Arc::area() const {
	if (height == 0.0 || !(width > 0.0)) {
		return 0.0;
	}
	const double r = radius(), w = width;
	const double b = chem::portable::asin(std::min(w / r, 1.0));
	const double a = b < SMALL_TURN ? r * r * (b * b * b / 6.0 - 7.0 * b * b * b * b * b / 120.0) : r * r * (chem::portable::sin(b) - 0.25 * chem::portable::sin(2.0 * b) - 0.5 * b);
	return height < 0.0 ? -a : a;
}

double Arc::moment() const {
	if (height == 0.0 || !(width > 0.0)) {
		return 0.0;
	}
	const double r = radius(), w = width;
	// the integral of u * over: r w^2 / 2 - (r^3 - root^3) / 3 (w^4 / 8r + w^6 / 48r^3 for a small turn); from_edge = w - u
	double by_u = 0.0;
	if (w < SMALL_TURN * r) {
		by_u = w * w * w * w / (8.0 * r) + w * w * w * w * w * w / (48.0 * r * r * r);
	} else {
		const double root = std::sqrt(std::max(r * r - w * w, 0.0));
		by_u = 0.5 * r * w * w - (r * r * r - root * root * root) / 3.0;
	}
	const double m = w * std::fabs(area()) - by_u;
	return height < 0.0 ? -m : m;
}

Arc arc(double length, double slope, double contact_cos, double room) {
	Arc out;
	const double psi = slope - chem::portable::acos(std::min(std::max(contact_cos, -1.0), 1.0));
	const double drawn = std::min(std::fabs(psi), 0.5 * PI);
	if (!(length > 0.0) || !(room > 0.0)) {
		return out;
	}
	if (drawn < LEVEL) {
		// (Stage 226) no height, and as wide as the arcs about it are: 2 l cos(psi / 2) at every inclination, so a
		// floor turned a little from level does not take its edge from nothing to that width at once
		out.width = std::min(2.0 * length, room);
		return out;
	}
	const double high = std::fabs(edge_height(length, slope, contact_cos));
	const double versed = 1.0 - chem::portable::cos(drawn);
	double r = high / versed;
	out.width = r * chem::portable::sin(drawn);
	out.height = high;
	if (out.width > room) {
		out.width = room;
		r = room / chem::portable::sin(drawn);
		out.height = r * versed;
	}
	if (psi < 0.0) {
		out.height = -out.height;
	}
	return out;
}

Arc between(const Arc &a, const Arc &b, double share) {
	return Arc{ a.height + (b.height - a.height) * share, a.width + (b.width - a.width) * share };
}

double band(const Arc &lo, const Arc &hi, double across, double deep) {
	if (!(across > 0.0) || !(deep > 0.0) || (lo.height == 0.0 && hi.height == 0.0)) {
		return 0.0;
	}
	if (lo.height == hi.height && lo.width == hi.width) {
		// (Stage 215) one arc all round: the sum below of a constant, in closed form
		return 2.0 * PI * deep * (lo.area() - lo.moment() / across);
	}
	// an element of the ellipse is deep (1 - x / across) dx dphi, x from the edge; around half of it, twice
	constexpr int STRETCHES = 6;
	double sum = 0.0;
	for (int k = 0; k < STRETCHES; ++k) {
		for (int g = 0; g < 4; ++g) {
			const double phi = PI * (k + 0.5 + 0.5 * GX[g]) / STRETCHES;
			const Arc at = between(lo, hi, 0.5 * (1.0 + chem::portable::cos(phi)));
			sum += GW[g] * 0.5 * PI / STRETCHES * (at.area() - at.moment() / across);
		}
	}
	return 2.0 * deep * sum;
}

double over(const Arc &lo, const Arc &hi, double across, double along, double into) {
	const double q = chem::portable::hypot(along, into);
	if (q <= 0.0) {
		return between(lo, hi, 0.5).over(across);
	}
	return between(lo, hi, 0.5 * (1.0 + along / q)).over((1.0 - std::min(q, 1.0)) * across);
}

double pool_volume(const Liquid &liquid, double radius) {
	if (!(radius > 0.0)) {
		return 0.0;
	}
	const Arc edge = arc(liquid.length, 0.0, liquid.dry_cos, radius);
	return PI * radius * radius * -edge.height + band(edge, edge, radius, radius);
}

Pool pool(const Liquid &liquid, double cm3) {
	Pool out;
	if (!(cm3 > 0.0) || !(puddle(liquid) > 0.0)) {
		return out;
	}
	// what it holds rises with its radius: doubled until it holds enough, then halved
	double lo = 0.0, hi = liquid.length;
	for (int i = 0; i < 60 && pool_volume(liquid, hi) < cm3; ++i) {
		lo = hi;
		hi *= 2.0;
	}
	for (int i = 0; i < 100 && hi - lo > 1e-14 * hi; ++i) {
		const double mid = 0.5 * (lo + hi);
		(pool_volume(liquid, mid) < cm3 ? lo : hi) = mid;
	}
	out.any = true;
	out.radius = 0.5 * (lo + hi);
	out.edge = arc(liquid.length, 0.0, liquid.dry_cos, out.radius);
	out.thickness = -out.edge.height;
	return out;
}

Brim brim(const Liquid &liquid, double radius) {
	Brim out;
	if (!(liquid.length > 0.0) || !(radius > 0.0)) {
		return out;
	}
	// a puddle on the mouth's disc whose edge leaves it at theta + 90 degrees (no more than overhanging it wholly)
	Liquid edge = liquid;
	edge.dry_cos = chem::portable::cos(std::min(chem::portable::acos(std::min(std::max(liquid.wall_cos, -1.0), 1.0)) + 0.5 * PI, PI));
	out.volume = std::max(pool_volume(edge, radius), 0.0);
	out.height = std::max(-arc(edge.length, 0.0, edge.dry_cos, radius).height, 0.0);
	return out;
}

} // namespace lab::surface
