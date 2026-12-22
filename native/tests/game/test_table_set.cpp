// A table set read in play (GAME_SPEC §4.1 "A table set"; Stage 478, docs/TDD_478_TABLES_IN_PLAY.md): the data's
// files read while the program runs are the tables the build embeds, bit for bit; a lab opened on such a set is the
// same lab; and a set with a species and a reaction the build does not have runs in a lab.
#include <doctest/doctest.h>

#include "chem/builtin_ids.hpp"
#include "chem/circuit.hpp"
#include "chem/optics.hpp"
#include "chem/species.hpp"
#include "chemdata/tables.hpp"
#include "lab/instruments.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

std::string text_of(const std::string &path) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + path);
	REQUIRE_MESSAGE(static_cast<bool>(in), path);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

chemdata::Files data_files() {
	return chemdata::directory(std::string(CHEM_REPO_ROOT) + "/data");
}

// the data's own set, read once for the cases here
std::shared_ptr<const chemdata::TableSet> data_set() {
	static const std::shared_ptr<const chemdata::TableSet> set = [] {
		std::string why;
		std::shared_ptr<const chemdata::TableSet> made = chemdata::load_tables(data_files(), why);
		REQUIRE_MESSAGE(made != nullptr, why);
		return made;
	}();
	return set;
}

// Everything a table holds, as text: each number by its bits. Two tables that say the same are the same tables.
struct Said {
	std::string text;
	void d(double v) {
		uint64_t u = 0;
		std::memcpy(&u, &v, sizeof u);
		char hex[24];
		std::snprintf(hex, sizeof hex, " %016llx", static_cast<unsigned long long>(u));
		text += hex;
	}
	void i(long long v) { text += " " + std::to_string(v); }
	void t(std::string_view s) {
		text += " \"";
		text += s;
		text += "\"";
	}
	void line(const char *what) {
		text += "\n";
		text += what;
	}
	template <class Table>
	void all(const Table &values) {
		for (const double v : values) {
			d(v);
		}
	}
};

void say(Said &o, const chem::SpeciesTable &table) {
	for (int e = 0; e < table.element_count(); ++e) {
		o.line("element");
		o.t(table.element(e).symbol);
		o.i(table.element(e).mass_ug_per_mol);
	}
	for (const chem::SpeciesDef &s : table.all_species()) {
		o.line("species");
		o.t(s.id);
		o.t(s.formula);
		o.i(static_cast<int>(s.phase));
		o.i(s.charge);
		for (const int32_t a : s.atoms) {
			o.i(a);
		}
		o.i(s.has_thermo);
		o.d(s.hf);
		o.d(s.cp);
		o.d(s.s0);
		o.i(s.wall);
		o.d(s.molar_volume);
		for (const chem::IonCount &ion : s.ions) {
			o.i(ion.ion);
			o.i(ion.count);
		}
		o.d(s.grain);
		o.d(s.air_diffusion);
		o.d(s.air_exponent);
		o.d(s.air_inverse_t);
		o.d(s.conductivity);
		o.i(s.retired);
		for (const chem::BasisCount &b : s.basis) {
			o.i(b.species);
			o.i(b.count);
		}
		o.i(s.liquid);
		o.i(s.dissolves);
		o.d(s.solvent_weight);
		o.i(table.molar_mass_ug(table.find(s.id)));
	}
	const chem::SolutionDef &m = table.solution();
	o.line("model");
	for (const double v : { m.a_phi, m.b, m.ionisation_h, m.ionisation_g, m.ionisation_cp, m.density_b, m.density_low, m.density_high, m.ion_size, m.compressibility_b,
				 m.compressibility_low, m.compressibility_high, m.water_dielectric, m.a_phi_slope, m.a_phi_curve, m.a_v }) {
		o.d(v);
	}
	o.all(m.density);
	o.all(m.compressibility);
	o.i(m.unsymmetrical);
	o.i(m.capillarity);
	for (const chem::IonDef &ion : m.ions) {
		o.line("ion");
		o.t(ion.name);
		o.i(ion.charge);
		o.d(ion.diffusion);
		o.d(ion.walden);
		o.d(ion.born_radius);
	}
	for (const chem::PairDef &p : m.pairs) {
		o.line("pair");
		o.i(p.cation);
		o.i(p.anion);
		for (const double v : { p.beta0, p.beta1, p.beta2, p.c_phi, p.alpha1, p.alpha2 }) {
			o.d(v);
		}
		for (const chem::Tempered *t : { &p.t_beta0, &p.t_beta1, &p.t_beta2, &p.t_c_phi }) {
			o.all(*t);
		}
		for (const chem::Warm *w : { &p.w_beta0, &p.w_beta1, &p.w_beta2, &p.w_c_phi }) {
			o.all(*w);
		}
	}
	const auto points = [&](const char *what, const std::vector<chem::ViscosityPoint> &rows) {
		o.line(what);
		for (const chem::ViscosityPoint &v : rows) {
			o.d(v.kelvin);
			o.d(v.pascal_seconds);
		}
	};
	const auto rows_of = [&](const char *what, const std::vector<chem::SolventPoint> &rows) {
		o.line(what);
		for (const chem::SolventPoint &v : rows) {
			for (const double x : { v.kelvin, v.rho, v.cp, v.k, v.alpha, v.nu, v.pr, v.beta }) {
				o.d(x);
			}
		}
	};
	points("viscosity", m.viscosity);
	points("gas viscosity", m.gas_viscosity);
	rows_of("solvent", m.solvent);
	o.line("dielectric");
	for (const chem::DielectricPoint &v : m.dielectric) {
		o.d(v.kelvin);
		o.d(v.epsilon);
	}
	for (const chem::LiquidDef &l : m.liquids) {
		o.line("liquid");
		o.i(l.species);
		o.all(l.density);
		o.all(l.compressibility);
		o.all(l.tension_a);
		o.all(l.tension_n);
		for (const double v : { l.density_b, l.density_low, l.density_high, l.compressibility_b, l.compressibility_low, l.compressibility_high, l.tension_tc, l.contact_cos,
					 l.dielectric }) {
			o.d(v);
		}
		o.i(l.dissolves);
		points("its viscosity", l.viscosity);
		rows_of("its rows", l.solvent);
	}
	for (const chem::LiquidPairDef &p : m.liquid_pairs) {
		o.line("liquid pair");
		o.i(p.a);
		o.i(p.b);
		o.d(p.tau_ab);
		o.d(p.tau_ba);
		o.d(p.alpha);
		o.i(p.splits);
		for (const auto &[x, e] : p.dielectric) {
			o.d(x);
			o.d(e);
		}
	}
	for (const chem::ThetaDef &t : m.thetas) {
		o.line("theta");
		o.i(t.a);
		o.i(t.b);
		o.d(t.theta);
		o.all(t.t);
		o.all(t.w);
	}
	for (const chem::PsiDef &p : m.psis) {
		o.line("psi");
		o.i(p.a);
		o.i(p.b);
		o.i(p.c);
		o.d(p.psi);
		o.all(p.t);
		o.all(p.w);
	}
	o.line("a_phi by temperature");
	for (const auto &[kelvin, a] : m.a_phi_by_temperature) {
		o.d(kelvin);
		o.d(a);
	}
	for (const chem::VolumePairDef &p : m.volume_pairs) {
		o.line("volume pair");
		o.i(p.cation);
		o.i(p.anion);
		for (const double v : { p.beta0, p.beta1, p.beta2, p.c, p.alpha1, p.alpha2 }) {
			o.d(v);
		}
	}
	for (const chem::LiquidVolumeDef &v : m.liquid_volumes) {
		o.line("liquid volume");
		o.i(v.a);
		o.i(v.b);
		o.all(v.coefficients);
	}
}

