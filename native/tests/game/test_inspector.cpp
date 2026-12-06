// The author mode's inspector (Stage 227, GAME_SPEC §13.11; §18 D14; the redesign's T-ED-4, its second part): a bench
// item's label, temperature and contents edited in the readout, each edit the file's, opened again; and a vessel
// that holds no more than its volume.
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/palette.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "authoring.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

json beaker_bench(double water_g) {
	return json{ { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
		{ "items", json::array({ { { "id", "b" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 30 }, { "at", { 20, 18 } },
				{ "contents", { { "water", { { "g", water_g } } } } } } }) } };
}

} // namespace

TEST_CASE("inspector: a vessel holds no more than its volume: a bench that overfills one is refused by name (Stage 227)") {
	std::string why;
	CHECK(lab::Lab::open(beaker_bench(40).dump(), why) != nullptr);
	CHECK(lab::Lab::open(beaker_bench(500).dump(), why) == nullptr);
	CHECK(why == "the bench cannot be built: the rigid cell \"b\" holds 501 mL of solids and liquids: more than its 75 mL"); // (a 50 mL beaker, 75 mL to its brim)
	// a range's high end is what is rolled at most: a bench is refused where its roll overfills, not before
	json ranged = beaker_bench(40);
	ranged["items"][0]["contents"]["water"]["g"] = json::array({ 30, 45 });
	CHECK(lab::Lab::open(ranged.dump(), why) != nullptr);
}

TEST_CASE("inspector: the jar's amount is the palette's own jar's (Stage 227)") {
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	CHECK(lab::jar_amount(table, "sodium_chloride") == json{ { "g", 5 }, { "particles", 2500000 } });
	CHECK(lab::jar_amount(table, "water") == json{ { "g", 100 } });
	CHECK(lab::jar_amount(table, "acetic_acid_aq") == json{ { "mol", 0.025 } });
	CHECK(lab::jar_amount(table, "carbon_dioxide") == json{ { "mol", 0.01 } });
	CHECK(lab::jar_amount(table, "sodium_ion").is_null()); // (charged: no jar)
	CHECK(lab::jar_amount(table, "no_such_species").is_null());
	int jars = 0;
	for (const json &entry : lab::palette(table)) {
		if (!entry.contains("contents")) {
			continue;
		}
		++jars;
		const std::string species = entry.at("id").get<std::string>();
		CHECK_MESSAGE(entry.at("contents").at(species) == lab::jar_amount(table, species), species);
	}
	CHECK(jars > 60);
}

using namespace authoring;

