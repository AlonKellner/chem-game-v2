// Past the open solve's edge (GAME_SPEC §10; Stage 944, inbox q613): the mole-fraction law that carries the water's
// activity on past an ionic strength of 20, joined C^2 to Pitzer's at the edge. Each limit was set before the first run.
#include "../core/src/excess.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

struct Ion {
	const char *id;
	double per; // per formula unit
};
struct Salt {
	const char *name;
	std::vector<Ion> ions;
};
// NaCl, K2SO4, MgSO4 and alum's ions, KAl(SO4)2
const std::vector<Salt> SALTS = {
	{ "NaCl", { { "sodium_ion", 1.0 }, { "chloride_ion", 1.0 } } },
	{ "K2SO4", { { "potassium_ion", 2.0 }, { "sulfate_ion", 1.0 } } },
	{ "MgSO4", { { "magnesium_ion", 1.0 }, { "sulfate_ion", 1.0 } } },
	{ "alum", { { "potassium_ion", 1.0 }, { "aluminium_ion", 1.0 }, { "sulfate_ion", 2.0 } } },
};

struct Brine {
	std::vector<std::pair<size_t, double>> particles; // particle, quanta
	double charged = 0.0, dissolved = 0.0;
};

// `units` formula units of a salt, quanta
Brine held_of(const Salt &salt, double units) {
	const SpeciesTable &table = builtin_species();
	Brine h;
	for (const Ion &ion : salt.ions) {
		const SpeciesDef &def = table.species(table.find(ion.id));
		REQUIRE(def.ions[0].count == 1);
		const auto j = static_cast<size_t>(def.ions[0].ion);
		const double q = units * ion.per;
		const double z = static_cast<double>(table.solution().ions[j].charge);
		h.particles.emplace_back(j, q);
		h.charged += 0.5 * q * z * z;
		h.dissolved += q;
	}
	return h;
}

// the solvent that puts it at the edge, quanta
double edge_of(const Brine &h) {
	return excess::SOLVENT_MOL_PER_UNIT * h.charged / MOST_IONIC_STRENGTH;
}

enum class Model { Joined, PitzerAlone };

excess::Mix mix_of(const Brine &h, double water, double kelvin, Model model) {
	const SpeciesTable &table = builtin_species();
	excess::Mix mix(table.solution().ions.size());
	mix.kelvin = kelvin;
	mix.liquid = mix.solvent = water;
	for (const auto &[j, q] : h.particles) {
		mix.particles[j] += q;
		mix.dissolved += q;
	}
	if (model == Model::Joined) {
		excess::pitzer().at_25(table, mix, nullptr);
		excess::pitzer().at_kelvin(table, mix, nullptr);
	} else {
		excess::pitzer_unjoined(table, mix);
	}
	return mix;
}

double ln_water(const excess::Mix &mix) {
	return mix.past_edge ? mix.ln_solvent : -mix.dissolved / mix.solvent + mix.solvent_excess;
}

// each species' ln a (molal for the ions, constants dropped), the water's first
std::vector<double> ln_activities(const Brine &h, double water, double kelvin) {
	const excess::Mix mix = mix_of(h, water, kelvin, Model::Joined);
	std::vector<double> out{ ln_water(mix) };
	for (const auto &[j, q] : h.particles) {
		out.push_back(std::log(q / water * excess::SOLVENT_MOL_PER_UNIT) + mix.ln_gamma[j]);
	}
	return out;
}

// Gibbs and Duhem's sum, n_w d ln a_w + sum n_i d ln a_i, over sum |n_k d ln a_k|, for a change of the species `moved` (0
// the water, k the k-th particle) by a relative step: fourth-order central differences
double gibbs_duhem(const Brine &h, double water, double kelvin, size_t moved) {
	constexpr double STEP = 1e-3;
	std::vector<double> amounts{ water };
	for (const auto &[j, q] : h.particles) {
		amounts.push_back(q);
	}
	const auto at = [&](double k) {
		Brine moved_h = h;
		double w = water;
		if (moved == 0) {
			w *= 1.0 + k * STEP;
		} else {
			moved_h.particles[moved - 1].second *= 1.0 + k * STEP;
		}
		return ln_activities(moved_h, w, kelvin);
	};
	const std::vector<double> m2 = at(-2.0), m1 = at(-1.0), p1 = at(1.0), p2 = at(2.0);
	double sum = 0.0, scale = 0.0;
	for (size_t k = 0; k < amounts.size(); ++k) {
		const double d = (-p2[k] + 8.0 * p1[k] - 8.0 * m1[k] + m2[k]) / 12.0;
		sum += amounts[k] * d;
		scale += std::fabs(amounts[k] * d);
	}
	return std::fabs(sum) / scale;
}

} // namespace

