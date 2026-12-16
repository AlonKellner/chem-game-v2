#include "chemdata/estimate.hpp"

#include "detail.hpp"

#include "chem/formula.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <functional>
#include <set>
#include <stdexcept>

namespace chemdata {

using detail::json;

namespace {

constexpr const char *FILE_NAME = "estimators.json";
constexpr double T25 = 298.15; // K
constexpr double ATM_BAR = 1.01325;
constexpr double NM3_PER_CM3_MOL = 1.0 / 602.214076; // a formula unit's volume from a mole's

constexpr QuantityInfo QUANTITIES[] = {
	{ Quantity::SolidDensity, "solid_density", "g/cm3", chem::Phase::Solid },
	{ Quantity::SolidEnthalpy, "solid_enthalpy", "kJ/mol", chem::Phase::Solid },
	{ Quantity::SolidEntropy, "solid_entropy", "J/mol/K", chem::Phase::Solid },
	{ Quantity::SolidHeatCapacity, "solid_heat_capacity", "J/mol/K", chem::Phase::Solid },
	{ Quantity::GasEnthalpy, "gas_enthalpy", "kJ/mol", chem::Phase::Gas },
	{ Quantity::GasEntropy, "gas_entropy", "J/mol/K", chem::Phase::Gas },
	{ Quantity::GasHeatCapacity, "gas_heat_capacity", "J/mol/K", chem::Phase::Gas },
	{ Quantity::GasDiffusion, "gas_diffusion", "cm2/s", chem::Phase::Gas },
	{ Quantity::SoluteHeatCapacity, "solute_heat_capacity", "J/mol/K", chem::Phase::Aqueous },
	{ Quantity::SoluteVolume, "solute_volume", "cm3/mol", chem::Phase::Aqueous },
	{ Quantity::SoluteDiffusion, "solute_diffusion", "1e-9 m2/s", chem::Phase::Aqueous },
};
constexpr size_t QUANTITY_COUNT = std::size(QUANTITIES);
size_t at(Quantity q) {
	return static_cast<size_t>(q);
}

// a formula's text before its waters, and how many they are: "CuSO4.5H2O"; nought waters where a '.' joins anything else
std::string dry_text(const std::string &formula, int &waters) {
	waters = 0;
	const size_t dot = formula.find('.');
	if (dot == std::string::npos) {
		return formula;
	}
	size_t i = dot + 1;
	int n = 0;
	while (i < formula.size() && formula[i] >= '0' && formula[i] <= '9' && n < 1000) {
		n = n * 10 + (formula[i++] - '0');
	}
	if (formula.substr(i) != "H2O") {
		return formula;
	}
	waters = n == 0 ? 1 : n;
	return formula.substr(0, dot);
}

// an ion's formula as it stands in a solid's, without its charge: "SO4-2" is "SO4"
std::string bare(const std::string &ion) {
	const size_t sign = ion.find_last_of("+-");
	return sign == std::string::npos ? ion : ion.substr(0, sign);
}

// The fewest of the table's ions that make a solid's formula: those whose own formula stands in it as written (so a
// basic carbonate's are copper's, carbonate's and hydroxide's, never a hydroxo complex's), the atoms all taken and no
// charge left.
std::optional<Constitution> constitution_of(const TableSet &set, const SpeciesRow &row, const std::vector<int> &dissolved) {
	Constitution best;
	const std::string dry = dry_text(row.formula, best.waters);
	const auto element = [&](const char *symbol) {
		return static_cast<size_t>(std::find(set.symbols.begin(), set.symbols.end(), symbol) - set.symbols.begin());
	};
	chem::Atoms left = row.atoms;
	if (best.waters > 0) {
		left[element("H")] -= 2 * best.waters;
		left[element("O")] -= best.waters;
	}
	std::vector<int> candidates;
	for (size_t i = 0; i < set.ions.size(); ++i) {
		if (set.ions[i].charge != 0 && dissolved[i] >= 0 && dry.find(bare(set.ions[i].name)) != std::string::npos) {
			candidates.push_back(static_cast<int>(i));
		}
	}
	std::vector<int> counts(candidates.size(), 0), found;
	int fewest = 0;
	const std::function<void(size_t, int, int)> place = [&](size_t k, int taken, int charge) {
		if (!found.empty() && taken >= fewest) {
			return;
		}
		if (k == candidates.size()) {
			if (charge == 0 && taken > 0 && std::all_of(left.begin(), left.end(), [](int32_t n) { return n == 0; })) {
				found = counts;
				fewest = taken;
			}
			return;
		}
		const IonRow &ion = set.ions[static_cast<size_t>(candidates[k])];
		int most = 1000;
		for (size_t e = 0; e < left.size(); ++e) {
			if (ion.atoms[e] > 0) {
				most = std::min(most, static_cast<int>(left[e] / ion.atoms[e]));
			}
		}
		for (int n = 0; n <= most; ++n) {
			counts[k] = n;
			for (size_t e = 0; e < left.size(); ++e) {
				left[e] -= n * ion.atoms[e];
			}
			place(k + 1, taken + n, charge + n * ion.charge);
			for (size_t e = 0; e < left.size(); ++e) {
				left[e] += n * ion.atoms[e];
			}
		}
		counts[k] = 0;
	};
	place(0, 0, 0);
	if (found.empty()) {
		return std::nullopt;
	}
	for (size_t k = 0; k < found.size(); ++k) {
		if (found[k] > 0) {
			best.ions.emplace_back(candidates[k], found[k]);
		}
	}
	return best;
}

// A x = b for a symmetric positive definite A (a ridge's normal equations), by elimination in order
std::vector<double> solve(std::vector<std::vector<double>> a, std::vector<double> b) {
	const size_t n = b.size();
	for (size_t i = 0; i < n; ++i) {
		for (size_t r = i + 1; r < n; ++r) {
			const double f = a[r][i] / a[i][i];
			if (f == 0.0) {
				continue;
			}
			for (size_t c = i; c < n; ++c) {
				a[r][c] -= f * a[i][c];
			}
			b[r] -= f * b[i];
		}
	}
	for (size_t i = n; i-- > 0;) {
		for (size_t c = i + 1; c < n; ++c) {
			b[i] -= a[i][c] * b[c];
		}
		b[i] /= a[i][i];
	}
	return b;
}

double middle(std::vector<double> v) {
	if (v.empty()) {
		return 0.0;
	}
	std::sort(v.begin(), v.end());
	const size_t n = v.size();
	return n % 2 == 1 ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
}

double num(const json &j, const char *key, const std::string &where) {
	if (!j.is_object() || !j.contains(key) || !j.at(key).is_number()) {
		throw std::runtime_error(where + " has no number \"" + key + "\"");
	}
	const double v = j.at(key).get<double>();
	if (!std::isfinite(v)) {
		throw std::runtime_error(where + "/" + key + " is not finite");
	}
	return v;
}
const json &part(const json &j, const char *key, const std::string &where) {
	if (!j.is_object() || !j.contains(key) || !j.at(key).is_object()) {
		throw std::runtime_error(where + " has no \"" + key + "\"");
	}
	return j.at(key);
}
std::array<double, 2> line(const json &j, const std::string &where) {
	return { num(j, "per_nm3", where), num(j, "at_nought", where) };
}
std::array<double, 4> cubic(const json &j, const std::string &where) {
	std::array<double, 4> out{};
	if (!j.is_object() || !j.contains("cp") || !j.at("cp").is_array() || j.at("cp").size() != 4) {
		throw std::runtime_error(where + "/cp is not four numbers");
	}
	for (size_t i = 0; i < 4; ++i) {
		if (!j.at("cp")[i].is_number()) {
			throw std::runtime_error(where + "/cp is not four numbers");
		}
		out[i] = j.at("cp")[i].get<double>();
	}
	return out;
}
void numbers(const json &j, const std::string &where, std::map<std::string, double, std::less<>> &out) {
	for (const auto &[name, v] : j.items()) {
		if (!v.is_number()) {
			throw std::runtime_error(where + "/" + name + " is not a number");
		}
		out[name] = v.get<double>();
	}
}

} // namespace

std::span<const QuantityInfo> quantities() {
	return QUANTITIES;
}
const QuantityInfo &info_of(Quantity q) {
	return QUANTITIES[at(q)];
}

std::optional<std::map<std::string, int>> joback_groups(const Molecule &m) {
	const size_t n = m.atoms.size();
	std::vector<std::vector<std::pair<int, int>>> next(n); // (bond, atom)
	for (size_t b = 0; b < m.bonds.size(); ++b) {
		next[static_cast<size_t>(m.bonds[b].a)].emplace_back(static_cast<int>(b), m.bonds[b].b);
		next[static_cast<size_t>(m.bonds[b].b)].emplace_back(static_cast<int>(b), m.bonds[b].a);
	}
	// what is reached from an atom, a bond left out
	const auto reached = [&](int from, int without) {
		std::vector<bool> seen(n, false);
		std::vector<int> todo{ from };
		seen[static_cast<size_t>(from)] = true;
		while (!todo.empty()) {
			const int a = todo.back();
			todo.pop_back();
			for (const auto &[b, other] : next[static_cast<size_t>(a)]) {
				if (b != without && !seen[static_cast<size_t>(other)]) {
					seen[static_cast<size_t>(other)] = true;
					todo.push_back(other);
				}
			}
		}
		return seen;
	};
	if (n == 0) {
		return std::nullopt;
	}
	const std::vector<bool> whole = reached(0, -1);
	if (!std::all_of(whole.begin(), whole.end(), [](bool b) { return b; })) {
		return std::nullopt; // a salt's ions, not a molecule
	}
	std::vector<bool> ring(n, false);
	for (size_t b = 0; b < m.bonds.size(); ++b) {
		if (reached(m.bonds[b].a, static_cast<int>(b))[static_cast<size_t>(m.bonds[b].b)]) {
			ring[static_cast<size_t>(m.bonds[b].a)] = ring[static_cast<size_t>(m.bonds[b].b)] = true;
		}
	}
	const auto is = [&](int a, const char *symbol) { return m.atoms[static_cast<size_t>(a)].symbol == symbol; };
	std::map<std::string, int> out;
	std::vector<bool> taken(n, false);
	// a carbon with its double-bonded oxygen first, and what else of it makes one group
	for (size_t i = 0; i < n; ++i) {
		const SmilesAtom &atom = m.atoms[i];
		if (atom.symbol != "C" || atom.aromatic) {
			continue;
		}
		int oxo = -1, single = -1;
		for (const auto &[b, other] : next[i]) {
			const int order = m.bonds[static_cast<size_t>(b)].order;
			if (is(other, "O") && order == 2) {
				if (oxo >= 0) {
					return std::nullopt; // carbon dioxide
				}
				oxo = other;
			} else if (is(other, "O") && order == 1) {
				if (single >= 0) {
					return std::nullopt; // a carbonate
				}
				single = other;
			}
		}
		if (oxo < 0) {
			continue;
		}
		if (ring[i]) {
			return std::nullopt; // a ring's carbonyl has a group of its own, not taken
		}
		taken[i] = taken[static_cast<size_t>(oxo)] = true;
		if (single >= 0) {
			taken[static_cast<size_t>(single)] = true;
			++out[m.atoms[static_cast<size_t>(single)].hydrogens == 1 ? "COOH" : "COO"];
		} else {
			++out[atom.hydrogens > 0 ? "CHO" : "CO"];
		}
	}
	for (size_t i = 0; i < n; ++i) {
		const SmilesAtom &atom = m.atoms[i];
		if (atom.charge != 0) {
			return std::nullopt;
		}
		if (taken[i]) {
			continue;
		}
		int doubles = 0, highest = 1;
		bool on_aromatic = false;
		for (const auto &[b, other] : next[i]) {
			const int order = m.bonds[static_cast<size_t>(b)].order;
			doubles += order == 2 ? 1 : 0;
			highest = std::max(highest, order);
			on_aromatic = on_aromatic || m.atoms[static_cast<size_t>(other)].aromatic;
		}
		if (highest > 2 || doubles > 1) {
			return std::nullopt;
		}
		const bool unsaturated = atom.aromatic || doubles == 1;
		std::string group;
		if (atom.symbol == "C") {
			if (atom.hydrogens > (unsaturated ? 2 : 3) || (ring[i] && atom.hydrogens > (unsaturated ? 1 : 2))) {
				return std::nullopt; // methane
			}
			group = std::string(ring[i] ? "ring " : "") + (unsaturated ? "=" : "") + "C" + (atom.hydrogens > 0 ? "H" : "") + (atom.hydrogens > 1 ? std::to_string(atom.hydrogens) : "");
		} else if (atom.symbol == "O" && !ring[i] && !unsaturated) {
			if (atom.hydrogens > 1) {
				return std::nullopt; // water
			}
			group = atom.hydrogens == 1 ? (on_aromatic ? "phenol OH" : "OH") : "O";
		} else if (atom.symbol == "N" && atom.hydrogens == 2) {
			group = "NH2";
		} else if ((atom.symbol == "F" || atom.symbol == "Cl" || atom.symbol == "Br" || atom.symbol == "I") && next[i].size() == 1 && is(next[i][0].second, "C")) {
			group = atom.symbol;
		} else {
			return std::nullopt;
		}
		++out[group];
	}
	return out;
}

void summarize(Score &score) {
	const auto over = [&](double HeldOut::*made, double &typical, double &rms, double &share) {
		std::vector<double> errors, shares;
		double sum = 0.0;
		for (const HeldOut &r : score.rows) {
			const double e = r.*made - r.held;
			errors.push_back(std::abs(e));
			if (r.held != 0.0) {
				shares.push_back(std::abs(e / r.held));
			}
			sum += e * e;
		}
		typical = middle(errors);
		share = middle(shares);
		rms = score.rows.empty() ? 0.0 : std::sqrt(sum / static_cast<double>(score.rows.size()));
	};
	over(&HeldOut::alone, score.typical, score.rms, score.typical_share);
	over(&HeldOut::cold, score.cold_typical, score.cold_rms, score.cold_typical_share);
}

// ---------------------------------------------------------------- the laws

double Estimators::volume_entropy(double nm3, bool hydrated) const {
	const std::array<double, 2> &l = hydrated ? wet_entropy_ : dry_entropy_;
	return l[0] * nm3 + l[1];
}
double Estimators::volume_heat_capacity(double nm3) const {
	return volume_cp_[0] * nm3 + volume_cp_[1];
}
double Estimators::fuller(double volume_a, double mass_a, double volume_b, double mass_b, double kelvin, double bar) const {
	const double mass_ab = 2.0 / (1.0 / mass_a + 1.0 / mass_b);
	const double across = chem::portable::cbrt(volume_a) + chem::portable::cbrt(volume_b);
	return fuller_constant_ * chem::portable::pow(kelvin, fuller_power_) / (bar * std::sqrt(mass_ab) * across * across);
}
double Estimators::joback_enthalpy(const std::map<std::string, int> &groups) const {
	double sum = joback_hf_;
	for (const auto &[name, n] : groups) {
		sum += n * groups_.at(name).hf;
	}
	return sum;
}
double Estimators::joback_gibbs(const std::map<std::string, int> &groups) const {
	double sum = joback_gf_;
	for (const auto &[name, n] : groups) {
		sum += n * groups_.at(name).gf;
	}
	return sum;
}
double Estimators::joback_heat_capacity(const std::map<std::string, int> &groups, double kelvin) const {
	std::array<double, 4> c = joback_cp_;
	for (const auto &[name, n] : groups) {
		for (size_t i = 0; i < c.size(); ++i) {
			c[i] += n * groups_.at(name).cp[i];
		}
	}
	return c[0] + kelvin * (c[1] + kelvin * (c[2] + kelvin * c[3]));
}

// ---------------------------------------------------------------- what the table holds

double Estimators::mass(int species) const {
	int64_t ug = 0;
	const SpeciesRow &row = set_->species[static_cast<size_t>(species)];
	for (size_t e = 0; e < set_->symbols.size(); ++e) {
		ug += row.atoms[e] * set_->masses[e];
	}
	return static_cast<double>(ug) * 1e-6;
}
double Estimators::formula_volume(int species, double density) const {
	return mass(species) / density * NM3_PER_CM3_MOL;
}

std::optional<double> Estimators::given(Quantity q, int species) const {
	const SpeciesRow &row = set_->species[static_cast<size_t>(species)];
	if (row.phase->phase != info_of(q).phase) {
		return std::nullopt;
	}
	const auto some = [](bool there, double v) { return there ? std::optional<double>(v) : std::nullopt; };
	switch (q) {
		case Quantity::SolidDensity: return some(row.density > 0.0, row.density);
		case Quantity::SolidEnthalpy:
		case Quantity::GasEnthalpy: return some(row.has_thermo, row.hf * 1e-3);
		case Quantity::SolidEntropy:
		case Quantity::GasEntropy: return some(row.has_thermo, row.s0);
		case Quantity::SolidHeatCapacity:
		case Quantity::GasHeatCapacity:
		case Quantity::SoluteHeatCapacity: return some(row.has_thermo, row.cp);
		case Quantity::GasDiffusion: return some(row.air_diffusion > 0.0, row.air_diffusion * 1e4);
		case Quantity::SoluteVolume: return some(row.molar_volume != 0.0, row.molar_volume * 1e6);
		case Quantity::SoluteDiffusion: {
			if (row.ions.size() != 1 || row.ions[0].second != 1) {
				return std::nullopt;
			}
			const double d = set_->solution.ions[static_cast<size_t>(row.ions[0].first)].diffusion;
			return some(d > 0.0, d * 1e9);
		}
	}
	return std::nullopt;
}
std::optional<double> Estimators::known(Quantity q, int species) const {
	return known_[at(q)][static_cast<size_t>(species)] ? given(q, species) : std::nullopt;
}
std::optional<double> Estimators::value(Quantity q, int species, Kept kept) const {
	if (kept != Kept::Row) {
		if (const std::optional<double> v = given(q, species)) {
			return v;
		}
	}
	for (const Method &m : methods_) {
		if (m.quantity == q) {
			if (const std::optional<double> v = by(m, species, kept)) {
				return v;
			}
		}
	}
	return std::nullopt;
}

// ---------------------------------------------------------------- the methods

std::optional<double> Estimators::from_parent(Quantity q, int species) const {
	const int p = parents_[static_cast<size_t>(species)];
	const std::optional<double> dry = p < 0 ? std::nullopt : given(q, p);
	if (!dry) {
		return std::nullopt;
	}
	const double waters = constitutions_[static_cast<size_t>(species)]->waters;
	switch (q) {
		case Quantity::SolidDensity: return mass(species) / ((formula_volume(p, *dry) + waters * water_volume_) / NM3_PER_CM3_MOL);
		case Quantity::SolidEnthalpy: return *dry + waters * water_hf_;
		case Quantity::SolidEntropy: return *dry + waters * water_s0_;
		case Quantity::SolidHeatCapacity: return *dry + waters * water_cp_;
		default: return std::nullopt;
	}
}

std::optional<double> Estimators::ionic_value(Quantity q, int species) const {
	const std::optional<double> v = known(q, species);
	if (v && q == Quantity::SolidDensity) {
		return formula_volume(species, *v);
	}
	return v;
}
std::optional<double> Estimators::first_guess(Quantity q, const Constitution &c) const {
	double sum = c.waters * (q == Quantity::SolidDensity ? water_volume_ : water_hf_);
	for (const auto &[ion, n] : c.ions) {
		if (q == Quantity::SolidDensity) {
			int heavy = 0;
			for (size_t e = 0; e < set_->symbols.size(); ++e) {
				heavy += set_->symbols[e] == "H" ? 0 : set_->ions[static_cast<size_t>(ion)].atoms[e];
			}
			sum += n * heavy * atom_volume_;
		} else {
			const SpeciesRow &row = set_->species[static_cast<size_t>(dissolved_[static_cast<size_t>(ion)])];
			if (!row.has_thermo) {
				return std::nullopt;
			}
			sum += n * row.hf * 1e-3;
		}
	}
	return sum;
}
std::optional<double> Estimators::from_ions(Quantity q, int species, Kept kept) const {
	const std::optional<Constitution> &c = constitutions_[static_cast<size_t>(species)];
	const std::optional<double> guess = c ? first_guess(q, *c) : std::nullopt;
	if (!guess) {
		return std::nullopt;
	}
	// what the table's other solids lack of their guesses, shared among their ions: least squares, each ion's share held
	// towards nought by the ridge (an ion no other solid has keeps its guess)
	std::vector<int> columns(set_->ions.size(), -1);
	std::vector<std::pair<int, double>> rows; // (species, what its guess lacks)
	int count = 0;
	for (size_t s = 0; s < set_->species.size(); ++s) {
		const int other = static_cast<int>(s);
		if (!constitutions_[s] || (other == species && kept != Kept::Nothing)) {
			continue;
		}
		const std::optional<double> v = ionic_value(q, other), g = first_guess(q, *constitutions_[s]);
		if (!v || !g) {
			continue;
		}
		rows.emplace_back(other, *v - *g);
		for (const auto &[ion, n] : constitutions_[s]->ions) {
			int &column = columns[static_cast<size_t>(ion)];
			column = column < 0 ? count++ : column;
		}
	}
	std::vector<std::vector<double>> a(static_cast<size_t>(count), std::vector<double>(static_cast<size_t>(count), 0.0));
	std::vector<double> b(static_cast<size_t>(count), 0.0);
	for (size_t i = 0; i < a.size(); ++i) {
		a[i][i] = q == Quantity::SolidDensity ? volume_ridge_ : enthalpy_ridge_;
	}
	for (const auto &[other, lacks] : rows) {
		const Constitution &o = *constitutions_[static_cast<size_t>(other)];
		for (const auto &[i, n] : o.ions) {
			const size_t ci = static_cast<size_t>(columns[static_cast<size_t>(i)]);
			b[ci] += n * lacks;
			for (const auto &[j, k] : o.ions) {
				a[ci][static_cast<size_t>(columns[static_cast<size_t>(j)])] += n * k;
			}
		}
	}
	const std::vector<double> share = solve(std::move(a), std::move(b));
	double sum = *guess;
	for (const auto &[ion, n] : c->ions) {
		const int column = columns[static_cast<size_t>(ion)];
		sum += column < 0 ? 0.0 : n * share[static_cast<size_t>(column)];
	}
	if (q == Quantity::SolidDensity) {
		return sum > 0.0 ? std::optional<double>(mass(species) * NM3_PER_CM3_MOL / sum) : std::nullopt;
	}
	return sum;
}

std::optional<double> Estimators::from_parts(Quantity q, int species) const {
	// its masters (GAME_SPEC §4.6), a proton taken away read as ammonia made of ammonium, else as a hydroxide taken up
	const SpeciesRow &row = set_->species[static_cast<size_t>(species)];
	const auto named = [&](const char *formula) {
		for (size_t s = 0; s < set_->species.size(); ++s) {
			const SpeciesRow &r = set_->species[s];
			if (r.phase->phase == chem::Phase::Aqueous && !r.retired && r.formula == formula) {
				return static_cast<int>(s);
			}
		}
		return -1;
	};
	const int proton = named("H+1"), ammonium = named("NH4+1"), ammonia = named("NH3"), hydroxide = named("OH-1");
	if (row.basis.empty() || species == ammonia || species == hydroxide || proton < 0) {
		return std::nullopt;
	}
	int protons = 0, ammoniums = 0;
	std::vector<std::pair<int, int>> parts;
	for (const auto &[s, n] : row.basis) {
		if (s == proton) {
			protons += n;
		} else if (s == ammonium) {
			ammoniums += n;
		} else {
			parts.emplace_back(s, n);
		}
	}
	const int freed = std::max(0, std::min(ammoniums, -protons));
	parts.emplace_back(ammonia, freed);
	parts.emplace_back(ammonium, ammoniums - freed);
	protons += freed;
	parts.emplace_back(protons < 0 ? hydroxide : proton, protons < 0 ? -protons : protons);
	double sum = 0.0;
	for (const auto &[s, n] : parts) {
		if (n == 0) {
			continue;
		}
		if (s < 0) {
			return std::nullopt;
		}
		// (the proton's volume is nought by convention, which the table gives as none)
		const std::optional<double> v = s == proton && q == Quantity::SoluteVolume ? std::optional<double>(0.0) : given(q, s);
		if (!v) {
			return std::nullopt;
		}
		sum += n * *v;
	}
	return sum;
}

std::optional<double> Estimators::by(const Method &m, int species, Kept kept) const {
	const SpeciesRow &row = set_->species[static_cast<size_t>(species)];
	const Quantity q = m.quantity;
	if (row.phase->phase != info_of(q).phase || row.retired) {
		return std::nullopt;
	}
	if (m.id.starts_with("hydrate_")) {
		return from_parent(q, species);
	}
	if (m.id == "ion_volumes" || m.id == "ion_enthalpies") {
		return from_ions(q, species, kept);
	}
	if (m.id == "volume_entropy" || m.id == "volume_heat_capacity") {
		const std::optional<Constitution> &c = constitutions_[static_cast<size_t>(species)];
		const std::optional<double> density = c ? value(Quantity::SolidDensity, species, kept) : std::nullopt;
		if (!density) {
			return std::nullopt;
		}
		const double nm3 = formula_volume(species, *density);
		return q == Quantity::SolidEntropy ? volume_entropy(nm3, c->waters > 0) : volume_heat_capacity(nm3);
	}
	if (m.id == "kopp") {
		double sum = 0.0;
		int elements = 0;
		for (size_t e = 0; e < set_->symbols.size(); ++e) {
			if (row.atoms[e] > 0) {
				const auto own = kopp_.find(set_->symbols[e]);
				sum += row.atoms[e] * (own == kopp_.end() ? kopp_other_ : own->second);
				++elements;
			}
		}
		return elements > 1 ? std::optional<double>(sum) : std::nullopt; // a rule for compounds
	}
	if (m.id.starts_with("joback_")) {
		const std::optional<std::map<std::string, int>> groups = row.has_structure ? joback_groups(row.structure) : std::nullopt;
		if (!groups) {
			return std::nullopt;
		}
		for (const auto &[name, n] : *groups) {
			if (!groups_.contains(name)) {
				return std::nullopt;
			}
		}
		if (q == Quantity::GasEnthalpy) {
			return joback_enthalpy(*groups);
		}
		if (q == Quantity::GasHeatCapacity) {
			return joback_heat_capacity(*groups, T25);
		}
		// its entropy: its elements', and what its formation's enthalpy and Gibbs energy leave
		double sum = (joback_enthalpy(*groups) - joback_gibbs(*groups)) * 1e3 / T25;
		for (size_t e = 0; e < set_->symbols.size(); ++e) {
			if (row.atoms[e] == 0) {
				continue;
			}
			bool found = false;
			for (const SpeciesRow &r : set_->species) {
				const bool alone = r.atoms[e] > 0 && std::count_if(r.atoms.begin(), r.atoms.end(), [](int32_t n) { return n > 0; }) == 1;
				if (!found && alone && r.has_thermo && r.hf == 0.0 && r.s0 > 0.0 && r.phase->phase != chem::Phase::Aqueous) {
					sum += r.s0 * row.atoms[e] / r.atoms[e];
					found = true;
				}
			}
			if (!found) {
				return std::nullopt;
			}
		}
		return sum;
	}
	if (m.id == "fuller") {
		double volume = 0.0;
		if (const auto whole = fuller_molecules_.find(row.formula); whole != fuller_molecules_.end()) {
			volume = whole->second;
		} else {
			for (size_t e = 0; e < set_->symbols.size(); ++e) {
				if (row.atoms[e] > 0) {
					const auto own = fuller_atoms_.find(set_->symbols[e]);
					if (own == fuller_atoms_.end()) {
						return std::nullopt;
					}
					volume += row.atoms[e] * own->second;
				}
			}
			int atoms = 0, bonds = 0; // the aromatic ones: in one piece, a ring for each bond past a tree's
			for (const SmilesAtom &atom : row.structure.atoms) {
				atoms += atom.aromatic ? 1 : 0;
			}
			for (const SmilesBond &bond : row.structure.bonds) {
				bonds += bond.order == 0 ? 1 : 0;
			}
			volume += atoms > 0 ? (bonds - atoms + 1) * fuller_ring_ : 0.0;
		}
		return volume > 0.0 ? std::optional<double>(fuller(volume, mass(species), air_volume_, air_mass_, T25, ATM_BAR)) : std::nullopt;
	}
	if (m.id == "parts_heat_capacity" || m.id == "parts_volume") {
		return from_parts(q, species);
	}
	if (m.id == "charge_diffusion") {
		// as the table's other ions of its charge's size: their geometric mean (but for the two whose protons hop)
		if (row.charge == 0) {
			return std::nullopt;
		}
		double sum = 0.0;
		int n = 0;
		for (size_t s = 0; s < set_->species.size(); ++s) {
			const SpeciesRow &r = set_->species[s];
			if (std::abs(r.charge) != std::abs(row.charge) || r.retired || r.formula == "H+1" || r.formula == "OH-1" ||
					(static_cast<int>(s) == species && kept != Kept::Nothing)) {
				continue;
			}
			if (const std::optional<double> d = known(q, static_cast<int>(s))) {
				sum += chem::portable::log(*d);
				++n;
			}
		}
		return n > 0 && row.formula != "H+1" && row.formula != "OH-1" ? std::optional<double>(chem::portable::exp(sum / n)) : std::nullopt;
	}
	return std::nullopt;
}

const Method *Estimators::method(std::string_view id) const {
	for (const Method &m : methods_) {
		if (m.id == id) {
			return &m;
		}
	}
	return nullptr;
}
const Score &Estimators::score(const Method &m) const {
	return scores_[static_cast<size_t>(&m - methods_.data())];
}
std::optional<Estimate> Estimators::best(Quantity q, int species, Kept kept) const {
	for (const Method &m : methods_) {
		if (m.quantity == q) {
			if (const std::optional<double> v = by(m, species, kept)) {
				return Estimate{ *v, &m, score(m).rms };
			}
		}
	}
	return std::nullopt;
}
std::vector<std::pair<int, Quantity>> Estimators::missing() const {
	std::vector<std::pair<int, Quantity>> out;
	for (size_t s = 0; s < set_->species.size(); ++s) {
		const int species = static_cast<int>(s);
		for (const QuantityInfo &q : QUANTITIES) {
			if (set_->species[s].phase->phase == q.phase && !set_->species[s].wall && !given(q.quantity, species) && best(q.quantity, species)) {
				out.emplace_back(species, q.quantity);
			}
		}
	}
	return out;
}

// ---------------------------------------------------------------- made

void Estimators::read(const Files &files) {
	const json j = detail::load(files, FILE_NAME, "chem-estimators/1");
	const json &hydrate = part(j, "hydrate", "");
	water_volume_ = num(hydrate, "volume_nm3", "hydrate");
	water_hf_ = num(hydrate, "hf_kj", "hydrate");
	water_s0_ = num(hydrate, "s0", "hydrate");
	water_cp_ = num(hydrate, "cp", "hydrate");
	const json &entropy = part(j, "volume_entropy", "");
	dry_entropy_ = line(part(entropy, "anhydrous", "volume_entropy"), "volume_entropy/anhydrous");
	wet_entropy_ = line(part(entropy, "hydrated", "volume_entropy"), "volume_entropy/hydrated");
	volume_cp_ = line(part(j, "volume_heat_capacity", ""), "volume_heat_capacity");
	numbers(part(j, "kopp", ""), "kopp", kopp_);
	kopp_other_ = num(j.at("kopp"), "other", "kopp");
	kopp_.erase("other");
	atom_volume_ = num(part(j, "ion_volumes", ""), "atom_nm3", "ion_volumes");
	volume_ridge_ = num(j.at("ion_volumes"), "ridge", "ion_volumes");
	enthalpy_ridge_ = num(part(j, "ion_enthalpies", ""), "ridge", "ion_enthalpies");
	if (!(volume_ridge_ > 0.0) || !(enthalpy_ridge_ > 0.0)) {
		throw std::runtime_error("a ridge is not positive");
	}
	const json &f = part(j, "fuller", "");
	fuller_constant_ = num(f, "constant", "fuller");
	fuller_power_ = num(f, "power", "fuller");
	air_volume_ = num(f, "air_volume", "fuller");
	air_mass_ = num(f, "air_mass", "fuller");
	fuller_ring_ = num(f, "ring", "fuller");
	numbers(part(f, "atoms", "fuller"), "fuller/atoms", fuller_atoms_);
	numbers(part(f, "molecules", "fuller"), "fuller/molecules", fuller_molecules_);
	const json &jo = part(j, "joback", "");
	joback_hf_ = num(jo, "hf_kj", "joback");
	joback_gf_ = num(jo, "gf_kj", "joback");
	joback_cp_ = cubic(jo, "joback");
	for (const auto &[name, g] : part(jo, "groups", "joback").items()) {
		const std::string where = "joback/groups/" + name;
		groups_[name] = Group{ num(g, "hf_kj", where), num(g, "gf_kj", where), cubic(g, where) };
	}
}

void Estimators::resolve(const Sources &sources) {
	const size_t n = set_->species.size();
	// an ion's dissolved species, then each solid's ions and a hydrate's dry parent
	dissolved_.assign(set_->ions.size(), -1);
	for (size_t s = 0; s < n; ++s) {
		const SpeciesRow &r = set_->species[s];
		if (r.phase->phase == chem::Phase::Aqueous && !r.retired && r.ions.size() == 1 && r.ions[0].second == 1) {
			int &d = dissolved_[static_cast<size_t>(r.ions[0].first)];
			d = d < 0 ? static_cast<int>(s) : d;
		}
	}
	constitutions_.assign(n, std::nullopt);
	parents_.assign(n, -1);
	for (size_t s = 0; s < n; ++s) {
		const SpeciesRow &r = set_->species[s];
		if (r.phase->phase != chem::Phase::Solid || r.wall) {
			continue;
		}
		constitutions_[s] = constitution_of(*set_, r, dissolved_);
		int waters = 0;
		const std::string dry = dry_text(r.formula, waters);
		for (size_t p = 0; p < n && waters > 0 && constitutions_[s]; ++p) {
			if (set_->species[p].phase->phase == chem::Phase::Solid && set_->species[p].formula == dry) {
				parents_[s] = static_cast<int>(p);
			}
		}
	}
	// which values are measured or calibrated: by their entries in the sources
	known_.assign(QUANTITY_COUNT, std::vector<bool>(n, false));
	const auto sure = [&](const std::string &path) {
		const SourceEntry *e = sources.of(path);
		return e != nullptr && (e->kind == ValueClass::Measured || e->kind == ValueClass::Calibrated);
	};
	for (const QuantityInfo &q : QUANTITIES) {
		for (size_t s = 0; s < n; ++s) {
			const SpeciesRow &r = set_->species[s];
			if (r.retired || !given(q.quantity, static_cast<int>(s))) {
				continue;
			}
			std::string path = "species.json/species/" + r.id + "/";
			switch (q.quantity) {
				case Quantity::SolidDensity: path += "density"; break;
				case Quantity::SolidEnthalpy:
				case Quantity::GasEnthalpy: path += "thermo/hf_kj"; break;
				case Quantity::SolidEntropy:
				case Quantity::GasEntropy: path += "thermo/s0"; break;
				case Quantity::SolidHeatCapacity:
				case Quantity::GasHeatCapacity:
				case Quantity::SoluteHeatCapacity: path += "thermo/cp"; break;
				case Quantity::GasDiffusion: path += "air_diffusion/cm2_s"; break;
				case Quantity::SoluteVolume: path += "volume_cm3"; break;
				case Quantity::SoluteDiffusion: path = "solutions.json/diffusion/" + set_->ions[static_cast<size_t>(r.ions[0].first)].name; break;
			}
			known_[at(q.quantity)][s] = sure(path);
		}
	}
}

std::shared_ptr<const Estimators> Estimators::make(const Files &files, std::shared_ptr<const TableSet> set, std::shared_ptr<const Sources> sources, std::string &why) {
	std::shared_ptr<Estimators> out(new Estimators());
	out->set_ = std::move(set);
	try {
		out->read(files);
	} catch (const std::exception &e) {
		why = e.what();
		if (why.find(FILE_NAME) == std::string::npos) {
			why = files.where + FILE_NAME + ": " + why;
		}
		return nullptr;
	}
	out->resolve(*sources);
	// in the order they are asked: a quantity's first that applies is its estimate
	out->methods_ = {
		{ "hydrate_density", Quantity::SolidDensity, "a hydrate from its dry salt, each water the same volume" },
		{ "ion_volumes", Quantity::SolidDensity, "its ions' volumes, fitted to the table's other solids" },
		{ "hydrate_enthalpy", Quantity::SolidEnthalpy, "a hydrate from its dry salt, each water the same enthalpy" },
		{ "ion_enthalpies", Quantity::SolidEnthalpy, "its ions' in water, each ion's share of the difference fitted to the table's other solids" },
		{ "hydrate_entropy", Quantity::SolidEntropy, "a hydrate from its dry salt, each water the same entropy" },
		{ "volume_entropy", Quantity::SolidEntropy, "by its formula unit's volume" },
		{ "hydrate_heat_capacity", Quantity::SolidHeatCapacity, "a hydrate from its dry salt, each water the same heat capacity" },
		{ "kopp", Quantity::SolidHeatCapacity, "the sum of its atoms' (Neumann and Kopp)" },
		{ "volume_heat_capacity", Quantity::SolidHeatCapacity, "by its formula unit's volume" },
		{ "joback_enthalpy", Quantity::GasEnthalpy, "the sum of its groups' (Joback and Reid)" },
		{ "joback_entropy", Quantity::GasEntropy, "from its groups' enthalpy and Gibbs energy of formation (Joback and Reid), and its elements' entropies" },
		{ "joback_heat_capacity", Quantity::GasHeatCapacity, "the sum of its groups' (Joback and Reid)" },
		{ "fuller", Quantity::GasDiffusion, "by its mass and its atoms' diffusion volumes (Fuller, Schettler and Giddings)" },
		{ "parts_heat_capacity", Quantity::SoluteHeatCapacity, "the sum of its parts', the binding's own change nought" },
		{ "parts_volume", Quantity::SoluteVolume, "the sum of its parts', the binding's own change nought" },
		{ "charge_diffusion", Quantity::SoluteDiffusion, "as the table's other ions of its charge" },
	};
	// each method's hold-out: every row the data is sure of, kept from it
	for (const Method &m : out->methods_) {
		Score score;
		for (size_t s = 0; s < out->set_->species.size(); ++s) {
			const int species = static_cast<int>(s);
			const std::optional<double> held = out->known(m.quantity, species);
			const std::optional<double> alone = held ? out->by(m, species, Kept::Value) : std::nullopt;
			if (alone) {
				score.rows.push_back(HeldOut{ species, *held, *alone, out->by(m, species, Kept::Row).value_or(*alone) });
			}
		}
		summarize(score);
		out->scores_.push_back(std::move(score));
	}
	return out;
}

} // namespace chemdata
