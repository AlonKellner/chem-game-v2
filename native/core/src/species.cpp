#include "chem/species.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <limits>
#include <numeric>
#include <utility>

namespace chem {

namespace {

void set_why(std::string *why, std::string text) {
	if (why != nullptr) {
		*why = std::move(text);
	}
}

} // namespace

double tempered_change(const Tempered &t, double kelvin) {
	constexpr double R = 298.15;
	return t[0] * (1.0 / kelvin - 1.0 / R) + t[1] * log(kelvin / R) + t[2] * (kelvin - R) + t[3] * (kelvin * kelvin - R * R) +
		   t[4] * (1.0 / (kelvin * kelvin) - 1.0 / (R * R));
}

double warm_u(double kelvin) {
	constexpr double R = 298.15;
	return R * R * (1.0 / kelvin - 1.0 / R) + 2.0 * R * log(kelvin / R);
}

double warm_v(double kelvin) {
	constexpr double R = 298.15;
	return R * R * R * (1.0 / kelvin - 1.0 / R) + R * R * log(kelvin / R);
}

Warm warm_fit(const std::vector<std::pair<double, double>> &kelvin_change) {
	double uu = 0.0, uv = 0.0, vv = 0.0, uc = 0.0, vc = 0.0; // the normal equations
	for (const auto &[kelvin, change] : kelvin_change) {
		if (kelvin < WARM_FROM - 1e-9 || kelvin > WARM_TO + 1e-9) {
			continue;
		}
		const double u = warm_u(kelvin), v = warm_v(kelvin);
		uu += u * u;
		uv += u * v;
		vv += v * v;
		uc += u * change;
		vc += v * change;
	}
	const double det = uu * vv - uv * uv;
	if (!(std::abs(det) > 0.0)) {
		return Warm{};
	}
	return Warm{ (uc * vv - vc * uv) / det, (vc * uu - uc * uv) / det };
}

Warm warm_fit(const Tempered &t) {
	if (t == Tempered{}) {
		return Warm{};
	}
	std::vector<std::pair<double, double>> at;
	for (int c = 0; c <= 100; c += 5) {
		const double kelvin = WARM_FROM + static_cast<double>(c);
		at.emplace_back(kelvin, tempered_change(t, kelvin));
	}
	return warm_fit(at);
}

void warm_terms(SolutionDef &model) {
	model.edged_pairs.clear();
	for (size_t k = 0; k < model.pairs.size(); ++k) {
		if (model.pairs[k].edge > 0.0) {
			model.edged_pairs.push_back(static_cast<uint16_t>(k));
		}
	}
	for (PairDef &p : model.pairs) {
		p.w_beta0 = warm_fit(p.t_beta0);
		p.w_beta1 = warm_fit(p.t_beta1);
		p.w_beta2 = warm_fit(p.t_beta2);
		p.w_c_phi = warm_fit(p.t_c_phi);
	}
	for (ThetaDef &t : model.thetas) {
		t.w = warm_fit(t.t);
	}
	for (PsiDef &p : model.psis) {
		p.w = warm_fit(p.t);
	}
	model.a_phi_slope = model.a_phi_curve = 0.0;
	const std::vector<std::pair<double, double>> &rows = model.a_phi_by_temperature;
	if (rows.size() < 3) {
		return;
	}
	double at25 = 0.0; // the table's own at 25 C, read straight between its rows
	for (size_t i = 1; i < rows.size(); ++i) {
		if (rows[i - 1].first <= 298.15 && rows[i].first >= 298.15) {
			at25 = rows[i - 1].second + (rows[i].second - rows[i - 1].second) * (298.15 - rows[i - 1].first) / (rows[i].first - rows[i - 1].first);
		}
	}
	if (!(at25 > 0.0)) {
		return;
	}
	std::vector<std::pair<double, double>> change;
	for (const auto &[kelvin, a] : rows) {
		change.emplace_back(kelvin, model.a_phi * (a / at25 - 1.0));
	}
	const Warm w = warm_fit(change);
	model.a_phi_slope = w[0];
	model.a_phi_curve = w[1];
}

std::optional<SpeciesTable> SpeciesTable::make(std::vector<ElementDef> elements, std::vector<SpeciesDef> species, std::string *why, SolutionDef solution) {
	if (elements.empty() || elements.size() > static_cast<size_t>(MAX_ELEMENTS)) {
		set_why(why, "a table has 1 to " + std::to_string(MAX_ELEMENTS) + " elements");
		return std::nullopt;
	}
	for (size_t i = 0; i < elements.size(); ++i) {
		if (elements[i].symbol.empty() || elements[i].mass_ug_per_mol <= 0) {
			set_why(why, "element " + std::to_string(i) + " needs a symbol and a positive mass");
			return std::nullopt;
		}
		for (size_t j = 0; j < i; ++j) {
			if (elements[j].symbol == elements[i].symbol) {
				set_why(why, "element " + std::string(elements[i].symbol) + " is listed twice");
				return std::nullopt;
			}
		}
	}
	SpeciesTable table;
	table.molar_mass_.reserve(species.size());
	for (size_t i = 0; i < species.size(); ++i) {
		const SpeciesDef &s = species[i];
		const std::string name(s.id);
		if (s.id.empty()) {
			set_why(why, "species " + std::to_string(i) + " has no id");
			return std::nullopt;
		}
		for (size_t j = 0; j < i; ++j) {
			if (species[j].id == s.id) {
				set_why(why, "species " + name + " is listed twice");
				return std::nullopt;
			}
		}
		int64_t mass = 0;
		int64_t atoms = 0;
		for (size_t e = 0; e < s.atoms.size(); ++e) {
			if (s.atoms[e] < 0) {
				set_why(why, "species " + name + " has a negative atom count");
				return std::nullopt;
			}
			if (e >= elements.size() && s.atoms[e] != 0) {
				set_why(why, "species " + name + " counts an element the table does not have");
				return std::nullopt;
			}
			if (e < elements.size()) {
				mass += static_cast<int64_t>(s.atoms[e]) * elements[e].mass_ug_per_mol;
				atoms += s.atoms[e];
			}
			if (mass >= (int64_t{ 1 } << 40)) {
				set_why(why, "species " + name + " is heavier than the mass total allows (2^40 ug/mol)");
				return std::nullopt;
			}
		}
		if (atoms == 0) {
			set_why(why, "species " + name + " has no atoms");
			return std::nullopt;
		}
		// (Stage 63) only what is dissolved carries a charge: matter moves between cells as neutral matter, and a
		// charged solid or gas would have no counter-ion to move with
		if (s.charge != 0 && s.phase != Phase::Aqueous) {
			set_why(why, "species " + name + " is charged and not dissolved");
			return std::nullopt;
		}
		// (Stage 63: an ion's apparent molar volume, by the convention of H+'s at nought, may be negative)
		if (!(s.molar_volume >= 0.0 || ((s.charge != 0 || s.retired) && s.phase == Phase::Aqueous)) || !(s.molar_volume - s.molar_volume == 0.0)) {
			set_why(why, "species " + name + " has a molar volume that is negative or not finite");
			return std::nullopt;
		}
		for (const double v : { s.hf, s.cp, s.s0 }) {
			if (s.has_thermo && !(v - v == 0.0)) {
				set_why(why, "species " + name + " has thermodynamic data that is not finite");
				return std::nullopt;
			}
		}
		table.molar_mass_.push_back(mass);
	}
	// (Stage 64) each basis: masters that are dissolved, not retired and their own masters, summing to the species'
	// charge and to its atoms but for whole waters
	int hydrogen = -1, oxygen = -1;
	for (size_t e = 0; e < elements.size(); ++e) {
		hydrogen = elements[e].symbol == std::string_view("H") ? static_cast<int>(e) : hydrogen;
		oxygen = elements[e].symbol == std::string_view("O") ? static_cast<int>(e) : oxygen;
	}
	for (const SpeciesDef &s : species) {
		if (s.basis[0].count == 0) {
			continue;
		}
		const std::string name(s.id);
		if (s.phase != Phase::Aqueous || s.retired) {
			set_why(why, "species " + name + " has a basis, and only a dissolved species that is not retired has one");
			return std::nullopt;
		}
		std::array<int64_t, MAX_ELEMENTS> rest{};
		int64_t charge = s.charge;
		for (size_t e = 0; e < rest.size(); ++e) {
			rest[e] = s.atoms[e];
		}
		for (const BasisCount &b : s.basis) {
			if (b.count == 0) {
				break;
			}
			if (b.species < 0 || static_cast<size_t>(b.species) >= species.size()) {
				set_why(why, "species " + name + ": its basis names a species out of range");
				return std::nullopt;
			}
			const SpeciesDef &m = species[static_cast<size_t>(b.species)];
			if (m.phase != Phase::Aqueous || m.retired || m.basis[0].count != 0) {
				set_why(why, "species " + name + ": its basis names " + std::string(m.id) + ", which is not a master (dissolved, not retired, with no basis)");
				return std::nullopt;
			}
			for (size_t e = 0; e < rest.size(); ++e) {
				rest[e] -= static_cast<int64_t>(b.count) * m.atoms[e];
			}
			charge -= static_cast<int64_t>(b.count) * m.charge;
		}
		bool water = charge == 0 && oxygen >= 0 && hydrogen >= 0 && rest[static_cast<size_t>(hydrogen)] == 2 * rest[static_cast<size_t>(oxygen)];
		for (size_t e = 0; e < rest.size(); ++e) {
			water = water && (static_cast<int>(e) == hydrogen || static_cast<int>(e) == oxygen || rest[e] == 0);
		}
		if (!water && !(charge == 0 && std::all_of(rest.begin(), rest.end(), [](int64_t v) { return v == 0; }))) {
			set_why(why, "species " + name + ": its basis does not sum to its charge and its atoms but for whole waters");
			return std::nullopt;
		}
	}
	// the solution model (GAME_SPEC §4.6, §10)
	const auto finite = [](double v) { return v - v == 0.0; };
	if (!finite(solution.a_phi) || !(solution.b > 0.0) || !finite(solution.b)) {
		set_why(why, "the solution model needs a finite A_phi and a positive b");
		return std::nullopt;
	}
	for (size_t i = 0; i < solution.ions.size(); ++i) {
		if (solution.ions[i].name.empty()) {
			set_why(why, "ion " + std::to_string(i) + " has no name");
			return std::nullopt;
		}
		if (!(solution.ions[i].diffusion >= 0.0) || !finite(solution.ions[i].diffusion)) {
			set_why(why, "ion " + std::string(solution.ions[i].name) + " has a diffusion coefficient that is negative or not finite");
			return std::nullopt;
		}
		if (!(solution.ions[i].walden > 0.0 && solution.ions[i].walden <= 2.0)) { // Stage 65
			set_why(why, "ion " + std::string(solution.ions[i].name) + " has a Walden exponent outside (0, 2]");
			return std::nullopt;
		}
		for (size_t j = 0; j < i; ++j) {
			if (solution.ions[j].name == solution.ions[i].name) {
				set_why(why, "ion " + std::string(solution.ions[i].name) + " is listed twice");
				return std::nullopt;
			}
		}
	}
	for (size_t i = 0; i < solution.viscosity.size(); ++i) {
		const ViscosityPoint &v = solution.viscosity[i];
		if (!(v.kelvin > 0.0) || !finite(v.kelvin) || !(v.pascal_seconds > 0.0) || !finite(v.pascal_seconds) || (i > 0 && !(v.kelvin > solution.viscosity[i - 1].kelvin))) {
			set_why(why, "the solvent's viscosity is a table of positive values at rising temperatures");
			return std::nullopt;
		}
	}
	// (Stage 65) the solvent's dielectric constant, and the ions' size
	for (size_t i = 0; i < solution.dielectric.size(); ++i) {
		const DielectricPoint &d = solution.dielectric[i];
		if (!(d.kelvin > 0.0) || !finite(d.kelvin) || !(d.epsilon > 1.0) || !finite(d.epsilon) || (i > 0 && !(d.kelvin > solution.dielectric[i - 1].kelvin))) {
			set_why(why, "the solvent's dielectric constant is a table of values above 1 at rising temperatures");
			return std::nullopt;
		}
	}
	if (!(solution.ion_size >= 0.0 && solution.ion_size < 1e-8)) {
		set_why(why, "the ions' size is a length from 0 to 100 Angstrom");
		return std::nullopt;
	}
	// the solvent's density (Stage 67): none, or finite with a range, positive at both its ends and between
	if (std::any_of(solution.density.begin(), solution.density.end(), [](double c) { return c != 0.0; })) {
		bool good = std::all_of(solution.density.begin(), solution.density.end(), [&](double c) { return finite(c); }) && finite(solution.density_b) && finite(solution.density_low) &&
				finite(solution.density_high) && solution.density_low < solution.density_high;
		for (int i = 0; good && i <= 100; ++i) {
			const double t = solution.density_low + (solution.density_high - solution.density_low) * i / 100.0;
			double n = 0.0;
			for (size_t k = solution.density.size(); k-- > 0;) {
				n = n * t + solution.density[k];
			}
			good = 1.0 + solution.density_b * t > 0.0 && n > 0.0;
		}
		if (!good) {
			set_why(why, "the solvent's density is finite and positive over its range, a range from low to high");
			return std::nullopt;
		}
	}
	// the solvent's compressibility (Stage 88): none, or finite with a range, positive at both its ends and between
	if (std::any_of(solution.compressibility.begin(), solution.compressibility.end(), [](double c) { return c != 0.0; })) {
		bool good = std::all_of(solution.compressibility.begin(), solution.compressibility.end(), [&](double c) { return finite(c); }) && finite(solution.compressibility_b) &&
				finite(solution.compressibility_low) && finite(solution.compressibility_high) && solution.compressibility_low < solution.compressibility_high;
		for (int i = 0; good && i <= 100; ++i) {
			const double t = solution.compressibility_low + (solution.compressibility_high - solution.compressibility_low) * i / 100.0;
			double n = 0.0;
			for (size_t k = solution.compressibility.size(); k-- > 0;) {
				n = n * t + solution.compressibility[k];
			}
			good = 1.0 + solution.compressibility_b * t > 0.0 && n > 0.0;
		}
		if (!good) {
			set_why(why, "the solvent's compressibility is finite and positive over its range, a range from low to high");
			return std::nullopt;
		}
	}
	const auto ion_count = static_cast<int32_t>(solution.ions.size());
	for (SpeciesDef &s : species) {
		const std::string name(s.id);
		int64_t charge = 0;
		size_t named = 0;
		for (const IonCount &ion : s.ions) {
			if (ion.count == 0 && ion.ion < 0) {
				break;
			}
			if (ion.ion < 0 || ion.ion >= ion_count || ion.count <= 0) {
				set_why(why, "species " + name + " names an ion out of range, or a count that is not positive");
				return std::nullopt;
			}
			charge += static_cast<int64_t>(ion.count) * solution.ions[static_cast<size_t>(ion.ion)].charge;
			++named;
		}
		if (named > 0 && s.phase != Phase::Aqueous) {
			set_why(why, "species " + name + " names ions, and only a dissolved species has them");
			return std::nullopt;
		}
		if (named > 0 && charge != s.charge) {
			set_why(why, "species " + name + ": the charges of its ions do not sum to its own");
			return std::nullopt;
		}
		if (named == 0 && s.phase == Phase::Aqueous) {
			// a neutral particle of its own
			solution.ions.push_back(IonDef{ s.id, s.charge });
			s.ions = {};
			s.ions[0] = IonCount{ static_cast<int32_t>(solution.ions.size() - 1), 1 };
		}
	}
	// (Stage 575, T-FND-6) as many particles as a table has, each kept by a ParticleIndex
	if (solution.ions.size() > static_cast<size_t>(std::numeric_limits<ParticleIndex>::max())) {
		set_why(why, "a table has at most " + std::to_string(std::numeric_limits<ParticleIndex>::max()) + " particles in solution");
		return std::nullopt;
	}
	for (const PairDef &p : solution.pairs) {
		const bool cation = p.cation >= 0 && p.cation < ion_count && solution.ions[static_cast<size_t>(p.cation)].charge > 0;
		const bool anion = p.anion >= 0 && p.anion < ion_count && solution.ions[static_cast<size_t>(p.anion)].charge < 0;
		if (!cation || !anion) {
			set_why(why, "a pair of the solution model is not one cation and one anion");
			return std::nullopt;
		}
		if (!finite(p.beta0) || !finite(p.beta1) || !finite(p.beta2) || !finite(p.c_phi) || !(p.alpha1 > 0.0) || !(p.alpha2 > 0.0) || !finite(p.alpha1) ||
				!finite(p.alpha2)) {
			set_why(why, "a pair of the solution model has a parameter that is not finite, or an alpha that is not positive");
			return std::nullopt;
		}
	}
	// (Stage 427) a volume pair one cation and one anion, its terms finite; A_V finite and not negative
	for (const VolumePairDef &p : solution.volume_pairs) {
		const bool cation = p.cation >= 0 && p.cation < ion_count && solution.ions[static_cast<size_t>(p.cation)].charge > 0;
		const bool anion = p.anion >= 0 && p.anion < ion_count && solution.ions[static_cast<size_t>(p.anion)].charge < 0;
		if (!cation || !anion || !finite(p.beta0) || !finite(p.beta1) || !finite(p.beta2) || !finite(p.c) || !(p.alpha1 > 0.0) || !(p.alpha2 > 0.0) ||
				!finite(p.alpha1) || !finite(p.alpha2)) {
			set_why(why, "a volume pair of the solution model is not one cation and one anion with finite terms and positive alphas");
			return std::nullopt;
		}
	}
	if (!finite(solution.a_v) || solution.a_v < 0.0) {
		set_why(why, "the solution model's A_V is not finite or is negative");
		return std::nullopt;
	}
	// (Stage 321) a theta two different ions of one sign; a psi those and one of the other sign
	const auto charge_of = [&](int32_t i) { return i >= 0 && i < ion_count ? solution.ions[static_cast<size_t>(i)].charge : 0; };
	for (const ThetaDef &t : solution.thetas) {
		if (t.a == t.b || charge_of(t.a) == 0 || charge_of(t.a) * charge_of(t.b) <= 0 || !finite(t.theta)) {
			set_why(why, "a theta of the solution model is not two different ions of one sign, or not finite");
			return std::nullopt;
		}
	}
	for (const NeutralDef &d : solution.neutrals) { // (Stage 850)
		if (d.particle < 0 || d.particle >= ion_count || charge_of(d.particle) != 0 || !finite(d.lambda) || !finite(d.mu) ||
				std::count_if(solution.neutrals.begin(), solution.neutrals.end(), [&](const NeutralDef &e) { return e.particle == d.particle; }) != 1) {
			set_why(why, "a neutral term of the solution model is not one particle of no charge, once, with finite terms");
			return std::nullopt;
		}
	}
	for (const PsiDef &p : solution.psis) {
		if (p.a == p.b || charge_of(p.a) == 0 || charge_of(p.a) * charge_of(p.b) <= 0 || charge_of(p.a) * charge_of(p.c) >= 0 || !finite(p.psi)) {
			set_why(why, "a psi of the solution model is not two different ions of one sign and one of the other, or not finite");
			return std::nullopt;
		}
	}
	table.elements_ = std::move(elements);
	// (Stage 108) each liquid of its own (water is liquid 0): a liquid species, named once, its density's range and its
	// tables by rising temperature; and each pair of liquids two different liquid species, its alpha positive
	// (Stage 575, T-FND-6) as many liquids as a table knows: a cell's arrays are by the liquids it holds (LIQUID_KINDS)
	for (SpeciesDef &s : species) {
		s.liquid = 0; // (derived here, never entered: a table made from another's species sets it again)
		s.solvent_weight = 1.0;
	}
	for (size_t g = 0; g < solution.liquids.size(); ++g) {
		const LiquidDef &l = solution.liquids[g];
		if (l.species < 0 || static_cast<size_t>(l.species) >= species.size() || species[static_cast<size_t>(l.species)].phase != Phase::Liquid ||
				species[static_cast<size_t>(l.species)].liquid != 0) {
			set_why(why, "a liquid of the solution model is not a liquid species, or is listed twice");
			return std::nullopt;
		}
		if (!(l.density_low < l.density_high) || !(l.density[0] > 0.0)) {
			set_why(why, "liquid " + std::string(species[static_cast<size_t>(l.species)].id) + "'s density has no range, or no value");
			return std::nullopt;
		}
		for (size_t i = 1; i < l.viscosity.size(); ++i) {
			if (!(l.viscosity[i].kelvin > l.viscosity[i - 1].kelvin) || !(l.viscosity[i].pascal_seconds > 0.0)) {
				set_why(why, "liquid " + std::string(species[static_cast<size_t>(l.species)].id) + "'s viscosity is not by rising temperature, each positive");
				return std::nullopt;
			}
		}
		for (size_t i = 1; i < l.solvent.size(); ++i) {
			if (!(l.solvent[i].kelvin > l.solvent[i - 1].kelvin)) {
				set_why(why, "liquid " + std::string(species[static_cast<size_t>(l.species)].id) + "'s rows are not by rising temperature");
				return std::nullopt;
			}
		}
		// (Stage 99) its compressibility, where it has one, has a range and is positive; its surface tension's terms
		if (l.compressibility[0] != 0.0 && (!(l.compressibility_low < l.compressibility_high) || !(l.compressibility[0] > 0.0))) {
			set_why(why, "liquid " + std::string(species[static_cast<size_t>(l.species)].id) + "'s compressibility has no range, or is not positive");
			return std::nullopt;
		}
		if (l.tension_tc != 0.0 && (!(l.tension_tc > 0.0) || !(l.tension_a[0] > 0.0) || !(l.tension_n[0] > 0.0))) {
			set_why(why, "liquid " + std::string(species[static_cast<size_t>(l.species)].id) + "'s surface tension has no critical temperature, or no first term");
			return std::nullopt;
		}
		species[static_cast<size_t>(l.species)].liquid = static_cast<int32_t>(g + 1);
		species[static_cast<size_t>(l.species)].dissolves = l.dissolves;
		// (Stage 130) its weight in a solution's solvent: its molar mass over water's (the molality's 18.015 g/mol)
		species[static_cast<size_t>(l.species)].solvent_weight = static_cast<double>(table.molar_mass_[static_cast<size_t>(l.species)]) * 1e-6 / 18.015;
	}
	for (const LiquidPairDef &p : solution.liquid_pairs) {
		const auto liquid = [&](int32_t s) { return s >= 0 && static_cast<size_t>(s) < species.size() && species[static_cast<size_t>(s)].phase == Phase::Liquid; };
		if (!liquid(p.a) || !liquid(p.b) || p.a == p.b || !(p.alpha > 0.0) || !(p.tau_ab - p.tau_ab == 0.0) || !(p.tau_ba - p.tau_ba == 0.0)) {
			set_why(why, "a pair of liquids is not two liquid species with finite taus and a positive alpha");
			return std::nullopt;
		}
	}
	for (const LiquidVolumeDef &v : solution.liquid_volumes) { // (Stage 427)
		const auto liquid = [&](int32_t s) { return s >= 0 && static_cast<size_t>(s) < species.size() && species[static_cast<size_t>(s)].phase == Phase::Liquid; };
		bool ok = liquid(v.a) && liquid(v.b) && v.a != v.b;
		for (const double c : v.coefficients) {
			ok = ok && finite(c);
		}
		if (!ok) {
			set_why(why, "a liquid pair's excess volume is not two liquid species with finite coefficients");
			return std::nullopt;
		}
	}
	table.species_ = std::move(species);
	table.solution_ = std::move(solution);
	// (Stage 341) every change with temperature fitted to the excess's two functions of T (GAME_SPEC §10)
	warm_terms(table.solution_);
	// (Stage 525) what is looked up by: the ids in order, each gas's liquid
	table.by_id_.resize(table.species_.size());
	std::iota(table.by_id_.begin(), table.by_id_.end(), 0);
	std::sort(table.by_id_.begin(), table.by_id_.end(), [&](int32_t a, int32_t b) { return table.species_[static_cast<size_t>(a)].id < table.species_[static_cast<size_t>(b)].id; });
	table.liquid_of_.resize(table.species_.size());
	table.dissolved_of_.resize(table.species_.size());
	for (size_t s = 0; s < table.species_.size(); ++s) {
		const SpeciesDef &d = table.species_[s];
		for (size_t l = 0; d.phase == Phase::Gas && table.dissolved_of_[s].index < 0 && l < table.species_.size(); ++l) {
			const SpeciesDef &aq = table.species_[l];
			if (aq.phase == Phase::Aqueous && !aq.retired && aq.atoms == d.atoms && aq.formula == d.formula) {
				table.dissolved_of_[s] = SpeciesId{ static_cast<int32_t>(l) };
			}
		}
	}
	for (size_t s = 0; s < table.species_.size(); ++s) {
		const SpeciesDef &d = table.species_[s];
		for (size_t l = 0; d.phase == Phase::Gas && d.has_thermo && table.liquid_of_[s].index < 0 && l < table.species_.size(); ++l) {
			const SpeciesDef &liquid = table.species_[l];
			if (liquid.phase == Phase::Liquid && !liquid.wall && liquid.has_thermo && liquid.atoms == d.atoms && liquid.molar_volume > 0.0) {
				table.liquid_of_[s] = SpeciesId{ static_cast<int32_t>(l) };
			}
		}
	}
	// (Stage 525) each particle's own species, the first that is it alone
	table.of_particle_.resize(table.solution_.ions.size());
	for (size_t s = 0; s < table.species_.size(); ++s) {
		const SpeciesDef &d = table.species_[s];
		if (d.phase == Phase::Aqueous && !d.retired && d.ions[0].ion >= 0 && d.ions[0].count == 1 && d.ions[1].count <= 0) {
			SpeciesId &alone = table.of_particle_[static_cast<size_t>(d.ions[0].ion)];
			alone = alone.index < 0 ? SpeciesId{ static_cast<int32_t>(s) } : alone;
		}
	}
	// (Stage 478) every name the rows view, taken into one text of the table's own: the texts given need not outlive it
	{
		size_t size = 0;
		const auto each = [&](const auto &take) {
			for (ElementDef &e : table.elements_) {
				take(e.symbol);
			}
			for (SpeciesDef &s : table.species_) {
				take(s.id);
				take(s.formula);
			}
			for (IonDef &ion : table.solution_.ions) {
				take(ion.name);
			}
		};
		each([&](std::string_view &name) { size += name.size(); });
		auto names = std::make_shared<std::string>();
		names->reserve(size);
		each([&](std::string_view &name) { names->append(name); });
		size_t at = 0;
		each([&](std::string_view &name) {
			name = std::string_view(names->data() + at, name.size());
			at += name.size();
		});
		table.names_ = std::move(names);
	}
	return table;
}

Electrodes::Electrodes(std::vector<HalfReaction> halves, std::vector<Material> materials, ConvectionLaw convection)
		: halves_(std::move(halves)), rows_(std::move(materials)), convection_(convection) {
	couples_.reserve(rows_.size());
	materials_.reserve(rows_.size());
	for (const Material &row : rows_) {
		std::vector<CoupleKinetics> couples;
		for (const Couple &c : row.couples) {
			couples.push_back(CoupleKinetics{ c.half, c.alpha_c, c.alpha_a, c.paths });
		}
		couples_.push_back(std::move(couples));
		materials_.push_back(ElectrodeMaterial{ row.id, row.metal, couples_.back() });
	}
}

int32_t Electrodes::material_of(std::string_view id) const {
	for (size_t m = 0; m < materials_.size(); ++m) {
		if (materials_[m].id == id) {
			return static_cast<int32_t>(m);
		}
	}
	return -1;
}

const Electrodes &SpeciesTable::electrodes() const {
	static const Electrodes none;
	return electrodes_ ? *electrodes_ : none;
}

uint64_t SpeciesTable::Serial::next() {
	static std::atomic<uint64_t> made{ 0 }; // (Stage 383)
	return ++made;
}

std::vector<std::pair<SpeciesId, int32_t>> SpeciesTable::as_species(SpeciesId s) const {
	std::vector<std::pair<SpeciesId, int32_t>> out;
	if (!has(s)) {
		return out;
	}
	const SpeciesDef &def = species(s);
	if (!def.retired) {
		out.emplace_back(s, 1);
		return out;
	}
	for (const IonCount &ion : def.ions) {
		if (ion.count <= 0) {
			break;
		}
		const SpeciesId alone = species_of_particle(ion.ion);
		if (has(alone) && species(alone).charge != 0) {
			out.emplace_back(alone, ion.count);
		}
	}
	return out;
}

SpeciesTable SpeciesTable::idealised(IdealParts parts) const {
	SpeciesTable out = *this;
	SolutionDef &model = out.solution_;
	if (parts.electrolyte) { // (S1) gamma 1: Debye and Hückel's term, Pitzer's pairs and the mixing of like ions, none
		model.a_phi = 0.0;
		model.a_phi_slope = model.a_phi_curve = 0.0; // (Stage 341's change of A_phi with temperature: none either)
		model.a_phi_by_temperature.clear();
		model.pairs.clear();
		model.edged_pairs.clear();
		model.thetas.clear();
		model.psis.clear();
		model.neutrals.clear(); // (Stage 850: a neutral solute's own terms, none)
		model.unsymmetrical = false;
	}
	if (parts.liquids) { // (S2) every pair of liquids mixes ideally: no NRTL pair, none that splits
		model.liquid_pairs.clear();
	}
	if (parts.born) { // (S3) salts as in water: no water's dielectric constant, no Born term
		model.water_dielectric = 0.0;
	}
	// (V1) each liquid's row its value at 25 C: nothing expands, every volume its 25 C one. (Stage 413) V2 holds it too:
	// a liquid that hardly gives but still expands has no stable state in a rigid cell (C_v = C_p - T V alpha^2 / kappa
	// falls below nought), so an incompressible liquid is one of constant density, as a textbook takes it
	if (parts.expansion || parts.compressibility) {
		const auto at25 = [](std::array<double, 6> &n, double &b, double low, double high) {
			if (n[0] == 0.0 && b == 0.0) {
				return; // (none known: nothing expands already)
			}
			const double t = 25.0, end = t < low ? low : t > high ? high : t;
			double top = 0.0, slope = 0.0;
			for (size_t i = n.size(); i-- > 0;) {
				slope = slope * end + top;
				top = top * end + n[i];
			}
			const double under = 1.0 + b * end, rho = top / under, d = (slope * under - top * b) / (under * under);
			n = { rho + d * (t - end), 0.0, 0.0, 0.0, 0.0, 0.0 };
			b = 0.0;
		};
		at25(model.density, model.density_b, model.density_low, model.density_high);
		for (LiquidDef &l : model.liquids) {
			at25(l.density, l.density_b, l.density_low, l.density_high);
		}
	}
	if (parts.compressibility) {
		// (V2; Stage 413) liquids incompressible as their limit: every row a thousandth of the table's (a liquid's own
		// nought is the solvent's, so its too). Nought would leave a rigid sealed cell full of liquid (a tube's slug) with
		// no pressure of its own, for nothing in it gives; a thousandth gives it one, a thousand times stiffer, its volume
		// moving a thousandth as much (as W1's plunger keeps a thousandth of its drag)
		for (double &c : model.compressibility) {
			c *= IDEAL_COMPRESSIBILITY;
		}
		for (LiquidDef &l : model.liquids) {
			for (double &c : l.compressibility) {
				c *= IDEAL_COMPRESSIBILITY;
			}
		}
	}
	if (parts.capillarity) { // (V3) no pull at a liquid's end
		model.capillarity = false;
	}
	if (parts.mixing) { // (V4, Stage 427) no volume of mixing: each liquid's own, each solute's at infinite dilution
		model.a_v = 0.0;
		model.volume_pairs.clear();
		model.liquid_volumes.clear();
	}
	return out;
}

SpeciesId SpeciesTable::find(std::string_view id) const {
	const auto at = std::lower_bound(by_id_.begin(), by_id_.end(), id, [&](int32_t s, std::string_view x) { return species_[static_cast<size_t>(s)].id < x; });
	return at != by_id_.end() && species_[static_cast<size_t>(*at)].id == id ? SpeciesId{ *at } : SpeciesId{};
}

int32_t Reaction::nu(SpeciesId s) const {
	for (const Term &t : terms()) {
		if (t.species == s) {
			return t.nu;
		}
	}
	return 0;
}

std::optional<Reaction> Reaction::make(const SpeciesTable &table, std::string_view id, std::span<const Term> terms, std::string *why, Kinetics kinetics) {
	const std::string name(id);
	if (terms.empty() || terms.size() > static_cast<size_t>(MAX_TERMS)) {
		set_why(why, "reaction " + name + " has 1 to " + std::to_string(MAX_TERMS) + " terms");
		return std::nullopt;
	}
	bool reactant = false;
	bool product = false;
	for (size_t i = 0; i < terms.size(); ++i) {
		if (!table.has(terms[i].species)) {
			set_why(why, "reaction " + name + " names a species the table does not have");
			return std::nullopt;
		}
		if (terms[i].nu == 0) {
			set_why(why, "reaction " + name + " has a zero stoichiometric number");
			return std::nullopt;
		}
		if (table.species(terms[i].species).wall) {
			set_why(why, "reaction " + name + " names a wall species: a vessel's material does not react");
			return std::nullopt;
		}
		for (size_t j = 0; j < i; ++j) {
			if (terms[j].species == terms[i].species) {
				set_why(why, "reaction " + name + " names a species twice");
				return std::nullopt;
			}
		}
		reactant = reactant || terms[i].nu < 0;
		product = product || terms[i].nu > 0;
	}
	if (!reactant || !product) {
		set_why(why, "reaction " + name + " needs a reactant and a product");
		return std::nullopt;
	}
	if (!balanced(table.all_species(), terms)) {
		set_why(why, "reaction " + name + " does not balance in every element and in charge");
		return std::nullopt;
	}
	if (kinetics.law == Kinetics::Law::Scale) { // (Stage 1168) a solid turned into another round it
		const bool solids = table.has(kinetics.in) && table.has(kinetics.driver) && table.species(kinetics.in).phase == Phase::Solid && table.species(kinetics.driver).phase == Phase::Solid;
		bool to = false;
		for (const Term &t : terms) {
			to = to || (t.species == kinetics.driver && t.nu > 0);
		}
		if (!solids || !to || !(table.species(kinetics.in).molar_volume > 0.0) || !(kinetics.film > 0.0) || !std::isfinite(kinetics.film)) {
			set_why(why, "reaction " + name + ": a scale's law goes from a solid of known density to the solid that coats it, with a positive film");
			return std::nullopt;
		}
	}
	if (kinetics.law == Kinetics::Law::Autocatalytic) { // (Stage 914) one of its solids turned into another
		bool from = false, to = false;
		for (const Term &t : terms) {
			const bool solid = table.species(t.species).phase == Phase::Solid;
			from = from || (t.species == kinetics.in && t.nu < 0 && solid);
			to = to || (t.species == kinetics.driver && t.nu > 0 && solid);
		}
		if (!from || !to || !(kinetics.nuclei_share > 0.0) || !std::isfinite(kinetics.nuclei_share)) {
			set_why(why, "reaction " + name + ": an autocatalytic law goes from a solid it uses up to a solid it makes, with a positive nuclei_share");
			return std::nullopt;
		}
	}
	if (kinetics.share_order != 0.0) { // (Stage 1037) its own share, exact over a step only where the solids' moles hold
		int64_t solids = 0;
		for (const Term &t : terms) {
			solids += table.species(t.species).phase == Phase::Solid ? t.nu : 0;
		}
		if (kinetics.law != Kinetics::Law::FirstOrder || !(kinetics.share_order > 0.0) || !std::isfinite(kinetics.share_order) || solids != 0) {
			set_why(why, "reaction " + name + ": a share's order is positive, a first-order law's, where as many moles of solid are made as go");
			return std::nullopt;
		}
	}
	if (kinetics.law == Kinetics::Law::FirstOrder && (table.has(kinetics.driver) || kinetics.catalyst_full != 0.0)) { // (Stage 911) its catalyst
		bool changed = !table.has(kinetics.driver) || table.species(kinetics.driver).phase != Phase::Solid;
		for (const Term &t : terms) {
			changed = changed || t.species == kinetics.driver;
		}
		if (changed || !(kinetics.catalyst_full > 0.0 && kinetics.catalyst_full <= 1.0) || !(kinetics.driver_order > 0.0) || !std::isfinite(kinetics.driver_order)) {
			set_why(why, "reaction " + name + ": a catalyst is a solid the reaction does not change, with a positive order and a full share up to one");
			return std::nullopt;
		}
	}
	if (kinetics.law == Kinetics::Law::FirstOrder || kinetics.law == Kinetics::Law::Autocatalytic || kinetics.law == Kinetics::Law::Scale) {
		bool is_reactant = false;
		for (const Term &t : terms) {
			is_reactant = is_reactant || (t.species == kinetics.in && t.nu < 0);
		}
		if (!is_reactant) {
			set_why(why, "reaction " + name + ": the species its rate is first order in is not one of its reactants");
			return std::nullopt;
		}
		const bool finite = kinetics.prefactor - kinetics.prefactor == 0.0 && kinetics.activation - kinetics.activation == 0.0;
		if (!finite || !(kinetics.prefactor > 0.0) || kinetics.activation < 0.0) {
			set_why(why, "reaction " + name + ": a prefactor is positive, an activation energy is not negative, both are finite");
			return std::nullopt;
		}
	}
	if (kinetics.law == Kinetics::Law::Surface) {
		bool names_solid = false;
		bool driver_ok = !table.has(kinetics.driver);
		for (const Term &t : terms) {
			const SpeciesDef &def = table.species(t.species);
			names_solid = names_solid || (t.species == kinetics.in && def.phase == Phase::Solid && def.molar_volume > 0.0);
			driver_ok = driver_ok || (t.species == kinetics.driver && t.nu < 0 && (def.phase == Phase::Aqueous || def.phase == Phase::Gas)); // (Stage 111: or a gas)
		}
		if (!names_solid) {
			set_why(why, "reaction " + name + ": the solid at whose surface it happens is not one of its solids with a molar volume");
			return std::nullopt;
		}
		if (!driver_ok) {
			set_why(why, "reaction " + name + ": the driver of its rate is not one of its dissolved or gaseous reactants");
			return std::nullopt;
		}
		for (const double v : { kinetics.prefactor, kinetics.activation, kinetics.nucleation, kinetics.nucleation_order, kinetics.secondary, kinetics.secondary_order, kinetics.nucleation_barrier, kinetics.growth_order }) {
			if (!(v >= 0.0) || !(v - v == 0.0)) {
				set_why(why, "reaction " + name + ": a rate's numbers are not negative and are finite");
				return std::nullopt;
			}
		}
		if (!(kinetics.prefactor > 0.0)) {
			set_why(why, "reaction " + name + ": a prefactor is positive");
			return std::nullopt;
		}
	}
	if (kinetics.law == Kinetics::Law::Solution || kinetics.law == Kinetics::Law::Gas) { // (Stage 87) its rate in dissolved species' molalities; (Stage 108) a gas law's in gases' concentrations
		const Phase ordered = kinetics.law == Kinetics::Law::Gas ? Phase::Gas : Phase::Aqueous;
		const bool finite = kinetics.prefactor - kinetics.prefactor == 0.0 && kinetics.activation - kinetics.activation == 0.0;
		if (!finite || !(kinetics.prefactor > 0.0) || kinetics.activation < 0.0) {
			set_why(why, "reaction " + name + ": a prefactor is positive, an activation energy is not negative, both are finite");
			return std::nullopt;
		}
		if (kinetics.order_count < 1 || kinetics.order_count > MAX_ORDERS) {
			set_why(why, "reaction " + name + ": a solution's or a gas law's rate goes with one to " + std::to_string(MAX_ORDERS) + " species");
			return std::nullopt;
		}
		bool in_ordered = false;
		for (int32_t i = 0; i < kinetics.order_count; ++i) {
			const RateOrder &o = kinetics.orders[static_cast<size_t>(i)];
			if (!table.has(o.species) || table.species(o.species).phase != ordered || table.species(o.species).retired) {
				set_why(why, "reaction " + name + (ordered == Phase::Gas ? ": a species a gas law's rate goes with is not a gas" : ": a species its rate goes with is not a dissolved one (a formula unit is its ions)"));
				return std::nullopt;
			}
			if (!(o.order >= 0.0) || !(o.order - o.order == 0.0)) {
				set_why(why, "reaction " + name + ": an order is not negative and is finite");
				return std::nullopt;
			}
			for (int32_t j = 0; j < i; ++j) {
				if (kinetics.orders[static_cast<size_t>(j)].species == o.species) {
					set_why(why, "reaction " + name + ": a species its rate goes with is named twice");
					return std::nullopt;
				}
			}
			in_ordered = in_ordered || (o.species == kinetics.in && o.order > 0.0);
		}
		bool is_reactant = false;
		for (const Term &t : terms) {
			is_reactant = is_reactant || (t.species == kinetics.in && t.nu < 0);
		}
		if (!is_reactant || !in_ordered) {
			set_why(why, "reaction " + name + ": the species a step is exact in is not one of its reactants with an order");
			return std::nullopt;
		}
	}
	Reaction r;
	r.table_ = &table;
	r.kinetics_ = kinetics;
	r.id_ = name;
	for (size_t i = 0; i < terms.size(); ++i) {
		r.terms_[i] = terms[i];
	}
	r.term_count_ = static_cast<int32_t>(terms.size());
	return r;
}

std::optional<HalfReaction> HalfReaction::make(const SpeciesTable &table, std::string_view id, std::span<const Term> terms, int32_t electrons, std::string *why) {
	const std::string name(id);
	if (terms.empty() || terms.size() > static_cast<size_t>(MAX_TERMS)) {
		set_why(why, "half-reaction " + name + " has 1 to " + std::to_string(MAX_TERMS) + " terms");
		return std::nullopt;
	}
	for (size_t i = 0; i < terms.size(); ++i) {
		if (!table.has(terms[i].species)) {
			set_why(why, "half-reaction " + name + " names a species the table does not have");
			return std::nullopt;
		}
		if (terms[i].nu == 0) {
			set_why(why, "half-reaction " + name + " has a zero stoichiometric number");
			return std::nullopt;
		}
		const SpeciesDef &def = table.species(terms[i].species);
		if (def.wall) {
			set_why(why, "half-reaction " + name + " names a wall species: a vessel's material does not react");
			return std::nullopt;
		}
		if (def.retired) {
			set_why(why, "half-reaction " + name + " names a formula unit: a half-reaction is written in ions");
			return std::nullopt;
		}
		for (size_t j = 0; j < i; ++j) {
			if (terms[j].species == terms[i].species) {
				set_why(why, "half-reaction " + name + " names a species twice");
				return std::nullopt;
			}
		}
	}
	if (electrons < 1 || electrons > 8) {
		set_why(why, "half-reaction " + name + " takes 1 to 8 electrons");
		return std::nullopt;
	}
	if (!balanced_half(table.all_species(), terms, electrons)) {
		set_why(why, "half-reaction " + name + " does not balance in every element and in charge with its electrons");
		return std::nullopt;
	}
	HalfReaction h;
	h.id_ = name;
	for (size_t i = 0; i < terms.size(); ++i) {
		h.terms_[i] = terms[i];
		h.solid_[i] = table.species(terms[i].species).phase == Phase::Solid;
	}
	h.term_count_ = static_cast<int32_t>(terms.size());
	h.electrons_ = electrons;
	return h;
}

double formula_units(const SpeciesTable &table, std::span<const std::pair<SpeciesId, double>> dissolved, SpeciesId unit) {
	if (!table.has(unit) || !table.species(unit).retired) {
		return 0.0;
	}
	// a species as its masters: its basis, or itself; a retired unit, its ions' (Stage 64)
	const auto basis_of = [&](SpeciesId s, auto &&add) {
		const SpeciesDef &d = table.species(s);
		if (d.basis[0].count == 0) {
			add(s.index, 1.0);
			return;
		}
		for (const BasisCount &b : d.basis) {
			if (b.count == 0) {
				break;
			}
			add(b.species, static_cast<double>(b.count));
		}
	};
	// what the matter holds of each master
	std::vector<double> held(static_cast<size_t>(table.species_count()), 0.0);
	for (const auto &[s, mol] : dissolved) {
		if (!table.has(s) || table.species(s).phase != Phase::Aqueous) {
			continue;
		}
		for (const auto &[part, count] : table.as_species(s)) {
			basis_of(part, [&, m = mol](int32_t master, double n) { held[static_cast<size_t>(master)] += m * static_cast<double>(count) * n; });
		}
	}
	// the unit's own masters, and the fewest units they make
	std::vector<double> needs(static_cast<size_t>(table.species_count()), 0.0);
	for (const auto &[part, count] : table.as_species(unit)) {
		basis_of(part, [&](int32_t master, double n) { needs[static_cast<size_t>(master)] += static_cast<double>(count) * n; });
	}
	double fewest = 0.0;
	bool any = false;
	for (size_t m = 0; m < needs.size(); ++m) {
		if (needs[m] == 0.0) {
			continue;
		}
		const double whole = held[m] / needs[m]; // a master given up (OH-'s hydrogen ion): the missing over the given
		fewest = !any || whole < fewest ? whole : fewest;
		any = true;
	}
	return fewest > 0.0 ? fewest : 0.0;
}

} // namespace chem
