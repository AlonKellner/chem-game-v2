// A liquid's index at the sodium D line (Stage 474, GAME_SPEC §12.3 "A solution's index", §13 refractometer)
#include "lab/refraction.hpp"

#include <cmath>

#include "chem/optics.hpp"
#include "chem/thermo.hpp"

namespace lab::refraction {

double index_d(const chem::SpeciesTable &table, const chem::CellState &cell, double kelvin) {
	// (the table is a nanometre a place from 380 nm: 589.3 nm is 0.3 past 589's)
	const auto at_d = [](const chem::optics::Spectrum &n) { return n[209] + 0.3 * (n[210] - n[209]); };
	const auto lorenz = [](double v) { return (v * v - 1.0) / (v * v + 2.0); };
	double liquid_ml = 0.0, weighed_ml = 0.0, n_sum = 0.0, solute_ml = 0.0, refraction = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const chem::SpeciesId id{ static_cast<int32_t>(s) };
		const chem::SpeciesDef &def = table.species(id);
		if (cell.amount[s] <= 0 || def.wall) {
			continue;
		}
		const double mol = static_cast<double>(cell.amount[s]) * chem::MOL_PER_QUANTUM;
		if (def.phase == chem::Phase::Liquid) {
			const double ml = mol * chem::molar_volume_at(table, def, kelvin) * 1e6;
			liquid_ml += ml;
			const chem::optics::Spectrum &n = table.media().refractive_index(id);
			if (n[0] != 1.0) { // (one with an index known)
				weighed_ml += ml;
				n_sum += ml * at_d(n);
			}
		} else if (def.phase == chem::Phase::Aqueous) {
			const double r = table.media().molar_refraction(id);
			if (r != 0.0) {
				refraction += mol * r;
				solute_ml += mol * chem::molar_volume_at(table, def, kelvin) * 1e6;
			}
		}
	}
	if (!(liquid_ml > 0.0)) {
		return 0.0;
	}
	const chem::optics::Spectrum &water = table.media().refractive_index(table.find("water"));
	const double liquids = weighed_ml > 0.0 ? n_sum / weighed_ml : at_d(water);
	// (Stage 558: liquids that shrink as they mix are more of them a cm3: ethanol and water read 0.008 low without it)
	const double shrink_ml = chem::volume_of_mixing(table, cell, kelvin, false) * 1e6;
	if (refraction == 0.0 && shrink_ml == 0.0) {
		return liquids;
	}
	solute_ml += refraction != 0.0 ? chem::volume_of_mixing(table, cell, kelvin, true) * 1e6 - shrink_ml : 0.0;
	const double all_ml = liquid_ml + shrink_ml + solute_ml;
	const double l = lorenz(liquids) * liquid_ml / all_ml + refraction / all_ml;
	return std::sqrt((1.0 + 2.0 * l) / (1.0 - l));
}

} // namespace lab::refraction
