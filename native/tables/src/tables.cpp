// A table set read from the data's files (GAME_SPEC §4.1 "A table set"; Stage 478): chemdata/tables.hpp. The species,
// the solution model, the reactions and the electrodes here (what chem_datagen read and refused, in its words, since
// Stage 0); the media in media.cpp.
#include "chemdata/tables.hpp"

#include "chem/formula.hpp"
#include "chem/math.hpp"
#include "chem/thermo.hpp"
#include "acids.hpp"
#include "detail.hpp"
#include "phases.hpp"
#include "salts.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#include <tuple>

namespace chemdata {

namespace detail {

[[noreturn]] void fail(const std::string &file, const std::string &message) {
	throw std::runtime_error(file + ": " + message);
}

bool has(const Files &files, const char *name) {
	std::string text;
	return files.read && files.read(name, text);
}

std::string text_of(const Files &files, const std::string &name) {
	std::string text;
	if (!files.read || !files.read(name, text)) {
		fail(files.where + name, "cannot be read");
	}
	return text;
}

double number(const std::string &cell) {
	std::istringstream in(cell);
	in.imbue(std::locale::classic());
	double v = 0.0;
	if (!(in >> v)) {
		throw std::runtime_error("\"" + cell + "\" is not a number");
	}
	return v;
}

json load(const Files &files, const char *name, const char *format) {
	json j;
	try {
		j = json::parse(text_of(files, name), nullptr, true, true);
	} catch (const json::parse_error &e) {
		fail(files.where + name, std::string("is not JSON: ") + e.what()); // (Stage 478: by its name, for a set read in play)
	}
	if (!j.is_object() || j.value("format", "") != format) {
		fail(files.where + name, std::string("\"format\" is not \"") + format + "\"");
	}
	return j;
}

} // namespace detail

namespace {

using namespace detail;

// (Stage 341) a parameter's change with temperature, pitzer.dat's A1 to A5: absent, none; fewer, the rest nought
chem::Tempered tempered(const json &entry, const char *key) {
	chem::Tempered t{};
	if (!entry.contains(key)) {
		return t;
	}
	const json &a = entry.at(key);
	if (!a.is_array() || a.size() > t.size()) {
		fail("solutions.json", std::string("a temperature term \"") + key + "\" is A1 to A5: at most five numbers");
	}
	for (size_t i = 0; i < a.size(); ++i) {
		t[i] = a[i].get<double>();
	}
	return t;
}

// "1.008" g/mol -> 1008000 ug/mol, exactly (at most 6 decimals, never a float)
int64_t parse_mass(const std::string &text, const std::string &file) {
	int64_t whole = 0;
	int64_t fraction = 0;
	int decimals = 0;
	bool point = false;
	bool any = false;
	for (const char ch : text) {
		if (ch == '.' && !point) {
			point = true;
		} else if (ch >= '0' && ch <= '9') {
			any = true;
			if (point) {
				if (++decimals > 6) {
					fail(file, "mass \"" + text + "\" has more than 6 decimals");
				}
				fraction = fraction * 10 + (ch - '0');
			} else {
				whole = whole * 10 + (ch - '0');
				if (whole > 1000) {
					fail(file, "mass \"" + text + "\" is too large");
				}
			}
		} else {
			fail(file, "mass \"" + text + "\" is not a decimal number");
		}
	}
	if (!any) {
		fail(file, "an empty mass");
	}
	for (; decimals < 6; ++decimals) {
		fraction *= 10;
	}
	return whole * 1000000 + fraction;
}

bool is_identifier(const std::string &s) {
	if (s.empty() || !(s[0] >= 'a' && s[0] <= 'z')) {
		return false;
	}
	for (const char ch : s) {
		if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_')) {
			return false;
		}
	}
	return true;
}

constexpr PhaseName PHASES[] = {
	{ "s", chem::Phase::Solid, "Phase::Solid" },
	{ "l", chem::Phase::Liquid, "Phase::Liquid" },
	{ "g", chem::Phase::Gas, "Phase::Gas" },
	{ "aq", chem::Phase::Aqueous, "Phase::Aqueous" },
};

} // namespace

const PhaseName &detail::phase_of(chem::Phase phase) {
	const PhaseName *out = &PHASES[0];
	for (const PhaseName &p : PHASES) {
		out = p.phase == phase ? &p : out;
	}
	return *out;
}