void say(Said &o, std::span<const chem::Reaction> reactions) {
	for (const chem::Reaction &r : reactions) {
		o.line("reaction");
		o.t(r.id());
		for (const chem::Term &t : r.terms()) {
			o.i(t.species.index);
			o.i(t.nu);
		}
		const chem::Kinetics &k = r.kinetics();
		o.i(static_cast<int>(k.law));
		o.i(k.in.index);
		o.i(k.driver.index);
		for (const double v : { k.prefactor, k.activation, k.nucleation, k.nucleation_order, k.driver_order, k.secondary, k.secondary_order, k.nucleation_barrier }) {
			o.d(v);
		}
		o.i(k.dissolves_by_transport);
		o.i(k.walls);
		for (int32_t n = 0; n < k.order_count; ++n) {
			o.i(k.orders[static_cast<size_t>(n)].species.index);
			o.d(k.orders[static_cast<size_t>(n)].order);
		}
	}
}

void say(Said &o, const chem::Electrodes &e) {
	for (const chem::HalfReaction &h : e.halves()) {
		o.line("half");
		o.t(h.id());
		o.i(h.electrons());
		for (const chem::Term &t : h.terms()) {
			o.i(t.species.index);
			o.i(t.nu);
			o.i(h.on_metal(t));
		}
	}
	for (const chem::ElectrodeMaterial &m : e.materials()) {
		o.line("material");
		o.t(m.id);
		o.i(m.metal.index);
		for (const chem::CoupleKinetics &c : m.couples) {
			o.i(c.half);
			o.d(c.alpha_c);
			o.d(c.alpha_a);
			for (const chem::CouplePath &p : c.paths) {
				o.i(p.with.index);
				for (const double v : { p.i0, p.molal, p.order, p.with_molal, p.with_order }) {
					o.d(v);
				}
			}
		}
	}
	o.line("convection");
	o.d(e.convection().a);
	o.d(e.convection().power);
}