TEST_CASE("inspector: a beaker's label, temperature and contents edited in the readout, each edit its file's, opened again (Stage 227)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(inspector_catalogue(), why), why);
	CHECK(!on_screen(*p.ui, "inspect:label")); // (play: no inspector)
	p.click("menu:experiments");
	p.frames(10);
	p.click("menu:author:new");
	p.frames(3);
	REQUIRE(p.ui->authoring());
	p.drag("item:beaker_250ml", "square:20,18");
	p.frames(3);
	p.click("item:beaker_250ml");
	p.frames(3);
	REQUIRE(on_screen(*p.ui, "inspect:label"));
	CHECK(on_screen(*p.ui, "inspect:celsius"));
	CHECK(on_screen(*p.ui, "inspect:add"));
	CHECK(p.drawn("the room's (20 C)"));

	// its label, typed
	entered(p, "inspect:label", "acid, unknown");
	CHECK(spec_of(*p.ui, "beaker_250ml").at("label") == "acid, unknown");
	CHECK(p.item("beaker_250ml").label == "acid, unknown");
	screen_is_file(*p.ui, "label");

	// its temperature, typed then nudged
	entered(p, "inspect:celsius", "35");
	CHECK(spec_of(*p.ui, "beaker_250ml").at("celsius") == 35);
	p.click("inspect:celsius:nudge:2");
	p.frames(2);
	p.click("inspect:celsius:nudge:-1");
	p.frames(2);
	CHECK(spec_of(*p.ui, "beaker_250ml").at("celsius") == 44);
	CHECK(p.item("beaker_250ml").celsius == doctest::Approx(44.0).epsilon(0.01));
	screen_is_file(*p.ui, "temperature");

	// water added by its search, at its jar's amount; then typed, nudged and its unit turned
	p.click("inspect:add");
	p.frames(2);
	typed(p, "wat"); // (a word begun, as every search's)
	REQUIRE(on_screen(*p.ui, "inspect:add:water"));
	p.click("inspect:add:water");
	p.frames(3);
	CHECK(spec_of(*p.ui, "beaker_250ml").at("contents").at("water") == json{ { "g", 100 } });
	p.ui->key(lab::Ui::KeyEscape); // (its field focused once added: left)
	p.frames(2);
	entered(p, "inspect:amount:water", "150");
	CHECK(spec_of(*p.ui, "beaker_250ml").at("contents").at("water").at("g") == 150);
	p.click("inspect:nudge:water:3");
	p.frames(2);
	p.click("inspect:nudge:water:-1");
	p.frames(2);
	CHECK(spec_of(*p.ui, "beaker_250ml").at("contents").at("water").at("g").get<double>() == doctest::Approx(150.99));
	screen_is_file(*p.ui, "water");
	p.click("inspect:unit:water");
	p.frames(2);
	const json mol = spec_of(*p.ui, "beaker_250ml").at("contents").at("water");
	REQUIRE(mol.contains("mol"));
	CHECK(!mol.contains("g"));
	CHECK(mol.at("mol").get<double>() == doctest::Approx(150.99 / 18.015).epsilon(1e-4));
	p.click("inspect:unit:water");
	p.frames(2);
	CHECK(spec_of(*p.ui, "beaker_250ml").at("contents").at("water").at("g").get<double>() == doctest::Approx(150.99).epsilon(1e-5));
	screen_is_file(*p.ui, "units");

	// refused: an amount that overfills it, and one of 0; the file as it was
	const json before = json::parse(p.ui->authored_bench());
	entered(p, "inspect:amount:water", "2000");
	CHECK(json::parse(p.ui->authored_bench()) == before);
	CHECK(p.ui->message().find("of solids and liquids: more than its") != std::string::npos);
	entered(p, "inspect:amount:water", "0");
	CHECK(json::parse(p.ui->authored_bench()) == before);
	CHECK(p.ui->message().find("an amount above 0") != std::string::npos);
	screen_is_file(*p.ui, "refused");

	// a salt added by Enter (the first found), then taken out by its x
	p.click("inspect:add");
	p.frames(2);
	typed(p, "sodium chloride");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	CHECK(spec_of(*p.ui, "beaker_250ml").at("contents").at("sodium_chloride") == json{ { "g", 5 }, { "particles", 2500000 } });
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(2);
	p.click("inspect:remove:sodium_chloride");
	p.frames(3);
	CHECK(!spec_of(*p.ui, "beaker_250ml").at("contents").contains("sodium_chloride"));
	screen_is_file(*p.ui, "removed");
	CHECK(p.ui->lab().view().ticks == 0);
	CHECK(p.drawn("(not kept)"));
}

TEST_CASE("inspector: played at a person's pace (data/plays/inspector.json): a beaker's label typed, water added by the search, typed and nudged, a salt added by its formula and taken out, its temperature typed (Stage 227)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(inspector_catalogue(), why), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/inspector.json"), play, why), why);
	std::map<std::string, json> at; // the beaker's spec at each mark's last frame
	for (int i = 0; i < 4000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		if (!play.mark().empty() && p.ui->authoring()) {
			at[play.mark()] = spec_of(*p.ui, "beaker_250ml");
			CHECK_MESSAGE(p.ui->lab().view().ticks == 0, play.mark() << ": time passed while authoring");
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not on the screen when its step came: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	REQUIRE(at.count("warm") == 1);
	CHECK(!at["beaker"].contains("label"));
	CHECK(at["label"].at("label") == "brine");
	CHECK(at["water"].at("contents").at("water") == json{ { "g", 100 } });
	CHECK(at["amount"].at("contents").at("water").at("g") == 150);
	CHECK(at["nudged"].at("contents").at("water").at("g") == 151);
	CHECK(at["salt"].at("contents").contains("sodium_chloride"));
	CHECK(!at["removed"].at("contents").contains("sodium_chloride"));
	CHECK(at["warm"].at("celsius") == 40);
	screen_is_file(*p.ui, "played");
}