namespace {

void read(const Files &files, TableSet &set) {
	// ---- elements
	const std::string elements_file = files.where + "elements.json";
	const json elements_json = load(files, "elements.json", "chem-elements/1");
	std::vector<std::string> &symbols = set.symbols;
	std::vector<int64_t> &masses = set.masses;
	for (const json &e : elements_json.at("elements")) {
		symbols.push_back(e.at("symbol").get<std::string>());
		masses.push_back(parse_mass(e.at("mass").get<std::string>(), elements_file));
	}
	if (symbols.size() > static_cast<size_t>(chem::MAX_ELEMENTS)) {
		fail(elements_file, "more elements than chem::MAX_ELEMENTS");
	}

	// ---- species
	std::string why;
	const std::string species_file = files.where + "species.json";
	const json species_json = load(files, "species.json", "chem-species/1");
	std::vector<SpeciesRow> &species = set.species;
	std::vector<IonRow> &ions = set.ions;
	chemdata::Names names; // (Stage 470) each species by its id, and by "H2O(g)" where one alone has it
	for (const json &s : species_json.at("species")) {
		SpeciesRow row;
		row.id = s.at("id").get<std::string>();
		row.formula = s.at("formula").get<std::string>();
		row.charge = s.value("charge", 0);
		if (s.contains("thermo")) {
			const json &t = s.at("thermo");
			row.has_thermo = true;
			// (a zero written "-0.0" is nought: + 0.0 leaves no negative zero, as the build's own tables never held one,
			// their numbers printed and compiled)
			row.hf = t.at("hf_kj").get<double>() * 1000.0 + 0.0;
			row.cp = t.at("cp").get<double>() + 0.0;
			row.s0 = t.at("s0").get<double>() + 0.0;
		}
		if (!is_identifier(row.id)) {
			fail(species_file, "species id \"" + row.id + "\" is not a lower-case identifier");
		}
		const std::string phase = s.at("phase").get<std::string>();
		for (const PhaseName &p : PHASES) {
			if (phase == p.text) {
				row.phase = &p;
			}
		}
		if (row.phase == nullptr) {
			fail(species_file, "species " + row.id + ": phase \"" + phase + "\" is not s, l, g or aq");
		}
		row.wall = s.value("wall", false);
		row.density = s.value("density", 0.0);
		if (row.density < 0.0 || (row.density > 0.0 && (row.phase->phase == chem::Phase::Gas || row.phase->phase == chem::Phase::Aqueous))) {
			fail(species_file, "species " + row.id + ": a density is positive, and only a solid or a liquid has one");
		}
		chemdata::AtomCounts counts;
		// (Stage 63) an ion's formula ends in its charge, "SO4-2": the charge read off it, the rest a formula
		std::string bare = row.formula;
		if (const size_t sign = row.formula.find_last_of("+-"); sign != std::string::npos && sign > 0 && sign + 1 < row.formula.size() &&
				row.formula.find_first_not_of("0123456789", sign + 1) == std::string::npos) {
			const int charge = std::stoi(row.formula.substr(sign + 1)) * (row.formula[sign] == '-' ? -1 : 1);
			if (row.phase->phase != chem::Phase::Aqueous || (s.contains("charge") && row.charge != charge)) {
				fail(species_file, "species " + row.id + ": an ion is dissolved, and its charge is its formula's");
			}
			row.charge = charge;
			bare = row.formula.substr(0, sign);
		}
		row.retired = s.value("retired", false);
		if (row.retired && (row.phase->phase != chem::Phase::Aqueous || !s.contains("ions"))) {
			fail(species_file, "species " + row.id + ": a retired species is a dissolved formula unit, with its ions");
		}
		if (!chemdata::parse_formula(bare, counts, why)) {
			fail(species_file, "species " + row.id + ": formula \"" + row.formula + "\": " + why);
		}
		for (const auto &[symbol, n] : counts) {
			size_t e = 0;
			while (e < symbols.size() && symbols[e] != symbol) {
				++e;
			}
			if (e == symbols.size()) {
				fail(species_file, "species " + row.id + ": element " + symbol + " is not in elements.json");
			}
			row.atoms[e] = n;
		}
		// what it is made of in solution (GAME_SPEC §4.6): its ions' elements and
		// charges sum to its own
		if (s.contains("ions")) {
			if (row.phase->phase != chem::Phase::Aqueous) {
				fail(species_file, "species " + row.id + ": only a dissolved species has ions");
			}
			for (const auto &[name, count_json] : s.at("ions").items()) {
				const int count = count_json.get<int>();
				if (is_identifier(name) && count > 0) { // (Stage 470) a dissolved species' own particle, by its id
					row.ion_ids.emplace_back(name, count);
					continue;
				}
				const size_t sign = name.find_last_of("+-");
				if (sign == std::string::npos || sign == 0 || sign + 1 >= name.size() || count <= 0) {
					fail(species_file, "species " + row.id + ": ion \"" + name + "\" is not a formula, a sign and a charge, with a positive count");
				}
				int index = -1;
				for (size_t i = 0; i < ions.size(); ++i) {
					index = ions[i].name == name ? static_cast<int>(i) : index;
				}
				if (index < 0) {
					IonRow ion;
					ion.name = name;
					ion.charge = std::stoi(name.substr(sign + 1)) * (name[sign] == '-' ? -1 : 1);
					chemdata::AtomCounts ion_counts;
					if (!chemdata::parse_formula(name.substr(0, sign), ion_counts, why)) {
						fail(species_file, "species " + row.id + ": ion \"" + name + "\": " + why);
					}
					for (const auto &[symbol, n] : ion_counts) {
						size_t e = 0;
						while (e < symbols.size() && symbols[e] != symbol) {
							++e;
						}
						if (e == symbols.size()) {
							fail(species_file, "species " + row.id + ": ion " + name + ": element " + symbol + " is not in elements.json");
						}
						ion.atoms[e] = n;
					}
					index = static_cast<int>(ions.size());
					ions.push_back(ion);
				}
				row.ions.emplace_back(index, count);
			}
			row.names_ions = !row.ions.empty() || !row.ion_ids.empty();
		}
		// (Stage 470) its structure (chem/smiles.hpp): the same atoms and charge as its formula
		if (s.contains("smiles")) {
			const std::string smiles = s.at("smiles").get<std::string>();
			if (!chemdata::parse_smiles(smiles, row.structure, why)) {
				fail(species_file, "species " + row.id + ": smiles \"" + smiles + "\": " + why);
			}
			int structure_charge = 0;
			chem::Atoms structure_atoms{};
			for (const auto &[symbol, n] : chemdata::atom_counts(row.structure, &structure_charge)) {
				size_t e = 0;
				while (e < symbols.size() && symbols[e] != symbol) {
					++e;
				}
				if (e == symbols.size()) {
					fail(species_file, "species " + row.id + ": smiles \"" + smiles + "\": element " + symbol + " is not in elements.json");
				}
				structure_atoms[e] = n;
			}
			if (structure_atoms != row.atoms || structure_charge != row.charge) {
				fail(species_file, "species " + row.id + ": smiles \"" + smiles + "\" does not hold its formula's atoms and charge");
			}
			row.has_structure = true;
		}
		row.form = s.value("form", std::string());
		if (s.contains("form") && !is_identifier(row.form)) {
			fail(species_file, "species " + row.id + ": form \"" + row.form + "\" is not a lower-case identifier");
		}
		if (s.contains("basis")) {
			// (Stage 64) its masters by their formulas ("CO3-2": 1, "H+1": 1), resolved once every species is read
			for (const auto &[name, count_json] : s.at("basis").items()) {
				const int count = count_json.get<int>();
				if (count == 0) {
					fail(species_file, "species " + row.id + ": a basis names " + name + " with a count of nought");
				}
				row.basis_names.emplace_back(name, count);
			}
			if (row.basis_names.empty() || row.basis_names.size() > static_cast<size_t>(chem::MAX_BASIS)) {
				fail(species_file, "species " + row.id + ": a basis names 1 to " + std::to_string(chem::MAX_BASIS) + " masters");
			}
		}
		if (s.contains("grain_um")) {
			const double g = s.at("grain_um").get<double>();
			if (row.phase->phase != chem::Phase::Solid || row.wall || !(g > 0.0)) {
				fail(species_file, "species " + row.id + ": grain_um is a solid's positive grain diameter as it comes out of a solution");
			}
			row.grain = g * 1e-6;
		}
		if (s.contains("conductivity")) {
			// (Stage 53) a wall's or a solid's thermal conductivity, W/m K (a wall's rings; a powder bed's grains)
			const double k = s.at("conductivity").get<double>();
			if ((!row.wall && row.phase->phase != chem::Phase::Solid) || !(k > 0.0)) {
				fail(species_file, "species " + row.id + ": conductivity is a wall's or a solid's positive thermal conductivity, W/m K");
			}
			row.conductivity = k;
		}
		if (s.contains("air_diffusion")) {
			// (Stage 50) {"cm2_s": D at 298.15 K and 1 atm, "exponent": n}; (Stage 129) "inverse_t_k": B, of NIST's form
			const nlohmann::json &d = s.at("air_diffusion");
			const double cm2 = d.value("cm2_s", 0.0), n = d.value("exponent", 0.0), b = d.value("inverse_t_k", 0.0);
			if (row.phase->phase != chem::Phase::Gas || !(cm2 > 0.0) || !(n >= 0.0 && n <= 3.0) || !(b >= 0.0 && b <= 1000.0)) {
				fail(species_file, "species " + row.id + ": air_diffusion is a gas's positive cm2_s at 298.15 K, an exponent from 0 to 3 and an inverse_t_k from 0 to 1000 K");
			}
			row.air_diffusion = cm2 * 1e-4;
			row.air_exponent = n;
			row.air_inverse_t = b;
		}
		if (s.contains("virial")) {
			// (Stage 1042) {"dm3_mol": [[a, b], ...]}: B(T) = sum a (T / 100 K)^b, dm^3/mol (Harvey and Lemmon's form), a gas's
			const nlohmann::json &v = s.at("virial");
			const nlohmann::json terms = v.value("dm3_mol", nlohmann::json::array());
			if (row.phase->phase != chem::Phase::Gas || !terms.is_array() || terms.empty() || terms.size() > chem::MAX_VIRIAL) {
				fail(species_file, "species " + row.id + ": virial is a gas's dm3_mol, 1 to 4 terms [a, b] of B = sum a (T / 100 K)^b");
			}
			for (size_t k = 0; k < terms.size(); ++k) {
				const nlohmann::json &t = terms[k];
				if (!t.is_array() || t.size() != 2 || !t[0].is_number() || !t[1].is_number() || !std::isfinite(t[0].get<double>()) || !std::isfinite(t[1].get<double>())) {
					fail(species_file, "species " + row.id + ": virial's terms are [a, b], two numbers");
				}
				row.virial_a[k] = t[0].get<double>() * 1e-3; // (dm^3 to m^3)
				row.virial_b[k] = t[1].get<double>();
			}
			// (Stage 1042) where its residual is taken as of a constant heat capacity: at_k, K
			const double at_k = v.value("at_k", 0.0);
			if (!(at_k >= chem::VIRIAL_KELVIN_LEAST && at_k <= chem::VIRIAL_KELVIN_MOST)) {
				fail(species_file, "species " + row.id + ": virial's at_k is where its residual is taken, a temperature from 250 to 2000 K");
			}
			const chem::RealGas real = chem::real_gas_of(row.virial_a, row.virial_b, at_k);
			row.real_h0 = real.h0;
			row.real_cp = real.cp;
			row.real_s0 = real.s0;
		}
		if (s.contains("viscosity")) {
			// (Stage 780, GAME_SPEC §6) a gas's own: {"kelvin": [rising], "upa_s": [as many, each above 0]}
			const nlohmann::json &v = s.at("viscosity");
			const std::vector<double> k = v.value("kelvin", std::vector<double>{}), mu = v.value("upa_s", std::vector<double>{});
			bool good = row.phase->phase == chem::Phase::Gas && !k.empty() && k.size() == mu.size() && k.size() <= static_cast<size_t>(chem::MAX_GAS_VISCOSITY);
			for (size_t i = 0; good && i < k.size(); ++i) {
				good = k[i] > (i ? k[i - 1] : 0.0) && mu[i] > 0.0 && std::isfinite(k[i]) && std::isfinite(mu[i]);
			}
			if (!good) {
				fail(species_file, "species " + row.id + ": viscosity is a gas's kelvin, rising, and upa_s, each above 0, as many of each, 1 to " + std::to_string(chem::MAX_GAS_VISCOSITY));
			}
			for (size_t i = 0; i < k.size(); ++i) {
				row.viscosity.push_back(chem::ViscosityPoint{ k[i], mu[i] * 1e-6 });
			}
		}
		if (s.contains("volume_cm3")) {
			const double v = s.at("volume_cm3").get<double>();
			// (Stage 63: an ion's, by the convention of H+'s at nought, may be negative, as Cu2+'s is)
			// (Stage 64: a retired unit's is its ions' sum, and may be too)
			if (row.phase->phase != chem::Phase::Aqueous || !(v > 0.0 || ((row.charge != 0 || s.value("retired", false)) && std::isfinite(v)))) {
				fail(species_file, "species " + row.id + ": volume_cm3 is a dissolved species' positive apparent molar volume (an ion's or a retired unit's may be negative)");
			}
			row.molar_volume = v * 1e-6;
		}
		if (row.density > 0.0) {
			// molar mass (ug/mol -> g/mol) over density (g/cm^3), in m^3/mol
			int64_t mass_ug = 0;
			for (size_t e = 0; e < symbols.size(); ++e) {
				mass_ug += row.atoms[e] * masses[e];
			}
			row.molar_volume = static_cast<double>(mass_ug) * 1e-6 / row.density * 1e-6;
		}
		detail::read_passes(s, row, species_file); // (Stage 532)
		detail::read_dissolves(s, row, species_file); // (Stage 539)
		detail::read_tested(s, row, species_file); // (Stage 880)
		detail::read_from_acid(s, row, species_file); // (Stage 563)
		for (const SpeciesRow &other : species) {
			if (other.id == row.id) {
				fail(species_file, "species " + row.id + " is listed twice");
			}
		}
		if (!row.wall) { // a wall's material never reacts: nothing names it
			names.add(static_cast<int>(species.size()), row.id, row.formula + "(" + phase + ")");
		}
		species.push_back(row);
	}

	detail::add_phases(files, set, names); // (Stage 532) the solids and vapours its liquids lack

	// (Stage 470) two species may share a formula and a phase where something tells them apart: their structures
	// (each a smiles, of different constitutions) or their forms (an isomer's or a solid form's name)
	for (const std::vector<int> &same : names.shared()) {
		for (size_t i = 0; i < same.size(); ++i) {
			for (size_t j = i + 1; j < same.size(); ++j) {
				const SpeciesRow &a = species[static_cast<size_t>(same[i])], &b = species[static_cast<size_t>(same[j])];
				const bool structures = a.has_structure && b.has_structure && !chemdata::same_constitution(a.structure, b.structure);
				if (!structures && a.form == b.form) {
					fail(species_file, "species " + a.formula + "(" + a.phase->text + ") is listed twice (" + a.id + ", " + b.id +
							"): isomers are told apart by a smiles each, or by a form");
				}
			}
		}
	}

	// (Stage 64) a dissolved species that names no ions is a particle of its own, named by its id (as the core
	// would name it), so solutions.json may give it a diffusion coefficient; (Stage 470) an ion too, with its charge
	for (SpeciesRow &row : species) {
		if (row.phase->phase == chem::Phase::Aqueous && !row.names_ions && !row.wall) {
			IonRow ion;
			ion.name = row.id;
			ion.charge = row.charge;
			ion.atoms = row.atoms;
			row.ions.emplace_back(static_cast<int>(ions.size()), 1);
			ions.push_back(ion);
		}
	}

	// (Stage 470) the ions a species names by id: each a dissolved species that is a particle of its own; then every
	// species' ions sum to its formula and charge
	for (SpeciesRow &row : species) {
		for (const auto &[name, count] : row.ion_ids) {
			int index = -1;
			for (size_t i = 0; i < ions.size(); ++i) {
				index = ions[i].name == name ? static_cast<int>(i) : index;
			}
			if (index < 0) {
				fail(species_file, "species " + row.id + ": ion \"" + name + "\" is no dissolved species that is a particle of its own (one that names no ions)");
			}
			row.ions.emplace_back(index, count);
		}
		if (!row.names_ions) {
			continue;
		}
		chem::Atoms sum{};
		int charge = 0;
		for (const auto &[index, count] : row.ions) {
			for (size_t e = 0; e < sum.size(); ++e) {
				sum[e] += count * ions[static_cast<size_t>(index)].atoms[e];
			}
			charge += count * ions[static_cast<size_t>(index)].charge;
		}
		if (sum != row.atoms || charge != row.charge || row.ions.size() > static_cast<size_t>(chem::MAX_IONS)) {
			fail(species_file, "species " + row.id + ": its ions do not sum to its formula and charge (at most " + std::to_string(chem::MAX_IONS) + " ions)");
		}
	}

	detail::add_bases(files, set); // (Stage 563) the thermochemistry of what an acid leaves, by its constant
	detail::add_salts(files, set); // (Stage 539) the thermochemistry of the solids known by their solubility

	// (Stage 470) a species as a data file names it: by its id, or by its formula and phase where one alone has them
	const auto species_named = [&](const std::string &name, const std::string &file, const std::string &who) {
		std::string reason;
		const int index = names.find(name, reason);
		if (index < 0) {
			fail(file, who + ": species " + name + " " + reason);
		}
		return index;
	};

	// (Stage 64) each basis by its masters' indices: dissolved species named by formula, or (Stage 470) by id
	for (SpeciesRow &row : species) {
		for (const auto &[name, count] : row.basis_names) {
			std::string reason;
			const int found = names.find(is_identifier(name) ? name : name + "(aq)", reason);
			if (found < 0 || species[static_cast<size_t>(found)].phase->phase != chem::Phase::Aqueous) {
				fail(species_file, "species " + row.id + ": its basis names " + name + ", which is no dissolved species" + (reason.empty() ? "" : " (it " + reason + ")"));
			}
			row.basis.emplace_back(found, count);
		}
	}

	// ---- the table, through the core's own validation
	std::vector<chem::ElementDef> element_defs;
	for (size_t i = 0; i < symbols.size(); ++i) {
		element_defs.push_back(chem::ElementDef{ symbols[i], masses[i] });
	}
	detail::find_tested(set, species_file); // (Stage 880)
	std::vector<chem::SpeciesDef> species_defs;
	for (const SpeciesRow &row : species) {
		chem::SpeciesDef def{ row.id, row.formula, row.phase->phase, row.charge, row.atoms, row.has_thermo, row.hf, row.cp, row.s0, row.wall, row.molar_volume };
		for (size_t i = 0; i < row.ions.size(); ++i) {
			def.ions[i] = chem::IonCount{ row.ions[i].first, row.ions[i].second };
		}
		def.grain = row.grain;
		def.tested = row.tested;
		def.hf_estimated = row.hf_estimated; // (Stage 1165)
		def.air_diffusion = row.air_diffusion;
		def.air_exponent = row.air_exponent;
		def.air_inverse_t = row.air_inverse_t;
		def.conductivity = row.conductivity;
		def.retired = row.retired;
		def.virial_a = row.virial_a; // (Stage 1042)
		def.virial_b = row.virial_b;
		def.real_h0 = row.real_h0;
		def.real_cp = row.real_cp;
		def.real_s0 = row.real_s0;
		for (size_t i = 0; i < row.viscosity.size(); ++i) {
			def.viscosity[i] = row.viscosity[i];
		}
		for (size_t i = 0; i < row.basis.size(); ++i) {
			def.basis[i] = chem::BasisCount{ row.basis[i].first, row.basis[i].second };
		}
		species_defs.push_back(def);
	}

	// ---- the solution model (GAME_SPEC §10): optional; without it, no pairs
	const std::string solutions_file = files.where + "solutions.json";
	chem::SolutionDef &solution = set.solution;
	for (const IonRow &ion : ions) {
		solution.ions.push_back(chem::IonDef{ ion.name, ion.charge });
	}
	if (has(files, "solutions.json")) {
		const json solutions_json = load(files, "solutions.json", "chem-solutions/1");
		// (Stage 108) each liquid's own properties: water's first (its tables Stages 47, 65, 67 and 88's), then the others
		const std::string liquids_file = files.where + "liquids.json";
		const json liquids_json = has(files, "liquids.json") ? load(files, "liquids.json", "chem-liquids/1") : json{ { "liquids", json::array() } };
		const json no_water = json::object();
		const json &water_json = !liquids_json.at("liquids").empty() ? liquids_json.at("liquids")[0] : no_water;
		if (!water_json.empty() && water_json.at("id").get<std::string>() != "water") {
			fail(liquids_file, "the first liquid is water: what a liquid with no entry of its own, and every solute, is");
		}
		solution.a_phi = solutions_json.at("a_phi").get<double>();
		if (solutions_json.contains("a_phi_by_temperature")) { // (Stage 341) Archer and Wang's A_phi by temperature
			const json &t = solutions_json.at("a_phi_by_temperature");
			const json &celsius = t.at("celsius"), &values = t.at("a_phi");
			if (celsius.size() != values.size()) {
				fail(solutions_file, "a_phi_by_temperature's celsius and a_phi are of one length");
			}
			for (size_t i = 0; i < celsius.size(); ++i) {
				solution.a_phi_by_temperature.emplace_back(celsius[i].get<double>() + 273.15, values[i].get<double>());
			}
		}
		solution.b = solutions_json.at("b").get<double>();
		solution.water_dispersion = water_json.empty() ? 0.0 : water_json.value("dispersion_mn_m", 0.0) * 1e-3; // (Stage 560)
		solution.water_dielectric = water_json.empty() ? 0.0 : water_json.value("dielectric", 0.0); // (Stage 130)
		// (Stage 130) each ion's Born radius: its own, or the default; plus the offset (Angstrom in the data, m here)
		if (solutions_json.contains("born")) {
			const json &born = solutions_json.at("born");
			// (Latimer, Pitzer and Slansky's form: a cation's and an anion's offsets apart)
			const double cation_offset = born.value("cation_offset_a", 0.0), anion_offset = born.value("anion_offset_a", 0.0), fallback = born.at("default_a").get<double>();
			for (chem::IonDef &ion : solution.ions) {
				const std::string name(ion.name);
				const double offset = ion.charge > 0 ? cation_offset : anion_offset;
				const double r = born.at("radii_a").contains(name) ? born.at("radii_a").at(name).get<double>() : fallback;
				if (!(r + offset > 0.0)) {
					fail(solutions_file, "ion " + name + "'s Born radius and the offset come to nothing");
				}
				ion.born_radius = (r + offset) * 1e-10;
			}
			for (const auto &[name, value] : born.at("radii_a").items()) {
				const bool known = std::any_of(solution.ions.begin(), solution.ions.end(), [&](const chem::IonDef &ion) { return ion.name == name; });
				if (!known && name != "note") {
					fail(solutions_file, "a Born radius names ion " + name + ", which no species is made of");
				}
			}
		}
		// each ion's diffusion coefficient at 25 C, and the solvent's viscosity (GAME_SPEC §7)
		if (solutions_json.contains("diffusion")) {
			for (const auto &[name, value] : solutions_json.at("diffusion").items()) {
				if (name == "note" || name.rfind("source", 0) == 0) {
					continue;
				}
				bool found = false;
				for (chem::IonDef &ion : solution.ions) {
					if (ion.name == name) {
						ion.diffusion = value.get<double>();
						found = true;
					}
				}
				if (!found) {
					fail(solutions_file, "a diffusion coefficient names ion " + name + ", which no species is made of");
				}
			}
		}
		// a liquid's rows, its density in Kell's form and its viscosity (water's: Stages 47, 67 and 65's)
		const auto rows_of = [&](const json &liquid, std::vector<chem::SolventPoint> &out) {
			for (const json &v : liquid.at("solvent")) {
				const chem::SolventPoint point{ v.at("celsius").get<double>() + 273.15, v.at("rho").get<double>(), v.at("cp").get<double>(), v.at("k").get<double>(),
					v.at("alpha").get<double>(), v.at("nu").get<double>(), v.at("pr").get<double>(), v.at("beta").get<double>() };
				if (!(point.rho > 0.0 && point.k > 0.0 && point.nu > 0.0) || (!out.empty() && !(point.kelvin > out.back().kelvin))) {
					fail(liquids_file, "a liquid's rows are by rising temperature, each density, conductivity and viscosity positive");
				}
				out.push_back(point);
			}
		};
		const auto density_of = [&](const json &liquid, std::array<double, 6> &numerator, double &b, double &low, double &high) {
			const json &d = liquid.at("density");
			const json &n = d.at("numerator");
			if (n.size() != numerator.size() || d.at("celsius").size() != 2) {
				fail(liquids_file, "a liquid's density is six numerator coefficients, b, and its range in C");
			}
			for (size_t i = 0; i < n.size(); ++i) {
				numerator[i] = n[i].get<double>();
			}
			b = d.at("b").get<double>();
			low = d.at("celsius")[0].get<double>();
			high = d.at("celsius")[1].get<double>();
		};
		const auto viscosity_of = [&](const json &liquid, std::vector<chem::ViscosityPoint> &out) {
			for (const json &v : liquid.at("viscosity")) {
				out.push_back(chem::ViscosityPoint{ v.at("celsius").get<double>() + 273.15, v.at("mpa_s").get<double>() / 1000.0 });
			}
		};
		if (water_json.contains("solvent")) {
			rows_of(water_json, solution.solvent);
		}
		// the solvent's density by temperature (Stage 67)
		if (water_json.contains("density")) {
			density_of(water_json, solution.density, solution.density_b, solution.density_low, solution.density_high);
		}
		// the solvent's compressibility by temperature (Stage 88): printed in 1/kPa, kept in 1/Pa
		if (water_json.contains("compressibility")) {
			const json &d = water_json.at("compressibility");
			const json &n = d.at("numerator_per_kpa");
			if (n.size() != solution.compressibility.size() || d.at("celsius").size() != 2) {
				fail(liquids_file, "the solvent's compressibility is six numerator coefficients, b, and its range in C");
			}
			for (size_t i = 0; i < n.size(); ++i) {
				solution.compressibility[i] = n[i].get<double>() * 1e-3;
			}
			solution.compressibility_b = d.at("b").get<double>();
			solution.compressibility_low = d.at("celsius")[0].get<double>();
			solution.compressibility_high = d.at("celsius")[1].get<double>();
		}
		if (water_json.contains("viscosity")) {
			viscosity_of(water_json, solution.viscosity);
		}
		// (Stage 108) the other liquids, each its own density, viscosity and rows (no compressibility of its own yet: every
		// liquid gives as water does), and the pairs of liquids that mix otherwise than ideally
		const auto liquid_index = [&](const std::string &name) {
			for (size_t i = 0; i < species.size(); ++i) {
				if (species[i].id == name) {
					if (species[i].phase->cpp != std::string("Phase::Liquid")) {
						fail(liquids_file, name + " is not a liquid species");
					}
					return static_cast<int32_t>(i);
				}
			}
			fail(liquids_file, "no species " + name);
			return -1;
		};
		const json &all_liquids = liquids_json.at("liquids");
		for (size_t g = 1; g < all_liquids.size(); ++g) {
			const json &l = all_liquids[g];
			chem::LiquidDef def;
			def.species = liquid_index(l.at("id").get<std::string>());
			// (Stage 99) its own compressibility (printed in 1/kPa as water's), surface tension and whether it dissolves
			if (l.contains("compressibility")) {
				const json &d = l.at("compressibility");
				const json &n = d.at("numerator_per_kpa");
				if (n.size() != def.compressibility.size() || d.at("celsius").size() != 2) {
					fail(liquids_file, "a liquid's compressibility is six numerator coefficients, b, and its range in C");
				}
				for (size_t i = 0; i < n.size(); ++i) {
					def.compressibility[i] = n[i].get<double>() * 1e-3;
				}
				def.compressibility_b = d.at("b").get<double>();
				def.compressibility_low = d.at("celsius")[0].get<double>();
				def.compressibility_high = d.at("celsius")[1].get<double>();
			}
			if (l.contains("tension")) {
				const json &t = l.at("tension");
				const json &terms = t.at("terms");
				if (terms.empty() || terms.size() > def.tension_a.size()) {
					fail(liquids_file, "a liquid's surface tension is one to three terms [a N/m, n] of (1 - T / tc_k)^n");
				}
				def.tension_tc = t.at("tc_k").get<double>();
				for (size_t i = 0; i < terms.size(); ++i) {
					def.tension_a[i] = terms[i].at(0).get<double>();
					def.tension_n[i] = terms[i].at(1).get<double>();
				}
			}
			def.dispersion = l.value("dispersion_mn_m", 0.0) * 1e-3; // (Stage 560)
			def.dissolves = l.value("dissolves", true);
			def.dielectric = l.value("dielectric", 0.0); // (Stage 130)
			// (Stage 100) its angle of contact with glass, degrees (none: it wets it)
			const double contact = l.value("contact_glass_deg", 0.0);
			if (!(contact >= 0.0) || !(contact <= 180.0)) {
				fail(liquids_file, "a liquid's angle of contact with glass is from 0 to 180 degrees");
			}
			def.contact_cos = chem::portable::cos(contact * 3.14159265358979323846 / 180.0);
			density_of(l, def.density, def.density_b, def.density_low, def.density_high);
			viscosity_of(l, def.viscosity);
			rows_of(l, def.solvent);
			// (Stage 582) a liquid made from a solid's melting point, with a density of its own: its volume at 25 C (what a
			// liquid's density is scaled from) is that density's there, so it is that density's at every temperature (its
			// melting point's among them); without one, it keeps the density at its melting point
			SpeciesRow &made = species[static_cast<size_t>(def.species)];
			if (made.made_from >= 0 && made.melts.kelvin > 0.0 && def.density[0] != 0.0) {
				int64_t mass_ug = 0;
				for (size_t e = 0; e < symbols.size(); ++e) {
					mass_ug += made.atoms[e] * masses[e];
				}
				made.molar_volume = static_cast<double>(mass_ug) * 1e-9 / chem::liquid_density(def, 298.15);
				species_defs[static_cast<size_t>(def.species)].molar_volume = made.molar_volume;
			}
			solution.liquids.push_back(std::move(def));
		}
		if (liquids_json.contains("pairs")) {
			for (const json &p : liquids_json.at("pairs")) {
				chem::LiquidPairDef pair;
				pair.a = liquid_index(p.at("a").get<std::string>());
				pair.b = liquid_index(p.at("b").get<std::string>());
				pair.tau_ab = p.at("tau_ab").get<double>();
				pair.tau_ba = p.at("tau_ba").get<double>();
				pair.alpha = p.at("alpha").get<double>();
				pair.splits = p.value("splits", false);
				if (p.contains("dielectric")) { // (Stage 130) [a's mole fraction, epsilon] by rising fraction
					for (const json &row : p.at("dielectric")) {
						pair.dielectric.emplace_back(row.at(0).get<double>(), row.at(1).get<double>());
					}
					for (size_t i = 1; i < pair.dielectric.size(); ++i) {
						if (!(pair.dielectric[i].first > pair.dielectric[i - 1].first) || !(pair.dielectric[i].second > 0.0)) {
							fail(liquids_file, "a pair's dielectric constants are by rising mole fraction, each positive");
						}
					}
				}
				solution.liquid_pairs.push_back(pair);
			}
		}
		// (Stage 427, GAME_SPEC §10, Volumes that mix) two liquids' excess volume at 25 C: Redlich and Kister's A_k, cm^3/mol,
		// in (x_a - x_b)^k
		if (liquids_json.contains("volumes")) {
			for (const json &v : liquids_json.at("volumes")) {
				chem::LiquidVolumeDef def;
				def.a = liquid_index(v.at("a").get<std::string>());
				def.b = liquid_index(v.at("b").get<std::string>());
				const json &a = v.at("coefficients_cm3");
				if (def.a == def.b || a.empty() || a.size() > def.coefficients.size()) {
					fail(liquids_file, "a liquid pair's excess volume names two liquids and one to eight coefficients");
				}
				for (size_t k = 0; k < a.size(); ++k) {
					def.coefficients[k] = a.at(k).get<double>() * 1e-6;
				}
				solution.liquid_volumes.push_back(def);
			}
		}
		// (Stage 65) Walden's exponents: `default` for every ion (a neutral solute keeps Stokes and Einstein's 1), or an
		// ion's own
		if (solutions_json.contains("walden")) {
			const json &w = solutions_json.at("walden");
			for (chem::IonDef &ion : solution.ions) {
				if (ion.charge != 0 && w.contains("default")) {
					ion.walden = w.at("default").get<double>();
				}
			}
			for (const auto &[name, value] : w.items()) {
				if (name == "note" || name == "default" || name.rfind("source", 0) == 0) {
					continue;
				}
				bool found = false;
				for (chem::IonDef &ion : solution.ions) {
					if (ion.name == name) {
						ion.walden = value.get<double>();
						found = true;
					}
				}
				if (!found) {
					fail(solutions_file, "a Walden exponent names ion " + name + ", which no species is made of");
				}
			}
		}
		// (Stage 605, GAME_SPEC §6 "Drops", Soap) an ion that gathers where water meets an oil: its CMC (mmol/L), Corrin and
		// Harkins' slope, the CMC's curve with temperature, its most at a boundary (umol/m^2), Szyszkowski's constant
		// (L/mol, on the ions' mean concentration) and the share of it that keeps its charge there
		if (solutions_json.contains("surfactants")) {
			for (const auto &[name, value] : solutions_json.at("surfactants").items()) {
				if (name == "note" || name.rfind("source", 0) == 0) {
					continue;
				}
				chem::Surfactant s;
				s.cmc = value.at("cmc_mmol_l").get<double>();
				s.salting = value.at("salting").get<double>();
				s.cmc_curve = value.at("cmc_curve_per_k2").get<double>();
				s.excess = value.at("excess_umol_m2").get<double>() * 1e-6;
				s.adsorbs = value.at("adsorbs_l_mol").get<double>() * 1e-3;
				s.charged = value.at("charged").get<double>();
				if (!(s.cmc > 0.0) || !(s.salting >= 0.0 && s.salting < 1.0) || !(s.cmc_curve >= 0.0) || !(s.excess > 0.0) || !(s.adsorbs > 0.0) || !(s.charged >= 0.0 && s.charged <= 1.0)) {
					fail(solutions_file, "surfactant " + name + ": a positive cmc_mmol_l, excess_umol_m2 and adsorbs_l_mol, a salting from 0 to 1, a cmc_curve_per_k2 of nought or more, charged from 0 to 1");
				}
				bool found = false;
				for (chem::IonDef &ion : solution.ions) {
					if (ion.name == name && ion.charge != 0) {
						ion.soap = s;
						found = true;
					}
				}
				if (!found) {
					fail(solutions_file, "a surfactant names ion " + name + ", which no species is made of, or has no charge");
				}
			}
		}
		// (Stage 79) a gas's viscosity (air's), by rising temperature
		if (solutions_json.contains("gas_viscosity")) {
			for (const json &v : solutions_json.at("gas_viscosity").at("rows")) {
				solution.gas_viscosity.push_back(chem::ViscosityPoint{ v.at("celsius").get<double>() + 273.15, v.at("upa_s").get<double>() * 1e-6 });
			}
		}
		// (Stage 65) a solution's conductivity: the ions' size and the solvent's dielectric constant
		if (solutions_json.contains("conductivity")) {
			const json &c = solutions_json.at("conductivity");
			solution.ion_size = c.at("ion_size_angstrom").get<double>() * 1e-10;
			for (const json &v : c.at("dielectric")) {
				solution.dielectric.push_back(chem::DielectricPoint{ v.at("celsius").get<double>() + 273.15, v.at("epsilon").get<double>() });
			}
		}
		// water's own ionisation (GAME_SPEC §9, Stage 43)
		if (solutions_json.contains("water_ionisation")) {
			const json &w = solutions_json.at("water_ionisation");
			solution.ionisation_h = w.at("h_kj").get<double>() * 1000.0;
			solution.ionisation_g = w.at("g_kj").get<double>() * 1000.0;
			solution.ionisation_cp = w.at("cp").get<double>();
			if (!(solution.ionisation_g > 0.0)) {
				fail(solutions_file, "water_ionisation: its Gibbs energy is positive: water is mostly not ionised");
			}
		}
		for (const json &p : solutions_json.at("pairs")) {
			const auto ion_of = [&](const char *key) {
				const std::string name = p.at(key).get<std::string>();
				for (size_t i = 0; i < ions.size(); ++i) {
					if (ions[i].name == name) {
						return static_cast<int32_t>(i);
					}
				}
				fail(solutions_file, "a pair names ion " + name + ", which no species is made of");
			};
			chem::PairDef pair{ ion_of("cation"), ion_of("anion"), p.at("beta0").get<double>(), p.at("beta1").get<double>(), p.value("beta2", 0.0),
				p.at("c_phi").get<double>(), p.at("alpha1").get<double>(), p.value("alpha2", 12.0) };
			pair.held = p.value("held", false); // (Stage 563)
			if (p.contains("t")) { // (Stage 341) each parameter's change with temperature, pitzer.dat's A1 to A5
				const json &t = p.at("t");
				pair.t_beta0 = tempered(t, "beta0");
				pair.t_beta1 = tempered(t, "beta1");
				pair.t_beta2 = tempered(t, "beta2");
				pair.t_c_phi = tempered(t, "c_phi");
			}
			solution.pairs.push_back(pair);
		}
		// (Stage 321, GAME_SPEC §10, Mixed electrolytes) Pitzer's mixing terms: theta and psi by their ions' names
		if (solutions_json.contains("mixing")) {
			const json &mixing = solutions_json.at("mixing");
			const auto named = [&](const json &entry, size_t k) {
				const std::string name = entry.at("ions").at(k).get<std::string>();
				for (size_t i = 0; i < ions.size(); ++i) {
					if (ions[i].name == name) {
						return static_cast<int32_t>(i);
					}
				}
				fail(solutions_file, "a mixing term names ion " + name + ", which no species is made of");
			};
			for (const json &t : mixing.at("theta")) {
				if (t.at("ions").size() != 2) {
					fail(solutions_file, "a theta names two ions");
				}
				solution.thetas.push_back(chem::ThetaDef{ named(t, 0), named(t, 1), t.at("theta").get<double>(), tempered(t, "t") });
			}
			for (const json &p : mixing.at("psi")) {
				if (p.at("ions").size() != 3) {
					fail(solutions_file, "a psi names three ions");
				}
				solution.psis.push_back(chem::PsiDef{ named(p, 0), named(p, 1), named(p, 2), p.at("psi").get<double>(), tempered(p, "t") });
			}
			solution.unsymmetrical = mixing.value("unsymmetrical", true);
			for (const json &n : mixing.value("neutral", json::array())) { // (Stage 850) a neutral solute's own terms
				const std::string name = n.at("particle").get<std::string>();
				int32_t at = -1;
				for (size_t i = 0; i < ions.size(); ++i) {
					at = ions[i].name == name ? static_cast<int32_t>(i) : at;
				}
				if (at < 0) {
					fail(solutions_file, "a neutral term names particle " + name + ", which no species is made of");
				}
				solution.neutrals.push_back(chem::NeutralDef{ at, n.at("lambda").get<double>(), n.value("mu", 0.0) });
			}
		}
		// (Stage 427, GAME_SPEC §10, Volumes that mix) Debye and Hückel's limiting slope of volume (cm^3 kg^1/2 mol^-3/2) and
		// each pair's Pitzer volume terms (kg/mol/bar), at 25 C
		if (solutions_json.contains("volume")) {
			const json &volume = solutions_json.at("volume");
			solution.a_v = volume.at("a_v").get<double>() * 1e-6;
			for (const json &p : volume.at("pairs")) {
				const auto ion_of = [&](const char *key) {
					const std::string name = p.at(key).get<std::string>();
					for (size_t i = 0; i < ions.size(); ++i) {
						if (ions[i].name == name) {
							return static_cast<int32_t>(i);
						}
					}
					fail(solutions_file, "a volume pair names ion " + name + ", which no species is made of");
				};
				constexpr double PER_BAR = 1e-5; // per bar to per Pa
				chem::VolumePairDef pair{ ion_of("cation"), ion_of("anion"), p.at("beta0").get<double>() * PER_BAR, p.at("beta1").get<double>() * PER_BAR,
					p.value("beta2", 0.0) * PER_BAR, p.at("c").get<double>() * PER_BAR, p.value("alpha1", 2.0), p.value("alpha2", 12.0) };
				for (const chem::VolumePairDef &other : solution.volume_pairs) {
					if (other.cation == pair.cation && other.anion == pair.anion) {
						fail(solutions_file, "a volume pair is listed twice");
					}
				}
				solution.volume_pairs.push_back(pair);
			}
		}
	}
	std::optional<chem::SpeciesTable> &table = set.made;
	table = chem::SpeciesTable::make(element_defs, species_defs, &why, solution);
	if (!table) {
		fail(species_file, why);
	}
	if (detail::saturate_salts(files, set)) { // (Stage 563) the salts known by how much water holds: by this table's activities
		for (size_t i = 0; i < species.size(); ++i) {
			species_defs[i].hf = species[i].hf;
			species_defs[i].s0 = species[i].s0;
			species_defs[i].cp = species[i].cp;
		}
		table = chem::SpeciesTable::make(element_defs, species_defs, &why, solution);
		if (!table) {
			fail(species_file, why);
		}
	}

	// ---- reactions: each must balance, or there is no build
	const std::string reactions_file = files.where + "reactions.json";
	const json reactions_json = load(files, "reactions.json", "chem-reactions/1");
	std::vector<ReactionRow> &reactions = set.reactions;
	for (const json &r : reactions_json.at("reactions")) {
		ReactionRow row;
		row.id = r.at("id").get<std::string>();
		if (!is_identifier(row.id)) {
			fail(reactions_file, "reaction id \"" + row.id + "\" is not a lower-case identifier");
		}
		for (const ReactionRow &other : reactions) {
			if (other.id == row.id) {
				fail(reactions_file, "reaction " + row.id + " is listed twice");
			}
		}
		const std::string equation = r.at("equation").get<std::string>();
		std::vector<chemdata::EquationTerm> terms;
		if (!chemdata::parse_equation(equation, terms, why)) {
			fail(reactions_file, "reaction " + row.id + ": \"" + equation + "\": " + why);
		}
		for (const chemdata::EquationTerm &t : terms) {
			row.terms.push_back(chem::Term{ chem::SpeciesId{ species_named(t.species, reactions_file, "reaction " + row.id) }, t.nu });
		}
		if (r.contains("kinetics")) {
			const json &k = r.at("kinetics");
			const std::string law = k.at("law").get<std::string>();
			if (law == "equilibrium") {
				row.kinetics.law = chem::Kinetics::Law::Equilibrium;
			} else if (law == "first_order") {
				row.kinetics.law = chem::Kinetics::Law::FirstOrder;
				row.kinetics.in = chem::SpeciesId{ species_named(k.at("in").get<std::string>(), reactions_file, "reaction " + row.id + ": kinetics") };
				row.kinetics.prefactor = k.at("prefactor").get<double>();
				row.kinetics.activation = k.at("activation_kj").get<double>() * 1000.0;
				if (k.contains("catalyst")) { // (Stage 911)
					row.kinetics.driver = chem::SpeciesId{ species_named(k.at("catalyst").get<std::string>(), reactions_file, "reaction " + row.id + ": kinetics") };
					row.kinetics.driver_order = k.at("catalyst_order").get<double>();
					row.kinetics.catalyst_full = k.at("catalyst_full").get<double>();
				}
				row.kinetics.share_order = k.value("share_order", 0.0); // (Stage 1037)
			} else if (law == "autocatalytic") { // (Stage 914)
				row.kinetics.law = chem::Kinetics::Law::Autocatalytic;
				row.kinetics.in = chem::SpeciesId{ species_named(k.at("in").get<std::string>(), reactions_file, "reaction " + row.id + ": kinetics") };
				row.kinetics.driver = chem::SpeciesId{ species_named(k.at("product_solid").get<std::string>(), reactions_file, "reaction " + row.id + ": kinetics") };
				row.kinetics.nuclei_share = k.at("nuclei_share").get<double>();
				row.kinetics.prefactor = k.at("prefactor").get<double>();
				row.kinetics.activation = k.at("activation_kj").get<double>() * 1000.0;
			} else if (law == "scale") { // (Stage 1168)
				row.kinetics.law = chem::Kinetics::Law::Scale;
				row.kinetics.in = chem::SpeciesId{ species_named(k.at("in").get<std::string>(), reactions_file, "reaction " + row.id + ": kinetics") };
				row.kinetics.driver = chem::SpeciesId{ species_named(k.at("product_solid").get<std::string>(), reactions_file, "reaction " + row.id + ": kinetics") };
				row.kinetics.film = k.at("film_nm").get<double>() * 1e-9;
				row.kinetics.prefactor = k.at("prefactor").get<double>();
				row.kinetics.activation = k.at("activation_kj").get<double>() * 1000.0;
			} else if (law == "surface") {
				row.kinetics.law = chem::Kinetics::Law::Surface;
				row.kinetics.in = chem::SpeciesId{ species_named(k.at("in").get<std::string>(), reactions_file, "reaction " + row.id + ": kinetics") };
				row.kinetics.prefactor = k.at("prefactor").get<double>();
				row.kinetics.activation = k.at("activation_kj").get<double>() * 1000.0;
				if (k.contains("driver")) {
					row.kinetics.driver = chem::SpeciesId{ species_named(k.at("driver").get<std::string>(), reactions_file, "reaction " + row.id + ": its driver") };
				}
				row.kinetics.nucleation = k.value("nucleation", 0.0);
				row.kinetics.nucleation_order = k.value("nucleation_order", 0.0);
				row.kinetics.secondary = k.value("secondary", 0.0); // (Stage 66) crystals bred by stirring
				row.kinetics.secondary_order = k.value("secondary_order", 0.0);
				row.kinetics.nucleation_barrier = k.value("nucleation_barrier", 0.0); // (Stage 71) the classical form
				if (k.contains("nucleation_barrier") && (k.contains("nucleation_order") || !k.contains("nucleation"))) {
					fail(reactions_file, "reaction " + row.id + ": a nucleation barrier takes the place of a nucleation order, beside a nucleation rate");
				}
				if (k.contains("secondary") != k.contains("secondary_order")) {
					fail(reactions_file, "reaction " + row.id + ": secondary nucleation has its rate and its order, or neither");
				}
				row.kinetics.growth_order = k.value("growth_order", 1.0); // (Stage 1294) a measured growth law's order
				if (!(row.kinetics.growth_order > 0.0) || !(row.kinetics.growth_order < 10.0)) {
					fail(reactions_file, "reaction " + row.id + ": a growth order is positive, and below 10");
				}
				row.kinetics.driver_order = k.value("driver_order", 1.0);
				if (!(row.kinetics.driver_order > 0.0) || (k.contains("driver_order") && !k.contains("driver"))) {
					fail(reactions_file, "reaction " + row.id + ": a driver's order is positive, and only a reaction with a driver has one");
				}
				if (k.contains("dissolution")) { // (Stage 57) "transport": its solid dissolves by transport alone
					if (k.at("dissolution") != "transport") {
						fail(reactions_file, "reaction " + row.id + ": a surface law's dissolution is \"transport\", or not given");
					}
					row.kinetics.dissolves_by_transport = true;
				}
				if (k.contains("walls")) { // (Stage 425; Stage 441: every such pair's, not a reaction's flag)
					fail(reactions_file, "reaction " + row.id + ": \"walls\" is no reaction's flag since Stage 441: every condensed species to its own gas deposits on walls");
				}
			} else if (law == "solution" || law == "gas") { // (Stage 87) its rate in dissolved species' molalities, each to its order; (Stage 108) a gas law's in gases' concentrations
				row.kinetics.law = law == "gas" ? chem::Kinetics::Law::Gas : chem::Kinetics::Law::Solution;
				row.kinetics.prefactor = k.at("prefactor").get<double>();
				row.kinetics.activation = k.at("activation_kj").get<double>() * 1000.0;
				const json &orders = k.at("orders");
				if (!orders.is_array() || orders.empty() || orders.size() > static_cast<size_t>(chem::MAX_ORDERS)) {
					fail(reactions_file, "reaction " + row.id + ": a solution law's orders are a list of one to " + std::to_string(chem::MAX_ORDERS) + " species");
				}
				for (const json &o : orders) {
					const int found = species_named(o.at("species").get<std::string>(), reactions_file, "reaction " + row.id + ": an order");
					const double order = o.at("order").get<double>();
					row.kinetics.orders[static_cast<size_t>(row.kinetics.order_count++)] = chem::RateOrder{ chem::SpeciesId{ found }, order };
					// a step is exact in the first reactant with an order
					bool reactant = false;
					for (const chem::Term &t : row.terms) {
						reactant = reactant || (t.species.index == found && t.nu < 0);
					}
					if (reactant && order > 0.0 && row.kinetics.in.index < 0) {
						row.kinetics.in = chem::SpeciesId{ found };
					}
				}
			} else {
				fail(reactions_file, "reaction " + row.id + ": a kinetics law is first_order, autocatalytic, scale, surface, solution or equilibrium");
			}
		}
		if (r.contains("notice")) {
			const json &n = r.at("notice");
			const std::string level = n.value("level", std::string("detail"));
			const char *const LEVELS[] = { "detail", "event", "warning", "danger" };
			row.notice_level = -1;
			for (int k = 0; k < 4; ++k) {
				row.notice_level = level == LEVELS[k] ? k : row.notice_level;
			}
			if (row.notice_level < 0) {
				fail(reactions_file, "reaction " + row.id + ": a notice's level is detail, event, warning or danger");
			}
			row.notice_says = n.value("says", std::string());
		}
		row.explain = r.value("explain", std::string());
		// (Stage 441, GAME_SPEC §11 "Deposits") its gas deposits on a cold wall: one condensed species (a liquid, a solid) to
		// a gas of its own formula, each once, with no driver, whatever its law (or none: one only a wall's face runs, ice's): every vapour, by its phase
		if (row.terms.size() == 2 && row.kinetics.driver.index < 0) {
			const SpeciesRow *condensed = nullptr, *gas = nullptr;
			for (const chem::Term &t : row.terms) {
				const SpeciesRow &sp = species[static_cast<size_t>(t.species.index)];
				const chem::Phase phase = sp.phase->phase;
				condensed = t.nu == -1 && !sp.wall && (phase == chem::Phase::Solid || phase == chem::Phase::Liquid) ? &sp : condensed;
				gas = t.nu == 1 && phase == chem::Phase::Gas ? &sp : gas;
			}
			row.kinetics.walls = condensed != nullptr && gas != nullptr && condensed->formula == gas->formula;
		}
		const std::optional<chem::Reaction> made = chem::Reaction::make(*table, row.id, row.terms, &why, row.kinetics);
		if (!made) {
			fail(reactions_file, "\"" + equation + "\": " + why);
		}
		set.reactions_made.push_back(*made);
		if (r.contains("written")) {
			// (Stage 63) as a student writes it: balanced, and its units' ions, the spectators cancelling, a whole
			// multiple of the reaction itself
			const std::string written = r.at("written").get<std::string>();
			std::vector<chemdata::EquationTerm> wterms;
			if (!chemdata::parse_equation(written, wterms, why)) {
				fail(reactions_file, "reaction " + row.id + ": written \"" + written + "\": " + why);
			}
			for (const chemdata::EquationTerm &t : wterms) {
				row.written.push_back(chem::Term{ chem::SpeciesId{ species_named(t.species, reactions_file, "reaction " + row.id + ": written") }, t.nu });
			}
			if (!chem::Reaction::make(*table, row.id + "_written", row.written, &why)) {
				fail(reactions_file, "reaction " + row.id + ": written \"" + written + "\": " + why);
			}
			std::map<int32_t, int64_t> net; // each ion's, the written units taken as their ions
			for (const chem::Term &t : row.written) {
				for (const auto &[ion, count] : table->as_species(t.species)) {
					net[ion.index] += static_cast<int64_t>(t.nu) * count;
				}
			}
			int64_t multiple = 0;
			bool whole = true;
			for (const chem::Term &t : row.terms) {
				const int64_t w = net.count(t.species.index) ? net[t.species.index] : 0;
				if (multiple == 0) {
					multiple = t.nu != 0 && w % t.nu == 0 ? w / t.nu : 0;
				}
				whole = whole && multiple > 0 && w == multiple * t.nu;
				net[t.species.index] = 0;
			}
			for (const auto &[ion, left] : net) {
				whole = whole && left == 0;
			}
			if (!whole) {
				fail(reactions_file, "reaction " + row.id + ": written \"" + written + "\" is not the reaction in formula units");
			}
		}
		reactions.push_back(row);
	}
	detail::add_phase_changes(files, set); // (Stage 532) the changes of phase none of them is
	detail::add_precipitations(files, set); // (Stage 539) and the precipitations
	detail::add_acidities(files, set); // (Stage 563) and the protons given up

	// (Stage 110) the couples at an electrode (data/electrodes.json): each written as its reduction with its electrons
	// ("Zn+2(aq) + 2 e- -> Zn(s)"), built through HalfReaction::make, so one that does not balance in its elements, or
	// whose charge is not its electrons', fails the build
	std::vector<HalfRow> &halves = set.halves;
	std::vector<MaterialRow> &materials = set.materials;
	double &convection_a = set.convection_a, &convection_power = set.convection_power;
	std::vector<chem::HalfReaction> halves_made;
	if (has(files, "electrodes.json")) {
		const std::string electrodes_file = files.where + "electrodes.json";
		const json electrodes_json = load(files, "electrodes.json", "chem-electrodes/1");
		for (const json &h : electrodes_json.at("halves")) {
			HalfRow row;
			row.id = h.at("id").get<std::string>();
			if (!is_identifier(row.id)) {
				fail(electrodes_file, "half-reaction id \"" + row.id + "\" is not a lower-case identifier");
			}
			for (const HalfRow &other : halves) {
				if (other.id == row.id) {
					fail(electrodes_file, "half-reaction " + row.id + " is listed twice");
				}
			}
			const std::string equation = h.at("equation").get<std::string>();
			std::vector<chemdata::EquationTerm> terms;
			if (!chemdata::parse_equation(equation, terms, why)) {
				fail(electrodes_file, "half-reaction " + row.id + ": \"" + equation + "\": " + why);
			}
			for (const chemdata::EquationTerm &t : terms) {
				if (t.species == "e-") {
					if (t.nu > 0) {
						fail(electrodes_file, "half-reaction " + row.id + ": \"" + equation + "\": a half-reaction is written as its reduction, its electrons taken in");
					}
					row.electrons += -t.nu;
					continue;
				}
				row.terms.push_back(chem::Term{ chem::SpeciesId{ species_named(t.species, electrodes_file, "half-reaction " + row.id) }, t.nu });
			}
			const std::optional<chem::HalfReaction> made = chem::HalfReaction::make(*table, row.id, row.terms, row.electrons, &why);
			if (!made) {
				fail(electrodes_file, "\"" + equation + "\": " + why);
			}
			halves_made.push_back(*made);
			halves.push_back(row);
		}
		// each material: its metal, and the couples on it with their kinetics (every number finite and in its range)
		for (const json &m : electrodes_json.value("materials", json::array())) {
			MaterialRow row;
			row.id = m.at("id").get<std::string>();
			if (!is_identifier(row.id)) {
				fail(electrodes_file, "material id \"" + row.id + "\" is not a lower-case identifier");
			}
			const int metal = species_named(m.at("metal").get<std::string>(), electrodes_file, "material " + row.id + ": its metal");
			if (species[static_cast<size_t>(metal)].phase->phase != chem::Phase::Solid) {
				fail(electrodes_file, "material " + row.id + ": its metal is not a solid in species.json");
			}
			row.metal = metal;
			for (const json &c : m.at("couples")) {
				CoupleRow k;
				const std::string half = c.at("half").get<std::string>();
				k.half = -1;
				for (size_t i = 0; i < halves.size(); ++i) {
					k.half = halves[i].id == half ? static_cast<int32_t>(i) : k.half;
				}
				if (k.half < 0) {
					fail(electrodes_file, "material " + row.id + ": a couple names a half-reaction there is not");
				}
				// (Stage 139) its transfer coefficients (the anodic 1 - the cathodic, unless its source gives it), and its
				// exchange current's paths, each measured in its own solution
				k.alpha_c = c.at("alpha_c").get<double>();
				k.alpha_a = c.contains("alpha_a") ? c.at("alpha_a").get<double>() : 1.0 - k.alpha_c;
				const int32_t n = halves[static_cast<size_t>(k.half)].electrons;
				if (!(k.alpha_c > 0.0 && k.alpha_c < 1.0) || !(k.alpha_a > 0.0 && k.alpha_a < static_cast<double>(n))) {
					fail(electrodes_file, "material " + row.id + ": a couple's cathodic transfer coefficient is within (0, 1), its anodic within (0, its electrons)");
				}
				for (const json &p : c.at("paths")) {
					PathRow path;
					path.i0 = p.at("i0_a_m2").get<double>();
					path.molal = p.at("molal").get<double>();
					path.order = p.at("order").get<double>();
					if (!(path.i0 > 0.0) || !(path.molal > 0.0) || !(path.order >= 0.0 && path.order <= 2.0) || path.i0 - path.i0 != 0.0 || path.molal - path.molal != 0.0) {
						fail(electrodes_file, "material " + row.id + ": a path's exchange current and molality are above nought, its order within [0, 2]");
					}
					if (p.contains("with")) {
						const json &w = p.at("with");
						const int found = species_named(w.at("species").get<std::string>(), electrodes_file, "material " + row.id + ": a path's with");
						if (species[static_cast<size_t>(found)].phase->phase != chem::Phase::Aqueous) {
							fail(electrodes_file, "material " + row.id + ": a path goes with a dissolved species in species.json");
						}
						path.with = found;
						path.with_molal = w.at("molal").get<double>();
						path.with_order = w.at("order").get<double>();
						if (!(path.with_molal > 0.0) || !(path.with_order >= 0.0 && path.with_order <= 2.0)) {
							fail(electrodes_file, "material " + row.id + ": what a path goes with has its molality above nought, its order within [0, 2]");
						}
					}
					k.paths.push_back(path);
				}
				if (k.paths.empty()) {
					fail(electrodes_file, "material " + row.id + ": a couple has a path at least");
				}
				row.couples.push_back(k);
			}
			materials.push_back(row);
		}
		if (electrodes_json.contains("convection")) {
			convection_a = electrodes_json.at("convection").at("a").get<double>();
			convection_power = electrodes_json.at("convection").at("power").get<double>();
			if (!(convection_a > 0.0) || !(convection_power > 0.0 && convection_power < 1.0)) {
				fail(electrodes_file, "the convection law's constant is above nought and its power within (0, 1)");
			}
		}
	}

	// (Stage 478) what goes with the table: its electrodes (the couples made over it, each material's rows) and its
	// media; then each reaction's texts (what the game says of it, how a student writes it)
	{
		std::vector<chem::Electrodes::Material> rows;
		for (const MaterialRow &m : materials) {
			chem::Electrodes::Material row{ m.id, chem::SpeciesId{ m.metal }, {} };
			for (const CoupleRow &c : m.couples) {
				chem::Electrodes::Couple couple{ c.half, c.alpha_c, c.alpha_a, {} };
				for (const PathRow &p : c.paths) {
					couple.paths.push_back(chem::CouplePath{ p.i0, p.molal, p.order, chem::SpeciesId{ p.with }, p.with_molal, p.with_order });
				}
				row.couples.push_back(std::move(couple));
			}
			rows.push_back(std::move(row));
		}
		table->attach(std::make_shared<const chem::Electrodes>(std::move(halves_made), std::move(rows), chem::ConvectionLaw{ convection_a, convection_power }));
	}
	table->attach(std::make_shared<const chem::optics::Media>(read_media(files, set)));
	for (size_t k = 0; k < reactions.size(); ++k) {
		const ReactionRow &row = reactions[k];
		set.reactions_made[k].attach(std::make_shared<const chem::ReactionTexts>(row.id, row.notice_level, row.notice_says, row.explain, row.written));
	}
}

} // namespace

Files directory(const std::string &path) {
	Files files;
	files.where = path.empty() || path.back() == '/' ? path : path + "/";
	const std::string root = files.where;
	files.read = [root](std::string_view name, std::string &text) {
		std::ifstream in(root + std::string(name), std::ios::binary);
		if (!in) {
			return false;
		}
		std::ostringstream all;
		all << in.rdbuf();
		text = all.str();
		return true;
	};
	return files;
}

std::shared_ptr<const TableSet> load_tables(const Files &files, std::string &why, ModelName model) {
	auto set = std::make_shared<TableSet>();
	set->model = std::move(model);
	try {
		read(files, *set);
	} catch (const std::exception &e) {
		why = e.what();
		return nullptr;
	}
	return set;
}

} // namespace chemdata
