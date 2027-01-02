// chem_datagen: embeds the game's data in the core, and refuses data that
// breaks a conservation law (GAME_SPEC §4.3).
//
//   chem_datagen <data dir> <out dir>
//
// Reads the data's files through the tables' own reader (chemdata/tables.hpp, native/tables; Stage 478: what read them
// here since Stage 0, now the reader a lab's tables are read by in play), which derives each species' element counts
// from its formula and builds the tables through the core's own SpeciesTable::make and Reaction::make (so a reaction
// that does not balance in every element and in charge fails here, and the build with it), and writes what it read as
//   <out dir>/builtin_tables.cpp             the tables, with a static_assert
//   <out dir>/builtin_optics.cpp             the observer, the illuminant and the table's media
//   <out dir>/builtin_flow.cpp               a conduit's flow law
//   <out dir>/include/chem/builtin_ids.hpp   the species' and reactions' indices by name
//   <out dir>/flame.json, <out dir>/lab_include/lab/flame_data.hpp   (Stage 1293) data/flame.json with what it derives
//                                            from the tables and data/walls.json worked out, and it embedded
#include "chemdata/tables.hpp"
#include "lab/sha256.hpp"

#include "chem/conduit.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// (Stage 563) the core's thermodynamics are compiled in here, to make a salt's constant of how much water holds. They name
// the flow's table, which is made below: nothing the generator asks of them reads it
const chem::FlowLaw &chem::builtin_flow() {
	static const FlowLaw none{};
	return none;
}

