#include "excess.hpp"

// The volume two liquids take beyond their own (GAME_SPEC §10, Volumes that mix; Stage 427), Redlich and Kister's:
//   V^E = n x_a x_b sum_k A_k (x_a - x_b)^k for each pair the table lists, x over the mixture's liquids (solutes not
//   counted, as NRTL's). Moved out of thermo.cpp as it was (Stage 552).
namespace chem::excess {

namespace {

class RedlichKister final : public Model {
public:
	std::string_view id() const override { return "redlich_kister"; }
	bool in(const SpeciesTable &table) const override { return !table.solution().liquid_volumes.empty(); }
	bool has_volume(const SpeciesTable &table, bool) const override { return in(table); }
	void volume(const SpeciesTable &table, const Mix &mix, bool, MixingVolume &out) const override {
		const SolutionDef &model = table.solution();
		const int kinds = mix.liquid_kinds;
		if (kinds < 2) {
			return;
		}
		double total = 0.0;
		for (int k = 0; k < kinds; ++k) {
			total += mix.liquid_amount[static_cast<size_t>(k)];
		}
		for (const LiquidVolumeDef &v : model.liquid_volumes) {
			int ia = -1, ib = -1;
			for (int k = 0; k < kinds; ++k) {
				ia = mix.liquid_species[static_cast<size_t>(k)] == v.a ? k : ia;
				ib = mix.liquid_species[static_cast<size_t>(k)] == v.b ? k : ib;
			}
			if (ia < 0 || ib < 0 || !(total > 0.0)) {
				continue;
			}
			const double xa = mix.liquid_amount[static_cast<size_t>(ia)] / total, xb = mix.liquid_amount[static_cast<size_t>(ib)] / total, dx = xa - xb;
			double poly = 0.0, slope = 0.0; // sum A_k dx^k and its derivative in dx
			for (size_t k = v.coefficients.size(); k-- > 0;) {
				slope = slope * dx + poly;
				poly = poly * dx + v.coefficients[k];
			}
			// V^E / n = xa xb P(dx): its derivative by each liquid's amount
			const double q = xa * xb, own = -q * poly - q * slope * dx;
			for (int k = 0; k < kinds; ++k) {
				out.liquid[static_cast<size_t>(k)] += own;
			}
			out.liquid[static_cast<size_t>(ia)] += xb * poly + q * slope;
			out.liquid[static_cast<size_t>(ib)] += xa * poly - q * slope;
			out.any = true;
		}
	}
};

} // namespace

const Model &redlich_kister() {
	static const RedlichKister model;
	return model;
}

} // namespace chem::excess