// what a table's species do to light, asked of each species (and of one past the table's end), and each named thing
void say(Said &o, const chem::optics::Media &media, int species) {
	namespace optics = chem::optics;
	for (int k = 0; k <= species; ++k) {
		const chem::SpeciesId id{ k };
		o.line("medium");
		o.i(static_cast<int>(media.kind(id)));
		o.all(media.spectrum(id));
		for (const optics::Line &l : media.lines(id)) {
			o.d(l.centre_nm);
			o.d(l.fwhm_nm);
			o.d(l.peak);
		}
		if (const optics::Fine *f = media.fine(id)) {
			o.d(f->below_um);
			o.d(f->factor);
		}
		o.all(media.refractive_index(id));
		o.d(media.index_density(id));
		o.all(media.extinction_index(id));
		o.d(media.molar_refraction(id));
		for (const optics::LwirSpectrum *s : { media.lwir_n(id), media.lwir_k(id) }) {
			o.i(s != nullptr);
			if (s != nullptr) {
				o.all(*s);
			}
		}
	}
	const optics::MediaDef &def = media.def();
	for (const auto *list : { &def.materials, &def.surfaces, &def.emitters }) {
		for (const optics::MediaDef::Named &n : *list) {
			o.line("named");
			o.t(n.name);
			const optics::Spectrum *s = list == &def.materials ? media.material_index(n.name) : list == &def.surfaces ? media.surface(n.name) : media.emitter(n.name);
			REQUIRE(s != nullptr);
			o.all(*s);
		}
	}
	for (const optics::MediaDef::NamedScatterer &n : def.scatterers) {
		o.line("scatterer");
		o.t(n.name);
		const optics::Scatterer *s = media.scatterer(n.name);
		REQUIRE(s != nullptr);
		o.all(*s->albedo);
		o.d(s->efficiency);
		o.d(s->asymmetry);
	}
	for (const optics::MediaDef::NamedValue &n : def.emissivity) {
		o.line("emissivity");
		o.t(n.name);
		o.d(media.lwir_emissivity(n.name).value_or(-1.0));
	}
	for (const optics::MediaDef::NamedValue &n : def.transmittance) {
		o.line("transmittance");
		o.t(n.name);
		o.d(media.lwir_transmittance(n.name).value_or(-1.0));
	}
	for (const optics::MediaDef::NamedFlame &n : def.flames) {
		o.line("flame");
		o.t(n.name);
		const optics::LwirFlame *f = media.lwir_flame(n.name);
		REQUIRE(f != nullptr);
		o.d(f->gas_per_cm);
		o.d(f->soot_per_cm);
	}
}

// the first line two texts differ at, for a message
std::string first_difference(const std::string &a, const std::string &b) {
	std::istringstream x(a), y(b);
	std::string p, q;
	for (int line = 1; std::getline(x, p) || !p.empty(); ++line) {
		if (!std::getline(y, q)) {
			q.clear();
		}
		if (p != q) {
			return "line " + std::to_string(line) + ": \"" + p.substr(0, 160) + "\" against \"" + q.substr(0, 160) + "\"";
		}
		p.clear();
	}
	return "the second says more";
}

std::vector<std::string> digests_of(const std::string &record) {
	std::vector<std::string> out;
	std::istringstream lines(text_of(record));
	for (std::string line; std::getline(lines, line);) {
		if (!line.empty()) {
			out.push_back(json::parse(line).at("digest").get<std::string>());
		}
	}
	return out;
}

// The data's files with a gas pair the build does not have: nitrogen dioxide and its dimer, their equilibrium, and what
// the brown gas absorbs. Each file but those three is the data's own. (The numbers are the test's, near the two gases'
// tabulated ones and in no file of data/: it holds the lab's equilibrium to those numbers' own K, whatever they are.)
chemdata::Files with_nitrogen_dioxide() {
	const chemdata::Files data = data_files();
	chemdata::Files files;
	files.read = [data](std::string_view name, std::string &text) {
		if (!data.read(name, text)) {
			return false;
		}
		if (name == "species.json") {
			json j = json::parse(text, nullptr, true, true);
			j.at("species").push_back(json::parse(R"j({"id": "nitrogen_dioxide", "formula": "NO2", "phase": "g", "thermo": {"hf_kj": 33.18, "cp": 37.2, "s0": 240.06}})j"));
			j.at("species").push_back(json::parse(R"j({"id": "dinitrogen_tetroxide", "formula": "N2O4", "phase": "g", "thermo": {"hf_kj": 9.16, "cp": 77.28, "s0": 304.29}})j"));
			text = j.dump();
		} else if (name == "reactions.json") {
			json j = json::parse(text, nullptr, true, true);
			j.at("reactions").push_back(json::parse(R"j({"id": "dimer_parts", "explain": "The colourless dimer comes apart into two molecules of the brown gas, the more the warmer it is.",
				"notice": {"level": "event", "says": "the dimer parts into the brown gas"}, "equation": "N2O4(g) -> 2 NO2(g)",
				"kinetics": {"law": "equilibrium"}})j"));
			text = j.dump();
		} else if (name == "optics/media.json") {
			json j = json::parse(text, nullptr, true, true);
			j.at("media")["nitrogen_dioxide"] = json::parse(R"j({"kind": "absorb", "bands": [{"centre_cm1": 25000, "fwhm_cm1": 7000, "peak": 150}]})j");
			text = j.dump();
		}
		return true;
	};
	return files;
}

