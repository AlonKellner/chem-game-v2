// Supplies and Storage (GAME_SPEC §13, Stage 61): what a bench gives without a square is a supply, a template no
// part of the room's world, of which each copy taken out joins it (the ledger counting what came in: C9); Storage, the
// outbox, holds what is put aside, still simulated, in as many slots as it needs.
#include "lab/lab.hpp"
#include "lab/search.hpp"
#include "lab/optics_scene.hpp"
#include "lab/renderer_key.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <nlohmann/json.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> bench(const char *file = "data/benches/lab.json") {
	std::string why;
	auto made = lab::Lab::open(read(file), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

const lab::ItemView *find(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &x : v.items) {
		if (x.id == id) {
			return &x;
		}
	}
	return nullptr;
}

} // namespace

TEST_CASE("supplies: what a bench gives without a square is a supply, no part of the room's world (Stage 61)") {
	auto l = bench();
	const lab::LabView v = l->view();
	REQUIRE(v.supplies.size() >= 8); // the free lab: all of it supplies
	for (const lab::ItemView &s : v.supplies) {
		CHECK(s.place == "supplies");
		CHECK(find(v, s.id) == nullptr); // (no item of it yet)
	}
	CHECK(v.conserved);
	// as it is when taken out: the flask's view holds its air at the room's temperature
	const lab::ItemView *flask = nullptr;
	for (const lab::ItemView &s : v.supplies) {
		flask = s.id == "flask" ? &s : flask;
	}
	REQUIRE(flask != nullptr);
	CHECK(flask->celsius == doctest::Approx(v.room_celsius).epsilon(1e-6));
}

TEST_CASE("supplies: a copy taken out joins the world at the room's temperature; another is a new item; the world conserves across its boundary (C9, Stage 61)") {
	auto l = bench();
	l->set_checking(true);
	must(*l, R"({"do": "take", "supply": "beaker", "at": [24, 19]})");
	CHECK(l->last_taken() == "beaker");
	must(*l, R"({"do": "take", "supply": "beaker"})");
	CHECK(l->last_taken() == "beaker2");
	lab::LabView v = l->view();
	REQUIRE(find(v, "beaker") != nullptr);
	REQUIRE(find(v, "beaker2") != nullptr);
	CHECK(find(v, "beaker")->place == "bench");
	CHECK(find(v, "beaker2")->place == "outbox"); // (no square: in Storage)
	int copies = 0;
	for (const int n : v.copies) {
		copies += n;
	}
	CHECK(copies == 2);
	CHECK(v.conserved);
	std::string why;
	REQUIRE_MESSAGE(l->advance(600, why), why);
	CHECK(l->view().conserved);
	CHECK(find(l->view(), "beaker")->celsius == doctest::Approx(20.0).epsilon(1e-3));
}

TEST_CASE("supplies: a command naming a supply none of whose copies is out takes one out first, to where it puts it (Stage 61)") {
	auto l = bench();
	l->set_checking(true);
	must(*l, R"({"do": "place", "item": "flask", "at": [24, 19]})"); // (the cabinet's place, as before)
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	must(*l, R"({"do": "attach", "item": "balloon", "to": "flask"})");
	const lab::LabView v = l->view();
	CHECK(find(v, "flask")->place == "bench");
	CHECK(find(v, "burner")->place == "under");
	CHECK(find(v, "balloon")->place == "on");
	CHECK(v.conserved);
	std::string why;
	REQUIRE_MESSAGE(l->advance(60 * 10, why), why);
	CHECK(l->view().conserved);
}

TEST_CASE("storage: an item put aside is in Storage, still simulated, and comes back to the bench (Stage 61)") {
	auto l = bench("data/benches/demo.json");
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	std::string why;
	REQUIRE_MESSAGE(l->advance(60 * 60, why), why);
	must(*l, R"({"do": "unheat", "burner": "burner"})");
	const double hot = find(l->view(), "flask")->celsius;
	REQUIRE(hot > 40.0);
	must(*l, R"({"do": "stow", "item": "flask"})");
	CHECK(find(l->view(), "flask")->place == "outbox");
	REQUIRE_MESSAGE(l->advance(60 * 300, why), why);
	CHECK(find(l->view(), "flask")->celsius < hot - 5.0); // (it cools there)
	must(*l, R"({"do": "place", "item": "flask", "at": [23, 23]})");
	CHECK(find(l->view(), "flask")->place == "bench");
}

TEST_CASE("trash: an item in it is frozen as it went in, restored exactly as it was, and thaws (Stage 61)") {
	auto l = bench("data/benches/demo.json");
	l->set_checking(true);
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	std::string why;
	REQUIRE_MESSAGE(l->advance(60 * 60, why), why);
	must(*l, R"({"do": "unheat", "burner": "burner"})");
	must(*l, R"({"do": "trash", "item": "flask"})");
	const lab::ItemView in = *find(l->view(), "flask");
	REQUIRE(in.celsius > 40.0);
	REQUIRE_MESSAGE(l->advance(60 * 600, why), why); // ten minutes
	const lab::ItemView later = *find(l->view(), "flask");
	CHECK(later.celsius == in.celsius); // not a hair of it changed
	CHECK(later.wall_c == in.wall_c);
	CHECK(l->view().conserved);
	must(*l, R"({"do": "restore", "item": "flask"})");
	CHECK(find(l->view(), "flask")->place == "bench");
	CHECK(find(l->view(), "flask")->celsius == doctest::Approx(in.celsius).epsilon(1e-6)); // (its state as it was; read open, not sealed)
	REQUIRE_MESSAGE(l->advance(60 * 300, why), why);
	CHECK(find(l->view(), "flask")->celsius < in.celsius - 2.0); // thawed, it cools
}

