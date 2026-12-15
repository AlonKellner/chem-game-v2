// chem_datagen: embeds the game's data in the core, and refuses data that
// breaks a conservation law (GAME_SPEC §4.3).
//
//   chem_datagen <data dir> <out dir>
//
// Reads elements.json, species.json and reactions.json. Derives each species'
// element counts from its formula, builds the tables through the core's own
// SpeciesTable::make and Reaction::make (so a reaction that does not balance in
// every element and in charge fails here, and the build with it), and writes
//   <out dir>/builtin_tables.cpp             the tables, with a static_assert
//   <out dir>/include/chem/builtin_ids.hpp   the species' and reactions' indices by name
#include "chem/species.hpp"
#include "chem/formula.hpp"
#include "chem/smiles.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

[[noreturn]] void fail(const std::string &file, const std::string &message) {
	throw std::runtime_error(file + ": " + message);
}

// (Stage 341) a parameter's change with temperature, pitzer.dat's A1 to A5: absent, none; fewer, the rest nought
chem::Tempered tempered(const json &entry, const char *key) {
	chem::Tempered t{};
	if (!entry.contains(key)) {
		return t;
	}
	const json &a = entry.at(key);
	if (!a.is_array() || a.size() > t.size()) {
		fail("data/solutions.json", std::string("a temperature term \"") + key + "\" is A1 to A5: at most five numbers");
	}
	for (size_t i = 0; i < a.size(); ++i) {
		t[i] = a[i].get<double>();
	}
	return t;
}

std::string tempered_text(const chem::Tempered &t) {
	char text[160];
	std::snprintf(text, sizeof text, "{ %.17g, %.17g, %.17g, %.17g, %.17g }", t[0], t[1], t[2], t[3], t[4]);
	return text;
}