// (Stage 824) The data's files with the gas pair put in: the two gases after the species the data lists (before the
// phases made of its liquids, each of which moves two places on), and halfway down its reactions an equilibrium and a
// rate law between them (every reaction after them a place on, and every one made of the data: its phase changes,
// precipitations and acidities). The numbers are the test's: nothing on the benches played holds either gas.
chemdata::Files with_two_put_in() {
	const chemdata::Files data = data_files();
	chemdata::Files files;
	files.read = [data](std::string_view name, std::string &text) {
		if (!data.read(name, text)) {
			return false;
		}
		if (name == "species.json") {
			json j = json::parse(text, nullptr, true, true);
			j.at("species").push_back(json::parse(R"j({"id": "nitrogen_dioxide", "formula": "NO2", "phase": "g", "thermo": {"hf_kj": 33.18, "cp": 37.2, "s0": 240.06}})j"));
			j.at("species").push_back(json::parse(R"j({"id": "dinitrogen_tetroxide", "formula": "N2O4", "phase": "g", "thermo": {"hf_kj": 9.16, "cp": 77.28, "s0": 304.29}})j"));
			text = j.dump();
		} else if (name == "reactions.json") {
			json j = json::parse(text, nullptr, true, true);
			json &list = j.at("reactions");
			const auto half = list.begin() + static_cast<std::ptrdiff_t>(list.size() / 2);
			list.insert(half, json::parse(R"j({"id": "dimer_joins", "explain": "Two molecules of the brown gas join, slowly.", "equation": "2 NO2(g) -> N2O4(g)",
				"kinetics": {"law": "first_order", "in": "NO2(g)", "prefactor": 1000.0, "activation_kj": 50.0}})j"));
			list.insert(list.begin() + static_cast<std::ptrdiff_t>(list.size() / 2), json::parse(R"j({"id": "dimer_parts", "explain": "The colourless dimer comes apart into the brown gas.",
				"equation": "N2O4(g) -> 2 NO2(g)", "kinetics": {"law": "equilibrium"}})j"));
			text = j.dump();
		}
		return true;
	};
	return files;
}

// The data's files with a liquid and a solute the build does not have, each with what it does to a light's speed:
// glycerol's index and urea's molar refraction. (The numbers are the test's, near the two substances' tabulated ones and
// in no file of data/: it holds the lab's reading to them, whatever they are.)
constexpr double GLYCEROL_INDEX = 1.4730, UREA_REFRACTION = 13.7, UREA_VOLUME = 44.2; // -, cm3/mol, cm3/mol
chemdata::Files with_glycerol_and_urea() {
	const chemdata::Files data = data_files();
	chemdata::Files files;
	files.read = [data](std::string_view name, std::string &text) {
		if (!data.read(name, text)) {
			return false;
		}
		if (name == "species.json") {
			json j = json::parse(text, nullptr, true, true);
			j.at("species").push_back(json::parse(R"j({"id": "glycerol", "formula": "C3H8O3", "phase": "l", "density": 1.2582, "thermo": {"hf_kj": -668.5, "cp": 218.9, "s0": 206.3}})j"));
			json urea = json::parse(R"j({"id": "urea_aq", "formula": "CH4N2O", "phase": "aq", "thermo": {"hf_kj": -317.7, "cp": 90.0, "s0": 173.9}})j");
			urea["volume_cm3"] = UREA_VOLUME;
			j.at("species").push_back(urea);
			text = j.dump();
		} else if (name == "optics/media.json") {
			json j = json::parse(text, nullptr, true, true);
			j.at("indices")["glycerol"] = json{ { "table", { { 435.8, GLYCEROL_INDEX }, { 546.1, GLYCEROL_INDEX }, { 589.3, GLYCEROL_INDEX }, { 656.3, GLYCEROL_INDEX } } } };
			j.at("refractions")["urea_aq"] = json{ { "cm3_mol", UREA_REFRACTION } };
			text = j.dump();
		}
		return true;
	};
	return files;
}

} // namespace

TEST_CASE("table set: the data's files read in play are the build's tables, bit for bit: the species and the solution model, the reactions and their texts, the electrodes, the media (Stage 478)") {
	const std::shared_ptr<const chemdata::TableSet> set = data_set();
	const chem::SpeciesTable &mine = set->table(), &built = chem::builtin_species();
	REQUIRE(&mine != &built);
	REQUIRE(mine.species_count() == chem::builtin::SPECIES_COUNT);
	{
		Said a, b;
		say(a, mine);
		say(b, built);
		REQUIRE(a.text.size() > 100000);
		CHECK_MESSAGE(a.text == b.text, first_difference(a.text, b.text));
	}
	{
		Said a, b;
		say(a, set->made_reactions());
		say(b, chem::builtin_reactions());
		REQUIRE(set->made_reactions().size() == static_cast<size_t>(chem::builtin::reaction::COUNT));
		CHECK_MESSAGE(a.text == b.text, first_difference(a.text, b.text));
	}
	// each reaction of the set is over the set's table, and carries the texts the build keeps beside its own
	const auto notes = chem::builtin_reaction_notes();
	for (size_t k = 0; k < set->made_reactions().size(); ++k) {
		const chem::Reaction &r = set->made_reactions()[k];
		CHECK(r.table() == &mine);
		REQUIRE(r.texts() != nullptr);
		const chem::ReactionNote &note = r.texts()->note;
		CHECK(note.id == notes[k].id);
		CHECK(note.level == notes[k].level);
		CHECK(note.says == notes[k].says);
		CHECK(note.explain == notes[k].explain);
		const auto written = chem::builtin_written(k);
		REQUIRE(r.texts()->written.size() == written.size());
		for (size_t t = 0; t < written.size(); ++t) {
			CHECK(r.texts()->written[t].species == written[t].species);
			CHECK(r.texts()->written[t].nu == written[t].nu);
		}
		// and the lab reads them of the reaction itself
		CHECK(lab::reaction_note(r) == &note);
		CHECK(lab::written_terms(r).size() == lab::written_terms(chem::builtin_reactions()[k]).size());
	}
	{
		Said a, b;
		say(a, mine.electrodes());
		say(b, built.electrodes());
		REQUIRE(mine.electrodes().halves().size() == static_cast<size_t>(chem::builtin::half::COUNT));
		REQUIRE(!mine.electrodes().materials().empty());
		CHECK_MESSAGE(a.text == b.text, first_difference(a.text, b.text));
		CHECK(mine.electrodes().material_of("zinc") == chem::material_of("zinc"));
		CHECK(mine.electrodes().material_of("no such") == -1);
	}
	{
		Said a, b;
		say(a, mine.media(), mine.species_count());
		say(b, built.media(), built.species_count());
		REQUIRE(a.text.size() > 1000000);
		CHECK_MESSAGE(a.text == b.text, first_difference(a.text, b.text));
		// the build's own functions answer by the built-in media
		CHECK(&chem::optics::spectrum(chem::builtin::copper_ion) == &built.media().spectrum(chem::builtin::copper_ion));
		CHECK(mine.media().kind(chem::builtin::copper_ion) == chem::optics::Kind::Absorb);
	}
	// the tables' ids and their hash, as a save names them
	CHECK(lab::table_ids(lab::tables_of(*set)).hash == lab::table_ids(lab::builtin_tables()).hash);
}