TEST_CASE("trash: emptied, its items leave the world (the ledger counts them: C9) and their ids are not given again (Stage 61)") {
	auto l = bench();
	l->set_checking(true);
	must(*l, R"({"do": "take", "supply": "beaker", "at": [24, 19]})");
	must(*l, R"({"do": "trash", "item": "beaker"})");
	const double mass = l->view().mass_g;
	must(*l, R"({"do": "empty_trash"})");
	const lab::LabView v = l->view();
	CHECK(v.conserved);
	CHECK(v.mass_g < mass - 50.0); // (the beaker's glass is gone)
	CHECK(find(v, "beaker")->place == "retired");
	std::string why;
	const bool placed = l->command(R"({"do": "place", "item": "beaker", "at": [24, 19]})", why); // (a new copy, not what left)
	CHECK((!placed || l->last_taken() != "beaker"));
	must(*l, R"({"do": "take", "supply": "beaker"})");
	CHECK(l->last_taken() != "beaker");
	REQUIRE_MESSAGE(l->advance(600, why), why);
	CHECK(l->view().conserved);
}

TEST_CASE("supplies: a lab with copies out, one frozen in the trash and one emptied out of the world, saved and loaded, goes on exactly (Stage 61)") {
	auto first = bench();
	first->set_checking(true);
	must(*first, R"({"do": "take", "supply": "beaker", "at": [24, 19]})");
	must(*first, R"({"do": "take", "supply": "flask", "at": [30, 19]})");
	must(*first, R"({"do": "take", "supply": "beaker"})");
	must(*first, R"({"do": "trash", "item": "beaker2"})");
	must(*first, R"({"do": "empty_trash"})");
	must(*first, R"({"do": "trash", "item": "flask"})");
	std::string why;
	REQUIRE_MESSAGE(first->advance(120, why), why);
	auto second = lab::Lab::load(first->save(), why);
	REQUIRE_MESSAGE(second != nullptr, why);
	CHECK(second->digest() == first->digest());
	CHECK(second->view().supplies.size() == first->view().supplies.size());
	REQUIRE_MESSAGE(first->advance(600, why), why);
	REQUIRE_MESSAGE(second->advance(600, why), why);
	CHECK(second->digest() == first->digest());
	must(*first, R"({"do": "take", "supply": "beaker"})");
	must(*second, R"({"do": "take", "supply": "beaker"})");
	CHECK(second->last_taken() == first->last_taken());
	CHECK(second->last_taken() == "beaker3"); // (beaker2 left the world: its id is not given again)
	CHECK(second->digest() == first->digest());
	must(*second, R"({"do": "restore", "item": "flask"})");
	CHECK(second->view().conserved);
}

namespace {

std::vector<std::string> found(const lab::LabView &v, const std::string &query) {
	std::vector<std::string> out;
	for (const lab::ItemView &s : v.supplies) {
		if (lab::search::matches(query, lab::search::keywords(s))) {
			out.push_back(s.id);
		}
	}
	return out;
}

} // namespace

TEST_CASE("search: a query's words, in any order and case, each start a keyword of what it is, holds, is made of or is like (Stage 61)") {
	auto l = bench();
	const lab::LabView v = l->view();
	// (Stage 64: and the free lab's reagents, the indicators and the salts in 50 mL beakers; Stage 76: the metals' salts,
	// limewater and chalk; Stage 81: the complexes' reagents, EDTA, the buffer and its indicator; Stage 82: the flame tests'
	// solutions)
	CHECK(found(v, "") == std::vector<std::string>{ "flask", "stopper", "balloon", "condenser", "beaker", "waste", "jar", "acid", "burner", "viewer", "camera", "scale",
			"hydrochloric", "hydroxide", "vinegar", "ammonia", "phenolphthalein", "bromothymol", "methyl_red", "khp", "soda", "bicarbonate", "silver_nitrate", "barium_chloride", "calcium_chloride", "magnesium_sulfate", "iron_iii_chloride", "iron_ii_sulfate", "zinc_sulfate", "aluminium_chloride", "cobalt_chloride",
			"thiocyanate", "chromate", "dichromate", "ammonia_strong", "hydrochloric_strong", "hydroxide_strong", "edta", "buffer_10", "eriochrome", "limewater", "chalk", "salt",
			"acetate", "ammonium", "sodium_chloride", "potassium_chloride", "lithium_chloride", "strontium_chloride", "copper_sulfate", "water_bottle", "black_card", "funnel", "suction", "crucible", "bath", "wash", "evaporating_dish" }); // (Stage 1856: the porcelain dish; Stage 1033: the free lab's water; Stage 1167: its filter funnel; Stage 773: the demo's suction flask, crucible, ice bath and wash water)
	CHECK(found(v, "BEAKER") == std::vector<std::string>{ "beaker", "waste", "jar", "phenolphthalein", "bromothymol", "methyl_red", "khp", "soda", "bicarbonate", "eriochrome",
			"chalk", "salt", "acetate", "ammonium", "sodium_chloride", "potassium_chloride", "lithium_chloride", "strontium_chloride", "copper_sulfate", "bath", "wash" }); // (the waste and the jar are beakers; Stage 81: the indicator's; Stage 82: the flame tests' solutions; Stage 773: the ice bath and the wash water)
	CHECK(found(v, "conical") == std::vector<std::string>{ "flask", "suction" });
	CHECK(found(v, "250 beaker") == std::vector<std::string>{ "beaker", "waste" });
	CHECK(found(v, "malach") == std::vector<std::string>{ "jar" });
	CHECK(found(v, "sulfuric") == std::vector<std::string>{ "acid" }); // (Stage 76: not a sulfate's trace of bisulfate)
	CHECK(found(v, "solution") == std::vector<std::string>{ "acid", "hydrochloric", "hydroxide", "vinegar", "ammonia", "phenolphthalein", "bromothymol", "methyl_red",
			"silver_nitrate", "barium_chloride", "calcium_chloride", "magnesium_sulfate", "iron_iii_chloride", "iron_ii_sulfate", "zinc_sulfate", "aluminium_chloride", "cobalt_chloride",
			"thiocyanate", "chromate", "dichromate", "ammonia_strong", "hydrochloric_strong", "hydroxide_strong", "edta", "buffer_10", "eriochrome", "limewater",
			"sodium_chloride", "potassium_chloride", "lithium_chloride", "strontium_chloride", "copper_sulfate", "water_bottle", "bath", "wash" }); // (Stage 1033: the free lab's water)
	CHECK(found(v, "latex") == std::vector<std::string>{ "stopper", "balloon" });
	CHECK(found(v, "empty glass") == std::vector<std::string>{ "flask", "condenser", "beaker", "waste", "funnel", "suction", "crucible" });
	CHECK(found(v, "camera") == std::vector<std::string>{ "camera" });
	CHECK(found(v, "balance") == std::vector<std::string>{ "scale" });
	CHECK(found(v, "hot").empty());
	CHECK(found(v, "flask malachite").empty()); // (every word, of one item)
	// its state: a beaker taken out and heated is hot; a goal's name finds what is handed in for it
	lab::ItemView hot = v.supplies[4];
	hot.celsius = 80.0;
	CHECK(lab::search::matches("hot beaker", lab::search::keywords(hot)));
	CHECK(lab::search::matches("water", lab::search::keywords(hot, "Pure water")));
}

