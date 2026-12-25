// A model switched with no rebuild (GAME_SPEC §4.1 "A model", §13.7; Stage 1207, docs/TDD_1207_MODEL_SWITCH.md;
// docs/roadmap/MODELS.md §7-§9): the dev model (data/models/dev/model.json) is the official model's files with one
// declared patch applied as they are read; a report's truth reads the tables' constants, so it follows the model; and
// the screen's "models" panel opens the bench again, fresh, on the model chosen, played here at a person's pace.
#include <doctest/doctest.h>

#include "chem/species.hpp"
#include "chemdata/model.hpp"
#include "chemdata/tables.hpp"
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"

#include "pupil.hpp"

#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

using pupil::Pupil;
using pupil::read;

namespace {

std::optional<std::string> data_file(const std::string &path) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/" + path, std::ios::binary);
	if (!in) {
		return std::nullopt;
	}
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

chemdata::Model dev_model() {
	chemdata::Model m;
	std::string why;
	REQUIRE_MESSAGE(chemdata::read_model(read("data/models/dev/model.json"), m, why), why);
	return m;
}

const chem::SpeciesTable &table_of_set(const std::shared_ptr<const chemdata::TableSet> &set) {
	return set->table();
}

// the dev model's set, read once for the cases here
std::shared_ptr<const chemdata::TableSet> dev_set() {
	static const std::shared_ptr<const chemdata::TableSet> set = [] {
		std::string why;
		std::vector<std::string> warnings;
		std::shared_ptr<const chemdata::TableSet> made = chemdata::load_model(chemdata::directory(std::string(CHEM_REPO_ROOT) + "/data"), dev_model(), why, &warnings);
		REQUIRE_MESSAGE(made != nullptr, why);
		CHECK(warnings.empty());
		return made;
	}();
	return set;
}

// the cup's highest temperature, its fourth reading in the notebook (step 17, "The highest temperature")
double highest(Pupil &p) {
	std::vector<double> cup;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.quantity.what == "celsius" && e.quantity.item == "cup") {
			cup.push_back(e.value);
		}
	}
	REQUIRE(cup.size() >= 4);
	return cup[3];
}

// the report typed as the student works it out from the notebook (test_specific_heat_lab.cpp's), checked: false where
// any row is marked wrong
struct Worked {
	double mass = 0.0, c = 0.0;
};
Worked report_checked(Pupil &p) {
	std::vector<double> cup, grams;
	double warm = 0.0, bath = 0.0;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.quantity.what == "reads_g") {
			grams.push_back(e.value);
		} else if (e.quantity.what == "celsius" && e.quantity.item == "cup") {
			cup.push_back(e.value);
		} else if (e.quantity.what == "celsius" && e.quantity.item == "cylinder") {
			warm = e.value;
		} else if (e.quantity.what == "celsius" && e.quantity.item == "bath") {
			bath = e.value;
		}
	}
	REQUIRE(cup.size() >= 4);
	REQUIRE(grams.size() >= 2);
	constexpr double C_W = 4.184; // J/g K
	const double mixed = cup[1], constant = (50.0 * C_W * (warm - mixed) - 50.0 * C_W * (mixed - cup[0])) / (mixed - cup[0]);
	const Worked w{ grams[0] - grams[1], (100.0 * C_W + constant) * (cup[3] - cup[2]) / ((grams[0] - grams[1]) * (bath - cup[3])) };
	const std::vector<double> typed{ w.mass, w.c };
	for (size_t k = 0; k < typed.size(); ++k) {
		p.click("report:" + std::to_string(k));
		for (int b = 0; b < 20; ++b) {
			p.ui->key(lab::Ui::KeyBackspace);
		}
		char number[32];
		std::snprintf(number, sizeof number, "%.6g", typed[k]);
		p.type(number);
	}
	p.click("report:2:0"); // aluminium, by Dulong and Petit
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	return w;
}

void marked_right(Pupil &p) {
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out"));
	CHECK(p.drawn("yours is within it"));
}

// a click at a person's pace: read, reached, pressed (lab::Pupil::person)
void press(Pupil &p, const std::string &what) {
	lab::TutorialGesture g;
	g.what = what;
	p.person(g);
}

} // namespace