TEST_CASE("table set: a lab opened on a set read in play plays the sessions digest for digest with their records, and says and saves what the build's lab does (Stage 478)") {
	const std::shared_ptr<const chemdata::TableSet> set = data_set();
	for (const char *name : { "pressure", "demo" }) {
		CAPTURE(name);
		const json session = json::parse(text_of(std::string("data/sessions/") + name + ".json"), nullptr, true, true);
		const std::string bench = text_of("data/sessions/" + session.at("bench").get<std::string>());
		const std::vector<std::string> recorded = digests_of(std::string("bench/sessions/") + name + ".jsonl");
		std::string why;
		const std::unique_ptr<lab::Lab> built = lab::Lab::open(bench, why);
		REQUIRE_MESSAGE(built != nullptr, why);
		const std::unique_ptr<lab::Lab> mine = lab::Lab::open(bench, why, lab::tables_of(*set));
		REQUIRE_MESSAGE(mine != nullptr, why);
		CHECK(mine->tables().species == &set->table());
		CHECK(mine->view().table == &set->table());
		built->set_checking(false);
		mine->set_checking(false);
		size_t played = 0;
		for (const json &command : session.at("script")) {
			json plain = command;
			plain.erase("note");
			REQUIRE_MESSAGE(built->command(plain.dump(), why), why);
			REQUIRE_MESSAGE(mine->command(plain.dump(), why), why);
			REQUIRE(played < recorded.size());
			REQUIRE_MESSAGE(mine->digest() == recorded[played], "command " << played << ": " << plain.dump());
			++played;
		}
		CHECK(played == recorded.size());
		CHECK(mine->report() == built->report());
		CHECK(mine->save() == built->save());
		// a save of one loads on the other's tables: the tables' ids and hash are the same
		const std::unique_ptr<lab::Lab> again = lab::Lab::load(built->save(), why, lab::tables_of(*set));
		REQUIRE_MESSAGE(again != nullptr, why);
		CHECK(again->digest() == built->digest());
	}
}

TEST_CASE("table set: a species and reactions put in before others move no digest: the sessions on a set with two gases after the data's species and two reactions halfway down its list give the same digests, command for command (Stage 824)") {
	std::string why;
	const std::shared_ptr<const chemdata::TableSet> more = chemdata::load_tables(with_two_put_in(), why);
	REQUIRE_MESSAGE(more != nullptr, why);
	// what moved: the phases made of the data's liquids two places on, the reactions after the halfway one and two
	const chem::SpeciesTable &table = more->table(), &data = data_set()->table();
	REQUIRE(table.species_count() == data.species_count() + 2);
	CHECK(table.find("solid_cyclohexane").index == data.find("solid_cyclohexane").index + 2);
	REQUIRE(more->made_reactions().size() == data_set()->made_reactions().size() + 2);
	CHECK(more->made_reactions().back().id() == data_set()->made_reactions().back().id());
	for (const char *name : { "pressure", "demo" }) {
		CAPTURE(name);
		const json session = json::parse(text_of(std::string("data/sessions/") + name + ".json"), nullptr, true, true);
		const std::string bench = text_of("data/sessions/" + session.at("bench").get<std::string>());
		const std::unique_ptr<lab::Lab> as_is = lab::Lab::open(bench, why, lab::tables_of(*data_set()));
		REQUIRE_MESSAGE(as_is != nullptr, why);
		const std::unique_ptr<lab::Lab> put_in = lab::Lab::open(bench, why, lab::tables_of(*more));
		REQUIRE_MESSAGE(put_in != nullptr, why);
		as_is->set_checking(false);
		put_in->set_checking(false);
		size_t played = 0, by_place = 0;
		for (const json &command : session.at("script")) {
			json plain = command;
			plain.erase("note");
			REQUIRE_MESSAGE(as_is->command(plain.dump(), why), why);
			REQUIRE_MESSAGE(put_in->command(plain.dump(), why), why);
			REQUIRE_MESSAGE(put_in->digest() == as_is->digest(), "command " << played << ": " << plain.dump());
			by_place += put_in->digest_by_place() != as_is->digest_by_place() ? 1 : 0;
			++played;
		}
		CHECK(put_in->report() == as_is->report());
		// D6's self-test: the same labs digested by their places, as before, differ (after most commands: 16 of 18 and 25
		// of 29 when written; the rest before any step has carried a remainder)
		CHECK(by_place > played / 2);
	}
}