TEST_CASE("search: a typed word matches a keyword it starts, a part within it, or one a slip or two of spelling from its start; a word with a digit as typed (Stage 225)") {
	using lab::search::edits_to_a_start;
	using lab::search::slips_allowed;
	using lab::search::word_matches;
	// the fewest edits to a start: put in, taken out, changed, two neighbours swapped
	CHECK(edits_to_a_start("beaker", "beaker", 2) == 0);
	CHECK(edits_to_a_start("beak", "beaker", 2) == 0);
	CHECK(edits_to_a_start("beakr", "beaker", 2) == 1);
	CHECK(edits_to_a_start("baeker", "beaker", 2) == 1); // (a swap is one)
	CHECK(edits_to_a_start("beakker", "beaker", 2) == 1);
	CHECK(edits_to_a_start("sulphate", "sulfate", 2) == 2);
	CHECK(edits_to_a_start("zzzzzz", "beaker", 2) == 3); // (past the most: most + 1)
	CHECK(edits_to_a_start("beaker", "", 1) == 2);
	// the slips allowed: none under five characters or with a digit, one to seven, two beyond
	CHECK(slips_allowed("hot") == 0);
	CHECK(slips_allowed("salt") == 0); // (four letters and a slip meet too many words)
	CHECK(slips_allowed("beakr") == 1);
	CHECK(slips_allowed("conical") == 1);
	CHECK(slips_allowed("sulphate") == 2);
	CHECK(slips_allowed("250ml") == 0);
	CHECK(slips_allowed("h2so3") == 0);
	// a start, a part (three characters from a letter), a slip
	CHECK(word_matches("con", "conical"));
	CHECK(word_matches("sulf", "bisulfate"));
	CHECK(word_matches("so4", "h2so4"));
	CHECK_FALSE(word_matches("ul", "sulfate")); // (a part of two is too little)
	CHECK_FALSE(word_matches("50ml", "250ml")); // (a number's part is another number)
	CHECK(word_matches("conicl", "conical"));
	CHECK(word_matches("aluminum", "aluminium"));
	CHECK(word_matches("sulphuric", "sulfuric"));
	CHECK(word_matches("phenolpthalein", "phenolphthalein"));
	CHECK_FALSE(word_matches("hit", "hot")); // (three letters: as typed)
	CHECK_FALSE(word_matches("titr", "litres")); // (four letters: as typed)
	CHECK_FALSE(word_matches("veaker", "beaker")); // (its first letter as typed)
	CHECK_FALSE(word_matches("250ml", "200ml"));
	CHECK_FALSE(word_matches("h2so3", "h2so4"));
	CHECK_FALSE(word_matches("beaker", "flask"));
	// how near: the keyword itself, one it starts, one it lies within, a slip, two slips
	using lab::search::word_rank;
	CHECK(word_rank("cell", "cell") == 0);
	CHECK(word_rank("cell", "cells") == 1);
	CHECK(word_rank("cell", "torricelli") == 2);
	CHECK(word_rank("beakr", "beaker") == 3);
	CHECK(word_rank("sulphate", "sulfate") == 4);
	CHECK(word_rank("beaker", "flask") == -1);
	// a query's: each word's nearest, summed; a word matching none, -1
	using lab::search::rank;
	CHECK(rank("", { "beaker" }) == 0);
	CHECK(rank("cell", { "torricelli", "cell" }) == 0);
	CHECK(rank("cell beakr", { "torricelli", "beaker" }) == 5);
	CHECK(rank("cell flask", { "torricelli", "beaker" }) == -1);
}

