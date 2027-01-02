// Why a reaction runs backward (Stage 1990, GAME_SPEC §13.28 "A reaction's page"; docs/TDD_1990_WHY_IT_GOES_BACK.md): the page of
// one that did tells that first, and why the other way happens under it.
#include <doctest/doctest.h>

#include "lab/a11y.hpp"
#include "lab/reaction_names.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace {

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	std::vector<lab::a11y::Element> tree;
	explicit Hand(const std::string &bench) {
		std::string why;
		ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		pause(3.0);
	}
	void pause(double seconds) {
		for (int k = 0; k < static_cast<int>(seconds * 60.0); ++k) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	}
	// the log's row whose words hold PART pressed, and every word then drawn, its lines joined by a space
	std::string page_of(const std::string &part) {
		REQUIRE(ui->press("notebook"));
		pause(1.0);
		REQUIRE(ui->press("notebook:tab:reactions"));
		pause(1.0);
		tree = ui->elements();
		const auto row = std::find_if(tree.begin(), tree.end(), [&](const lab::a11y::Element &e) { return e.name.starts_with("notebook:reaction:") && e.value.find(part) != std::string::npos; });
		REQUIRE(row != tree.end());
		MESSAGE(row->value);
		REQUIRE(ui->press(row->name));
		pause(1.5);
		std::string all;
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				all += std::string(d.text.c_str() + c.first) + " ";
			}
		}
		return all;
	}
};

const char *const SALT = R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
	{"id": "cup", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"water": {"g": 100}}},
	{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9, "contents": {"sodium_chloride": {"g": 20, "particles": 20000}}}],
	"setup": [{"do": "tip", "from": "jar", "to": "cup", "species": "sodium_chloride", "g": 5}]})";

const char *const CHALK = R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
	{"id": "cup", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
	{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9, "contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}],
	"setup": [{"do": "tip", "from": "jar", "to": "cup", "species": "calcium_carbonate", "g": 6}]})";

} // namespace

TEST_CASE("why it goes back: every reaction has a text for it, its own where its equation is written the other way from its kind's (Stage 1990)") {
	const lab::Tables tables = lab::builtin_tables();
	const chem::SpeciesTable &table = lab::builtin_table();
	const lab::ReactionName *vinegar = lab::reaction_name_of("acetic_acid_dissociation");
	REQUIRE(vinegar != nullptr);
	int given = 0;
	for (const chem::Reaction &r : tables.reactions) {
		CAPTURE(std::string(r.id()));
		const lab::ReactionName *n = lab::reaction_name_of(r.id());
		REQUIRE(n != nullptr);
		CHECK(n->why_back.size() > 60);
		CHECK(n->why_back.size() < 320);
		// an acid's step that takes a hydrogen ion as it is written gives one up run backward: its kind's text says the contrary
		if (n->kind_forward.name == vinegar->kind_forward.name) {
			bool takes = false;
			for (const chem::Term &t : r.terms()) {
				takes = takes || (t.nu < 0 && table.species(t.species).id == "hydrogen_ion");
			}
			CHECK((n->why_back != vinegar->why_back || !takes));
			given += takes ? 1 : 0;
		}
	}
	CHECK(given == 5); // (chromate, and EDTA's four)
}

TEST_CASE("why it goes back: salt dissolving tells why it dissolves, and under it why the crystals grow; chalk in acid, its one text (Stage 1990)") {
	Hand salt(SALT);
	const std::string page = salt.page_of("NaCl(s)");
	const size_t why = page.find("WHY IT HAPPENS"), back = page.find("more leaves their surface"), other = page.find("WHY THE OTHER WAY HAPPENS");
	REQUIRE(why != std::string::npos);
	REQUIRE(back != std::string::npos);
	REQUIRE(other != std::string::npos);
	CHECK(why < back);
	CHECK(back < other);
	Hand chalk(CHALK);
	const std::string one = chalk.page_of("CaCO3(s) + 2 HCl");
	CHECK(one.find("WHY IT HAPPENS") != std::string::npos);
	CHECK(one.find("WHY THE OTHER WAY HAPPENS") == std::string::npos);
}