TEST_CASE("table set: benches with electrodes and with a spectrophotometer step the same on a set read in play: the circuit's couples and what a solution absorbs are the set's own (Stage 478)") {
	const std::shared_ptr<const chemdata::TableSet> set = data_set();
	for (const char *name : { "galvanic_cell", "electroplating", "beer", "kc" }) {
		CAPTURE(name);
		const std::string bench = text_of(std::string("data/benches/") + name + ".json");
		std::string why;
		const std::unique_ptr<lab::Lab> built = lab::Lab::open(bench, why);
		REQUIRE_MESSAGE(built != nullptr, why);
		const std::unique_ptr<lab::Lab> mine = lab::Lab::open(bench, why, lab::tables_of(*set));
		REQUIRE_MESSAGE(mine != nullptr, why);
		CHECK(mine->digest() == built->digest());
		for (int k = 0; k < 3; ++k) {
			REQUIRE_MESSAGE(built->command(R"j({"do": "wait", "seconds": 20})j", why), why);
			REQUIRE_MESSAGE(mine->command(R"j({"do": "wait", "seconds": 20})j", why), why);
			REQUIRE(mine->digest() == built->digest());
		}
		CHECK(mine->report() == built->report());
		CHECK(mine->save() == built->save());
	}
}

TEST_CASE("table set: a set with two gases and an equilibrium the build does not have runs in a lab: the species placed, the equilibrium kept, its texts its own (Stage 478)") {
	std::string why;
	const std::shared_ptr<const chemdata::TableSet> set = chemdata::load_tables(with_nitrogen_dioxide(), why);
	REQUIRE_MESSAGE(set != nullptr, why);
	const chem::SpeciesTable &table = set->table();
	// the species the data lists keep their places, the two new ones after them, then (Stage 532) the phases made of its liquids
	REQUIRE(table.species_count() == chem::builtin::SPECIES_COUNT + 2);
	const chem::SpeciesId brown = table.find("nitrogen_dioxide"), dimer = table.find("dinitrogen_tetroxide");
	CHECK(brown.index == chem::builtin::SPECIES_LISTED);
	CHECK(dimer.index == chem::builtin::SPECIES_LISTED + 1);
	CHECK(table.find("solid_cyclohexane").index >= chem::builtin::SPECIES_LISTED + 2);
	CHECK(table.find("water") == chem::builtin::water);
	REQUIRE(set->made_reactions().size() == static_cast<size_t>(chem::builtin::reaction::COUNT) + 1);
	const auto own = std::find_if(set->made_reactions().begin(), set->made_reactions().end(), [](const chem::Reaction &r) { return r.id() == "dimer_parts"; });
	REQUIRE(own != set->made_reactions().end());
	const chem::Reaction &parts = *own;
	CHECK(parts.nu(brown) == 2);
	CHECK(parts.nu(dimer) == -1);
	// its media: the brown gas absorbs, by the set's table alone (Stage 532: the build's media have a phase it made at that index)
	CHECK(table.media().kind(brown) == chem::optics::Kind::Absorb);
	CHECK(table.media().spectrum(brown)[20] > 100.0); // (400 nm, the band's middle)
	CHECK(table.media().kind(dimer) == chem::optics::Kind::None);
	CHECK(chem::optics::kind(brown) != chem::optics::Kind::Absorb);
	CHECK(table.media().kind(chem::builtin::copper_ion) == chem::optics::Kind::Absorb);
	// its texts: the reaction's own
	REQUIRE(lab::reaction_note(parts) != nullptr);
	CHECK(lab::reaction_note(parts)->says == "the dimer parts into the brown gas");
	CHECK(lab::reaction_note(parts)->level == 1);
	REQUIRE(lab::written_terms(parts).size() == 2);
	// a stoppered flask of the dimer at 25 C: the lab opens on the set, the dimer parts until the two are at the
	// equilibrium the set's own numbers give, K = exp(-(dH - T dS) / R T) with p in bar, every invariant checked
	const char *bench = R"j({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 25, "air_mol": 1000},
		"items": [{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [16, 21],
				"contents": {"dinitrogen_tetroxide": {"mol": 0.004}}},
			{"id": "stopper", "kind": "stopper", "wall": "latex", "wall_g": 8, "hold_n": 30, "loss": 0.1}]})j";
	// the build's own tables know no such species: the same bench is refused on them
	CHECK(lab::Lab::open(bench, why) == nullptr);
	const std::unique_ptr<lab::Lab> l = lab::Lab::open(bench, why, lab::tables_of(*set));
	REQUIRE_MESSAGE(l != nullptr, why);
	// what the flask holds of the two, of gas in all, and its state
	struct Held {
		double brown = 0.0, dimer = 0.0, gas = 0.0, kelvin = 0.0, pascal = 0.0;
	};
	const auto held = [&] {
		Held h;
		const lab::LabView v = l->view();
		CHECK(v.table == &table);
		CHECK(v.conserved);
		for (const lab::ItemView &x : v.items) {
			if (x.id != "flask") {
				continue;
			}
			CHECK(x.table == &table);
			h.kelvin = x.celsius + 273.15;
			h.pascal = x.pressure_kpa * 1000.0;
			for (const lab::SubstanceView &s : x.contents) {
				h.gas += s.phase == 'g' ? s.mol : 0.0;
				h.brown += s.species == "nitrogen_dioxide" ? s.mol : 0.0;
				h.dimer += s.species == "dinitrogen_tetroxide" ? s.mol : 0.0;
			}
		}
		return h;
	};
	// (open, the gas the dimer makes as it parts leaves by the mouth until the flask is at the room's pressure; then it
	// is stoppered)
	REQUIRE_MESSAGE(l->command(R"j({"do": "wait", "seconds": 20})j", why), why);
	REQUIRE_MESSAGE(l->command(R"j({"do": "attach", "item": "stopper", "to": "flask"})j", why), why);
	const Held sealed = held();
	REQUIRE_MESSAGE(l->command(R"j({"do": "wait", "seconds": 120})j", why), why);
	const Held h = held();
	const double n_brown = h.brown, n_dimer = h.dimer, n_gas = h.gas, kelvin = h.kelvin, pascal = h.pascal;
	REQUIRE(n_brown > 1e-5);
	REQUIRE(n_dimer > 1e-5);
	REQUIRE(n_gas > 0.0);
	REQUIRE(kelvin > 250.0);
	// nitrogen kept in the sealed flask: every dimer that parts is two of the brown gas
	CHECK(n_dimer + 0.5 * n_brown == doctest::Approx(sealed.dimer + 0.5 * sealed.brown).epsilon(1e-9));
	INFO("brown " << n_brown << " mol, dimer " << n_dimer << " mol, of " << n_gas << " mol of gas at " << kelvin << " K and " << pascal << " Pa");
	const double dh = 2.0 * 33180.0 - 9160.0, ds = 2.0 * 240.06 - 304.29, dcp = 2.0 * 37.2 - 77.28, t0 = 298.15;
	const double g = dh + dcp * (kelvin - t0) - kelvin * (ds + dcp * std::log(kelvin / t0));
	const double k = std::exp(-g / (8.314462618 * kelvin));
	const double p_brown = n_brown / n_gas * pascal / 1e5, p_dimer = n_dimer / n_gas * pascal / 1e5;
	CHECK(p_brown * p_brown / p_dimer == doctest::Approx(k).epsilon(1e-6));
	// the lab says of the reaction what the set's text says
	bool said = false;
	for (const lab::ReactionDebug &r : l->debug("flask").reactions) {
		if (r.id == "dimer_parts") {
			said = true;
			CHECK(r.explain.find("brown gas") != std::string::npos);
		}
	}
	CHECK(said);
	// its save loads on the set; on the build's tables it is refused: a species they have not
	const std::string save = l->save();
	const std::unique_ptr<lab::Lab> again = lab::Lab::load(save, why, lab::tables_of(*set));
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	CHECK(lab::Lab::load(save, why) == nullptr);
}