namespace {

using chemdata::CoupleRow;
using chemdata::HalfRow;
using chemdata::IonRow;
using chemdata::MaterialRow;
using chemdata::PathRow;
using chemdata::ReactionRow;
using chemdata::SpeciesRow;

std::string tempered_text(const chem::Tempered &t) {
	char text[160];
	std::snprintf(text, sizeof text, "{ %.17g, %.17g, %.17g, %.17g, %.17g }", t[0], t[1], t[2], t[3], t[4]);
	return text;
}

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

// a table of numbers at 17 significant digits: the doubles the reader made, exactly
template <class Table>
void emit(std::ostringstream &o, const char *type, const std::string &name, const Table &values) {
	o << "constexpr " << type << " " << name << " = { {";
	for (size_t i = 0; i < values.size(); ++i) {
		char number[40];
		std::snprintf(number, sizeof number, "%.17g", values[i]);
		o << (i % 8 == 0 ? "\n\t" : " ") << number << ",";
	}
	o << "\n} };\n\n";
}

// (Stage 563) a generated file written only where it changes: the generator holds the thermodynamics now, and an edit there
// that moves no table rebuilds nothing that reads one (ninja's restat)
void written(const std::filesystem::path &path, const std::string &text) {
	std::ifstream in(path, std::ios::binary);
	std::ostringstream was;
	was << in.rdbuf();
	if (!in || was.str() != text) {
		std::ofstream(path, std::ios::binary) << text;
	}
}

// (Stage 1293, GAME_SPEC §12.5 "A flame's fields"; QA's Q-19) data/flame.json as the game and chem_flamegen read it: what
// the tables already hold worked out here, not typed twice. Each fuel's molar mass its species' (its formula by the
// elements' standard weights), its diffusivity in air its species' (species.json air_diffusion, at 298.15 K: taken at
// the solve's air temperature, as the rows typed before it were), and a liquid fuel's boiling point where its liquid's
// and its vapour's Gibbs energies meet at one atmosphere (species.json thermo, each c_p constant); the air's kinematic
// viscosity at its temperature, and its power of T, the least-squares slope of ln nu on ln T over data/walls.json's
// rows from there up (Lemmon and Jacobsen's, as a wall's convection reads them)
std::string flame_worked_out(const std::string &flame_text, const std::string &walls_text, const chemdata::TableSet &set) {
	nlohmann::json j = nlohmann::json::parse(flame_text);
	const auto row_of = [&](const std::string &id) -> const SpeciesRow & {
		for (const SpeciesRow &r : set.species) {
			if (r.id == id) {
				return r;
			}
		}
		throw std::runtime_error("data/flame.json: no species " + id);
	};
	const auto grams = [&](const SpeciesRow &r) {
		double g = 0.0;
		for (size_t e = 0; e < set.masses.size(); ++e) {
			g += static_cast<double>(r.atoms[e]) * static_cast<double>(set.masses[e]) * 1e-6;
		}
		return g;
	};
	for (auto &[name, fuel] : j.at("field").at("fuels").items()) {
		const SpeciesRow &gas = row_of(fuel.at("species").get<std::string>());
		if (!(gas.air_diffusion > 0.0)) {
			throw std::runtime_error("data/flame.json: fuel " + name + "'s species " + gas.id + " has no diffusivity in air");
		}
		fuel["molar_mass"] = grams(gas);
		fuel["diffusivity_m2_s"] = gas.air_diffusion;
		if (fuel.contains("liquid")) {
			// dG(T) = dH + dcp (T - T0) - T (dS + dcp ln(T / T0)) = 0, bisected between 200 and 1000 K
			const SpeciesRow &liq = row_of(fuel.at("liquid").get<std::string>());
			const double t0 = 298.15, dh = gas.hf - liq.hf, ds = gas.s0 - liq.s0, dcp = gas.cp - liq.cp;
			const auto dg = [&](double t) { return dh + dcp * (t - t0) - t * (ds + dcp * std::log(t / t0)); };
			double lo = 200.0, hi = 1000.0;
			if (!(dg(lo) > 0.0 && dg(hi) < 0.0)) {
				throw std::runtime_error("data/flame.json: fuel " + name + " does not boil between 200 and 1000 K by its table");
			}
			for (int i = 0; i < 200; ++i) {
				const double mid = 0.5 * (lo + hi);
				(dg(mid) > 0.0 ? lo : hi) = mid;
			}
			fuel["boils_k"] = 0.5 * (lo + hi);
		}
	}
	nlohmann::json &air = j.at("field").at("air");
	const double kelvin = air.at("kelvin").get<double>();
	std::vector<std::pair<double, double>> rows; // ln T, ln nu
	const nlohmann::json walls = nlohmann::json::parse(walls_text);
	for (const nlohmann::json &r : walls.at("air")) {
		rows.emplace_back(std::log(r.at("kelvin").get<double>()), std::log(r.at("nu").get<double>()));
	}
	std::sort(rows.begin(), rows.end());
	double nu = 0.0, mx = 0.0, my = 0.0, sxy = 0.0, sxx = 0.0;
	std::vector<std::pair<double, double>> up;
	for (size_t i = 0; i < rows.size(); ++i) {
		const double lt = std::log(kelvin);
		if (i + 1 < rows.size() && rows[i].first <= lt && lt <= rows[i + 1].first) { // (log-log between its rows)
			nu = std::exp(rows[i].second + (rows[i + 1].second - rows[i].second) * (lt - rows[i].first) / (rows[i + 1].first - rows[i].first));
		}
		if (rows[i].first >= lt - 1e-12) {
			up.push_back(rows[i]);
		}
	}
	if (!(nu > 0.0) || up.size() < 2) {
		throw std::runtime_error("data/flame.json: its air's temperature (" + std::to_string(kelvin) + " K) is not within data/walls.json's air (" + std::to_string(rows.size()) + " rows)");
	}
	for (const auto &[x, y] : up) {
		mx += x / static_cast<double>(up.size());
		my += y / static_cast<double>(up.size());
	}
	for (const auto &[x, y] : up) {
		sxy += (x - mx) * (y - my);
		sxx += (x - mx) * (x - mx);
	}
	air["nu_m2_s"] = nu;
	air["exponent"] = sxy / sxx;
	return j.dump(1, '\t');
}

int run(const std::filesystem::path &data, const std::filesystem::path &out) {
	const chemdata::Files files = chemdata::directory(data.string());
	std::string why;
	// (Stage 1225, GAME_SPEC §4.1 "A model") the official model's identity: the files its tables are read from, each
	// as read, hashed by their bytes (lab::files_sha256)
	std::vector<std::pair<std::string, std::string>> read_files;
	chemdata::Files recorded = files;
	recorded.read = [&](std::string_view name, std::string &text) {
		const bool there = files.read(name, text);
		if (there) {
			read_files.emplace_back(std::string(name), text);
		}
		return there;
	};
	const std::shared_ptr<const chemdata::TableSet> loaded = chemdata::load_tables(recorded, why);
	if (!loaded) {
		throw std::runtime_error(why);
	}
	const std::string model_sha256 = lab::files_sha256(read_files);
	const chemdata::TableSet &set = *loaded;
	chemdata::Observer observer;
	chem::FlowLaw flow_law;
	bool flow_given = false;
	if (!chemdata::load_observer(files, observer, why) || !chemdata::load_flow(files, flow_law, flow_given, why)) {
		throw std::runtime_error(why);
	}
	const std::vector<std::string> &symbols = set.symbols;
	const std::vector<int64_t> &masses = set.masses;
	const std::vector<SpeciesRow> &species = set.species;
	const std::vector<IonRow> &ions = set.ions;
	const chem::SolutionDef &solution = set.solution;
	const std::vector<ReactionRow> &reactions = set.reactions;
	const std::vector<HalfRow> &halves = set.halves;
	const std::vector<MaterialRow> &materials = set.materials;

	// ---- write
	std::filesystem::create_directories(out / "include" / "chem");
	std::ostringstream cpp;
	cpp << "// Generated by chem_datagen from data/elements.json, data/species.json and\n"
		<< "// data/reactions.json. Do not edit.\n"
		<< "#include \"chem/species.hpp\"\n#include \"chem/circuit.hpp\"\n#include \"chem/optics.hpp\"\n#include \"chem/version.hpp\"\n\n#include <cstdio>\n#include <cstdlib>\n#include <memory>\n#include <string>\n#include <vector>\n\n"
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
		char tested[120];
		std::snprintf(tested, sizeof tested, "TestedRange{ %.17g, %.17g, %d, %.17g }", row.tested.least_c, row.tested.most_c, static_cast<int>(row.tested.ion), row.tested.most_molal); // (Stage 880)
		cpp << " } }, { {"; // (Stage 780) a gas's own viscosity
		for (size_t i = 0; i < static_cast<size_t>(chem::MAX_GAS_VISCOSITY); ++i) {
			char point[80];
			const chem::ViscosityPoint v = i < row.viscosity.size() ? row.viscosity[i] : chem::ViscosityPoint{};
			std::snprintf(point, sizeof point, "%sViscosityPoint{ %.17g, %.17g }", i ? ", " : " ", v.kelvin, v.pascal_seconds);
			cpp << point;
		}
		cpp << " } }, " << tested << (row.hf_estimated ? ", true" : ", false") << " },\n"; // (Stage 1165: hf_estimated)
	}
	cpp << "};\n\n// the solution model (GAME_SPEC §10): data/solutions.json\nconstexpr IonDef IONS[] = {\n";
	for (const chem::IonDef &ion : solution.ions) {
		char diffusion[400];
		std::snprintf(diffusion, sizeof diffusion, "%.17g, %.17g, %.17g, Surfactant{ %.17g, %.17g, %.17g, %.17g, %.17g, %.17g }", ion.diffusion, ion.walden, ion.born_radius,
				ion.soap.cmc, ion.soap.salting, ion.soap.cmc_curve, ion.soap.excess, ion.soap.adsorbs, ion.soap.charged); // (Stage 605: its soap's)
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
		char edge[40];
		std::snprintf(edge, sizeof edge, "%.17g", p.edge);
		cpp << pair << tempered_text(p.t_beta0) << ", " << tempered_text(p.t_beta1) << ", " << tempered_text(p.t_beta2) << ", " << tempered_text(p.t_c_phi) << ", {}, {}, {}, {}, " << (p.held ? "true, " : "false, ") << edge << " },\n";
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
	std::snprintf(ion_size, sizeof ion_size, "constexpr double ION_SIZE = %.17g, WATER_DIELECTRIC = %.17g, WATER_DISPERSION = %.17g;\n", solution.ion_size, solution.water_dielectric, solution.water_dispersion);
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
	cpp << "};\n\nconstexpr NeutralDef NEUTRALS[] = {\n"; // (Stage 850)
	for (const chem::NeutralDef &d : solution.neutrals) {
		char row[120];
		std::snprintf(row, sizeof row, "\t{ %d, %.17g, %.17g },\n", d.particle, d.lambda, d.mu);
		cpp << row;
	}
	if (solution.neutrals.empty()) {
		cpp << "\t{},\n";
	}
	cpp << "};\nconstexpr size_t NEUTRAL_COUNT = " << solution.neutrals.size() << ";\n";
	cpp << "\nconstexpr VolumePairDef VOLUME_PAIRS[] = {\n"; // (Stage 427)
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
		char more[760]; // (Stage 99)
		std::snprintf(more, sizeof more,
				"\t\tl.compressibility = { %.17g, %.17g, %.17g, %.17g, %.17g, %.17g };\n\t\tl.compressibility_b = %.17g;\n\t\tl.compressibility_low = %.17g;\n"
				"\t\tl.compressibility_high = %.17g;\n\t\tl.tension_tc = %.17g;\n\t\tl.tension_a = { %.17g, %.17g, %.17g };\n\t\tl.tension_n = { %.17g, %.17g, %.17g };\n\t\tl.dissolves = %s;\n\t\tl.contact_cos = %.17g;\n\t\tl.dielectric = %.17g;\n\t\tl.dispersion = %.17g;\n",
				l.compressibility[0], l.compressibility[1], l.compressibility[2], l.compressibility[3], l.compressibility[4], l.compressibility[5], l.compressibility_b,
				l.compressibility_low, l.compressibility_high, l.tension_tc, l.tension_a[0], l.tension_a[1], l.tension_a[2], l.tension_n[0], l.tension_n[1], l.tension_n[2],
				l.dissolves ? "true" : "false", l.contact_cos, l.dielectric, l.dispersion);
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
						: row.kinetics.law == chem::Kinetics::Law::Autocatalytic ? "Kinetics::Law::Autocatalytic"
						: row.kinetics.law == chem::Kinetics::Law::Scale ? "Kinetics::Law::Scale"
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
		cpp << " } }, " << row.terms.size() << kinetics << orders << " } }, " << row.kinetics.order_count;
		if (row.kinetics.growth_order != 1.0) { // (Stage 1294) every field after the orders, to the growth's order
			char tail[200];
			std::snprintf(tail, sizeof tail, ", %s, %.17g, %.17g, %.17g, %.17g, %.17g", row.kinetics.walls ? "true" : "false", row.kinetics.nuclei_share,
					row.kinetics.catalyst_full, row.kinetics.share_order, row.kinetics.film, row.kinetics.growth_order);
			cpp << tail << " } },\n";
			continue;
		}
		cpp << (row.kinetics.walls ? ", true" : row.kinetics.nuclei_share > 0.0 || row.kinetics.catalyst_full > 0.0 || row.kinetics.share_order > 0.0 || row.kinetics.film > 0.0 ? ", false" : "");
		if (row.kinetics.nuclei_share > 0.0) {
			char seed[40];
			std::snprintf(seed, sizeof seed, ", %.17g", row.kinetics.nuclei_share);
			cpp << seed;
		}
		if (row.kinetics.catalyst_full > 0.0) { // (Stage 911; a first order's, which has no nuclei's share)
			char full[40];
			std::snprintf(full, sizeof full, ", 0.0, %.17g", row.kinetics.catalyst_full);
			cpp << full;
		}
		if (row.kinetics.share_order > 0.0) { // (Stage 1037)
			char share[64];
			std::snprintf(share, sizeof share, "%s, %.17g", row.kinetics.catalyst_full > 0.0 ? "" : ", 0.0, 0.0", row.kinetics.share_order);
			cpp << share;
		}
		if (row.kinetics.film > 0.0) { // (Stage 1168; a scale's, which has none of those)
			char film[48];
			std::snprintf(film, sizeof film, ", 0.0, 0.0, 0.0, %.17g", row.kinetics.film);
			cpp << film;
		}
		cpp << " } },\n";
	}
	cpp << "};\n\n"
		<< "// The compiler's own proof, independent of the generator's: no build holds an\n"
		<< "// unbalanced reaction (GAME_SPEC §4.3).\n"
		<< "static_assert(all_balanced(SPECIES, REACTIONS), \"data/reactions.json: a reaction does not balance in every element and in charge\");\n\n"
		<< "[[noreturn]] void broken(const std::string &why) {\n"
		<< "\tstd::fprintf(stderr, \"the built-in tables do not load: %s\\n\", why.c_str());\n"
		<< "\tstd::abort();\n}\n\n"
		<< "// (Stage 110; Stage 478: one object, attached to the table) the electrodes: the half-reactions, made again through\n"
		<< "// HalfReaction::make when the core loads them, the materials and the convection at a vertical electrode\n"
		<< "std::shared_ptr<const Electrodes> builtin_electrodes(const SpeciesTable &table) {\n\tstd::vector<HalfReaction> halves;\n";
	for (const HalfRow &row : halves) {
		cpp << "\t{\n\t\tstatic constexpr Term T[] = { ";
		for (const chem::Term &t : row.terms) {
			cpp << "{ SpeciesId{ " << t.species.index << " }, " << t.nu << " }, ";
		}
		cpp << "};\n\t\tstatic_assert(balanced_half(SPECIES, T, " << row.electrons << "), \"data/electrodes.json: a half-reaction does not balance\");\n"
			<< "\t\tstd::string why;\n\t\tstd::optional<HalfReaction> h = HalfReaction::make(table, " << quoted(row.id) << ", T, " << row.electrons
			<< ", &why);\n\t\tif (!h) {\n\t\t\tbroken(why);\n\t\t}\n\t\thalves.push_back(*h);\n\t}\n";
	}
	cpp << "\tstd::vector<Electrodes::Material> materials;\n";
	for (const MaterialRow &m : materials) {
		cpp << "\t{\n\t\tElectrodes::Material m{ " << quoted(m.id) << ", SpeciesId{ " << m.metal << " }, {} };\n";
		for (const CoupleRow &c : m.couples) {
			char one[200];
			std::snprintf(one, sizeof one, "\t\tm.couples.push_back(Electrodes::Couple{ %d, %.17g, %.17g, {", c.half, c.alpha_c, c.alpha_a);
			cpp << one;
			for (const PathRow &p : c.paths) {
				char path[240];
				std::snprintf(path, sizeof path, " CouplePath{ %.17g, %.17g, %.17g, SpeciesId{ %d }, %.17g, %.17g },", p.i0, p.molal, p.order, p.with, p.with_molal, p.with_order);
				cpp << path;
			}
			cpp << " } });\n";
		}
		cpp << "\t\tmaterials.push_back(std::move(m));\n\t}\n";
	}
	{
		char law[200];
		std::snprintf(law, sizeof law, "\treturn std::make_shared<const Electrodes>(std::move(halves), std::move(materials), ConvectionLaw{ %.17g, %.17g });\n}\n\n", set.convection_a,
				set.convection_power);
		cpp << law;
	}
	cpp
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
		<< "\t\tsolution.water_dispersion = WATER_DISPERSION; // (Stage 560)\n"
		<< "\t\tsolution.a_phi_by_temperature = { " << a_phi_text << " }; // (Stage 341)\n"
		<< "\t\tsolution.thetas.assign(THETAS, THETAS + THETA_COUNT); // (Stage 321)\n"
		<< "\t\tsolution.psis.assign(PSIS, PSIS + PSI_COUNT);\n"
		<< "\t\tsolution.neutrals.assign(NEUTRALS, NEUTRALS + NEUTRAL_COUNT); // (Stage 850)\n"
		<< "\t\tsolution.unsymmetrical = UNSYMMETRICAL;\n"
		<< "\t\tsolution.a_v = A_V; // (Stage 427)\n"
		<< "\t\tsolution.volume_pairs.assign(VOLUME_PAIRS, VOLUME_PAIRS + VOLUME_PAIR_COUNT);\n"
		<< "\t\tsolution.liquid_volumes.assign(LIQUID_VOLUMES, LIQUID_VOLUMES + LIQUID_VOLUME_COUNT);\n"
		<< "\t\tstd::optional<SpeciesTable> made = SpeciesTable::make(std::vector<ElementDef>(std::begin(ELEMENTS), std::end(ELEMENTS)),\n"
		<< "\t\t\t\tstd::vector<SpeciesDef>(std::begin(SPECIES), std::end(SPECIES)), &why, std::move(solution));\n"
		<< "\t\tif (!made) {\n\t\t\tbroken(why);\n\t\t}\n"
		<< "\t\tmade->attach(builtin_electrodes(*made)); // (Stage 478) what goes with the table\n"
		<< "\t\tmade->attach(optics::builtin_media_shared());\n"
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
	cpp << "};\n\treturn reaction < " << reactions.size() << " ? ALL[reaction] : std::span<const Term>();\n}\n\n"
		// (Stage 110; Stage 478: the built-in table's own) the half-reactions, the electrodes' materials and the convection
		<< "std::span<const HalfReaction> builtin_half_reactions() {\n\treturn builtin_species().electrodes().halves();\n}\n\n"
		<< "std::span<const ElectrodeMaterial> builtin_materials() {\n\treturn builtin_species().electrodes().materials();\n}\n\n"
		<< "const ConvectionLaw &builtin_convection() {\n\treturn builtin_species().electrodes().convection();\n}\n\n"
		<< "int32_t material_of(std::string_view id) {\n\treturn builtin_species().electrodes().material_of(id);\n}\n\n"
		// (Stage 1225, chem/version.hpp) the official model's identity: its files' SHA-256
		<< "const char *builtin_model_sha256() {\n\treturn \"" << model_sha256 << "\";\n}\n\n"
		<< "} // namespace chem\n";

