#include "excess.hpp"

// Born's term for salts in a solvent of other liquids than water (GAME_SPEC §10, Salts in mixed solvents). Moved out of
// thermo.cpp as it was (Stage 552).
namespace chem::excess {

namespace {

// (Stage 130, GAME_SPEC §10, Salts in mixed solvents) Born's constant, e^2 N_A / (8 pi eps0 R T) at 25 C, m: an ion of
// charge z and radius r gains z^2 BORN / r (1 / eps - 1 / eps_water) in ln gamma in a solvent of dielectric constant eps
// (at 25 C at every temperature, as A_phi)
constexpr double BORN = 1.602176634e-19 * 1.602176634e-19 * 6.02214076e23 / (8.0 * 3.14159265358979323846 * 8.8541878128e-12 * 8.314462618 * 298.15);

// (Stage 130) the dielectric constant at 20 C of a mixture's liquids that dissolve: their mole-fraction mean (each one's
// own; a liquid with none left out), and (Stage 1135) each measured pair's deviation from its own two's mean, read straight
// between its table's points at the pair's own fraction, times the square of the pair's share of the liquids (Kohler 1960):
// two liquids alone read the table, and a trace of a third moves it by a trace; and its derivative by each of the mixture's
// liquids' amount, per quantum (`slopes`, indexed as its liquids; exact: what each liquid's share of Born's term is)
double mixture_dielectric(const SpeciesTable &table, const Mix &mix, std::array<double, LIQUID_KINDS> *slopes = nullptr) {
	const SolutionDef &model = table.solution();
	double total = 0.0, weighted = 0.0;
	std::array<double, LIQUID_KINDS> own{}; // each liquid's own, nought where it is not in it
	const auto amount = [&](int k) { return mix.liquid_amount[static_cast<size_t>(k)]; };
	for (int k = 0; k < mix.liquid_kinds; ++k) {
		const SpeciesDef &def = *mix.liquid_def[static_cast<size_t>(k)];
		const double e = def.liquid == 0 ? model.water_dielectric : model.liquids[static_cast<size_t>(def.liquid - 1)].dielectric;
		if (!def.dissolves || !(amount(k) > 0.0) || !(e > 0.0)) {
			continue;
		}
		own[static_cast<size_t>(k)] = e;
		total += amount(k);
		weighted += amount(k) * e;
	}
	if (slopes != nullptr) {
		slopes->fill(0.0);
	}
	if (!(total > 0.0)) {
		return model.water_dielectric;
	}
	const double mean = weighted / total;
	double eps = mean;
	for (int k = 0; slopes != nullptr && k < mix.liquid_kinds; ++k) {
		const double e = own[static_cast<size_t>(k)];
		(*slopes)[static_cast<size_t>(k)] = e > 0.0 ? (e - mean) / total : 0.0;
	}
	for (const LiquidPairDef &p : model.liquid_pairs) {
		const auto &t = p.dielectric;
		int a = -1, b = -1;
		for (int k = 0; k < mix.liquid_kinds; ++k) {
			if (own[static_cast<size_t>(k)] > 0.0) {
				a = mix.liquid_species[static_cast<size_t>(k)] == p.a ? k : a;
				b = mix.liquid_species[static_cast<size_t>(k)] == p.b ? k : b;
			}
		}
		if (a < 0 || b < 0 || t.size() < 2) {
			continue;
		}
		const double pair = amount(a) + amount(b), x = amount(a) / pair, share = pair / total; // (x: a's fraction of the two)
		size_t i = 1;
		while (i + 1 < t.size() && x > t[i].first) {
			++i;
		}
		const double ea = own[static_cast<size_t>(a)], eb = own[static_cast<size_t>(b)];
		const double slope = (t[i].second - t[i - 1].second) / (t[i].first - t[i - 1].first);
		const double off = t[i - 1].second + (x - t[i - 1].first) * slope - (eb + x * (ea - eb));
		eps += share * share * off;
		for (int k = 0; slopes != nullptr && k < mix.liquid_kinds; ++k) {
			if (own[static_cast<size_t>(k)] > 0.0) {
				const double in = k == a || k == b ? 1.0 : 0.0; // d share / d n_k = (in - share) / N
				const double dx = k == a ? (1.0 - x) / pair : k == b ? -x / pair : 0.0;
				(*slopes)[static_cast<size_t>(k)] += 2.0 * share * (in - share) / total * off + share * share * (slope - (ea - eb)) * dx;
			}
		}
	}
	return eps;
}

// (Stage 130) whether a mixture's salts are in a solvent of other liquids than water: one that dissolves, of its own
bool mixed_solvent(const SpeciesTable &table, const Mix &mix) {
	if (!(table.solution().water_dielectric > 0.0)) {
		return false;
	}
	for (int k = 0; k < mix.liquid_kinds; ++k) {
		const SpeciesDef &def = *mix.liquid_def[static_cast<size_t>(k)];
		if (def.dissolves && def.liquid != 0 && mix.liquid_amount[static_cast<size_t>(k)] > 0.0) {
			return true;
		}
	}
	return false;
}

// (Stage 130) Born's term in each ion's ln gamma at the mixture's dielectric constant, and each liquid's share of it as
// the mixture's dielectric constant moves with it (Gibbs-Duhem: d(sum n_j B_j) / d n_k, by its derivative)
void add_born(const SpeciesTable &table, Mix &mix, const Subset *subset, double eps, const std::array<double, LIQUID_KINDS> &slopes) {
	const SolutionDef &model = table.solution();
	const double ew = model.water_dielectric;
	const size_t n = subset ? subset->ion_count : model.ions.size();
	double charged = 0.0; // the particles' sum of z^2 / r, quanta / m
	for (size_t k = 0; k < n; ++k) {
		const size_t j = subset ? static_cast<size_t>(subset->ions[k]) : k;
		const double z = static_cast<double>(model.ions[j].charge), r = model.ions[j].born_radius;
		if (z == 0.0 || !(r > 0.0)) {
			continue;
		}
		mix.ln_gamma[j] += BORN * z * z / r * (1.0 / eps - 1.0 / ew);
		charged += mix.particles[j] * z * z / r;
	}
	for (int k = 0; k < mix.liquid_kinds; ++k) { // d(1 / eps) / d n_k = -(d eps / d n_k) / eps^2
		mix.liquid_ln_gamma[static_cast<size_t>(k)] -= BORN * charged * slopes[static_cast<size_t>(k)] / (eps * eps);
	}
	mix.mixes = true;
}

class Born final : public Model {
public:
	std::string_view id() const override { return "born"; }
	bool in(const SpeciesTable &table) const override { return table.solution().water_dielectric > 0.0; }
	void at_kelvin(const SpeciesTable &table, Mix &mix, const Subset *subset) const override {
		// (Stage 130) salts in a solvent of other liquids: Born's term at the mixture's dielectric constant (Debye-Hückel's A
		// held at water's: scaled with the mixture's, its long-range term over-corrects what water's Pitzer pairs hold at a
		// saturated salt's molality, docs/DATA_SOURCES.md)
		if (!(mix.solvent > 0.0 && mix.dissolved > 0.0 && mixed_solvent(table, mix))) {
			return;
		}
		std::array<double, LIQUID_KINDS> slopes{}; // (Stage 132: its slopes with it, not asked twice)
		const double eps = mixture_dielectric(table, mix, &slopes);
		add_born(table, mix, subset, eps, slopes);
	}
};

} // namespace

const Model &born() {
	static const Born model;
	return model;
}

} // namespace chem::excess
