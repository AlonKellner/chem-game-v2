#include "excess.hpp"

// A neutral solute's own terms (Stage 850, GAME_SPEC §10, A neutral solute): Pitzer's lambda_nn and mu_nnn. A solute of no
// charge in water at a molality m adds lambda m^2 + mu m^3 to G_ex / (w RT): its ln gamma 2 lambda m + 3 mu m^2, the
// solvent's ln a's excess -(lambda m^2 + 2 mu m^3) / 55.508 (phi - 1 = lambda m + 2 mu m^2), Gibbs and Duhem's by
// construction. Its terms with ions (lambda_nc, lambda_na, zeta) none: no source reads them for the table's neutrals
// (declared, §20); at 25 C at every temperature (no slope known).
namespace chem::excess {

namespace {

class Neutral final : public Model {
public:
	std::string_view id() const override { return "neutral"; }
	bool in(const SpeciesTable &table) const override { return !table.solution().neutrals.empty(); }
	void at_25(const SpeciesTable &table, Mix &mix, const Subset *subset) const override {
		const SolutionDef &model = table.solution();
		double f = 0.0, weighted = 0.0;
		for (const NeutralDef &d : model.neutrals) {
			const auto j = static_cast<size_t>(d.particle);
			if (subset != nullptr && !std::binary_search(subset->ions, subset->ions + subset->ion_count, static_cast<ParticleIndex>(j))) {
				continue; // (not listed: none of it in the mixture, and its ln gamma left as it was)
			}
			const double n = mix.particles[j];
			if (!(n > 0.0)) {
				continue; // (none of it: its ln gamma, of itself alone, nought)
			}
			const double m = n / mix.solvent * SOLVENT_MOL_PER_UNIT;
			const double own = (2.0 * d.lambda + 3.0 * d.mu * m) * m;
			mix.ln_gamma[j] += own;
			f += (d.lambda + d.mu * m) * m * m;
			weighted += m * own;
		}
		if (weighted != 0.0 || f != 0.0) {
			mix.solvent_excess += (f - weighted) / SOLVENT_MOL_PER_UNIT;
		}
	}
	void slopes(const SpeciesTable &table, const Mix &mix, Slopes &out) const override {
		if (!(mix.solvent > 0.0)) {
			return;
		}
		std::vector<double> by_solvent(out.of.size(), 0.0);
		double solvent = 0.0;
		for (const NeutralDef &d : table.solution().neutrals) {
			for (size_t i = 0; i < out.of.size(); ++i) {
				const double n = static_cast<int32_t>(out.of[i]) == d.particle ? mix.particles[out.of[i]] : 0.0;
				if (!(n > 0.0)) {
					continue;
				}
				const double m = n / mix.solvent * SOLVENT_MOL_PER_UNIT, curve = 2.0 * d.lambda + 6.0 * d.mu * m; // d2F/dm2
				out.at(i, i) += SOLVENT_MOL_PER_UNIT * curve / mix.solvent;
				by_solvent[i] -= curve * m / mix.solvent;
				solvent += m * curve * m / (SOLVENT_MOL_PER_UNIT * mix.solvent);
			}
		}
		out.add_solvent(mix, by_solvent, solvent);
	}
};

} // namespace

const Model &neutral() {
	static const Neutral model;
	return model;
}

} // namespace chem::excess