	std::ostringstream hpp;
	hpp << "// Generated by chem_datagen from data/species.json and data/reactions.json.\n"
		<< "// Do not edit.\n#pragma once\n\n#include \"chem/species.hpp\"\n\n"
		<< "// The built-in species' ids and the built-in reactions' indices, by name.\n"
		<< "namespace chem::builtin {\n\n";
	for (size_t i = 0; i < species.size(); ++i) {
		hpp << "inline constexpr SpeciesId " << species[i].id << "{ " << i << " }; // " << species[i].formula << "(" << species[i].phase->text << ")\n";
	}
	// (Stage 532) how many of them the data lists: a set read in play begins with those; the phases a set makes of its
	// liquids come after its own rows, so they are named by place in this table alone
	const auto listed = std::find_if(species.begin(), species.end(), [](const SpeciesRow &r) { return r.made_from >= 0; }) - species.begin();
	hpp << "inline constexpr int SPECIES_LISTED = " << listed << ";\n";
	hpp << "inline constexpr int SPECIES_COUNT = " << species.size() << ";\n\nnamespace reaction {\n";
	for (size_t i = 0; i < reactions.size(); ++i) {
		hpp << "inline constexpr int " << reactions[i].id << " = " << i << ";\n";
	}
	hpp << "inline constexpr int COUNT = " << reactions.size() << ";\n} // namespace reaction\n\nnamespace half {\n";
	for (size_t i = 0; i < halves.size(); ++i) {
		hpp << "inline constexpr int " << halves[i].id << " = " << i << ";\n";
	}
	hpp << "inline constexpr int COUNT = " << halves.size() << ";\n} // namespace half\n\n} // namespace chem::builtin\n";
	// ---- light: the observer, the illuminant, and what each species of the table does to it (Stage 478: the media as the
	// reader made them, MediaDef's rows, and the built-in Media made of them when the core first asks)
	const chem::optics::MediaDef &media = set.table().media().def();
	std::ostringstream optics;
	optics << "// Generated by chem_datagen from data/optics. Do not edit.\n#include \"chem/optics.hpp\"\n\nnamespace chem::optics {\nnamespace {\n\n";
	emit(optics, "Spectrum", "XBAR", observer.xbar);
	emit(optics, "Spectrum", "YBAR", observer.ybar);
	emit(optics, "Spectrum", "ZBAR", observer.zbar);
	emit(optics, "Spectrum", "D65", observer.d65);
	for (size_t i = 0; i < media.spectra.size(); ++i) {
		emit(optics, "Spectrum", "S" + std::to_string(i), media.spectra[i]);
	}
	for (size_t i = 0; i < media.lwir.size(); ++i) {
		emit(optics, "LwirSpectrum", "L" + std::to_string(i), media.lwir[i]);
	}
	optics << "MediaDef builtin_def() {\n\tMediaDef def;\n\tstatic constexpr const Spectrum *SPECTRA[] = {";
	for (size_t i = 0; i < media.spectra.size(); ++i) {
		optics << " &S" << i << ",";
	}
	optics << " nullptr };\n\tdef.spectra.reserve(" << media.spectra.size() << ");\n\tfor (size_t i = 0; i < " << media.spectra.size()
		   << "; ++i) {\n\t\tdef.spectra.push_back(*SPECTRA[i]);\n\t}\n\tstatic constexpr const LwirSpectrum *LWIR[] = {";
	for (size_t i = 0; i < media.lwir.size(); ++i) {
		optics << " &L" << i << ",";
	}
	optics << " nullptr };\n\tdef.lwir.reserve(" << media.lwir.size() << ");\n\tfor (size_t i = 0; i < " << media.lwir.size()
		   << "; ++i) {\n\t\tdef.lwir.push_back(*LWIR[i]);\n\t}\n\tdef.species.resize(" << media.species.size() << ");\n";
	const auto number = [](double v) {
		char text[40];
		std::snprintf(text, sizeof text, "%.17g", v);
		return std::string(text);
	};
	for (size_t i = 0; i < media.species.size(); ++i) {
		const chem::optics::MediaDef::Species &s = media.species[i];
		std::ostringstream row;
		if (s.kind != chem::optics::Kind::None) {
			row << "\t\ts.kind = " << (s.kind == chem::optics::Kind::Absorb ? "Kind::Absorb" : s.kind == chem::optics::Kind::Reflect ? "Kind::Reflect" : "Kind::Transmit") << ";\n";
		}
		if (s.spectrum >= 0) {
			row << "\t\ts.spectrum = " << s.spectrum << ";\n";
		}
		if (!s.lines.empty()) {
			row << "\t\ts.lines = {";
			for (const chem::optics::Line &l : s.lines) {
				row << " Line{ " << number(l.centre_nm) << ", " << number(l.fwhm_nm) << ", " << number(l.peak) << " },";
			}
			row << " };\n";
		}
		if (s.fines) {
			row << "\t\ts.fines = true;\n\t\ts.fine = Fine{ " << number(s.fine.below_um) << ", " << number(s.fine.factor) << " };\n";
		}
		if (s.index >= 0) {
			row << "\t\ts.index = " << s.index << ";\n\t\ts.index_density = " << number(s.index_density) << ";\n";
		}
		if (s.extinction >= 0) {
			row << "\t\ts.extinction = " << s.extinction << ";\n";
		}
		if (s.refraction != 0.0) {
			row << "\t\ts.refraction = " << number(s.refraction) << ";\n";
		}
		if (s.lwir_n >= 0) {
			row << "\t\ts.lwir_n = " << s.lwir_n << ";\n\t\ts.lwir_k = " << s.lwir_k << ";\n";
		}
		if (s.metal) {
			row << "\t\ts.metal = true;\n";
		}
		if (!row.str().empty()) {
			optics << "\t{ // " << species[i].id << "\n\t\tMediaDef::Species &s = def.species[" << i << "];\n" << row.str() << "\t}\n";
		}
	}
	const auto named = [&](const char *list, const std::vector<chem::optics::MediaDef::Named> &entries) {
		for (const chem::optics::MediaDef::Named &n : entries) {
			optics << "\tdef." << list << ".push_back(MediaDef::Named{ " << quoted(n.name) << ", " << n.spectrum << " });\n";
		}
	};
	named("materials", media.materials);
	named("surfaces", media.surfaces);
	named("emitters", media.emitters);
	named("faces_n", media.faces_n);
	named("faces_k", media.faces_k);
	for (const chem::optics::MediaDef::NamedScatterer &s : media.scatterers) {
		optics << "\tdef.scatterers.push_back(MediaDef::NamedScatterer{ " << quoted(s.name) << ", " << s.albedo << ", " << number(s.efficiency) << ", " << number(s.asymmetry) << " });\n";
	}
	for (const chem::optics::MediaDef::NamedValue &v : media.emissivity) {
		optics << "\tdef.emissivity.push_back(MediaDef::NamedValue{ " << quoted(v.name) << ", " << number(v.value) << " });\n";
	}
	for (const chem::optics::MediaDef::NamedValue &v : media.transmittance) {
		optics << "\tdef.transmittance.push_back(MediaDef::NamedValue{ " << quoted(v.name) << ", " << number(v.value) << " });\n";
	}
	for (const chem::optics::MediaDef::NamedFlame &f : media.flames) {
		optics << "\tdef.flames.push_back(MediaDef::NamedFlame{ " << quoted(f.name) << ", LwirFlame{ " << number(f.flame.gas_per_cm) << ", " << number(f.flame.soot_per_cm) << " } });\n";
	}
	optics << "\treturn def;\n}\n\n} // namespace\n\n"
		   << "std::shared_ptr<const Media> builtin_media_shared() {\n\tstatic const std::shared_ptr<const Media> media = std::make_shared<const Media>(builtin_def());\n\treturn media;\n}\n\n"
		   << "const Media &builtin_media() {\n\tstatic const Media &media = *builtin_media_shared();\n\treturn media;\n}\n\n"
		   << "// the build's own table's, each by the media above\n"
		   << "Kind kind(SpeciesId species) {\n\treturn builtin_media().kind(species);\n}\n"
		   << "const Spectrum &spectrum(SpeciesId species) {\n\treturn builtin_media().spectrum(species);\n}\n"
		   << "std::span<const Line> lines(SpeciesId species) {\n\treturn builtin_media().lines(species);\n}\n"
		   << "const Fine *fine(SpeciesId species) {\n\treturn builtin_media().fine(species);\n}\n"
		   << "const Spectrum &refractive_index(SpeciesId species) {\n\treturn builtin_media().refractive_index(species);\n}\n"
		   << "double index_density(SpeciesId species) {\n\treturn builtin_media().index_density(species);\n}\n"
		   << "const Spectrum &extinction_index(SpeciesId species) {\n\treturn builtin_media().extinction_index(species);\n}\n"
		   << "double molar_refraction(SpeciesId species) {\n\treturn builtin_media().molar_refraction(species);\n}\n"
		   << "const LwirSpectrum *lwir_n(SpeciesId species) {\n\treturn builtin_media().lwir_n(species);\n}\n"
		   << "const LwirSpectrum *lwir_k(SpeciesId species) {\n\treturn builtin_media().lwir_k(species);\n}\n"
		   << "const Spectrum *material_index(std::string_view name) {\n\treturn builtin_media().material_index(name);\n}\n"
		   << "const Spectrum *surface(std::string_view name) {\n\treturn builtin_media().surface(name);\n}\n"
		   << "const Spectrum *emitter(std::string_view name) {\n\treturn builtin_media().emitter(name);\n}\n"
		   << "const Scatterer *scatterer(std::string_view name) {\n\treturn builtin_media().scatterer(name);\n}\n"
		   << "std::pair<const Spectrum *, const Spectrum *> faces(std::string_view name) {\n\treturn builtin_media().faces(name);\n}\n"
		   << "std::optional<double> lwir_emissivity(std::string_view name) {\n\treturn builtin_media().lwir_emissivity(name);\n}\n"
		   << "std::optional<double> lwir_transmittance(std::string_view name) {\n\treturn builtin_media().lwir_transmittance(name);\n}\n"
		   << "const LwirFlame *lwir_flame(std::string_view name) {\n\treturn builtin_media().lwir_flame(name);\n}\n\n"
		   << "const Spectrum &xbar() {\n\treturn XBAR;\n}\nconst Spectrum &ybar() {\n\treturn YBAR;\n}\nconst Spectrum &zbar() {\n\treturn ZBAR;\n}\n"
		   << "const Spectrum &d65() {\n\treturn D65;\n}\n\n} // namespace chem::optics\n";
	written(out / "builtin_optics.cpp", optics.str());