TEST_CASE("search: Supplies found with a word misspelt or in part, what it finds as the word spelt right (Stage 225)") {
	auto l = bench();
	const lab::LabView v = l->view();
	CHECK(found(v, "beakr") == found(v, "beaker"));
	CHECK(found(v, "BAEKER") == found(v, "beaker"));
	CHECK(found(v, "conicl flaks") == std::vector<std::string>{ "flask", "suction" });
	CHECK(found(v, "flsk").empty()); // (four letters: as typed)
	CHECK(found(v, "malachyte") == std::vector<std::string>{ "jar" });
	CHECK(found(v, "sulphuric") == std::vector<std::string>{ "acid" });
	CHECK(found(v, "aluminum") == std::vector<std::string>{ "aluminium_chloride" });
	CHECK(found(v, "phenolpthalein") == found(v, "phenolphthalein"));
	CHECK(found(v, "camra") == std::vector<std::string>{ "camera" });
	const std::vector<std::string> chloride = found(v, "chloride");
	CHECK(found(v, "chlorde") == chloride);
	CHECK(found(v, "loride") == chloride); // (a part of a word)
	// a number as typed: no 250 mL beaker is any other size
	CHECK(found(v, "250 beaker") == std::vector<std::string>{ "beaker", "waste" });
	CHECK(found(v, "hot").empty());
	CHECK(found(v, "flask malachite").empty()); // (still every word, of one item)
	CHECK(found(v, "zzqx").empty());
}

namespace {

// a bench whose only supply is a beaker of water
// (Stage 779, the mockup: a supply vessel is a tile the screen paints, no picture; a burner's box is still its picture)
const char *const ONE_BURNER = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";

// (Stage 779) Supplies open as a hand opens it to reach the burner's box, the pointer left in the card; where the box is
void open_supplies(lab::Ui &ui, float &x, float &y) {
	REQUIRE(reach::locate(ui, "item:burner", x, y));
	ui.frame(1.0 / 60.0);
}

// how many bodies the screen's scene holds (a box drawn live is a burner's several; its picture, none)
int bodies_of(const lab::OpticsScene &scene) {
	return scene.table.empty() ? 0 : static_cast<int>(scene.table[0]);
}

} // namespace

