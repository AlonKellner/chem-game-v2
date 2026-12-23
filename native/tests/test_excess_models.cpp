// The models of a mixture's excess behind their one interface (GAME_SPEC §10 "One excess, its models"; Stage 552,
// docs/TDD_552_ACTIVITY_MODELS.md): what every model of excess::models() is held to, one added later too. Each is the
// derivative of one energy (so the activities, the heat and the density agree, and Gibbs and Duhem hold), and one
// whose parameters the table lacks adds nothing.
#include "../core/src/excess.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string_view>
#include <utility>
#include <vector>

using namespace chem;

namespace {

struct Row {
	const char *id;
	double mol;
};
using Amounts = std::vector<std::pair<SpeciesId, double>>; // quanta

Amounts amounts_of(const SpeciesTable &table, const std::vector<Row> &held) {
	Amounts out;
	for (const Row &h : held) {
		const SpeciesId s = table.find(h.id);
		REQUIRE_MESSAGE(table.has(s), h.id);
		out.emplace_back(s, h.mol / MOL_PER_QUANTUM);
	}
	return out;
}

excess::Mix mix_of(const SpeciesTable &table, const Amounts &amounts, double kelvin) {
	excess::Mix mix(table.solution().ions.size());
	mix.kelvin = kelvin;
	for (const auto &[s, quanta] : amounts) {
		const SpeciesDef &def = table.species(s);
		if (def.phase == Phase::Liquid) {
			mix.liquid += quanta;
			mix.solvent += def.dissolves ? quanta * def.solvent_weight : 0.0;
			mix.add_liquid(def, s.index, quanta);
		} else {
			for (const IonCount &ion : def.ions) {
				if (ion.count > 0) {
					mix.particles[static_cast<size_t>(ion.ion)] += quanta * static_cast<double>(ion.count);
					mix.dissolved += quanta * static_cast<double>(ion.count);
				}
			}
		}
	}
	return mix;
}

// A solution with a solvent and its ions, one of mixed liquids, both at once, and one near the fits' edge
const std::vector<std::vector<Row>> MIXTURES = {
	{ { "water", 5.0 }, { "sodium_ion", 0.1 }, { "chloride_ion", 0.1 } },
	{ { "water", 5.0 }, { "sodium_ion", 0.02 }, { "potassium_ion", 0.05 }, { "chloride_ion", 0.03 }, { "sulfate_ion", 0.02 } },
	{ { "water", 1.0 }, { "calcium_ion", 0.05 }, { "chloride_ion", 0.1 } },
	{ { "water", 3.0 }, { "ethanol", 1.0 } },
	{ { "water", 3.0 }, { "acetone", 1.0 }, { "ethanol", 0.5 } },
	{ { "water", 3.0 }, { "ethanol", 1.0 }, { "potassium_ion", 0.04 }, { "sulfate_ion", 0.02 } },
	{ { "water", 2.0 }, { "ethanol", 1.5 }, { "cyclohexane", 1.0 } },
	{ { "water", 2.0 }, { "sucrose_aq", 0.1 }, { "sodium_ion", 0.02 }, { "chloride_ion", 0.02 } }, // (Stage 850: a neutral solute's own terms, with a salt beside it)
};

enum class Part { Value, Slope, Curve, Volume };
constexpr Part PARTS[] = { Part::Value, Part::Slope, Part::Curve, Part::Volume };

// what one model alone gives of a mixture: its energy (or a layer of it, or its volume), and each species' share of it,
// as the kernel adds them up
struct Given {
	double whole = 0.0;
	std::vector<double> each;
};
Given given(const excess::Model &model, const SpeciesTable &table, const Amounts &amounts, Part part, double kelvin) {
	excess::Mix mix = mix_of(table, amounts, kelvin);
	excess::MixingVolume volume;
	if (part == Part::Volume) {
		model.volume(table, mix, true, volume);
	} else {
		if (mix.solvent > 0.0 && mix.dissolved > 0.0) {
			model.at_25(table, mix, nullptr);
		}
		if (part == Part::Value) {
			model.at_kelvin(table, mix, nullptr);
		}
	}
	const auto &particles = part == Part::Volume ? volume.particle : part == Part::Value ? mix.ln_gamma : part == Part::Slope ? mix.ln_gamma_slope : mix.ln_gamma_curve;
	const double solvent = part == Part::Volume ? volume.solvent : part == Part::Value ? mix.solvent_excess : part == Part::Slope ? mix.solvent_slope : mix.solvent_curve;
	Given out;
	int liquid = 0;
	for (const auto &[s, quanta] : amounts) {
		const SpeciesDef &def = table.species(s);
		double share = 0.0;
		if (def.phase == Phase::Liquid) {
			const auto k = static_cast<size_t>(liquid++);
			share = (def.dissolves ? def.solvent_weight * solvent : 0.0) + (part == Part::Volume ? volume.liquid[k] : part == Part::Value ? mix.liquid_ln_gamma[k] : 0.0);
		} else {
			for (const IonCount &ion : def.ions) {
				share += ion.count > 0 ? static_cast<double>(ion.count) * particles[static_cast<size_t>(ion.ion)] : 0.0;
			}
		}
		out.each.push_back(share);
		out.whole += share * quanta;
	}
	return out;
}

// the most any species' share is off the derivative of the whole by its amount, over the largest share (0: it gives
// nothing); Gibbs and Duhem's relation is what makes the two one
double off(const excess::Model &model, const SpeciesTable &table, const Amounts &amounts, Part part, double kelvin) {
	const Given at = given(model, table, amounts, part, kelvin);
	double largest = 0.0, most = 0.0;
	for (const double e : at.each) {
		largest = std::fmax(largest, std::fabs(e));
	}
	if (largest == 0.0) {
		return 0.0;
	}
	for (size_t i = 0; i < amounts.size(); ++i) {
		Amounts up = amounts, down = amounts;
		const double step = amounts[i].second * 1e-4;
		up[i].second += step;
		down[i].second -= step;
		const double slope = (given(model, table, up, part, kelvin).whole - given(model, table, down, part, kelvin).whole) / (2.0 * step);
		most = std::fmax(most, std::fabs(slope - at.each[i]));
	}
	return most / largest;
}

// a model made wrong on purpose: a particle's ln gamma by its molality, the solvent's share forgotten
class Broken final : public excess::Model {
public:
	std::string_view id() const override { return "broken"; }
	bool in(const SpeciesTable &) const override { return true; }
	void at_25(const SpeciesTable &table, excess::Mix &mix, const excess::Subset *) const override {
		for (size_t j = 0; j < table.solution().ions.size(); ++j) {
			mix.ln_gamma[j] += 0.1 * mix.particles[j] / mix.solvent;
		}
	}
};

} // namespace

