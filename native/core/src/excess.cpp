#include "excess.hpp"

// The models of a mixture's excess, asked in turn (Stage 552, GAME_SPEC §10)
namespace chem::excess {

std::span<const Model *const> models() {
	static const std::array<const Model *, 5> all{ &pitzer(), &nrtl(), &born(), &redlich_kister(), &neutral() }; // (Stage 850: the neutral solutes' last)
	return all;
}

void first(const SpeciesTable &table, Mix &mix, const Subset *subset) {
	if (mix.solvent > 0.0 && mix.dissolved > 0.0) {
		for (const Model *m : models()) {
			if (m->in(table)) {
				m->at_25(table, mix, subset);
			}
		}
	}
}

void at_kelvin(const SpeciesTable &table, Mix &mix, const Subset *subset) {
	for (const Model *m : models()) {
		if (m->in(table)) {
			m->at_kelvin(table, mix, subset);
		}
	}
}

void complete(const SpeciesTable &table, Mix &mix, const Subset *subset) {
	first(table, mix, subset);
	at_kelvin(table, mix, subset);
}

void slopes(const SpeciesTable &table, const Mix &mix, Slopes &out) {
	for (const Model *m : models()) {
		if (m->in(table)) {
			m->slopes(table, mix, out);
		}
	}
}

bool has_mixing_volume(const SpeciesTable &table, bool electrolyte) {
	for (const Model *m : models()) {
		if (m->has_volume(table, electrolyte)) {
			return true;
		}
	}
	return false;
}

MixingVolume mixing_volume(const SpeciesTable &table, const Mix &mix, bool electrolyte) {
	MixingVolume out(table); // (Stage 575: as many as its table has)
	for (const Model *m : models()) {
		if (m->has_volume(table, electrolyte)) {
			m->volume(table, mix, electrolyte, out);
		}
	}
	if (!out.any) {
		return out;
	}
	if (out.solutes) {
		for (size_t j = 0; j < table.solution().ions.size(); ++j) {
			out.by[0] += mix.particles[j] * MOL_PER_QUANTUM * out.particle[j];
		}
	}
	for (int k = 0; k < mix.liquid_kinds; ++k) {
		const SpeciesDef &def = *mix.liquid_def[static_cast<size_t>(k)];
		if (out.solvent != 0.0 && def.dissolves) {
			out.liquid[static_cast<size_t>(k)] += out.solvent * def.solvent_weight;
		}
		out.by[static_cast<size_t>(def.liquid)] += mix.liquid_amount[static_cast<size_t>(k)] * MOL_PER_QUANTUM * out.liquid[static_cast<size_t>(k)];
	}
	return out;
}

} // namespace chem::excess