TEST_CASE("pictures: a supply's box is its picture, captured once of it alone, painted by the screen under the pass as the pass drew it there, and no body of the pass; given back, none is captured again (Stage 61)") {
	std::string why;
	auto ui = lab::Ui::open(ONE_BURNER, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	float bx = 0, by = 0;
	open_supplies(*ui, bx, by); // (Stage 779: as a hand opens it)
	// drawn live by the pass until it has its picture
	const lab::OpticsScene &live_scene = ui->optics();
	const int live_bodies = bodies_of(live_scene);
	REQUIRE(live_bodies > 0);
	const int x0 = static_cast<int>(bx) - 60, y0 = static_cast<int>(by) - 120, x1 = static_cast<int>(bx) + 60, y1 = static_cast<int>(by) + 40; // (about its tile: its picture over its name)
	const float cx = bx, cy = by;
	std::vector<std::array<double, 4>> live;
	for (int y = y0; y < y1; y += 7) { // (its box, where the pass draws it)
		for (int x = x0; x < x1; x += 7) {
			std::array<double, 4> rgba{};
			lab::optics_pixel(live_scene, x, y, rgba.data());
			live.push_back(rgba);
		}
	}
	CHECK_FALSE(ui->pictures_changed());
	ui->capture_pictures();
	CHECK(ui->pictures_changed());
	const std::string kept = ui->pictures();
	CHECK_FALSE(ui->pictures_changed());
	ui->frame(1.0 / 60.0);
	// (the user: a picture in the scene was seen, a screen's three primaries, through the rims of what was held)
	const int pictured_bodies = bodies_of(ui->optics());
	CHECK(pictured_bodies < live_bodies);
	const lab::DrawList &list = ui->draw();
	const lab::DrawCommand *painted = nullptr;
	for (size_t k = 0; k < list.commands.size(); ++k) { // (Stage 779: Supplies a card over the room, its pictures with it)
		const lab::DrawCommand &c = list.commands[k];
		// (Stage 246: the box's own, not a part's after it)
		// (Stage 779: the tile's picture over its name, the hand's place on the tile under the picture: the picture over it)
		painted = c.type == lab::DrawCommand::Image && c.x <= cx && c.x + c.w >= cx && c.y <= cy && (painted == nullptr || c.y > painted->y) ? &c : painted;
	}
	REQUIRE(painted != nullptr); // (painted by the screen)
	const lab::DrawImage &picture = list.images[static_cast<size_t>(painted->first)];
	REQUIRE(picture.rgb != nullptr);
	double worst = 0.0;
	size_t k = 0;
	for (int y = y0; y < y1; y += 7) {
		for (int x = x0; x < x1; x += 7, ++k) {
			if (live[k][3] < 0.999 || static_cast<float>(x) < painted->x || static_cast<float>(x) >= painted->x + painted->w || static_cast<float>(y) < painted->y || static_cast<float>(y) >= painted->y + painted->h) {
				continue; // (where the pass drew nothing the picture holds the wall as painted; off the picture, not its)
			}
			const int px = static_cast<int>((static_cast<float>(x) - painted->x) * static_cast<float>(picture.w) / painted->w);
			const int py = static_cast<int>((static_cast<float>(y) - painted->y) * static_cast<float>(picture.h) / painted->h);
			for (int c = 0; c < 3; ++c) {
				const double shown = picture.rgb[(static_cast<size_t>(py) * static_cast<size_t>(picture.w) + static_cast<size_t>(px)) * 3 + static_cast<size_t>(c)] / 255.0;
				worst = std::max(worst, std::fabs(shown - live[k][static_cast<size_t>(c)]));
			}
		}
	}
	MESSAGE("the picture against the pass: worst " << worst);
	CHECK(worst < 1.5 / 255.0);
	// given back to a screen of the same bench, it is painted at once, and nothing is captured
	auto again = lab::Ui::open(ONE_BURNER, why);
	REQUIRE(again != nullptr);
	again->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	REQUIRE_MESSAGE(again->add_pictures(kept, why), why);
	again->capture_pictures(); // (it has every one: none to capture)
	CHECK_FALSE(again->pictures_changed());
	again->frame(1.0 / 60.0);
	{
		float ax = 0, ay = 0;
		open_supplies(*again, ax, ay);
	}
	CHECK(bodies_of(again->optics()) == pictured_bodies);
}

TEST_CASE("pictures: a picture's key holds the renderer's, a hash of every file it is rendered by, so a picture built by another renderer is captured again (Stage 86)") {
	// (the hash itself, a function of the files' names and contents alone: ctest renderer_key_moves)
	const std::string key = lab::RENDERER_KEY;
	CHECK(key.size() == 16);
	CHECK(key.find_first_not_of("0123456789abcdef") == std::string::npos);
	// the per-pixel source, the tracers, the scene, colour, what lies in a vessel, the glassware, the core's optics and
	// math, every file of data/optics and the two tables made of them
	size_t optics_data = 0;
	for (const char *f : { "bromothymol_blue_blue.csv", "cie_1931_2deg.csv", "d65.csv", "media.json", "water.csv" }) {
		optics_data += read(std::string("data/optics/") + f).empty() ? 0 : 1;
	}
	CHECK(optics_data == 5);
	CHECK(lab::RENDERER_FILES >= 30);
	// the pictures a screen gives say whose they are; given back, they are this renderer's
	std::string why;
	auto ui = lab::Ui::open(ONE_BURNER, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	float bx = 0, by = 0;
	open_supplies(*ui, bx, by);
	const int live_bodies = bodies_of(ui->optics());
	ui->capture_pictures();
	const std::string kept = ui->pictures();
	const std::string said = std::string("\"renderer\":\"") + lab::RENDERER_KEY + "\"";
	REQUIRE(kept.find(said) != std::string::npos);
	auto again = lab::Ui::open(ONE_BURNER, why);
	REQUIRE(again != nullptr);
	again->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	REQUIRE_MESSAGE(again->add_pictures(kept, why), why);
	again->capture_pictures();
	CHECK_FALSE(again->pictures_changed());
	// another renderer's (or a file from before the key, which says none) are taken as none: each captured again, and
	// what the screen gives is its own renderer's alone
	for (const std::string &other : { std::string("\"renderer\":\"0123456789abcdef\""), std::string() }) {
		std::string theirs = kept;
		const size_t at = theirs.find(said);
		if (other.empty()) { // (the last of the file's keys, as they are sorted: gone with the comma before it)
			REQUIRE(theirs[at - 1] == ',');
			theirs.erase(at - 1, said.size() + 1);
		} else {
			theirs.replace(at, said.size(), other);
		}
		auto fresh = lab::Ui::open(ONE_BURNER, why);
		REQUIRE(fresh != nullptr);
		fresh->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
		REQUIRE_MESSAGE(fresh->add_pictures(theirs, why), why);
		float fx = 0, fy = 0;
		open_supplies(*fresh, fx, fy);
		CHECK(bodies_of(fresh->optics()) == live_bodies); // (drawn live by the pass: no picture of its own)
		fresh->capture_pictures();
		CHECK(fresh->pictures_changed());
		const std::string given = fresh->pictures();
		CHECK(given.find(said) != std::string::npos);
		CHECK(given.find("0123456789abcdef") == std::string::npos);
	}
}

namespace {

float body_width(lab::Ui &ui, const std::string &id) {
	const lab::OpticsScene &scene = ui.optics();
	const int b = lab::optics_body(scene, id);
	REQUIRE_MESSAGE(b >= 0, "no body " << id);
	return scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS) * 4 + 2];
}

} // namespace