TEST_CASE("excess: each model's activities, their change with temperature and its volumes are the derivatives of one energy (Stage 552)") {
	const SpeciesTable &table = builtin_species();
	for (const excess::Model *model : excess::models()) {
		int gave = 0;
		for (size_t m = 0; m < MIXTURES.size(); ++m) {
			const Amounts amounts = amounts_of(table, MIXTURES[m]);
			for (const Part part : PARTS) {
				CAPTURE(model->id());
				CAPTURE(m);
				CAPTURE(static_cast<int>(part));
				const Given at = given(*model, table, amounts, part, 298.15);
				for (const double e : at.each) {
					gave += e != 0.0 ? 1 : 0;
				}
				CHECK(off(*model, table, amounts, part, 298.15) < 1e-6);
				if (part == Part::Value) {
					CHECK(off(*model, table, amounts, part, 340.0) < 1e-6);
				}
			}
		}
		CAPTURE(model->id());
		CHECK(gave > 0); // (else give MIXTURES one it speaks of)
	}
}

TEST_CASE("excess: a model that is no energy's derivative is caught (Stage 552)") {
	const SpeciesTable &table = builtin_species();
	CHECK(off(Broken(), table, amounts_of(table, MIXTURES[0]), Part::Value, 298.15) > 0.01);
}

TEST_CASE("excess: a table without a model's parameters gets nothing from it (Stage 552)") {
	const SpeciesTable &table = builtin_species();
	IdealParts every;
	every.electrolyte = every.liquids = every.born = every.mixing = true;
	const SpeciesTable ideal = table.idealised(every);
	for (const excess::Model *model : excess::models()) {
		CAPTURE(model->id());
		CHECK(model->in(table));
		CHECK_FALSE(model->in(ideal));
		CHECK_FALSE(model->has_volume(ideal, true));
	}
	for (const std::vector<Row> &held : MIXTURES) {
		const Amounts amounts = amounts_of(ideal, held);
		excess::Mix mix = mix_of(ideal, amounts, 340.0);
		excess::complete(ideal, mix);
		for (size_t j = 0; j < ideal.solution().ions.size(); ++j) {
			CHECK(mix.ln_gamma[j] == 0.0);
		}
		CHECK(mix.solvent_excess == 0.0);
		CHECK_FALSE(mix.mixes);
		CHECK(excess::heat_of(mix).enthalpy == 0.0);
		CHECK_FALSE(excess::mixing_volume(ideal, mix, true).any);
	}
}

TEST_CASE("excess: a mixture's volume is its species' partial volumes over their amounts, and a subset gives what the whole does (Stage 552)") {
	const SpeciesTable &table = builtin_species();
	for (size_t m = 0; m < MIXTURES.size(); ++m) {
		CAPTURE(m);
		const Amounts amounts = amounts_of(table, MIXTURES[m]);
		excess::Mix mix = mix_of(table, amounts, 320.0);
		const excess::MixingVolume volume = excess::mixing_volume(table, mix, true);
		double sum = 0.0, by = 0.0;
		for (size_t j = 0; j < table.solution().ions.size(); ++j) {
			sum += mix.particles[j] * MOL_PER_QUANTUM * volume.particle[j];
		}
		for (int k = 0; k < mix.liquid_kinds; ++k) {
			sum += mix.liquid_amount[static_cast<size_t>(k)] * MOL_PER_QUANTUM * volume.liquid[static_cast<size_t>(k)];
		}
		for (const double v : volume.by) {
			by += v;
		}
		CHECK(std::fabs(sum - by) <= 1e-12 * std::fabs(by));
		// the particles there are, and the pairs among them: the same bits
		std::vector<ParticleIndex> ions;
		PerParticle<bool> listed(table.solution().ions.size());
		for (size_t j = 0; j < table.solution().ions.size(); ++j) {
			if (mix.particles[j] > 0.0) {
				ions.push_back(static_cast<ParticleIndex>(j));
				listed[j] = true;
			}
		}
		std::array<uint16_t, 64> pairs{};
		size_t count = 0;
		REQUIRE(excess::pairs_among(table, listed, pairs, count));
		excess::Mix part = mix;
		const excess::Subset subset{ ions.data(), ions.size(), pairs.data(), count };
		excess::complete(table, mix);
		excess::complete(table, part, &subset);
		for (const ParticleIndex j : ions) {
			CHECK(part.ln_gamma[j] == mix.ln_gamma[j]);
		}
		CHECK(part.solvent_excess == mix.solvent_excess);
		CHECK(part.liquid_ln_gamma == mix.liquid_ln_gamma);
		CHECK(part.lambda == mix.lambda);
	}
}