TEST_CASE("a model: the dev model is the official model's files with its one patch applied as they are read, aluminium's heat capacity 29.04, every other species as the build's but the liquid made of it (Stage 1207)") {
	const chemdata::Model m = dev_model();
	CHECK(m.id == "dev");
	CHECK(m.base == "official");
	CHECK(!m.official());
	REQUIRE(m.patches.size() == 1);
	CHECK(m.patches[0].at == "species.json/species/aluminium/thermo/cp");
	CHECK(m.patches[0].from == 24.2);
	CHECK(m.patches[0].to == 29.04);
	const chem::SpeciesTable &dev = table_of_set(dev_set());
	const chem::SpeciesTable &built = lab::builtin_table();
	REQUIRE(dev.species_count() == built.species_count());
	std::string why;
	CHECK_MESSAGE(lab::begins_as_builtin(dev, why), why);
	// a phase the set makes of aluminium (Stage 582: molten aluminium, its enthalpy and entropy carried from the solid's
	// at 25 C to its melting point by the solid's heat capacity) is the patch's too
	const auto made_of_aluminium = [&](std::string_view id) {
		for (const chemdata::SpeciesRow &r : dev_set()->species) {
			if (r.id == id) {
				return r.made_from >= 0 && dev_set()->species[static_cast<size_t>(r.made_from)].id == "aluminium";
			}
		}
		return false;
	};
	int made = 0;
	for (int i = 0; i < built.species_count(); ++i) {
		const chem::SpeciesDef &a = dev.species(chem::SpeciesId{ i }), &b = built.species(chem::SpeciesId{ i });
		REQUIRE(a.id == b.id);
		if (made_of_aluminium(a.id)) {
			++made;
			MESSAGE(std::string(a.id) << ": hf " << b.hf << " to " << a.hf << " J/mol, s0 " << b.s0 << " to " << a.s0 << " J/mol K");
			CHECK(a.hf > b.hf); // (more heat to bring the solid to its melting point)
			CHECK(a.s0 > b.s0);
			CHECK(a.cp == b.cp);
			continue;
		}
		CHECK(a.hf == b.hf);
		CHECK(a.s0 == b.s0);
		CHECK(a.molar_volume == b.molar_volume);
		CHECK(dev.molar_mass_ug(chem::SpeciesId{ i }) == built.molar_mass_ug(chem::SpeciesId{ i }));
		if (a.id == "aluminium") {
			CHECK(a.cp == 29.04);
			CHECK(b.cp == 24.2);
		} else {
			CHECK(a.cp == b.cp);
		}
	}
	CHECK(made == 1);
	CHECK(dev_set()->made_reactions().size() == lab::builtin_tables().reactions.size());
}

TEST_CASE("a model's manifest: refused where it is not chem-model/1, its version no date and counter, a key not its own, its base another; a patch naming nothing refused, one from another value warned of (Stage 1207)") {
	const std::string good = read("data/models/dev/model.json");
	chemdata::Model m;
	std::string why;
	const auto refused = [&](std::string text, const std::string &said) {
		chemdata::Model x;
		std::string w;
		CHECK(!chemdata::read_model(text, x, w));
		CHECK_MESSAGE(w.find(said) != std::string::npos, w);
	};
	const auto swapped = [&](const std::string &from, const std::string &to) {
		std::string t = good;
		const size_t at = t.find(from);
		REQUIRE(at != std::string::npos);
		return t.replace(at, from.size(), to);
	};
	refused(swapped("chem-model/1", "chem-model/2"), "chem-model/1");
	refused(swapped("\"2026.12.24.1\"", "\"2026-12-24\""), "a date and a counter");
	refused(swapped("\"base\"", "\"bass\""), "has no \"bass\"");
	refused(swapped("\"base\": \"official\"", "\"base\": \"dev\""), "its base is the official model");
	refused(swapped("\"to\": 29.04", "\"to\": \"29.04\""), "a patch is");
	// a patch naming no species, or no number
	const chemdata::Files data = chemdata::directory(std::string(CHEM_REPO_ROOT) + "/data");
	REQUIRE(chemdata::read_model(swapped("species/aluminium/thermo/cp", "species/unobtainium/thermo/cp"), m, why));
	chemdata::Files out;
	CHECK(!chemdata::patched(data, m, out, why));
	CHECK_MESSAGE(why.find("names nothing") != std::string::npos, why);
	REQUIRE(chemdata::read_model(swapped("species/aluminium/thermo/cp", "species/aluminium/formula"), m, why));
	CHECK(!chemdata::patched(data, m, out, why));
	CHECK_MESSAGE(why.find("no number") != std::string::npos, why);
	// another `from` than the base holds: applied, and said
	REQUIRE(chemdata::read_model(swapped("\"from\": 24.2", "\"from\": 24.3"), m, why));
	std::vector<std::string> warnings;
	REQUIRE_MESSAGE(chemdata::patched(data, m, out, why, &warnings), why);
	REQUIRE(warnings.size() == 1);
	CHECK_MESSAGE(warnings[0].find("its base holds 24.2") != std::string::npos, warnings[0]);
	std::string text;
	REQUIRE(out.read("species.json", text));
	CHECK(text.find("29.04") != std::string::npos);
	REQUIRE(out.read("reactions.json", text)); // (a file no patch names: the base's own)
	CHECK(text == read("data/reactions.json"));
}