	// (Stage 89) a conduit's flow law (data/flow.json): the correlations' own numbers, as chem::builtin_flow()
	{
		std::ostringstream flow;
		flow << "// Generated by chem_datagen from data/flow.json. Do not edit.\n#include \"chem/conduit.hpp\"\n\nnamespace chem {\n\nconst FlowLaw &builtin_flow() {\n\tstatic const FlowLaw law{";
		if (flow_given) {
			const double numbers[] = { flow_law.laminar, flow_law.join, flow_law.log, flow_law.smooth, flow_law.smooth_power, flow_law.transition, flow_law.power, flow_law.entrance, flow_law.excess, flow_law.developed, flow_law.c,
				flow_law.contraction, flow_law.dean_onset, flow_law.dean_power, flow_law.curved, flow_law.curved_slope, flow_law.curved_power, flow_law.curved_onset, flow_law.curved_straight };
			for (size_t i = 0; i < std::size(numbers); ++i) {
				char text[40];
				std::snprintf(text, sizeof text, "%s%.17g", i > 0 ? ", " : " ", numbers[i]);
				flow << text;
			}
			// (as the struct holds them: an array in its own braces, a number by itself)
			std::vector<double> more(flow_law.viana.begin(), flow_law.viana.end());
			more.push_back(flow_law.bubble_least);
			more.insert(more.end(), flow_law.marcotte.begin(), flow_law.marcotte.end());
			more.push_back(flow_law.bubble_fade);
			more.push_back(flow_law.zukoski_from);
			more.insert(more.end(), flow_law.zukoski.begin(), flow_law.zukoski.end());
			more.insert(more.end(), flow_law.tension.begin(), flow_law.tension.end());
			more.push_back(flow_law.blend); // (Stage 697)
			more.push_back(flow_law.blend_homogeneity);
			more.insert(more.end(), flow_law.dispersion.begin(), flow_law.dispersion.end()); // (Stage 1380)
			const int groups[] = { 13, -1, 4, -1, -1, 20, 4, -1, -1, 3 };
			size_t at = 0;
			for (const int group : groups) {
				flow << (group > 0 ? ", { { " : ", ");
				for (int k = 0; k < (group > 0 ? group : 1); ++k, ++at) {
					char text[40];
					std::snprintf(text, sizeof text, "%s%.17g", k > 0 ? ", " : "", more[at]);
					flow << text;
				}
				flow << (group > 0 ? " } }" : "");
			}
			flow << " ";
		}
		flow << "};\n\treturn law;\n}\n\n} // namespace chem\n";
		written(out / "builtin_flow.cpp", flow.str());
	}
	// (Stage 1293) data/flame.json worked out, as chem_flamegen reads it and the lab embeds it (a set of tables alone, as
	// the generator's own tests give it, has none)
	if (std::string flame_text, walls_text; files.read("flame.json", flame_text)) {
		if (!files.read("walls.json", walls_text)) {
			throw std::runtime_error("data/flame.json and no data/walls.json, whose air it reads");
		}
		const std::string worked = flame_worked_out(flame_text, walls_text, set);
		written(out / "flame.json", worked);
		std::filesystem::create_directories(out / "lab_include" / "lab");
		written(out / "lab_include" / "lab" / "flame_data.hpp",
			"#pragma once\n// Generated by chem_datagen from data/flame.json (GAME_SPEC §12, Stage 82; Stage 1293: what it derives worked out). Do not edit.\n"
			"namespace lab::flame {\ninline constexpr const char *FLAME_JSON = R\"flame(" + worked + ")flame\";\n}\n");
	}
	written(out / "builtin_tables.cpp", cpp.str());
	written(out / "include" / "chem" / "builtin_ids.hpp", hpp.str());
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