TEST_CASE("supplies: a supply pressed is its copy in hand at its full size, simulated and drawn; put nowhere, the lab is as it was (Stage 61)") {
	std::string why;
	auto ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	ui->frame(1.0 / 60.0);
	float x = 0, y = 0, sx = 0, sy = 0;
	REQUIRE(reach::locate(*ui, "item:flask", x, y));
	REQUIRE(reach::locate(*ui, "square:26,21", sx, sy));
	// pressed: a copy, in the world, in hand
	const std::string start = ui->lab().digest(); // (the lab as it is at the press: the clock runs between frames)
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	CHECK(ui->lab().last_taken() == "flask");
	CHECK(ui->lab().digest() != start);
	ui->pointer(sx, sy, false);
	for (int k = 0; k < 60; ++k) { // (Stage 779: a person's second over the square, the hand's ease from its tile done)
		ui->frame(1.0 / 60.0);
	}
	const float in_hand = body_width(*ui, "flask");
	{
		// (the user: it was drawn off the screen, held by its storage slot's place, not by where its box was pressed)
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "flask");
		REQUIRE(b >= 0);
		const float *r = &scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS) * 4];
		CHECK(sx >= r[0]);
		CHECK(sx <= r[0] + r[2]);
		CHECK(sy >= r[1]);
		CHECK(sy <= r[1] + r[3]); // under the pointer
		double rgba[4];
		lab::optics_pixel(scene, static_cast<int>(r[0] + r[2] / 2), static_cast<int>(r[1] + r[3] / 2), rgba);
		CHECK(rgba[3] > 0.5); // and seen there
	}
	// Escape: nothing was taken
	ui->key(lab::Ui::KeyEscape, 0);
	CHECK(ui->lab().digest() == start);
	// pressed again and put on a square: it stays, as large as it was in hand
	REQUIRE(reach::locate(*ui, "item:flask", x, y));
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	ui->pointer(sx, sy, false);
	ui->pointer(sx, sy, true);
	ui->pointer(sx, sy, false);
	for (int k = 0; k < 60; ++k) { // (Stage 779: its landing's ease done)
		ui->frame(1.0 / 60.0);
	}
	bool placed = false;
	for (const lab::ItemView &v : ui->lab().view().items) {
		placed = placed || (v.id == "flask" && v.place == "bench");
	}
	CHECK(placed);
	CHECK(body_width(*ui, "flask") == doctest::Approx(in_hand).epsilon(0.02));
	CHECK(in_hand > 45.0f); // (in hand it is the size it stands on the bench: 85 mm at the bench's scale, 50 px since Stage 134)
	// a second copy pressed and put back over Supplies: nothing more was taken
	const std::string placed_digest = ui->lab().digest();
	float cx = 0, cy = 0;
	REQUIRE(reach::locate(*ui, "cabinet", cx, cy));
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	ui->pointer(cx, cy, false);
	ui->pointer(cx, cy, true);
	ui->pointer(cx, cy, false);
	CHECK(ui->lab().digest() == placed_digest);
}

namespace {

// the screen's colours over a held flask's middle
std::vector<double> held_colours(lab::Ui &ui) {
	const lab::OpticsScene &scene = ui.optics();
	const int b = lab::optics_body(scene, "flask");
	REQUIRE(b >= 0);
	const float *r = &scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS) * 4];
	std::vector<double> out;
	for (int y = static_cast<int>(r[1] + r[3] * 0.55f); y < static_cast<int>(r[1] + r[3] * 0.9f); y += 5) {
		for (int x = static_cast<int>(r[0] + r[2] * 0.3f); x < static_cast<int>(r[0] + r[2] * 0.7f); x += 5) {
			double rgba[4];
			lab::optics_pixel(scene, x, y, rgba);
			out.insert(out.end(), { rgba[0], rgba[1], rgba[2] });
		}
	}
	return out;
}

void type(lab::Ui &ui, const std::string &field, const std::string &text) {
	float x = 0, y = 0;
	REQUIRE(reach::locate(ui, field, x, y));
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
	for (const char c : text) {
		ui.key(lab::Ui::KeyText, static_cast<uint32_t>(c));
	}
	ui.key(lab::Ui::KeyEnter, 0);
}

} // namespace

TEST_CASE("supplies: what is held over Supplies sees the room's wall through it, not the panel's boxes (Stage 61)") {
	std::string why;
	auto ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	REQUIRE(ui->lab().command(R"({"do": "take", "supply": "flask", "at": [26, 21]})", why));
	ui->frame(1.0 / 60.0);
	const auto held_over_first_box = [&](const std::string &query) {
		type(*ui, "search:supplies", query); // (the first box shows what the search leaves)
		float fx = 0, fy = 0;
		REQUIRE(reach::locate(*ui, "item:flask", fx, fy));
		ui->pointer(fx, fy, true);
		ui->pointer(fx, fy, false);
		ui->pointer(60.0f, 214.0f, false); // over Supplies' first box (Stage 241: under its tabs)
		for (int k = 0; k < 20; ++k) {
			ui->frame(1.0 / 60.0); // (Stage 557: it rises from where it stood, then goes to the hand)
		}
		std::vector<double> seen = held_colours(*ui);
		ui->key(lab::Ui::KeyEscape, 0); // back where it stood
		for (int k = 0; k < 20; ++k) {
			ui->frame(1.0 / 60.0);
		}
		float sx = 0, sy = 0;
		REQUIRE(reach::locate(*ui, "search:supplies", sx, sy));
		ui->pointer(sx, sy, true);
		ui->pointer(sx, sy, false);
		ui->key(lab::Ui::KeyEscape, 0); // the search cleared
		return seen;
	};
	const std::vector<double> over_beaker = held_over_first_box("beaker"), over_camera = held_over_first_box("camera");
	REQUIRE(!over_beaker.empty());
	CHECK(over_beaker == over_camera); // whatever box is behind it, it sees the same wall
}

namespace {

// every pixel whose ray goes through a held flask's glass (its rims too: where rays are bent far), relative to its
// rectangle, the rays at a middle wavelength
std::vector<double> glass_colours(lab::Ui &ui) {
	const lab::OpticsScene &scene = ui.optics();
	const int b = lab::optics_body(scene, "flask");
	REQUIRE(b >= 0);
	const float *r = &scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS) * 4];
	std::vector<double> out;
	for (int dy = 0; dy < static_cast<int>(r[3]); ++dy) {
		for (int dx = 0; dx < static_cast<int>(r[2]); ++dx) {
			const int x = static_cast<int>(r[0]) + dx, y = static_cast<int>(r[1]) + dy;
			const lab::OpticsRay ray = lab::optics_ray(scene, x + 0.5, y + 0.5, 550.0);
			if (ray.bent > 0 && ray.body[0] == b) {
				double rgba[4];
				lab::optics_pixel(scene, x, y, rgba);
				out.insert(out.end(), { static_cast<double>(dx), static_cast<double>(dy), rgba[0], rgba[1], rgba[2] });
			}
		}
	}
	return out;
}

} // namespace