TEST_CASE("a report's expression reads its lab's tables: cp(id) and molar_mass(id), the official's 24.2 exactly and the dev model's 29.04 (Stage 1207)") {
	const std::string bench = read("data/benches/specific_heat.json");
	std::string why;
	const std::unique_ptr<lab::Lab> official = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(official != nullptr, why);
	const std::unique_ptr<lab::Lab> dev = lab::Lab::open(bench, why, lab::tables_of(*dev_set()));
	REQUIRE_MESSAGE(dev != nullptr, why);
	double v = 0.0;
	REQUIRE_MESSAGE(lab::evaluate("cp(aluminium)", official->view(), v, why), why);
	CHECK(v == 24.2);
	REQUIRE_MESSAGE(lab::evaluate("cp( aluminium ) * 2", dev->view(), v, why), why);
	CHECK(v == 29.04 * 2);
	REQUIRE_MESSAGE(lab::evaluate("molar_mass(aluminium)", dev->view(), v, why), why);
	CHECK(v == doctest::Approx(26.9815).epsilon(1e-4));
	CHECK(!lab::evaluate("cp(unobtainium)", official->view(), v, why));
	CHECK_MESSAGE(why.find("is not there") != std::string::npos, why);
	CHECK(!lab::evaluate("cp(aluminium", official->view(), v, why));
}

TEST_CASE("the screen's models: specific_heat played at a person's pace on the official model, then the dev model chosen in the list's models: the bench opened again fresh and the model named, the cup's highest higher; the official again as at first; the report right on each (Stage 1207)") {
	Pupil p("data/benches/specific_heat.json", "data/tutorials/specific_heat.json");
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(read("data/experiments.json"), why, data_file), why);
	CHECK(p.ui->model() == "official");
	// the experiment opened from the list, as a person opens it
	press(p, "menu:experiments");
	press(p, "experiment:specific_heat");
	REQUIRE(p.tutorial().step == 0);
	pupil::play_as_person(p, 1800);
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	const double official = highest(p);
	const Worked worked_official = report_checked(p);
	marked_right(p);
	CHECK(!p.drawn("model: dev"));
	MESSAGE("the official model: the cup's highest " << official << " C; the specific heat worked out " << worked_official.c << " J/g K");
	CHECK(official == doctest::Approx(36.72).epsilon(0.3 / 36.72)); // (the strict record's 36.72: a person's pace reads it a little after)

	// the list's models: the official marked current, the dev model listed with what it changes
	press(p, "menu:experiments");
	press(p, "menu:models");
	CHECK(p.drawn("[current] official 2026.12.24.1"));
	CHECK(p.drawn("dev 2026.12.24.1"));
	CHECK(p.drawn("official 2026.12.24.1 with aluminium's heat capacity +20 %"));
	CHECK(p.drawn("species.json/species/aluminium/thermo/cp: 24.2 to 29.04"));
	press(p, "models:dev");
	CHECK(p.ui->model() == "dev");
	// opened again, fresh: its first step, nothing noted, the cup empty; said, and the model named on the top bar
	CHECK(p.tutorial().step == 0);
	CHECK(p.tutorial().state == lab::TutorialView::Running);
	CHECK(p.ui->lab().view().notebook.empty());
	CHECK(p.grams("cup", "water") == 0.0);
	CHECK(p.drawn("The bench opened again, fresh, on the dev model"));
	CHECK(p.drawn("model: dev 2026.12.24.1"));
	pupil::play_as_person(p, 1800);
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	const double dev = highest(p);
	const Worked worked_dev = report_checked(p);
	marked_right(p);
	MESSAGE("the dev model: the cup's highest " << dev << " C; the specific heat worked out " << worked_dev.c << " J/g K");
	CHECK(dev > official + 0.5); // (over five times the thermometer's 0.1 K)
	CHECK(worked_dev.c > worked_official.c * 1.1);

	// and back: the official's reading again
	press(p, "menu:experiments");
	press(p, "menu:models");
	CHECK(p.drawn("[current] dev 2026.12.24.1"));
	press(p, "models:official");
	CHECK(p.ui->model() == "official");
	CHECK(p.drawn("The bench opened again, fresh, on the official model"));
	CHECK(p.tutorial().step == 0);
	CHECK(!p.drawn("model: dev"));
	pupil::play_as_person(p, 1800);
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(highest(p) == doctest::Approx(official).epsilon(0.05 / official));
	report_checked(p);
	marked_right(p);
}