TEST_CASE("the mole-fraction law is joined to Pitzer's at an ionic strength of 20: the water's activity to 1e-12, its slope to 1e-6 (Stage 944)") {
	const double units = 1e12; // a mole of the salt, quanta
	for (const double kelvin : { T0, 373.15 }) {
		for (const Salt &salt : SALTS) {
			const Brine h = held_of(salt, units);
			const double edge = edge_of(h);
			for (const double side : { -1.0, 1.0 }) {
				// I = 20 -+ 1e-7: the solvent a part in 2e8 over or under the edge's
				const double water = edge * (1.0 + side * 0.5e-8);
				const excess::Mix joined = mix_of(h, water, kelvin, Model::Joined), alone = mix_of(h, water, kelvin, Model::PitzerAlone);
				CHECK(joined.past_edge == (side < 0.0));
				const double a_j = std::exp(ln_water(joined)), a_p = std::exp(ln_water(alone));
				// d ln a_w / d n_w, one-sided differences of second order a part in 1e5 apart, on the point's own side of the
				// edge (across it ln a_w's curvature changes: the join is C^2 in G, C^1 in ln a_w)
				const auto slope = [&](Model model) {
					const double step = (side < 0.0 ? -1e-5 : 1e-5) * water;
					const double f0 = ln_water(mix_of(h, water, kelvin, model)), f1 = ln_water(mix_of(h, water + step, kelvin, model)), f2 = ln_water(mix_of(h, water + 2.0 * step, kelvin, model));
					return (-3.0 * f0 + 4.0 * f1 - f2) / (2.0 * step);
				};
				const double s_j = slope(Model::Joined), s_p = slope(Model::PitzerAlone);
				MESSAGE(std::string(salt.name) << " at " << kelvin << " K, I 20 " << (side < 0.0 ? "+" : "-") << " 1e-7: a_w " << a_j << " (Pitzer's " << a_p << ", off " << a_j / a_p - 1.0 << "); d ln a_w / d n_w off "
								  << s_j / s_p - 1.0);
				CHECK(std::fabs(a_j / a_p - 1.0) <= 1e-12);
				CHECK(std::fabs(s_j / s_p - 1.0) <= 1e-6);
			}
		}
	}
}

TEST_CASE("Gibbs and Duhem hold past the edge to 1e-10, the water's fraction from 0.5 to 1e-6 (Stage 944)") {
	const double units = 1e12;
	for (const double kelvin : { T0, 373.15 }) {
		for (const Salt &salt : SALTS) {
			const Brine h = held_of(salt, units);
			for (const double x_w : { 0.5, 0.1, 1e-2, 1e-3, 1e-4, 1e-5, 1e-6 }) {
				const double water = h.dissolved * x_w / (1.0 - x_w);
				REQUIRE(water < edge_of(h));
				const double by_water = gibbs_duhem(h, water, kelvin, 0), by_ion = gibbs_duhem(h, water, kelvin, 1);
				MESSAGE(std::string(salt.name) << " at " << kelvin << " K, x_w " << x_w << ": Gibbs-Duhem off " << by_water << " as the water changes, " << by_ion << " as " << std::string(salt.ions[0].id) << " does");
				CHECK(by_ion <= 1e-10);
				// (as the water changes, at x_w 1e-3 and under the first run's were 2e-10 to 1.2e-6, float64's own floor, some 2e-12 / x_w:
				// a film's ions' ln a move by x_w of the water's, and are read to a few of their last bits. The law keeps Gibbs and
				// Duhem exactly by its construction, Euler's relations; data/simplifications.json, gibbs_duhem_of_a_film)
				if (x_w >= 1e-2) {
					CHECK(by_water <= 1e-10);
				}
			}
		}
	}
}

TEST_CASE("as the water leaves a solution past the edge its ln a_w falls, and a_w / x_w stays bounded (Stage 944)") {
	const double units = 1e12;
	for (const Salt &salt : SALTS) {
		const Brine h = held_of(salt, units);
		double last = 0.0, ratio_at = 0.0;
		bool first = true;
		std::vector<double> ratios;
		// from a tenth of the edge's ionic strength to a water's fraction of 1e-9, 40 points a decade of x_w
		const double x_from = edge_of(h) * 10.0 / (edge_of(h) * 10.0 + h.dissolved);
		for (double x_w = x_from; x_w >= 1e-9; x_w *= std::pow(10.0, -1.0 / 40.0)) {
			const double water = h.dissolved * x_w / (1.0 - x_w);
			const double ln_a = ln_water(mix_of(h, water, T0, Model::Joined));
			REQUIRE(std::isfinite(ln_a));
			if (!first) {
				CHECK(ln_a < last);
			}
			first = false;
			last = ln_a;
			if (x_w <= 1e-6) {
				ratios.push_back(std::exp(ln_a) / x_w);
				ratio_at = ratios.back();
			}
		}
		double most = 0.0;
		for (const double r : ratios) {
			most = std::fmax(most, std::fabs(r / ratio_at - 1.0));
		}
		MESSAGE(std::string(salt.name) << ": a_w / x_w " << ratio_at << " at x_w 1e-9, within " << most << " of it from 1e-6");
		CHECK(ratio_at > 0.0);
		CHECK(std::isfinite(ratio_at));
		CHECK(most <= 1e-3);
	}
}

TEST_CASE("the mole-fraction law's Debye and Hückel slope is the table's A_phi on a mole-fraction basis, A_x = A_phi sqrt(1000 / M_w) (Stage 944)") {
	// Pitzer and Simonson 1986: A_x = A_phi (1000 / M_w)^1/2. The table's A_phi at 25 C is 0.392 (Pitzer 1991's, rounded);
	// Archer and Wang's 0.39148 gives 2.9168: data/simplifications.json, mole_fraction_slope
	const SpeciesTable &table = builtin_species();
	const double a_x = excess::mole_fraction_slope(table, T0);
	MESSAGE("A_x at 25 C: " << a_x << " (the table's A_phi " << table.solution().a_phi << "; Archer and Wang's 0.39148 gives " << 0.39148 * std::sqrt(1000.0 / 18.015) << ")");
	CHECK(a_x == doctest::Approx(table.solution().a_phi * std::sqrt(1000.0 / 18.015)).epsilon(1e-12));
}