TEST_CASE("supplies: a flask held over Supplies sees through its glass exactly what it sees with nothing in Supplies there, its rims too (Stage 61)") {
	// (the user: its rims pixelated over Supplies, not over the bench: a ray seen through what is in hand met the
	// panel's boxes beside it, bent far at a rim, or passing its glass where its outline still covers the pixel)
	const auto held_at = [](const std::string &bench, float x, float y, bool emptied) {
		std::string why;
		auto ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
		if (emptied) { // (Stage 246: the cabinet's parts are boxes of every bench; a search that finds nothing leaves it empty)
			ui->frame(1.0 / 60.0);
			const float bodies = ui->optics().table[0];
			float sx = 0, sy = 0;
			REQUIRE(reach::locate(*ui, "search:supplies", sx, sy));
			ui->pointer(sx, sy, true);
			ui->pointer(sx, sy, false);
			for (const char c : std::string("qqqqqqqq")) {
				ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
			}
			ui->key(lab::Ui::KeyEnter);
			ui->frame(1.0 / 60.0);
			CHECK(ui->optics().table[0] < bodies);
		}
		REQUIRE(ui->lab().command(R"({"do": "take", "supply": "flask", "at": [34, 16]})", why));
		ui->frame(1.0 / 60.0);
		float fx = 0, fy = 0;
		REQUIRE(reach::locate(*ui, "item:flask", fx, fy));
		ui->pointer(fx, fy, true);
		ui->pointer(fx, fy, false);
		ui->pointer(x, y, false);
		ui->hand_rests(lab::BOOKNOTE_REST_S); // (Stage 1326: held there, as a hand holds it: Supplies where it settles)
		return glass_colours(*ui);
	};
	// the free lab, its boxes under the flask; and a lab whose only supply is the flask, its parts searched away (nothing
	// in Supplies there)
	const char *const ALONE = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100}]})";
	for (const float y : { 564.0f, 684.0f }) { // (Stage 241: as far into the boxes as before the tabs moved them down)
		const std::vector<double> over_boxes = held_at(read("data/benches/lab.json"), 60.0f, y, false), over_nothing = held_at(ALONE, 60.0f, y, true);
		REQUIRE(over_boxes.size() > 1000);
		REQUIRE(over_boxes.size() == over_nothing.size());
		size_t differ = 0;
		double worst = 0.0;
		std::ostringstream where;
		for (size_t k = 0; k < over_boxes.size(); k += 5) {
			const double d = std::fabs(over_boxes[k + 2] - over_nothing[k + 2]) + std::fabs(over_boxes[k + 3] - over_nothing[k + 3]) + std::fabs(over_boxes[k + 4] - over_nothing[k + 4]);
			differ += d > 0.0 ? 1 : 0;
			if (d > worst) {
				worst = d;
				where.str("");
				where << "(" << over_boxes[k] << ", " << over_boxes[k + 1] << ")";
			}
		}
		MESSAGE("at " << y << ": " << differ << " of " << over_boxes.size() / 5 << " differ, the most " << worst << " at " << where.str());
		// (a pixel at its mouth's edge reaches past the glass beside the opening, and sees what is there: under two
		// 8-bit steps (Stage 134: at the bench's half scale a pixel spans twice the glass there), and a few of thousands)
		CHECK(worst < 5.0 / 255.0);
		CHECK(differ * 200 < over_boxes.size() / 5);
	}
}

TEST_CASE("pictures: a bench's supplies listed with their pictures' keys, and one captured alone the same picture as all of them captured together (Stage 93)") {
	const char *const TWO = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "contents": {"water": {"g": 100}}},
	{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "contents": {"water": {"g": 50}}}]})";
	std::string why;
	auto all = lab::Ui::open(TWO, why);
	REQUIRE_MESSAGE(all != nullptr, why);
	all->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	all->frame(1.0 / 60.0);
	const nlohmann::json keys = nlohmann::json::parse(all->picture_keys());
	CHECK(keys.at("format") == "chem-picture-keys/1");
	CHECK(keys.at("renderer") == lab::RENDERER_KEY);
	// (Stage 246: after the supplies, the cabinet's parts' boxes and the tubing's, pictures too)
	REQUIRE(keys.at("supplies").size() == 2 + 7);
	CHECK(keys.at("supplies")[0].at("id") == "beaker");
	CHECK(keys.at("supplies")[1].at("id") == "flask");
	std::set<std::string> listed;
	for (size_t i = 0; i < keys.at("supplies").size(); ++i) {
		CHECK((i < 2 || keys.at("supplies")[i].at("id").get<std::string>().rfind("part:", 0) == 0));
		listed.insert(keys.at("supplies")[i].at("key").get<std::string>());
	}
	CHECK(listed.size() == 2 + 7);
	all->capture_pictures();
	const nlohmann::json together = nlohmann::json::parse(all->pictures());
	REQUIRE(together.at("pictures").size() == 2 + 7);
	// the keys listed are the pictures' own
	for (const nlohmann::json &p : together.at("pictures")) {
		CHECK(listed.count(p.at("key").get<std::string>()) == 1);
	}
	// each alone (the two supplies, a part): that one picture, the same pixels, and nothing else
	for (const nlohmann::json &s : { keys.at("supplies")[0], keys.at("supplies")[1], keys.at("supplies")[3] }) {
		auto one = lab::Ui::open(TWO, why);
		REQUIRE(one != nullptr);
		one->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
		one->frame(1.0 / 60.0);
		REQUIRE(one->capture_picture(s.at("id").get<std::string>()));
		const nlohmann::json alone = nlohmann::json::parse(one->pictures());
		REQUIRE(alone.at("pictures").size() == 1);
		CHECK(alone.at("pictures")[0].at("key") == s.at("key"));
		for (const nlohmann::json &p : together.at("pictures")) {
			if (p.at("key") == s.at("key")) {
				CHECK(p == alone.at("pictures")[0]);
			}
		}
	}
	// no supply of that id: none captured
	CHECK_FALSE(all->capture_picture("no_such_supply"));
}