json load(const std::filesystem::path &path, const char *format) {
	std::ifstream in(path);
	if (!in) {
		fail(path.string(), "cannot be read");
	}
	json j = json::parse(in, nullptr, true, true);
	if (!j.is_object() || j.value("format", "") != format) {
		fail(path.string(), std::string("\"format\" is not \"") + format + "\"");
	}
	return j;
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

struct PhaseName {
	const char *text;
	chem::Phase phase;
	const char *cpp;
};
const PhaseName PHASES[] = {
	{ "s", chem::Phase::Solid, "Phase::Solid" },
	{ "l", chem::Phase::Liquid, "Phase::Liquid" },
	{ "g", chem::Phase::Gas, "Phase::Gas" },
	{ "aq", chem::Phase::Aqueous, "Phase::Aqueous" },
};

struct SpeciesRow {
	std::string id;
	std::string formula;
	const PhaseName *phase = nullptr;
	int charge = 0;
	chem::Atoms atoms{};
	bool has_thermo = false;
	double hf = 0.0, cp = 0.0, s0 = 0.0; // J/mol, J/mol/K, J/mol/K
	bool wall = false;
	double density = 0.0; // g/cm^3; 0: none given
	double molar_volume = 0.0; // m^3/mol, derived (a dissolved species: from volume_cm3)
	double grain = 0.0; // m: a precipitate's grains (grain_um)
	double air_diffusion = 0.0, air_exponent = 0.0, air_inverse_t = 0.0; // (Stage 129: and its reciprocal temperature's term, K) a gas's in the room's air: m^2/s at 298.15 K, and its exponent (Stage 50)
	double conductivity = 0.0; // a wall's thermal conductivity, W/m K (Stage 53)
	std::vector<std::pair<int, int>> ions; // (ion, count): GAME_SPEC §4.6
	bool retired = false; // (Stage 63) a formula unit whose ions are species now: an amount of it is taken as its ions
	std::vector<std::pair<std::string, int>> basis_names; // (Stage 64) masters by formula, as species.json names them
	std::vector<std::pair<int, int>> basis; // (Stage 64) (species, count)
	bool names_ions = false; // it has an "ions" (the rest are particles of their own)
	std::vector<std::pair<std::string, int>> ion_ids; // (Stage 470) ions named by a dissolved species' id
	bool has_structure = false; // (Stage 470) its "smiles", read
	chemdata::Molecule structure;
	std::string form; // (Stage 470) what tells it from another of its formula, phase and constitution
};

// An ion as species.json names it: its formula, then its charge, "SO4-2".
struct IonRow {
	std::string name;
	int charge = 0;
	chem::Atoms atoms{};
};

struct ReactionRow {
	std::string id;
	std::vector<chem::Term> terms;
	chem::Kinetics kinetics{};
	int notice_level = 0; // GAME_SPEC §13.4: detail, event, warning, danger
	std::string notice_says;
	std::string explain; // GAME_SPEC §13.6: why it happens
	std::vector<chem::Term> written; // (Stage 63) as a student writes it, in formula units
};

std::string quoted(const std::string &s) {
	std::string out = "\"";
	for (const char ch : s) {
		if (ch == '"' || ch == '\\') {
			out += '\\';
		}
		out += ch;
	}
	return out + "\"";
}

int run(const std::filesystem::path &data, const std::filesystem::path &out) {
	// ---- elements
	const std::string elements_file = (data / "elements.json").string();
	const json elements_json = load(data / "elements.json", "chem-elements/1");
	std::vector<std::string> symbols;
	std::vector<int64_t> masses;
	for (const json &e : elements_json.at("elements")) {
		symbols.push_back(e.at("symbol").get<std::string>());
		masses.push_back(parse_mass(e.at("mass").get<std::string>(), elements_file));
	}
	if (symbols.size() > static_cast<size_t>(chem::MAX_ELEMENTS)) {
		fail(elements_file, "more elements than chem::MAX_ELEMENTS");
	}

	// ---- species
	std::string why;
	const std::string species_file = (data / "species.json").string();
	const json species_json = load(data / "species.json", "chem-species/1");
	std::vector<SpeciesRow> species;
	std::vector<IonRow> ions;
	chemdata::Names names; // (Stage 470) each species by its id, and by "H2O(g)" where one alone has it
	for (const json &s : species_json.at("species")) {
		SpeciesRow row;
		row.id = s.at("id").get<std::string>();
		row.formula = s.at("formula").get<std::string>();
		row.charge = s.value("charge", 0);
		if (s.contains("thermo")) {
			const json &t = s.at("thermo");
			row.has_thermo = true;
			row.hf = t.at("hf_kj").get<double>() * 1000.0;
			row.cp = t.at("cp").get<double>();
			row.s0 = t.at("s0").get<double>();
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

	// (Stage 470) two species may share a formula and a phase where something tells them apart: their structures
	// (each a smiles, of different constitutions) or their forms (an isomer's or a solid form's name)
	for (const std::vector<int> &set : names.shared()) {
		for (size_t i = 0; i < set.size(); ++i) {
			for (size_t j = i + 1; j < set.size(); ++j) {
				const SpeciesRow &a = species[static_cast<size_t>(set[i])], &b = species[static_cast<size_t>(set[j])];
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
	std::vector<chem::SpeciesDef> species_defs;
	for (const SpeciesRow &row : species) {
		chem::SpeciesDef def{ row.id, row.formula, row.phase->phase, row.charge, row.atoms, row.has_thermo, row.hf, row.cp, row.s0, row.wall, row.molar_volume };
		for (size_t i = 0; i < row.ions.size(); ++i) {
			def.ions[i] = chem::IonCount{ row.ions[i].first, row.ions[i].second };
		}
		def.grain = row.grain;
		def.air_diffusion = row.air_diffusion;
		def.air_exponent = row.air_exponent;
		def.air_inverse_t = row.air_inverse_t;
		def.conductivity = row.conductivity;
		def.retired = row.retired;
		for (size_t i = 0; i < row.basis.size(); ++i) {
			def.basis[i] = chem::BasisCount{ row.basis[i].first, row.basis[i].second };
		}
		species_defs.push_back(def);
	}

	// ---- the solution model (GAME_SPEC §10): optional; without it, no pairs
	const std::string solutions_file = (data / "solutions.json").string();
	chem::SolutionDef solution;
	for (const IonRow &ion : ions) {
		solution.ions.push_back(chem::IonDef{ ion.name, ion.charge });
	}
	if (std::filesystem::exists(data / "solutions.json")) {
		const json solutions_json = load(data / "solutions.json", "chem-solutions/1");
		// (Stage 108) each liquid's own properties: water's first (its tables Stages 47, 65, 67 and 88's), then the others
		const std::string liquids_file = (data / "liquids.json").string();
		const json liquids_json = std::filesystem::exists(data / "liquids.json") ? load(data / "liquids.json", "chem-liquids/1") : json{ { "liquids", json::array() } };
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
				fail("data/solutions.json", "a_phi_by_temperature's celsius and a_phi are of one length");
			}
			for (size_t i = 0; i < celsius.size(); ++i) {
				solution.a_phi_by_temperature.emplace_back(celsius[i].get<double>() + 273.15, values[i].get<double>());
			}
		}
		solution.b = solutions_json.at("b").get<double>();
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
			def.dissolves = l.value("dissolves", true);
			def.dielectric = l.value("dielectric", 0.0); // (Stage 130)
			// (Stage 100) its angle of contact with glass, degrees (none: it wets it)
			const double contact = l.value("contact_glass_deg", 0.0);
			if (!(contact >= 0.0) || !(contact <= 180.0)) {
				fail(liquids_file, "a liquid's angle of contact with glass is from 0 to 180 degrees");
			}
			def.contact_cos = std::cos(contact * 3.14159265358979323846 / 180.0);
			density_of(l, def.density, def.density_b, def.density_low, def.density_high);
			viscosity_of(l, def.viscosity);
			rows_of(l, def.solvent);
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
	const std::optional<chem::SpeciesTable> table = chem::SpeciesTable::make(element_defs, species_defs, &why, solution);
	if (!table) {
		fail(species_file, why);
	}

	// ---- reactions: each must balance, or there is no build
	const std::string reactions_file = (data / "reactions.json").string();
	const json reactions_json = load(data / "reactions.json", "chem-reactions/1");
	std::vector<ReactionRow> reactions;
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
				if (k.value("walls", false)) { // (Stage 425) its gas deposits on a cold wall
					bool solid = false, gas = false;
					for (const chem::Term &t : row.terms) {
						const chem::Phase phase = species[static_cast<size_t>(t.species.index)].phase->phase;
						solid = solid || (t.nu == -1 && phase == chem::Phase::Solid);
						gas = gas || (t.nu == 1 && phase == chem::Phase::Gas);
					}
					if (row.terms.size() != 2 || !solid || !gas || k.contains("driver")) {
						fail(reactions_file, "reaction " + row.id + ": a reaction that deposits on walls is one solid to one gas, each once, with no driver");
					}
					row.kinetics.walls = true;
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
				fail(reactions_file, "reaction " + row.id + ": a kinetics law is first_order, surface, solution or equilibrium");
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
		if (!chem::Reaction::make(*table, row.id, row.terms, &why, row.kinetics)) {
			fail(reactions_file, "\"" + equation + "\": " + why);
		}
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

	// (Stage 110) the couples at an electrode (data/electrodes.json): each written as its reduction with its electrons
	// ("Zn+2(aq) + 2 e- -> Zn(s)"), built through HalfReaction::make, so one that does not balance in its elements, or
	// whose charge is not its electrons', fails the build
	struct HalfRow {
		std::string id;
		std::vector<chem::Term> terms;
		int32_t electrons = 0;
	};
	std::vector<HalfRow> halves;
	struct PathRow {
		double i0 = 0.0, molal = 0.0, order = 0.0;
		int32_t with = -1;
		double with_molal = 1.0, with_order = 0.0;
	};
	struct CoupleRow {
		int32_t half = -1;
		double alpha_c = 0.0, alpha_a = 0.0;
		std::vector<PathRow> paths;
	};
	struct MaterialRow {
		std::string id;
		int32_t metal = -1;
		std::vector<CoupleRow> couples;
	};
	std::vector<MaterialRow> materials;
	double convection_a = 0.0, convection_power = 0.0;
	if (std::filesystem::exists(data / "electrodes.json")) {
		const std::string electrodes_file = (data / "electrodes.json").string();
		const json electrodes_json = load(data / "electrodes.json", "chem-electrodes/1");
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
			if (!chem::HalfReaction::make(*table, row.id, row.terms, row.electrons, &why)) {
				fail(electrodes_file, "\"" + equation + "\": " + why);
			}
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

	// ---- write
	std::filesystem::create_directories(out / "include" / "chem");
	std::ostringstream cpp;
	cpp << "// Generated by chem_datagen from data/elements.json, data/species.json and\n"
		<< "// data/reactions.json. Do not edit.\n"
		<< "#include \"chem/species.hpp\"\n#include \"chem/circuit.hpp\"\n\n#include <cstdio>\n#include <cstdlib>\n#include <string>\n#include <vector>\n\n"
		<< "namespace chem {\nnamespace {\n\n"
		<< "constexpr ElementDef ELEMENTS[] = {\n";
	for (size_t i = 0; i < symbols.size(); ++i) {
		cpp << "\t{ " << quoted(symbols[i]) << ", " << masses[i] << " },\n";
	}
	cpp << "};\n\nconstexpr SpeciesDef SPECIES[] = {\n";
	for (const SpeciesRow &row : species) {
		cpp << "\t{ " << quoted(row.id) << ", " << quoted(row.formula) << ", " << row.phase->cpp << ", " << row.charge << ", Atoms{ { ";
		for (size_t e = 0; e < symbols.size(); ++e) {
			cpp << row.atoms[e] << (e + 1 < symbols.size() ? ", " : "");
		}
		// 17 significant digits: the double the data file's number rounds to, exactly
		char thermo[200];
		std::snprintf(thermo, sizeof thermo, ", %s, %.17g, %.17g, %.17g, %s, %.17g", row.has_thermo ? "true" : "false", row.hf, row.cp, row.s0,
				row.wall ? "true" : "false", row.molar_volume);
		cpp << " } }" << thermo << ", { {";
		for (size_t i = 0; i < static_cast<size_t>(chem::MAX_IONS); ++i) {
			cpp << (i ? ", " : " ") << "IonCount{ " << (i < row.ions.size() ? row.ions[i].first : -1) << ", " << (i < row.ions.size() ? row.ions[i].second : 0) << " }";
		}
		char grain[200];
		std::snprintf(grain, sizeof grain, "%.17g, %.17g, %.17g, %.17g, %.17g, %s", row.grain, row.air_diffusion, row.air_exponent, row.air_inverse_t, row.conductivity, row.retired ? "true" : "false");
		cpp << " } }, " << grain << ", { {";
		for (size_t i = 0; i < static_cast<size_t>(chem::MAX_BASIS); ++i) {
			cpp << (i ? ", " : " ") << "BasisCount{ " << (i < row.basis.size() ? row.basis[i].first : -1) << ", " << (i < row.basis.size() ? row.basis[i].second : 0) << " }";
		}
		cpp << " } } },\n";
	}
	cpp << "};\n\n// the solution model (GAME_SPEC §10): data/solutions.json\nconstexpr IonDef IONS[] = {\n";
	for (const chem::IonDef &ion : solution.ions) {
		char diffusion[80];
		std::snprintf(diffusion, sizeof diffusion, "%.17g, %.17g, %.17g", ion.diffusion, ion.walden, ion.born_radius);
		cpp << "\t{ " << quoted(std::string(ion.name)) << ", " << ion.charge << ", " << diffusion << " },\n";
	}
	if (ions.empty()) {
		cpp << "\t{ \"none\", 0, 0.0, 1.0, 0.0 },\n";
	}
	cpp << "};\n\nconstexpr DielectricPoint DIELECTRIC[] = {\n";
	for (const chem::DielectricPoint &d : solution.dielectric) {
		char point[80];
		std::snprintf(point, sizeof point, "\t{ %.17g, %.17g },\n", d.kelvin, d.epsilon);
		cpp << point;
	}
	if (solution.dielectric.empty()) {
		cpp << "\t{},\n";
	}
	cpp << "};\n\nconstexpr ViscosityPoint VISCOSITY[] = {\n";
	for (const chem::ViscosityPoint &v : solution.viscosity) {
		char point[80];
		std::snprintf(point, sizeof point, "\t{ %.17g, %.17g },\n", v.kelvin, v.pascal_seconds);
		cpp << point;
	}
	if (solution.viscosity.empty()) {
		cpp << "\t{},\n";
	}
	cpp << "};\n\nconstexpr ViscosityPoint GAS_VISCOSITY[] = {\n";
	for (const chem::ViscosityPoint &v : solution.gas_viscosity) {
		char point[80];
		std::snprintf(point, sizeof point, "\t{ %.17g, %.17g },\n", v.kelvin, v.pascal_seconds);
		cpp << point;
	}
	if (solution.gas_viscosity.empty()) {
		cpp << "\t{},\n";
	}
	cpp << "};\n\nconstexpr SolventPoint SOLVENT[] = {\n";
	for (const chem::SolventPoint &v : solution.solvent) {
		char point[300];
		std::snprintf(point, sizeof point, "\t{ %.17g, %.17g, %.17g, %.17g, %.17g, %.17g, %.17g, %.17g },\n", v.kelvin, v.rho, v.cp, v.k, v.alpha, v.nu, v.pr, v.beta);
		cpp << point;
	}
	if (solution.solvent.empty()) {
		cpp << "\t{},\n";
	}
	cpp << "};\n\nconstexpr PairDef PAIRS[] = {\n";
	for (const chem::PairDef &p : solution.pairs) {
		char pair[300];
		std::snprintf(pair, sizeof pair, "\t{ %d, %d, %.17g, %.17g, %.17g, %.17g, %.17g, %.17g, ", p.cation, p.anion, p.beta0, p.beta1, p.beta2, p.c_phi, p.alpha1,
				p.alpha2);
		cpp << pair << tempered_text(p.t_beta0) << ", " << tempered_text(p.t_beta1) << ", " << tempered_text(p.t_beta2) << ", " << tempered_text(p.t_c_phi) << " },\n";
	}
	if (solution.pairs.empty()) {
		cpp << "\t{},\n";
	}
	char density_text[400];
	std::snprintf(density_text, sizeof density_text, "constexpr std::array<double, 6> DENSITY{ %.17g, %.17g, %.17g, %.17g, %.17g, %.17g };\nconstexpr double DENSITY_B = %.17g, DENSITY_LOW = %.17g, DENSITY_HIGH = %.17g;\n",
			solution.density[0], solution.density[1], solution.density[2], solution.density[3], solution.density[4], solution.density[5], solution.density_b, solution.density_low,
			solution.density_high);
	char compressibility_text[440];
	std::snprintf(compressibility_text, sizeof compressibility_text,
			"constexpr std::array<double, 6> COMPRESSIBILITY{ %.17g, %.17g, %.17g, %.17g, %.17g, %.17g };\nconstexpr double COMPRESSIBILITY_B = %.17g, COMPRESSIBILITY_LOW = %.17g, COMPRESSIBILITY_HIGH = %.17g;\n",
			solution.compressibility[0], solution.compressibility[1], solution.compressibility[2], solution.compressibility[3], solution.compressibility[4], solution.compressibility[5],
			solution.compressibility_b, solution.compressibility_low, solution.compressibility_high);
	char model[240];
	std::snprintf(model, sizeof model, "constexpr double A_PHI = %.17g, DEBYE_B = %.17g, IONISATION_H = %.17g, IONISATION_G = %.17g, IONISATION_CP = %.17g;\n", solution.a_phi,
			solution.b, solution.ionisation_h, solution.ionisation_g, solution.ionisation_cp);
	char ion_size[160];
	std::snprintf(ion_size, sizeof ion_size, "constexpr double ION_SIZE = %.17g, WATER_DIELECTRIC = %.17g;\n", solution.ion_size, solution.water_dielectric);
	std::string a_phi_text; // (Stage 341)
	for (const auto &[kelvin, a] : solution.a_phi_by_temperature) {
		char row[80];
		std::snprintf(row, sizeof row, "%s{ %.17g, %.17g }", a_phi_text.empty() ? "" : ", ", kelvin, a);
		a_phi_text += row;
	}
	cpp << "};\n\nconstexpr ThetaDef THETAS[] = {\n"; // (Stage 321)
	for (const chem::ThetaDef &t : solution.thetas) {
		char row[120];
		std::snprintf(row, sizeof row, "\t{ %d, %d, %.17g, ", t.a, t.b, t.theta);
		cpp << row << tempered_text(t.t) << " },\n";
	}
	if (solution.thetas.empty()) {
		cpp << "\t{},\n";
	}
	cpp << "};\n\nconstexpr PsiDef PSIS[] = {\n";
	for (const chem::PsiDef &p : solution.psis) {
		char row[120];
		std::snprintf(row, sizeof row, "\t{ %d, %d, %d, %.17g, ", p.a, p.b, p.c, p.psi);
		cpp << row << tempered_text(p.t) << " },\n";
	}
	if (solution.psis.empty()) {
		cpp << "\t{},\n";
	}
	cpp << "};\n\nconstexpr VolumePairDef VOLUME_PAIRS[] = {\n"; // (Stage 427)
	for (const chem::VolumePairDef &p : solution.volume_pairs) {
		char row[240];
		std::snprintf(row, sizeof row, "\t{ %d, %d, %.17g, %.17g, %.17g, %.17g, %.17g, %.17g },\n", p.cation, p.anion, p.beta0, p.beta1, p.beta2, p.c, p.alpha1, p.alpha2);
		cpp << row;
	}
	if (solution.volume_pairs.empty()) {
		cpp << "\t{},\n";
	}
	cpp << "};\nconstexpr LiquidVolumeDef LIQUID_VOLUMES[] = {\n";
	for (const chem::LiquidVolumeDef &v : solution.liquid_volumes) {
		char row[400];
		std::snprintf(row, sizeof row, "\t{ %d, %d, { %.17g, %.17g, %.17g, %.17g, %.17g, %.17g, %.17g, %.17g } },\n", v.a, v.b, v.coefficients[0], v.coefficients[1],
				v.coefficients[2], v.coefficients[3], v.coefficients[4], v.coefficients[5], v.coefficients[6], v.coefficients[7]);
		cpp << row;
	}
	if (solution.liquid_volumes.empty()) {
		cpp << "\t{},\n";
	}
	{
		char row[160];
		std::snprintf(row, sizeof row, "};\nconstexpr double A_V = %.17g;\nconstexpr size_t VOLUME_PAIR_COUNT = %zu, LIQUID_VOLUME_COUNT = %zu;\n", solution.a_v,
				solution.volume_pairs.size(), solution.liquid_volumes.size());
		cpp << row;
	}
	cpp << "constexpr size_t THETA_COUNT = " << solution.thetas.size() << ", PSI_COUNT = " << solution.psis.size() << ";\nconstexpr bool UNSYMMETRICAL = "
		<< (solution.unsymmetrical ? "true" : "false") << ";\n";
	cpp << "\n" << model << density_text << compressibility_text << ion_size << "constexpr size_t ION_COUNT = " << ions.size() << ", PAIR_COUNT = " << solution.pairs.size() << ", VISCOSITY_COUNT = " << solution.viscosity.size() << ", SOLVENT_COUNT = " << solution.solvent.size()
		<< ", DIELECTRIC_COUNT = " << solution.dielectric.size() << ", GAS_VISCOSITY_COUNT = " << solution.gas_viscosity.size() << ";\n";
	// (Stage 108) the liquids after water and the pairs of liquids
	cpp << "\nstd::vector<LiquidDef> builtin_liquids() {\n\tstd::vector<LiquidDef> out;\n";
	for (const chem::LiquidDef &l : solution.liquids) {
		char head[400];
		std::snprintf(head, sizeof head, "\t{\n\t\tLiquidDef l;\n\t\tl.species = %d;\n\t\tl.density = { %.17g, %.17g, %.17g, %.17g, %.17g, %.17g };\n", l.species, l.density[0],
				l.density[1], l.density[2], l.density[3], l.density[4], l.density[5]);
		cpp << head;
		char range[160];
		std::snprintf(range, sizeof range, "\t\tl.density_b = %.17g;\n\t\tl.density_low = %.17g;\n\t\tl.density_high = %.17g;\n", l.density_b, l.density_low, l.density_high);
		char more[700]; // (Stage 99)
		std::snprintf(more, sizeof more,
				"\t\tl.compressibility = { %.17g, %.17g, %.17g, %.17g, %.17g, %.17g };\n\t\tl.compressibility_b = %.17g;\n\t\tl.compressibility_low = %.17g;\n"
				"\t\tl.compressibility_high = %.17g;\n\t\tl.tension_tc = %.17g;\n\t\tl.tension_a = { %.17g, %.17g, %.17g };\n\t\tl.tension_n = { %.17g, %.17g, %.17g };\n\t\tl.dissolves = %s;\n\t\tl.contact_cos = %.17g;\n\t\tl.dielectric = %.17g;\n",
				l.compressibility[0], l.compressibility[1], l.compressibility[2], l.compressibility[3], l.compressibility[4], l.compressibility[5], l.compressibility_b,
				l.compressibility_low, l.compressibility_high, l.tension_tc, l.tension_a[0], l.tension_a[1], l.tension_a[2], l.tension_n[0], l.tension_n[1], l.tension_n[2],
				l.dissolves ? "true" : "false", l.contact_cos, l.dielectric);
		cpp << range << more << "\t\tl.viscosity = {\n";
		for (const chem::ViscosityPoint &v : l.viscosity) {
			char point[80];
			std::snprintf(point, sizeof point, "\t\t\t{ %.17g, %.17g },\n", v.kelvin, v.pascal_seconds);
			cpp << point;
		}
		cpp << "\t\t};\n\t\tl.solvent = {\n";
		for (const chem::SolventPoint &v : l.solvent) {
			char point[300];
			std::snprintf(point, sizeof point, "\t\t\t{ %.17g, %.17g, %.17g, %.17g, %.17g, %.17g, %.17g, %.17g },\n", v.kelvin, v.rho, v.cp, v.k, v.alpha, v.nu, v.pr, v.beta);
			cpp << point;
		}
		cpp << "\t\t};\n\t\tout.push_back(std::move(l));\n\t}\n";
	}
	cpp << "\treturn out;\n}\n\nstd::vector<LiquidPairDef> builtin_liquid_pairs() {\n\treturn {\n";
	for (const chem::LiquidPairDef &p : solution.liquid_pairs) {
		char pair[200];
		std::snprintf(pair, sizeof pair, "\t\tLiquidPairDef{ %d, %d, %.17g, %.17g, %.17g, %s, {", p.a, p.b, p.tau_ab, p.tau_ba, p.alpha, p.splits ? "true" : "false");
		cpp << pair;
		for (const auto &[x, e] : p.dielectric) { // (Stage 130)
			char row[64];
			std::snprintf(row, sizeof row, " { %.17g, %.17g },", x, e);
			cpp << row;
		}
		cpp << " } },\n";
	}
	cpp << "\t};\n}\n";
	cpp << "\nconstexpr ReactionDef REACTIONS[] = {\n";
	for (const ReactionRow &row : reactions) {
		cpp << "\t{ " << quoted(row.id) << ", { { ";
		for (size_t i = 0; i < row.terms.size(); ++i) {
			cpp << "{ SpeciesId{ " << row.terms[i].species.index << " }, " << row.terms[i].nu << " }" << (i + 1 < row.terms.size() ? ", " : "");
		}
		char kinetics[560];
		std::snprintf(kinetics, sizeof kinetics, ", Kinetics{ %s, SpeciesId{ %d }, %.17g, %.17g, SpeciesId{ %d }, %.17g, %.17g, %.17g, %s, %.17g, %.17g, %.17g, { {",
				row.kinetics.law == chem::Kinetics::Law::FirstOrder ? "Kinetics::Law::FirstOrder"
						: row.kinetics.law == chem::Kinetics::Law::Equilibrium ? "Kinetics::Law::Equilibrium"
						: row.kinetics.law == chem::Kinetics::Law::Surface	   ? "Kinetics::Law::Surface"
						: row.kinetics.law == chem::Kinetics::Law::Solution	   ? "Kinetics::Law::Solution"
						: row.kinetics.law == chem::Kinetics::Law::Gas		   ? "Kinetics::Law::Gas"
																			   : "Kinetics::Law::None",
				row.kinetics.in.index, row.kinetics.prefactor, row.kinetics.activation, row.kinetics.driver.index, row.kinetics.nucleation,
				row.kinetics.nucleation_order, row.kinetics.driver_order, row.kinetics.dissolves_by_transport ? "true" : "false", row.kinetics.secondary,
				row.kinetics.secondary_order, row.kinetics.nucleation_barrier);
		std::string orders; // (Stage 87) a solution law's
		for (int32_t o = 0; o < row.kinetics.order_count; ++o) {
			char one[96];
			std::snprintf(one, sizeof one, "%s RateOrder{ SpeciesId{ %d }, %.17g }", o > 0 ? "," : "", row.kinetics.orders[static_cast<size_t>(o)].species.index,
					row.kinetics.orders[static_cast<size_t>(o)].order);
			orders += one;
		}
		cpp << " } }, " << row.terms.size() << kinetics << orders << " } }, " << row.kinetics.order_count << (row.kinetics.walls ? ", true" : "") << " } },\n";
	}
	cpp << "};\n\n"
		<< "// The compiler's own proof, independent of the generator's: no build holds an\n"
		<< "// unbalanced reaction (GAME_SPEC §4.3).\n"
		<< "static_assert(all_balanced(SPECIES, REACTIONS), \"data/reactions.json: a reaction does not balance in every element and in charge\");\n\n"
		<< "[[noreturn]] void broken(const std::string &why) {\n"
		<< "\tstd::fprintf(stderr, \"the built-in tables do not load: %s\\n\", why.c_str());\n"
		<< "\tstd::abort();\n}\n\n"
		<< "} // namespace\n\n"
		<< "const SpeciesTable &builtin_species() {\n"
		<< "\tstatic const SpeciesTable table = [] {\n"
		<< "\t\tstd::string why;\n"
		<< "\t\tSolutionDef solution{ A_PHI, DEBYE_B, std::vector<IonDef>(IONS, IONS + ION_COUNT), std::vector<PairDef>(PAIRS, PAIRS + PAIR_COUNT),\n"
		<< "\t\t\t\tstd::vector<ViscosityPoint>(VISCOSITY, VISCOSITY + VISCOSITY_COUNT), IONISATION_H, IONISATION_G, IONISATION_CP,\n"
		<< "\t\t\t\tstd::vector<SolventPoint>(SOLVENT, SOLVENT + SOLVENT_COUNT), DENSITY, DENSITY_B, DENSITY_LOW, DENSITY_HIGH,\n"
		<< "\t\t\t\tstd::vector<DielectricPoint>(DIELECTRIC, DIELECTRIC + DIELECTRIC_COUNT), ION_SIZE,\n"
		<< "\t\t\t\tstd::vector<ViscosityPoint>(GAS_VISCOSITY, GAS_VISCOSITY + GAS_VISCOSITY_COUNT), COMPRESSIBILITY, COMPRESSIBILITY_B,\n"
		<< "\t\t\t\tCOMPRESSIBILITY_LOW, COMPRESSIBILITY_HIGH, builtin_liquids(), builtin_liquid_pairs() };\n"
		<< "\t\tsolution.water_dielectric = WATER_DIELECTRIC; // (Stage 130)\n"
		<< "\t\tsolution.a_phi_by_temperature = { " << a_phi_text << " }; // (Stage 341)\n"
		<< "\t\tsolution.thetas.assign(THETAS, THETAS + THETA_COUNT); // (Stage 321)\n"
		<< "\t\tsolution.psis.assign(PSIS, PSIS + PSI_COUNT);\n"
		<< "\t\tsolution.unsymmetrical = UNSYMMETRICAL;\n"
		<< "\t\tsolution.a_v = A_V; // (Stage 427)\n"
		<< "\t\tsolution.volume_pairs.assign(VOLUME_PAIRS, VOLUME_PAIRS + VOLUME_PAIR_COUNT);\n"
		<< "\t\tsolution.liquid_volumes.assign(LIQUID_VOLUMES, LIQUID_VOLUMES + LIQUID_VOLUME_COUNT);\n"
		<< "\t\tstd::optional<SpeciesTable> made = SpeciesTable::make(std::vector<ElementDef>(std::begin(ELEMENTS), std::end(ELEMENTS)),\n"
		<< "\t\t\t\tstd::vector<SpeciesDef>(std::begin(SPECIES), std::end(SPECIES)), &why, std::move(solution));\n"
		<< "\t\tif (!made) {\n\t\t\tbroken(why);\n\t\t}\n"
		<< "\t\treturn *made;\n\t}();\n\treturn table;\n}\n\n"
		<< "std::span<const Reaction> builtin_reactions() {\n"
		<< "\tstatic const std::vector<Reaction> reactions = [] {\n"
		<< "\t\tstd::vector<Reaction> made;\n"
		<< "\t\tfor (const ReactionDef &def : REACTIONS) {\n"
		<< "\t\t\tstd::string why;\n"
		<< "\t\t\tstd::optional<Reaction> r = Reaction::make(builtin_species(), def.id,\n"
		<< "\t\t\t\t\tstd::span<const Term>(def.terms.data(), static_cast<size_t>(def.term_count)), &why, def.kinetics);\n"
		<< "\t\t\tif (!r) {\n\t\t\t\tbroken(why);\n\t\t\t}\n"
		<< "\t\t\tmade.push_back(*r);\n\t\t}\n"
		<< "\t\treturn made;\n\t}();\n\treturn reactions;\n}\n\n"
		<< "std::span<const ReactionNote> builtin_reaction_notes() {\n"
		<< "\tstatic constexpr ReactionNote NOTES[] = {\n";
	for (const ReactionRow &row : reactions) {
		cpp << "\t\t{ " << quoted(row.id) << ", " << row.notice_level << ", " << quoted(row.notice_says) << ", " << quoted(row.explain) << " },\n";
	}
	cpp << "\t};\n\treturn NOTES;\n}\n\n";
	// (Stage 63) each reaction as a student writes it
	cpp << "std::span<const Term> builtin_written(size_t reaction) {\n";
	for (size_t k = 0; k < reactions.size(); ++k) {
		cpp << "\tstatic constexpr Term W" << k << "[] = { ";
		for (const chem::Term &t : reactions[k].written) {
			cpp << "{ SpeciesId{ " << t.species.index << " }, " << t.nu << " }, ";
		}
		cpp << "{ SpeciesId{}, 0 } };\n";
	}
	cpp << "\tstatic constexpr std::span<const Term> ALL[] = { ";
	for (size_t k = 0; k < reactions.size(); ++k) {
		cpp << "std::span<const Term>(W" << k << ", " << reactions[k].written.size() << "), ";
	}
	cpp << "};\n\treturn reaction < " << reactions.size() << " ? ALL[reaction] : std::span<const Term>();\n}\n\n";
	// (Stage 110) the half-reactions, made again through HalfReaction::make when the core loads them
	cpp << "std::span<const HalfReaction> builtin_half_reactions() {\n\tstatic const std::vector<HalfReaction> halves = [] {\n\t\tstd::vector<HalfReaction> made;\n";
	for (const HalfRow &row : halves) {
		cpp << "\t\t{\n\t\t\tstatic constexpr Term T[] = { ";
		for (const chem::Term &t : row.terms) {
			cpp << "{ SpeciesId{ " << t.species.index << " }, " << t.nu << " }, ";
		}
		cpp << "};\n\t\t\tstatic_assert(balanced_half(SPECIES, T, " << row.electrons << "), \"data/electrodes.json: a half-reaction does not balance\");\n"
			<< "\t\t\tstd::string why;\n\t\t\tstd::optional<HalfReaction> h = HalfReaction::make(builtin_species(), " << quoted(row.id) << ", T, " << row.electrons
			<< ", &why);\n\t\t\tif (!h) {\n\t\t\t\tbroken(why);\n\t\t\t}\n\t\t\tmade.push_back(*h);\n\t\t}\n";
	}
	cpp << "\t\treturn made;\n\t}();\n\treturn halves;\n}\n\n";
	// (Stage 110) the electrodes' materials and the convection at a vertical electrode
	for (size_t m = 0; m < materials.size(); ++m) {
		for (size_t k = 0; k < materials[m].couples.size(); ++k) {
			cpp << "static constexpr CouplePath PATHS_" << m << "_" << k << "[] = { ";
			for (const PathRow &p : materials[m].couples[k].paths) {
				char one[240];
				std::snprintf(one, sizeof one, "{ %.17g, %.17g, %.17g, SpeciesId{ %d }, %.17g, %.17g }, ", p.i0, p.molal, p.order, p.with, p.with_molal, p.with_order);
				cpp << one;
			}
			cpp << "};\n";
		}
		cpp << "static constexpr CoupleKinetics COUPLES_" << m << "[] = { ";
		for (size_t k = 0; k < materials[m].couples.size(); ++k) {
			const CoupleRow &c = materials[m].couples[k];
			char one[200];
			std::snprintf(one, sizeof one, "{ %d, %.17g, %.17g, PATHS_%zu_%zu }, ", c.half, c.alpha_c, c.alpha_a, m, k);
			cpp << one;
		}
		cpp << "};\n";
	}
	cpp << "std::span<const ElectrodeMaterial> builtin_materials() {\n\tstatic const ElectrodeMaterial MATERIALS[] = {\n";
	for (size_t m = 0; m < materials.size(); ++m) {
		cpp << "\t\t{ " << quoted(materials[m].id) << ", SpeciesId{ " << materials[m].metal << " }, COUPLES_" << m << " },\n";
	}
	cpp << "\t\t{ \"\", SpeciesId{}, {} },\n\t};\n\treturn std::span<const ElectrodeMaterial>(MATERIALS, " << materials.size() << ");\n}\n\n";
	{
		char law[160];
		std::snprintf(law, sizeof law, "const ConvectionLaw &builtin_convection() {\n\tstatic constexpr ConvectionLaw LAW{ %.17g, %.17g };\n\treturn LAW;\n}\n\n", convection_a, convection_power);
		cpp << law;
	}
	cpp << "int32_t material_of(std::string_view id) {\n\tconst auto all = builtin_materials();\n\tfor (size_t m = 0; m < all.size(); ++m) {\n\t\tif (all[m].id == id) {\n\t\t\treturn static_cast<int32_t>(m);\n\t\t}\n\t}\n\treturn -1;\n}\n\n"
		<< "} // namespace chem\n";

	std::ostringstream hpp;
	hpp << "// Generated by chem_datagen from data/species.json and data/reactions.json.\n"
		<< "// Do not edit.\n#pragma once\n\n#include \"chem/species.hpp\"\n\n"
		<< "// The built-in species' ids and the built-in reactions' indices, by name.\n"
		<< "namespace chem::builtin {\n\n";
	for (size_t i = 0; i < species.size(); ++i) {
		hpp << "inline constexpr SpeciesId " << species[i].id << "{ " << i << " }; // " << species[i].formula << "(" << species[i].phase->text << ")\n";
	}
	hpp << "inline constexpr int SPECIES_COUNT = " << species.size() << ";\n\nnamespace reaction {\n";
	for (size_t i = 0; i < reactions.size(); ++i) {
		hpp << "inline constexpr int " << reactions[i].id << " = " << i << ";\n";
	}
	hpp << "inline constexpr int COUNT = " << reactions.size() << ";\n} // namespace reaction\n\nnamespace half {\n";
	for (size_t i = 0; i < halves.size(); ++i) {
		hpp << "inline constexpr int " << halves[i].id << " = " << i << ";\n";
	}
	hpp << "inline constexpr int COUNT = " << halves.size() << ";\n} // namespace half\n\n} // namespace chem::builtin\n";

	// ---- light: the observer, the illuminant, and what each species does to it
	const auto column_of = [&](const char *file, size_t column) {
		std::ifstream in(data / "optics" / file);
		if (!in) {
			fail((data / "optics" / file).string(), "cannot be read");
		}
		std::vector<double> values;
		std::string line;
		while (std::getline(in, line)) {
			if (line.empty() || line[0] == '#') {
				continue;
			}
			std::vector<double> cells;
			std::stringstream row(line);
			std::string cell;
			while (std::getline(row, cell, ',')) {
				cells.push_back(std::stod(cell));
			}
			if (cells.size() <= column || static_cast<size_t>(cells[0]) != 380 + values.size()) {
				fail(file, "is not a table at 1 nm from 380 nm");
			}
			values.push_back(cells[column]);
		}
		if (values.size() != 401) {
			fail(file, "does not run from 380 to 780 nm");
		}
		return values;
	};
	const auto emit = [](std::ostringstream &o, const char *name, const std::vector<double> &values) {
		o << "constexpr Spectrum " << name << " = { {";
		for (size_t i = 0; i < values.size(); ++i) {
			char number[40];
			std::snprintf(number, sizeof number, "%.17g", values[i]);
			o << (i % 8 == 0 ? "\n\t" : " ") << number << ",";
		}
		o << "\n} };\n\n";
	};
	const std::string media_file = (data / "optics" / "media.json").string();
	const json media = load(data / "optics" / "media.json", "chem-optics/1");
	std::ostringstream optics;
	optics << "// Generated by chem_datagen from data/optics. Do not edit.\n#include \"chem/optics.hpp\"\n\nnamespace chem::optics {\nnamespace {\n\n";
	emit(optics, "XBAR", column_of("cie_1931_2deg.csv", 1));
	emit(optics, "YBAR", column_of("cie_1931_2deg.csv", 2));
	emit(optics, "ZBAR", column_of("cie_1931_2deg.csv", 3));
	emit(optics, "D65", column_of("d65.csv", 1));
	optics << "constexpr Spectrum NOTHING = {};\n\n";
	std::vector<std::pair<int, std::string>> kinds; // species index -> its Kind
	std::map<int, std::vector<double>> absorbs; // (Stage 63) each absorber's spectrum, for the formula units of its ions
	std::vector<std::array<double, 3>> fines; // (Stage 92) species index, the grain under which it darkens, by how much
	for (const auto &[name, m] : media.at("media").items()) {
		int index = -1;
		for (size_t i = 0; i < species.size(); ++i) {
			if (species[i].id == name) {
				index = static_cast<int>(i);
			}
		}
		if (index < 0) {
			fail(media_file, "\"" + name + "\" is not a species");
		}
		const std::string kind = m.at("kind").get<std::string>();
		// A measured table in data/optics (nm, then its values). An absorber's: coefficients per metre, summed,
		// over the concentration it has as a pure liquid (its mol_per_litre), as a molar absorptivity (decadic,
		// L/mol/cm); or, with "units": "L/mol/cm", the molar absorptivity itself. A reflector's: its diffuse
		// reflectance, a fraction (Stage 23).
		std::vector<std::pair<double, double>> measured;
		if (m.contains("nk")) {
			// (Stage 92) a metal's: its measured n + ik (nm, n, k), its reflectance at normal incidence by Fresnel,
			// R = ((n - 1)^2 + k^2) / ((n + 1)^2 + k^2), at each measured point
			const std::string file = m.at("nk").get<std::string>();
			std::ifstream in(data / "optics" / file);
			if (!in || kind != "reflect" || m.contains("table")) {
				fail(media_file, "\"" + name + "\": an n + k table is a reflector's, in data/optics, in place of a table");
			}
			std::string line;
			while (std::getline(in, line)) {
				if (line.empty() || line[0] == '#') {
					continue;
				}
				std::vector<double> cells;
				std::stringstream row(line);
				std::string cell;
				while (std::getline(row, cell, ',')) {
					cells.push_back(std::stod(cell));
				}
				if (cells.size() != 3 || !(cells[1] > 0.0) || !(cells[2] >= 0.0) || (!measured.empty() && cells[0] <= measured.back().first)) {
					fail(file, "is not a table of ascending wavelengths, each with n over 0 and k at least 0");
				}
				const double n = cells[1], k = cells[2];
				measured.emplace_back(cells[0], ((n - 1.0) * (n - 1.0) + k * k) / ((n + 1.0) * (n + 1.0) + k * k));
			}
			if (measured.empty() || measured.front().first > 380.0 || measured.back().first < 780.0) {
				fail(file, "does not run from 380 to 780 nm");
			}
		}
		if (m.contains("fine")) {
			// (Stage 92) a solid that darkens as fine grains (a metal's spongy deposit): under `below_um`, its
			// reflectance times `factor`
			const json &f = m.at("fine");
			const double below = f.at("below_um").get<double>(), factor = f.at("factor").get<double>();
			if (kind != "reflect" || !(below > 0.0) || !(factor > 0.0 && factor <= 1.0)) {
				fail(media_file, "\"" + name + "\": a reflector's fine grains are under a size over 0, their factor over 0 and at most 1");
			}
			fines.push_back({ static_cast<double>(index), below, factor });
		}
		if (m.contains("table")) {
			const std::string file = m.at("table").get<std::string>();
			std::ifstream in(data / "optics" / file);
			const std::string units = m.value("units", std::string(kind == "reflect" ? "fraction" : "per_metre"));
			const bool absorptivity = kind == "absorb" && units == "L/mol/cm", reflectance = kind == "reflect" && units == "fraction";
			if (!in || !(absorptivity || reflectance || (kind == "absorb" && units == "per_metre" && m.contains("mol_per_litre")))) {
				fail(media_file, "\"" + name + "\": a table is named in data/optics: an absorber's per metre with its mol_per_litre, or in L/mol/cm; a reflector's as a fraction");
			}
			std::string line;
			while (std::getline(in, line)) {
				if (line.empty() || line[0] == '#' || line[0] == 'n') {
					continue;
				}
				std::vector<double> cells;
				std::stringstream row(line);
				std::string cell;
				while (std::getline(row, cell, ',')) {
					cells.push_back(std::stod(cell));
				}
				double sum = 0.0;
				for (size_t c = 1; c < cells.size(); ++c) {
					sum += cells[c];
				}
				if (cells.size() < 2 || (!measured.empty() && cells[0] <= measured.back().first)) {
					fail(file, "is not a table of ascending wavelengths");
				}
				measured.emplace_back(cells[0], absorptivity || reflectance ? sum : sum / 100.0 / std::log(10.0) / m.at("mol_per_litre").get<double>());
			}
			if (measured.empty() || measured.front().first > 380.0 || measured.back().first < 780.0) {
				fail(file, "does not run from 380 to 780 nm");
			}
		}
		std::vector<double> values(401, 0.0);
		for (size_t i = 0; i < values.size(); ++i) {
			const double nm = 380.0 + static_cast<double>(i);
			double v = m.value("base", 0.0);
			for (size_t k = 0; k + 1 < measured.size(); ++k) {
				if (nm >= measured[k].first && nm <= measured[k + 1].first) {
					v += measured[k].second + (measured[k + 1].second - measured[k].second) * (nm - measured[k].first) / (measured[k + 1].first - measured[k].first);
					break;
				}
			}
			if (kind == "absorb") {
				const double wavenumber = 1e7 / nm;
				for (const json &b : m.value("bands", json::array())) {
					const double d = (wavenumber - b.at("centre_cm1").get<double>()) / b.at("fwhm_cm1").get<double>();
					v += b.at("peak").get<double>() * std::exp(-4.0 * std::log(2.0) * d * d);
				}
			} else if (kind == "reflect") {
				for (const json &b : m.value("bands", json::array())) {
					const double d = (nm - b.at("centre_nm").get<double>()) / b.at("width_nm").get<double>();
					v += b.at("peak").get<double>() * std::exp(-d * d);
				}
			} else if (kind == "transmit") {
				v += m.at("rise").get<double>() / (1.0 + std::exp(-(nm - m.at("edge_nm").get<double>()) / m.at("edge_width_nm").get<double>()));
			} else {
				fail(media_file, "\"" + name + "\": a kind is absorb, reflect or transmit");
			}
			if (v < 0.0 || (kind != "absorb" && v > 1.0)) {
				fail(media_file, "\"" + name + "\": a reflectance or a transmittance is between 0 and 1");
			}
			values[i] = v;
		}
		emit(optics, ("MEDIUM_" + std::to_string(index)).c_str(), values);
		// narrow lines are kept as lines: read where each point falls, never averaged over a nanometre
		std::vector<std::array<double, 3>> line_list;
		for (const json &l : m.value("lines", json::array())) {
			if (kind != "absorb" || !(l.at("fwhm_nm").get<double>() > 0.0) || !(l.at("peak").get<double>() >= 0.0)) {
				fail(media_file, "\"" + name + "\": a line is an absorber's, with a width and a peak at least 0");
			}
			line_list.push_back({ l.at("centre_nm").get<double>(), l.at("fwhm_nm").get<double>(), l.at("peak").get<double>() });
		}
		optics << "constexpr std::array<Line, " << line_list.size() << "> LINES_" << index << (line_list.empty() ? "{};\n\n" : " = { {");
		for (const auto &l : line_list) {
			char text[120];
			std::snprintf(text, sizeof text, "\n\t{ %.17g, %.17g, %.17g },", l[0], l[1], l[2]);
			optics << text;
		}
		optics << (line_list.empty() ? "" : " } };\n\n");
		kinds.emplace_back(index, kind == "absorb" ? "Kind::Absorb" : kind == "reflect" ? "Kind::Reflect" : "Kind::Transmit");
		if (kind == "absorb") {
			absorbs[index] = values;
		}
	}
	// (Stage 63) a retired formula unit absorbs as its ions together, each by its count (copper sulfate as its Cu2+):
	// a view or a scene that names one sees what its ions would
	for (size_t i = 0; i < species.size(); ++i) {
		if (!species[i].retired) {
			continue;
		}
		std::vector<double> sum(401, 0.0);
		bool any = false;
		for (const auto &[ion, count] : table->as_species(chem::SpeciesId{ static_cast<int32_t>(i) })) {
			const auto found = absorbs.find(ion.index);
			if (found == absorbs.end()) {
				continue;
			}
			any = true;
			for (size_t k = 0; k < sum.size(); ++k) {
				sum[k] += static_cast<double>(count) * found->second[k];
			}
		}
		if (any) {
			emit(optics, ("MEDIUM_" + std::to_string(i)).c_str(), sum);
			optics << "constexpr std::array<Line, 0> LINES_" << i << "{};\n\n";
			kinds.emplace_back(static_cast<int>(i), "Kind::Absorb");
		}
	}
	// a refractive index at 1 nm from a Sellmeier formula (micrometres) or a table fitted by Cauchy's: a clear
	// dielectric's, k nought; or (Stage 78) a measured table of n and k, a metal's, read between its points linearly in
	// the dielectric function (n + ik)^2 against the photon's energy, as such sources tabulate it
	const auto index_of = [&](const std::string &name, const json &m, std::vector<double> &k_out) {
		std::vector<double> n(401, 0.0);
		k_out.assign(401, 0.0);
		if (m.contains("nk_table")) {
			std::vector<std::array<double, 3>> rows; // (eV, eps1, eps2), by energy
			for (const json &row : m.at("nk_table")) {
				const double nm = row.at(0).get<double>(), nn = row.at(1).get<double>(), kk = row.at(2).get<double>();
				if (!(nm > 0.0 && nn > 0.0 && kk >= 0.0)) {
					fail(media_file, "\"" + name + "\": an nk_table row needs a wavelength, n > 0 and k >= 0");
				}
				rows.push_back({ 1239.841984 / nm, nn * nn - kk * kk, 2.0 * nn * kk });
			}
			std::sort(rows.begin(), rows.end(), [](const auto &a, const auto &b) { return a[0] < b[0]; });
			if (rows.size() < 2 || rows.front()[0] > 1239.841984 / 780.0 || rows.back()[0] < 1239.841984 / 380.0) {
				fail(media_file, "\"" + name + "\": an nk_table must span 380 to 780 nm (no extrapolation)");
			}
			for (size_t i = 0; i < n.size(); ++i) {
				const double ev = 1239.841984 / (380.0 + static_cast<double>(i));
				size_t j = 1;
				while (j + 1 < rows.size() && rows[j][0] < ev) {
					++j;
				}
				const double t = (ev - rows[j - 1][0]) / (rows[j][0] - rows[j - 1][0]);
				const double e1 = rows[j - 1][1] + t * (rows[j][1] - rows[j - 1][1]), e2 = rows[j - 1][2] + t * (rows[j][2] - rows[j - 1][2]);
				// n + ik = sqrt(e1 + i e2), the root with n and k both positive
				const double mod = std::sqrt(e1 * e1 + e2 * e2);
				n[i] = std::sqrt((mod + e1) / 2.0);
				k_out[i] = std::sqrt((mod - e1) / 2.0);
			}
			return n;
		}
		if (m.contains("sellmeier_um")) {
			for (size_t i = 0; i < n.size(); ++i) {
				const double um = (380.0 + static_cast<double>(i)) / 1000.0, l2 = um * um;
				double sum = 1.0;
				for (const json &term : m.at("sellmeier_um")) {
					sum += term.at(0).get<double>() * l2 / (l2 - term.at(1).get<double>());
				}
				n[i] = std::sqrt(sum);
			}
		} else if (m.contains("table")) {
			// least squares for n = A + B / l^2 + C / l^4 (l in micrometres): the normal equations, 3 x 3
			double a[3][4] = {};
			for (const json &row : m.at("table")) {
				const double um = row.at(0).get<double>() / 1000.0, x[3] = { 1.0, 1.0 / (um * um), 1.0 / (um * um * um * um) }, y = row.at(1).get<double>();
				for (int r = 0; r < 3; ++r) {
					for (int c = 0; c < 3; ++c) {
						a[r][c] += x[r] * x[c];
					}
					a[r][3] += x[r] * y;
				}
			}
			for (int k = 0; k < 3; ++k) {
				for (int r = k + 1; r < 3; ++r) {
					const double f = a[r][k] / a[k][k];
					for (int c = k; c < 4; ++c) {
						a[r][c] -= f * a[k][c];
					}
				}
			}
			double coef[3];
			for (int k = 2; k >= 0; --k) {
				double v = a[k][3];
				for (int c = k + 1; c < 3; ++c) {
					v -= a[k][c] * coef[c];
				}
				coef[k] = v / a[k][k];
			}
			const auto cauchy = [&](double nm) { const double um = nm / 1000.0; return coef[0] + coef[1] / (um * um) + coef[2] / (um * um * um * um); };
			for (const json &row : m.at("table")) {
				if (std::fabs(cauchy(row.at(0).get<double>()) - row.at(1).get<double>()) > 2e-4) {
					fail(media_file, "\"" + name + "\": the Cauchy fit misses its table by more than 2e-4");
				}
			}
			for (size_t i = 0; i < n.size(); ++i) {
				n[i] = cauchy(380.0 + static_cast<double>(i));
			}
		} else {
			fail(media_file, "\"" + name + "\": an index is a sellmeier_um formula, a table or an nk_table");
		}
		for (const double v : n) {
			if (!(v >= 1.0 && v < 3.0)) {
				fail(media_file, "\"" + name + "\": an index outside [1, 3)");
			}
		}
		return n;
	};
	// refractive indices at 1 nm, and the density of what has one (for a wall's thickness); a metal's k (Stage 78)
	std::vector<std::tuple<int, std::vector<double>, double>> indices;
	std::vector<int> extinctions;
	const json index_entries = media.value("indices", json::object()); // held: items() of a temporary would dangle
	for (const auto &[name, m] : index_entries.items()) {
		int index = -1;
		for (size_t i = 0; i < species.size(); ++i) {
			if (species[i].id == name) {
				index = static_cast<int>(i);
			}
		}
		if (index < 0) {
			fail(media_file, "an index for \"" + name + "\", which is not a species");
		}
		std::vector<double> k;
		const std::vector<double> n = index_of(name, m, k);
		emit(optics, ("INDEX_" + std::to_string(index)).c_str(), n);
		if (std::any_of(k.begin(), k.end(), [](double v) { return v > 0.0; })) {
			emit(optics, ("EXTINCTION_" + std::to_string(index)).c_str(), k);
			extinctions.push_back(index);
		}
		indices.emplace_back(index, n, m.value("density_g_cm3", 0.0));
	}
	optics << "constexpr Spectrum ONES = [] {\n\tSpectrum s{};\n\tfor (double &v : s) {\n\t\tv = 1.0;\n\t}\n\treturn s;\n}();\n\n";
	optics << "} // namespace\n\n"
			<< "const Spectrum &refractive_index(SpeciesId species) {\n\tswitch (species.index) {\n";
	for (const auto &[index, n, density] : indices) {
		optics << "\t\tcase " << index << ":\n\t\t\treturn INDEX_" << index << ";\n";
	}
	optics << "\t\tdefault:\n\t\t\treturn ONES;\n\t}\n}\n\ndouble index_density(SpeciesId species) {\n\tswitch (species.index) {\n";
	for (const auto &[index, n, density] : indices) {
		char text[80];
		std::snprintf(text, sizeof text, "\t\tcase %d:\n\t\t\treturn %.17g;\n", index, density);
		optics << text;
	}
	optics << "\t\tdefault:\n\t\t\treturn 0.0;\n\t}\n}\n\nconst Spectrum &extinction_index(SpeciesId species) {\n\tstatic constexpr Spectrum ZEROS{};\n\tswitch (species.index) {\n";
	for (const int index : extinctions) {
		optics << "\t\tcase " << index << ":\n\t\t\treturn EXTINCTION_" << index << ";\n";
	}
	optics << "\t\tdefault:\n\t\t\treturn ZEROS;\n\t}\n}\n\n";
	// (Stage 460) a solute's molar refraction at the sodium D line, cm3/mol (Lorentz-Lorenz): what it adds to a solution's
	// index; a species, dissolved
	optics << "double molar_refraction(SpeciesId species) {\n\tswitch (species.index) {\n";
	const json refraction_entries = media.value("refractions", json::object());
	for (const auto &[name, m] : refraction_entries.items()) {
		int index = -1;
		for (size_t i = 0; i < species.size(); ++i) {
			index = species[i].id == name ? static_cast<int>(i) : index;
		}
		if (index < 0) {
			fail(media_file, "a refraction for \"" + name + "\", which is not a species");
		}
		const double r = m.at("cm3_mol").get<double>();
		if (!(r > -10.0 && r < 200.0)) { // (an ion's may be under nought: its split's share of the water it orders, Fajans')
			fail(media_file, "\"" + name + "\": a molar refraction is between -10 and 200 cm3/mol");
		}
		char text[96];
		std::snprintf(text, sizeof text, "\t\tcase %d:\n\t\t\treturn %.17g;\n", index, r);
		optics << text;
	}
	optics << "\t\tdefault:\n\t\t\treturn 0.0;\n\t}\n}\n\n";
	// optical materials that are no species: by name
	const json material_entries = media.value("materials", json::object());
	int material_count = 0;
	std::string material_cases;
	for (const auto &[name, m] : material_entries.items()) {
		std::vector<double> k; // (a material's k: none yet is a metal)
		const std::vector<double> n = index_of(name, m, k);
		if (std::any_of(k.begin(), k.end(), [](double v) { return v > 0.0; })) {
			fail(media_file, "\"" + name + "\": a material is a clear dielectric (a metal is a species, or a surface's)");
		}
		emit(optics, ("MATERIAL_" + std::to_string(material_count)).c_str(), n);
		material_cases += "\tif (name == \"" + name + "\") {\n\t\treturn &MATERIAL_" + std::to_string(material_count) + ";\n\t}\n";
		++material_count;
	}
	// the lab's things that are no substance (Stage 22): what they reflect, and what they emit, by name
	std::map<std::string, std::vector<double>> energies;
	const std::vector<double> white = column_of("d65.csv", 1);
	for (const char *section : { "surfaces", "emitters" }) {
		const bool emits = std::string(section) == "emitters";
		std::string cases;
		int count = 0;
		const json entries = media.value(section, json::object());
		for (const auto &[name, m] : entries.items()) {
			std::vector<double> values(401, 0.0);
			for (size_t i = 0; i < values.size(); ++i) {
				const double nm = 380.0 + static_cast<double>(i);
				double v = m.value("base", 0.0);
				for (const json &b : m.value("bands", json::array())) {
					const double d = (nm - b.at("centre_nm").get<double>()) / b.at("width_nm").get<double>();
					v += b.at("peak").get<double>() * std::exp(-d * d);
				}
				const json measured = m.value("energy", json::object());
				for (const auto &[file, share] : measured.items()) {
					// (Stage 498) measured light, its energy a nanometre (tools/flame_light.py), against the room's white
					if (!emits) {
						fail(media_file, "\"" + name + "\": energy is an emitter's");
					}
					if (i == 0) {
						energies[file] = column_of(file.c_str(), 1);
					}
					v += m.at("scale").get<double>() * share.get<double>() * energies.at(file)[i] / (white[i] / white[560 - 380]);
				}
				if (v < 0.0 || (!emits && v > 1.0)) {
					fail(media_file, "\"" + name + "\": a reflectance is between 0 and 1, and a light at least 0");
				}
				values[i] = v;
			}
			if (const double across = m.value("smooth_nm", 0.0); across > 0.0) {
				// (Stage 498) a light no narrower than the pass's bands read reliably: its spectrum under a Gaussian this wide
				// (its full width at half its height), its colour as it was
				const std::vector<double> sharp = values;
				const double sigma = across / 2.354820045;
				for (int i = 0; i < 401; ++i) {
					double sum = 0.0, all = 0.0;
					for (int j = std::max(0, i - 80); j <= std::min(400, i + 80); ++j) {
						const double g = std::exp(-0.5 * (i - j) * (i - j) / (sigma * sigma));
						sum += g * sharp[static_cast<size_t>(j)];
						all += g;
					}
					values[static_cast<size_t>(i)] = sum / all;
				}
			}
			const std::string symbol = std::string(emits ? "EMITTER_" : "SURFACE_") + std::to_string(count);
			emit(optics, symbol.c_str(), values);
			cases += "\tif (name == \"" + name + "\") {\n\t\treturn &" + symbol + ";\n\t}\n";
			++count;
		}
		optics << "const Spectrum *" << (emits ? "emitter" : "surface") << "(std::string_view name) {\n" << cases << "\treturn nullptr;\n}\n\n";
	}
	// ---- the long-wave infrared, 8-14 um (GAME_SPEC §12.1, Stage 46)
	const json lwir = media.value("lwir", json::object());
	const auto species_index = [&](const std::string &name) {
		for (size_t i = 0; i < species.size(); ++i) {
			if (species[i].id == name) {
				return static_cast<int>(i);
			}
		}
		return -1;
	};
	const auto emit_lwir = [](std::ostringstream &o, const std::string &name, const std::vector<double> &values) {
		o << "constexpr LwirSpectrum " << name << " = { {";
		for (size_t i = 0; i < values.size(); ++i) {
			char number[40];
			std::snprintf(number, sizeof number, "%.17g", values[i]);
			o << (i % 8 == 0 ? "\n\t" : " ") << number << ",";
		}
		o << "\n} };\n\n";
	};
	{
		const json response = lwir.at("response");
		if (response.at("first_nm").get<int>() != 8000 || response.at("last_nm").get<int>() != 14000) {
			fail(media_file, "the long-wave response is the band the tables cover, 8000 to 14000 nm");
		}
	}
	std::string lwir_n_cases, lwir_k_cases;
	const json lwir_indices = lwir.value("indices", json::object());
	for (const auto &[name, m] : lwir_indices.items()) {
		const int index = species_index(name);
		if (index < 0) {
			fail(media_file, "a long-wave index for \"" + name + "\", which is not a species");
		}
		const std::string file = m.at("table").get<std::string>();
		std::ifstream in(data / "optics" / file);
		if (!in) {
			fail(file, "is not in data/optics");
		}
		std::vector<std::array<double, 3>> rows;
		std::string line;
		while (std::getline(in, line)) {
			if (line.empty() || line[0] == '#' || line[0] == 'n') {
				continue;
			}
			std::array<double, 3> r{};
			std::stringstream row(line);
			std::string cell;
			for (double &v : r) {
				if (!std::getline(row, cell, ',')) {
					fail(file, "a row is nm, n, k");
				}
				v = std::stod(cell);
			}
			if ((!rows.empty() && r[0] <= rows.back()[0]) || !(r[1] > 0.0) || r[2] < 0.0) {
				fail(file, "is not a table of ascending wavelengths with n > 0 and k >= 0");
			}
			rows.push_back(r);
		}
		if (rows.empty() || rows.front()[0] > 8000.0 || rows.back()[0] < 14000.0) {
			fail(file, "does not run from 8000 to 14000 nm");
		}
		std::vector<double> n(301), k(301);
		for (size_t i = 0; i < n.size(); ++i) {
			const double nm = 8000.0 + 20.0 * static_cast<double>(i);
			for (size_t j = 0; j + 1 < rows.size(); ++j) {
				if (nm >= rows[j][0] && nm <= rows[j + 1][0]) {
					const double f = (nm - rows[j][0]) / (rows[j + 1][0] - rows[j][0]);
					n[i] = rows[j][1] + (rows[j + 1][1] - rows[j][1]) * f;
					k[i] = rows[j][2] + (rows[j + 1][2] - rows[j][2]) * f;
					break;
				}
			}
		}
		emit_lwir(optics, "LWIR_N_" + std::to_string(index), n);
		emit_lwir(optics, "LWIR_K_" + std::to_string(index), k);
		lwir_n_cases += "\t\tcase " + std::to_string(index) + ":\n\t\t\treturn &LWIR_N_" + std::to_string(index) + ";\n";
		lwir_k_cases += "\t\tcase " + std::to_string(index) + ":\n\t\t\treturn &LWIR_K_" + std::to_string(index) + ";\n";
	}
	optics << "const LwirSpectrum *lwir_n(SpeciesId species) {\n\tswitch (species.index) {\n" << lwir_n_cases << "\t\tdefault:\n\t\t\treturn nullptr;\n\t}\n}\n\n"
		   << "const LwirSpectrum *lwir_k(SpeciesId species) {\n\tswitch (species.index) {\n" << lwir_k_cases << "\t\tdefault:\n\t\t\treturn nullptr;\n\t}\n}\n\n";
	// grey values by name: a surface's or a solid species' emissivity, a wall's transmittance
	const auto by_name = [&](const char *section, const char *function, bool positive) {
		std::string cases;
		const json entries = lwir.value(section, json::object());
		for (const auto &[name, v] : entries.items()) {
			const double x = v.get<double>();
			const bool known = media.value("surfaces", json::object()).contains(name) || species_index(name) >= 0;
			if (!known || !(x >= 0.0 && x <= 1.0) || (positive && !(x > 0.0))) {
				fail(media_file, "\"" + name + "\": a long-wave " + section + " is a surface's or a species', between 0 and 1");
			}
			char text[200];
			std::snprintf(text, sizeof text, "\tif (name == \"%s\") {\n\t\treturn %.17g;\n\t}\n", name.c_str(), x);
			cases += text;
		}
		optics << "std::optional<double> " << function << "(std::string_view name) {\n" << cases << "\treturn std::nullopt;\n}\n\n";
	};
	by_name("emissivity", "lwir_emissivity", true);
	by_name("transmittance", "lwir_transmittance", false);
	{
		std::string cases;
		int count = 0;
		const json flames = lwir.value("flames", json::object());
		for (const auto &[name, f] : flames.items()) {
			if (!media.value("emitters", json::object()).contains(name)) {
				fail(media_file, "\"" + name + "\": a long-wave flame is an emitter's");
			}
			const double gas = f.at("gas_per_cm").get<double>(), soot = f.at("soot_per_cm").get<double>();
			if (!(gas >= 0.0) || !(soot >= 0.0)) {
				fail(media_file, "\"" + name + "\": a flame's absorption is at least 0");
			}
			char text[300];
			std::snprintf(text, sizeof text, "constexpr LwirFlame FLAME_%d{ %.17g, %.17g };\n", count, gas, soot);
			optics << text;
			cases += "\tif (name == \"" + name + "\") {\n\t\treturn &FLAME_" + std::to_string(count) + ";\n\t}\n";
			++count;
		}
		optics << "\nconst LwirFlame *lwir_flame(std::string_view name) {\n" << cases << "\treturn nullptr;\n}\n\n";
	}
	// what scatters in a liquid and is no species (Stage 45): its albedo at 1 nm, its efficiency and its asymmetry
	{
		std::string cases;
		int count = 0;
		const json scatterers = media.value("scatterers", json::object()); // (a value: items() of a temporary dangles)
		for (const auto &[name, m] : scatterers.items()) {
			if (m.value("kind", std::string()) != "scatter" || !(m.value("efficiency", 0.0) > 0.0) || !(m.value("asymmetry", 2.0) > -1.0 && m.value("asymmetry", 2.0) < 1.0)) {
				fail(media_file, "\"" + name + "\": a scatterer is of kind scatter, with an efficiency over 0 and an asymmetry in (-1, 1)");
			}
			std::vector<double> values(401, 0.0);
			for (size_t i = 0; i < values.size(); ++i) {
				const double nm = 380.0 + static_cast<double>(i);
				double v = m.value("base", 0.0);
				for (const json &b : m.value("bands", json::array())) {
					const double d = (nm - b.at("centre_nm").get<double>()) / b.at("width_nm").get<double>();
					v += b.at("peak").get<double>() * std::exp(-d * d);
				}
				if (v < 0.0 || v > 1.0) {
					fail(media_file, "\"" + name + "\": an albedo is between 0 and 1");
				}
				values[i] = v;
			}
			const std::string symbol = "SCATTER_" + std::to_string(count);
			emit(optics, symbol.c_str(), values);
			char text[200];
			std::snprintf(text, sizeof text, "constexpr Scatterer %s_IS{ &%s, %.17g, %.17g };\n\n", symbol.c_str(), symbol.c_str(), m.at("efficiency").get<double>(),
					m.at("asymmetry").get<double>());
			optics << text;
			cases += "\tif (name == \"" + name + "\") {\n\t\treturn &" + symbol + "_IS;\n\t}\n";
			++count;
		}
		optics << "const Scatterer *scatterer(std::string_view name) {\n" << cases << "\treturn nullptr;\n}\n\n";
	}
	optics << "const Spectrum *material_index(std::string_view name) {\n" << material_cases << "\treturn nullptr;\n}\n\n"
		   << "const Spectrum &xbar() {\n\treturn XBAR;\n}\nconst Spectrum &ybar() {\n\treturn YBAR;\n}\nconst Spectrum &zbar() {\n\treturn ZBAR;\n}\n"
		   << "const Spectrum &d65() {\n\treturn D65;\n}\n\nKind kind(SpeciesId species) {\n\tswitch (species.index) {\n";
	for (const auto &[index, kind] : kinds) {
		optics << "\t\tcase " << index << ":\n\t\t\treturn " << kind << ";\n";
	}
	optics << "\t\tdefault:\n\t\t\treturn Kind::None;\n\t}\n}\n\nconst Spectrum &spectrum(SpeciesId species) {\n\tswitch (species.index) {\n";
	for (const auto &[index, kind] : kinds) {
		optics << "\t\tcase " << index << ":\n\t\t\treturn MEDIUM_" << index << ";\n";
	}
	optics << "\t\tdefault:\n\t\t\treturn NOTHING;\n\t}\n}\n\nstd::span<const Line> lines(SpeciesId species) {\n\tswitch (species.index) {\n";
	for (const auto &[index, kind] : kinds) {
		optics << "\t\tcase " << index << ":\n\t\t\treturn LINES_" << index << ";\n";
	}
	optics << "\t\tdefault:\n\t\t\treturn {};\n\t}\n}\n\nconst Fine *fine(SpeciesId species) {\n";
	for (const auto &f : fines) {
		char text[200];
		std::snprintf(text, sizeof text, "\tif (species.index == %d) {\n\t\tstatic constexpr Fine F{ %.17g, %.17g };\n\t\treturn &F;\n\t}\n", static_cast<int>(f[0]), f[1], f[2]);
		optics << text;
	}
	optics << "\treturn nullptr;\n}\n\n} // namespace chem::optics\n";
	std::ofstream(out / "builtin_optics.cpp") << optics.str();

	// (Stage 89) a conduit's flow law (data/flow.json): the correlations' own numbers, as chem::builtin_flow()
	{
		std::ostringstream flow;
		flow << "// Generated by chem_datagen from data/flow.json. Do not edit.\n#include \"chem/conduit.hpp\"\n\nnamespace chem {\n\nconst FlowLaw &builtin_flow() {\n\tstatic const FlowLaw law{";
		if (std::filesystem::exists(data / "flow.json")) {
			const std::string flow_file = (data / "flow.json").string();
			const json f = load(data / "flow.json", "chem-flow/1");
			const json &c = f.at("churchill"), &h = f.at("shah");
			const double numbers[] = { c.at("laminar").get<double>(), c.at("join").get<double>(), c.at("log").get<double>(), c.at("smooth").get<double>(),
				c.at("smooth_power").get<double>(), c.at("transition").get<double>(), c.at("power").get<double>(), h.at("entrance").get<double>(),
				h.at("excess").get<double>(), h.at("developed").get<double>(), h.at("c").get<double>(), f.at("contraction").at("loss").get<double>(),
				// (Stage 95) a curved pipe's friction over a straight one's: White's laminar, Ito's turbulent
				f.at("white").at("onset").get<double>(), f.at("white").at("power").get<double>(), f.at("ito").at("constant").get<double>(),
				f.at("ito").at("slope").get<double>(), f.at("ito").at("power").get<double>(), f.at("ito").at("onset").get<double>(), f.at("ito").at("straight").get<double>() };
			for (const double v : numbers) {
				if (!(v > 0.0) || v - v != 0.0) {
					fail(flow_file, "every number of the flow law is above 0");
				}
			}
			if (numbers[1] != std::floor(numbers[1]) || numbers[6] != std::floor(numbers[6])) {
				fail(flow_file, "Churchill's join and power are whole");
			}
			for (size_t i = 0; i < std::size(numbers); ++i) {
				char text[40];
				std::snprintf(text, sizeof text, "%s%.17g", i > 0 ? ", " : " ", numbers[i]);
				flow << text;
			}
			// (Stage 98) a long bubble's rise: Viana's thirteen, the least that moves upright and aslant, the fit's width,
			// Zukoski's angle and curve, water's surface tension (some below 0: each as its source has it)
			{
				std::vector<double> more;
				const json &v = f.at("viana");
				for (const char *key : { "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m" }) {
					more.push_back(v.at(key).get<double>());
				}
				more.push_back(f.at("bretherton").at("least").get<double>());
				for (const char *key : { "least", "angle", "square", "fourth" }) {
					more.push_back(f.at("marcotte").at(key).get<double>());
				}
				more.push_back(f.at("bubble_fade").at("width").get<double>());
				more.push_back(f.at("zukoski").at("from_degrees").get<double>());
				const json &curve = f.at("zukoski").at("curve");
				if (!curve.is_array() || curve.size() != 10) {
					fail(flow_file, "Zukoski's curve is ten pairs of degrees and w");
				}
				double before = 0.0;
				for (const json &pair : curve) {
					if (!pair.is_array() || pair.size() != 2 || !(pair.at(0).get<double>() > before)) {
						fail(flow_file, "Zukoski's curve rises in its degrees");
					}
					before = pair.at(0).get<double>();
					more.push_back(before);
					more.push_back(pair.at(1).get<double>());
				}
				for (const char *key : { "b_n_m", "b", "mu", "tc" }) {
					more.push_back(f.at("tension").at(key).get<double>());
				}
				// (as the struct holds them: an array in its own braces, a number by itself)
				const int groups[] = { 13, -1, 4, -1, -1, 20, 4 };
				size_t at = 0;
				for (const int group : groups) {
					flow << (group > 0 ? ", { { " : ", ");
					for (int k = 0; k < (group > 0 ? group : 1); ++k, ++at) {
						if (more[at] - more[at] != 0.0) {
							fail(flow_file, "every number of the flow law is finite");
						}
						char text[40];
						std::snprintf(text, sizeof text, "%s%.17g", k > 0 ? ", " : "", more[at]);
						flow << text;
					}
					flow << (group > 0 ? " } }" : "");
				}
			}
			flow << " ";
		}
		flow << "};\n\treturn law;\n}\n\n} // namespace chem\n";
		std::ofstream(out / "builtin_flow.cpp") << flow.str();
	}
	std::ofstream(out / "builtin_tables.cpp") << cpp.str();
	std::ofstream(out / "include" / "chem" / "builtin_ids.hpp") << hpp.str();
	return 0;
}

} // namespace

int main(int argc, char **argv) {
	if (argc != 3) {
		std::fprintf(stderr, "usage: chem_datagen <data dir> <out dir>\n");
		return 2;
	}
	try {
		return run(argv[1], argv[2]);
	} catch (const std::exception &e) {
		std::fprintf(stderr, "chem_datagen: %s\n", e.what());
		return 1;
	}
}