TEST_CASE("table set: the refractometer reads a set's own liquid by the set's index and its own solute by the set's molar refraction (Stage 504)") {
	std::string why;
	const std::shared_ptr<const chemdata::TableSet> set = chemdata::load_tables(with_glycerol_and_urea(), why);
	REQUIRE_MESSAGE(set != nullptr, why);
	// (the build's media have nothing at either's place)
	CHECK(set->table().media().molar_refraction(set->table().find("urea_aq")) == UREA_REFRACTION);
	CHECK(chem::optics::molar_refraction(set->table().find("urea_aq")) == 0.0);
	CHECK(chem::optics::refractive_index(set->table().find("glycerol"))[0] == 1.0);
	// what the instrument reads of a beaker of this, at 20 C
	const auto reads = [&](const std::string &contents) {
		const std::string bench = R"j({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "readings": "truth",
			"items": [{"id": "refractometer", "kind": "refractometer", "at": [10, 18]},
				{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [26, 22], "contents": )j" +
			contents + "}]}";
		const std::unique_ptr<lab::Lab> l = lab::Lab::open(bench, why, lab::tables_of(*set));
		REQUIRE_MESSAGE(l != nullptr, why);
		REQUIRE_MESSAGE(l->command(R"j({"do": "sample", "refractometer": "refractometer", "from": "beaker"})j", why), why);
		for (const lab::ItemView &v : l->view().items) {
			if (v.id == "refractometer") {
				REQUIRE(v.sample.nd);
				return *v.sample.nd;
			}
		}
		FAIL("no refractometer");
		return 0.0;
	};
	const double air = lab::instruments::air_index(lab::instruments::refractometer(), 293.15, 101325.0);
	const double water = reads(R"j({"water": {"g": 100}})j");
	CHECK(std::fabs(water - 1.3330) < 1.5e-4);
	// the liquid alone: its own index over the air's
	CHECK(std::fabs(reads(R"j({"glycerol": {"g": 100}})j") - GLYCEROL_INDEX / air) < 2e-5);
	// the solute, 0.2 mol in 100 g of water: Lorentz and Lorenz over the water's volume at 20 C and its own
	const double water_ml = 100.0 / 0.998207, all_ml = water_ml + 0.2 * UREA_VOLUME;
	const double n = water * air, l = ((n * n - 1.0) / (n * n + 2.0) * water_ml + 0.2 * UREA_REFRACTION) / all_ml;
	const double solution = reads(R"j({"water": {"g": 100}, "urea_aq": {"mol": 0.2}})j");
	MESSAGE("water reads " << water << ", with the set's urea " << solution);
	CHECK(solution > water + 0.01);
	CHECK(std::fabs(solution - std::sqrt((1.0 + 2.0 * l) / (1.0 - l)) / air) < 1e-4);
}

TEST_CASE("table set: a lab is refused a set whose first species are not the build's in their order, with the first that is not (Stage 478)") {
	const chemdata::Files data = data_files();
	const auto with_species = [&](const std::function<void(json &)> &change) {
		chemdata::Files files;
		files.read = [data, change](std::string_view name, std::string &text) {
			if (!data.read(name, text)) {
				return false;
			}
			if (name == "species.json") {
				json j = json::parse(text, nullptr, true, true);
				change(j.at("species"));
				text = j.dump();
			}
			return true;
		};
		return files;
	};
	const std::string bench = text_of("data/benches/pressure.json");
	std::string why;
	// a species put before the build's: the set is a set (the reader knows nothing of the build's), the lab refuses it
	const std::shared_ptr<const chemdata::TableSet> shifted = chemdata::load_tables(with_species([](json &species) {
		species.insert(species.begin(), json::parse(R"j({"id": "dinitrogen_tetroxide", "formula": "N2O4", "phase": "g", "thermo": {"hf_kj": 9.16, "cp": 77.28, "s0": 304.29}})j"));
	}),
			why);
	REQUIRE_MESSAGE(shifted != nullptr, why);
	CHECK(lab::Lab::open(bench, why, lab::tables_of(*shifted)) == nullptr);
	CHECK(why.find("does not begin with the build's species") != std::string::npos);
	CHECK(why.find("its species 0 is dinitrogen_tetroxide, the build's malachite") != std::string::npos);
	CHECK_FALSE(lab::begins_as_builtin(shifted->table(), why));
	// two of the build's species in each other's place
	const std::shared_ptr<const chemdata::TableSet> swapped = chemdata::load_tables(with_species([](json &species) { std::swap(species[3], species[4]); }), why);
	REQUIRE_MESSAGE(swapped != nullptr, why);
	CHECK(lab::Lab::open(bench, why, lab::tables_of(*swapped)) == nullptr);
	CHECK(why.find("its species 3 is") != std::string::npos);
	// the data's own set, and one with species after the build's, begin as the build's
	CHECK(lab::begins_as_builtin(data_set()->table(), why));
	CHECK(lab::begins_as_builtin(chem::builtin_species(), why));
	const std::shared_ptr<const chemdata::TableSet> more = chemdata::load_tables(with_nitrogen_dioxide(), why);
	REQUIRE_MESSAGE(more != nullptr, why);
	CHECK(lab::begins_as_builtin(more->table(), why));
}

TEST_CASE("table set: what the reader refuses in play it refuses in datagen's words, and makes no set (Stage 478)") {
	const chemdata::Files data = data_files();
	const auto with = [&](std::string_view file, const std::function<void(json &)> &change) {
		chemdata::Files files;
		files.read = [data, file = std::string(file), change](std::string_view name, std::string &text) {
			if (!data.read(name, text)) {
				return false;
			}
			if (name == file) {
				json j = json::parse(text, nullptr, true, true);
				change(j);
				text = j.dump();
			}
			return true;
		};
		return files;
	};
	std::string why;
	// a reaction that does not balance
	CHECK(chemdata::load_tables(with("reactions.json", [](json &j) { j.at("reactions").push_back(json::parse(R"j({"id": "alchemy", "equation": "H2O(l) -> O2(g)"})j")); }), why) == nullptr);
	CHECK(why.find("does not balance in every element") != std::string::npos);
	CHECK(why.find("reactions.json") != std::string::npos);
	// a species named that there is not
	CHECK(chemdata::load_tables(with("reactions.json", [](json &j) { j.at("reactions").push_back(json::parse(R"j({"id": "ghost", "equation": "XeF2(s) -> XeF2(g)"})j")); }), why) == nullptr);
	CHECK(why.find("is not in the species table") != std::string::npos);
	// a species listed twice
	CHECK(chemdata::load_tables(with("species.json", [](json &j) { j.at("species").push_back(j.at("species")[0]); }), why) == nullptr);
	CHECK(why.find("is listed twice") != std::string::npos);
	// a medium for a species there is not
	CHECK(chemdata::load_tables(with("optics/media.json", [](json &j) { j.at("media")["unobtainium"] = json::parse(R"j({"kind": "absorb"})j"); }), why) == nullptr);
	CHECK(why.find("\"unobtainium\" is not a species") != std::string::npos);
	// no files at all
	chemdata::Files none;
	none.read = [](std::string_view, std::string &) { return false; };
	CHECK(chemdata::load_tables(none, why) == nullptr);
	CHECK(why.find("elements.json: cannot be read") != std::string::npos);
	// what is not JSON
	CHECK(chemdata::load_tables(with("species.json", [](json &j) { j = json::array(); }), why) == nullptr);
	CHECK(why.find("species.json: \"format\" is not") != std::string::npos);
	chemdata::Files torn;
	torn.read = [data](std::string_view name, std::string &text) {
		const bool read = data.read(name, text);
		if (name == "solutions.json") {
			text.resize(text.size() / 2);
		}
		return read;
	};
	CHECK(chemdata::load_tables(torn, why) == nullptr);
	CHECK(why.find("solutions.json: is not JSON") != std::string::npos);
}