TEST_CASE("pictures: a supply's key is spelled once and kept while the supply is as it was, and is another supply's own where one of the same id takes its place (Stage 528)") {
	const auto bench = [](int water_g, const char *label) {
		return nlohmann::json{ { "format", "chem-bench/2" }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } },
			{ "items", nlohmann::json::array({ { { "id", "beaker" }, { "kind", "vessel" }, { "label", label }, { "volume_ml", 250 }, { "wall", "glass" }, { "glassware", "beaker" },
																{ "wall_g", 80 }, { "contents", { { "water", { { "g", water_g } } } } } },
										  { { "id", "flask" }, { "kind", "vessel" }, { "volume_ml", 250 }, { "wall", "glass" }, { "glassware", "conical_flask" }, { "wall_g", 100 } } }) } };
	};
	const auto entry = [&](const char *id, int water_g, const char *label) {
		return nlohmann::json{ { "id", id }, { "title", id }, { "bench", bench(water_g, label) } };
	};
	const auto keys_of = [](const lab::Ui &ui) { return nlohmann::json::parse(ui.picture_keys()).at("supplies"); };
	std::string why;
	auto ui = lab::Ui::open(bench(100, "one").dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const std::string catalogue = nlohmann::json{ { "format", "chem-experiments/1" }, { "experiments", nlohmann::json::array({ entry("as_it_was", 100, "one"), entry("more", 101, "one"), entry("named", 100, "two") }) } }.dump();
	REQUIRE_MESSAGE(ui->experiments(catalogue, why), why);
	std::vector<nlohmann::json> seen;
	for (const char *id : { "as_it_was", "more", "named", "as_it_was" }) {
		CAPTURE(id);
		REQUIRE_MESSAGE(ui->choose(id, why), why);
		for (int i = 0; i < 3; ++i) {
			ui->frame(1.0 / 60.0);
		}
		ui->capture_pictures(); // (every box a picture: what a player's frames are, the keys asked by all three askers)
		const unsigned long long before = lab::supply_keys_spelled();
		for (int i = 0; i < 20; ++i) {
			ui->frame(1.0 / 60.0);
			ui->optics();
			ui->draw();
		}
		CHECK(lab::supply_keys_spelled() == before);
		seen.push_back(keys_of(*ui));
		// as a screen that never kept another's
		const bool more = std::string(id) == "more", named = std::string(id) == "named";
		auto fresh = lab::Ui::open(bench(more ? 101 : 100, named ? "two" : "one").dump(), why);
		REQUIRE_MESSAGE(fresh != nullptr, why);
		fresh->frame(1.0 / 60.0);
		CHECK(seen.back() == keys_of(*fresh));
	}
	CHECK(seen[0][0] != seen[1][0]); // (the beaker, by what it holds)
	CHECK(seen[0][0] != seen[2][0]); // (and by its label)
	CHECK(seen[0][1] == seen[1][1]); // (the flask, the same in each)
	CHECK(seen[0] == seen[3]);
}

TEST_CASE("pictures: a supply's picture leaves the screen's scene as it was: the next scene is told from the screen's, no body new to it (Stage 253)") {
	// (a picture's scene was composed into the screen's own: the next one, told from the picture's, had every body new,
	// so the pass traced every kept beam again, and what changed between the two was lost)
	static const char *const TWO = R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [12, 7], "contents": {"water": {"g": 100}}},
	{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
	// (Stage 779, the mockup: a supply vessel is a tile the screen paints, never a body of the screen's scene: the supply
	// burner's picture made, its bodies gone from the scene, the beaker on the bench is what must be told as it was)
	namespace L = lab::optics_layout;
	std::string why;
	auto ui = lab::Ui::open(TWO, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	ui->frame(1.0 / 60.0);
	const int beaker = lab::optics_body(ui->optics(), "beaker");
	REQUIRE(beaker >= 0);
	const int bodies = static_cast<int>(ui->optics().table[0]);
	const auto content = [&](const lab::OpticsScene &scene, int b, int k) { return scene.lies[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4 + static_cast<size_t>(k)]; };
	REQUIRE(content(ui->optics(), beaker, 2) > 0.5); // (what lies in it is given: its content tag is its)
	REQUIRE(ui->capture_picture("burner"));
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &after = ui->optics();
	REQUIRE(static_cast<int>(after.table[0]) < bodies); // (the burner's box a picture: its bodies gone, every lie told again)
	const int still = lab::optics_body(after, "beaker");
	REQUIRE(still >= 0);
	// (the burner now a picture, the scene is told from the screen's last: the beaker in it, as it was; from the
	// picture's, the beaker was new to it, -1)
	CHECK(content(after, still, 31) == content(after, still, 30));
}
