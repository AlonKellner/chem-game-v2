// Text in runs (Stage 1240, GAME_SPEC §13.24, §18 TX1; docs/TDD_1240_FONT_AND_SPANS.md): the bundled font's advances
// measure a string, runs lay out one after another, wrap by width without parting a name from its formula, and a hover
// run is a name on the screen.
#include "lab/text_metrics.hpp"
#include "lab/text_spans.hpp"
#include "lab/ui.hpp"

#include "chem/species.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

using lab::typeset::Face;
using lab::typeset::Run;

namespace {

std::string joined(const std::vector<Run> &line) {
	std::string s;
	for (const Run &r : line) {
		s += r.text;
	}
	return s;
}

} // namespace

TEST_CASE("a run's width is the sum of its advances, read from the bundled font (Stage 1240)") {
	// Open Sans SemiBold's own hmtx (2048 units an em): 'A' 1354, 'V' 1276 (Bold's 'A' 1413)
	CHECK(lab::typeset::units_per_em(Face::Regular) == 2048);
	CHECK(lab::typeset::advance_units(U'A', Face::Regular) == 1354);
	CHECK(lab::typeset::advance_units(U'V', Face::Regular) == 1276);
	CHECK(lab::typeset::advance_units(U'A', Face::Bold) > lab::typeset::advance_units(U'A', Face::Regular));
	CHECK(lab::typeset::holds(U'₃', Face::Regular));
	CHECK_FALSE(lab::typeset::holds(U'→', Face::Regular)); // (Open Sans has no arrows: the .notdef's advance)
	CHECK(lab::typeset::advance_units(U'→', Face::Regular) == lab::typeset::advance_units(U'\uE000', Face::Regular));
	// at a size, on a 64th of a pixel; no kerning, so "AV" is A and V
	CHECK(lab::typeset::advance(U'A', 12.0f, Face::Regular) == doctest::Approx(508.0 / 64.0));
	for (const float size : { 12.0f, 15.0f, 18.0f, 28.0f }) {
		for (const Face face : { Face::Regular, Face::Bold }) {
			const std::string s = "calcium carbonate, CaCO₃ → 25.0 °C";
			double sum = 0.0;
			for (const char32_t c : lab::typeset::decode(s)) {
				sum += lab::typeset::advance(c, size, face);
			}
			CHECK(lab::typeset::width(s, size, face) == sum);
			CHECK(lab::typeset::width("AV", size, face) == lab::typeset::width("A", size, face) + lab::typeset::width("V", size, face));
		}
	}
	// a line's width is its runs' gaps and widths; each run laid where the one before it ends
	std::vector<Run> line(3);
	line[0].text = "chalk";
	line[0].face = Face::Bold;
	line[1].text = "CaCO";
	line[1].level = 1;
	line[1].gap_em = 0.15f;
	line[2].text = "3";
	line[2].level = 2;
	const auto laid = lab::typeset::lay(line, 100.0f, 50.0f, 20.0f);
	REQUIRE(laid.size() == 3);
	CHECK(laid[0].x == 100.0f);
	CHECK(laid[1].x == doctest::Approx(100.0 + lab::typeset::width("chalk", 20.0f, Face::Bold) + 0.15 * 20.0));
	CHECK(laid[2].x == doctest::Approx(laid[1].x + laid[1].w));
	CHECK(lab::typeset::width_of(line, 20.0f) == doctest::Approx(laid[2].x + laid[2].w - 100.0f));
	// TX1 holds of the line as laid, and fires on a run a 64th of a pixel wider, on one moved off the end of the one before,
	// and on one not at its level's size
	CHECK(lab::typeset::check_TX1(line, laid, 100.0f, 20.0f).empty());
	auto wider = laid;
	wider[1].w += 1.0f / 64.0f;
	CHECK(lab::typeset::check_TX1(line, wider, 100.0f, 20.0f).rfind("TX1: run 1", 0) == 0);
	auto moved = laid;
	moved[2].x += 0.5f;
	CHECK(lab::typeset::check_TX1(line, moved, 100.0f, 20.0f).find("not where the one before ends") != std::string::npos);
	auto sized = laid;
	sized[2].size = 20.0f * lab::typeset::SUB_SCALE;
	CHECK(lab::typeset::check_TX1(line, sized, 100.0f, 20.0f).find("level's size") != std::string::npos);
}

TEST_CASE("a subscript run follows its word, smaller and lowered (Stage 1240)") {
	std::vector<Run> line(2);
	line[0].text = "CO";
	line[1].text = "2";
	line[1].level = 1;
	line[1].glued = true;
	const auto laid = lab::typeset::lay(line, 0.0f, 100.0f, 18.0f);
	REQUIRE(laid.size() == 2);
	CHECK(laid[1].x == doctest::Approx(lab::typeset::width("CO", 18.0f)));
	CHECK(laid[1].size == doctest::Approx(18.0 * lab::typeset::SUB_SCALE));
	CHECK(laid[1].y == doctest::Approx(100.0 + lab::typeset::SUB_DROP * 18.0)); // (y grows downwards)
	// a superscript (a charge) is lifted; a level under a subscript is smaller again, lowered again
	Run charge;
	charge.text = "2+";
	charge.level = 1;
	charge.raised = true;
	CHECK(lab::typeset::drop_of(charge, 18.0f) == doctest::Approx(-lab::typeset::SUPER_RISE * 18.0));
	charge.level = 2; // (a formula's charge: lowered with its formula, then lifted from it)
	CHECK(lab::typeset::drop_of(charge, 18.0f) == doctest::Approx(18.0 * (lab::typeset::SUB_DROP - lab::typeset::SUPER_RISE * lab::typeset::SUB_SCALE)));
	Run deeper;
	deeper.level = 2;
	CHECK(lab::typeset::size_of(deeper, 20.0f) == doctest::Approx(20.0 * lab::typeset::SUB_SCALE * lab::typeset::SUB_SCALE));
	CHECK(lab::typeset::drop_of(deeper, 20.0f) == doctest::Approx(lab::typeset::SUB_DROP * 20.0 * (1.0 + lab::typeset::SUB_SCALE)));
	// the formula's runs: letters at their level, each count a level under, an ion's charge raised, its sign a minus
	const auto sulfate = lab::typeset::formula_runs("SO4-2", 0x808080ffu, 0);
	REQUIRE(sulfate.size() == 3);
	CHECK(sulfate[0].text == "SO");
	CHECK(sulfate[1].text == "4");
	CHECK(sulfate[1].level == 1);
	CHECK_FALSE(sulfate[1].raised);
	CHECK(sulfate[2].text == "2−");
	CHECK(sulfate[2].raised);
	CHECK(sulfate[1].glued);
	const auto hydroxide = lab::typeset::formula_runs("Ca(OH)2", 0x808080ffu, 0);
	REQUIRE(hydroxide.size() == 2);
	CHECK(hydroxide[0].text == "Ca(OH)");
	CHECK(hydroxide[1].text == "2");
	CHECK(lab::typeset::formula_runs("H+1", 0x808080ffu, 0).back().text == "+");
	// a hydrate's dot is a middle dot, the count after it the line's own
	const auto hydrate = lab::typeset::formula_runs("CaCl2.6H2O", 0x808080ffu, 0);
	REQUIRE(hydrate.size() == 5);
	CHECK(hydrate[2].text == "·6H");
	CHECK(hydrate[2].level == 0);
}

TEST_CASE("wrapping by width never parts a name from its formula (Stage 1240)") {
	const chem::SpeciesTable &table = chem::builtin_species();
	const std::vector<Run> runs = lab::typeset::markup("Pour the {name:hydrogen_ion|acid} onto the {name:calcium_carbonate|chalk}. It fizzes: "
													"{name:carbon_dioxide} leaves, and {name:calcium_chloride_hexahydrate} dries from the water.",
			table);
	const float size = 21.0f;
	const double whole = lab::typeset::width_of(runs, size);
	REQUIRE(whole > 300.0);
	// at every width from a name's own to the whole line's, each name's line holds its formula, and no line is wider
	// than asked unless one name and formula alone is
	for (float width = 120.0f; width <= static_cast<float>(whole) + 10.0f; width += 7.0f) {
		const auto lines = lab::typeset::wrap(runs, size, width);
		std::string all;
		for (const auto &line : lines) {
			REQUIRE_FALSE(line.empty());
			CHECK_FALSE(line.front().glued); // (a glued run is never a line's first)
			CHECK(lab::typeset::check_TX1(line, lab::typeset::lay(line, 10.0f, 0.0f, size), 10.0f, size).empty());
			const double w = lab::typeset::width_of(line, size);
			if (w > width) {
				// only a unit too wide alone: a name and its formula, with what is glued to it
				bool one = true;
				for (const Run &r : line) {
					one = one && (r.text.find(' ') == std::string::npos || !r.hover.empty());
				}
				CHECK_MESSAGE(one, "width ", width, ": a line ", w, " wide: ", joined(line));
			}
			for (size_t k = 0; k < line.size(); ++k) {
				if (!line[k].hover.empty()) {
					REQUIRE_MESSAGE(k + 1 < line.size(), "width ", width, ": ", line[k].text, " ends its line, its formula on the next");
					CHECK(line[k + 1].glued);
					CHECK(line[k + 1].level == 1);
				}
			}
			all += (all.empty() ? "" : " ") + joined(line);
		}
		// nothing lost or added but the spaces at the breaks
		CHECK(all == joined(runs));
	}
	// a line's runs are drawn where they lie: the block's second line one LINE_EM under the first
	const auto laid = lab::typeset::lay_block(runs, 10.0f, 40.0f, size, 360.0f);
	REQUIRE(laid.size() > 2);
	CHECK(laid.front().at.y == 40.0f);
	CHECK(laid.back().at.y == doctest::Approx(40.0 + lab::typeset::LINE_EM * size * static_cast<float>(lab::typeset::wrap(runs, size, 360.0f).size() - 1)));
}

TEST_CASE("a hover run is a name the screen locates by its id (Stage 1240)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [12, 7]}]})",
			why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(ui->locate("name:calcium_carbonate", x, y));
	const auto runs = lab::typeset::markup("Add the {name:calcium_carbonate|chalk} to it.", chem::builtin_species());
	ui->show_text(runs, 700.0f, 300.0f, 20.0f, 600.0f);
	ui->frame(1.0 / 60.0);
	REQUIRE(ui->locate("name:calcium_carbonate", x, y));
	// where the word is drawn: its box about its Text command, a run in the bold face (w 2)
	const lab::DrawList &d = ui->draw();
	bool drawn = false, own = false;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == "supplies") {
			own = true;
			CHECK(c.w == 0.0f); // (the screen's own text, drawn as it was)
		}
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == "chalk") {
			drawn = true;
			CHECK(c.w == 2.0f);
			CHECK(c.x == doctest::Approx(700.0 + lab::typeset::width("Add the ", 20.0f)));
			CHECK(x == doctest::Approx(c.x + 0.5 * lab::typeset::width("chalk", 20.0f, Face::Bold)));
			CHECK(y < c.y);
		}
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == "3") {
			CHECK(c.w == 1.0f); // (a run in the regular face)
			CHECK(c.h < 20.0f * lab::typeset::SUB_SCALE);
		}
	}
	CHECK(drawn);
	CHECK(own);
	CHECK(ui->name_at(x, y) == "name:calcium_carbonate");
	ui->show_text({}, 0.0f, 0.0f, 20.0f, 600.0f);
	ui->frame(1.0 / 60.0);
	CHECK_FALSE(ui->locate("name:calcium_carbonate", x, y));
}

TEST_CASE("the markup's runs for a name give its formula's digits as subscripts (Stage 1240)") {
	const chem::SpeciesTable &table = chem::builtin_species();
	const auto runs = lab::typeset::markup("{name:calcium_carbonate}", table);
	REQUIRE(runs.size() == 3);
	CHECK(runs[0].text == "calcium carbonate");
	CHECK(runs[0].face == Face::Bold);
	CHECK(runs[0].hover == "name:calcium_carbonate");
	CHECK(runs[0].color == lab::typeset::Inks{}.name);
	CHECK(runs[1].text == "CaCO");
	CHECK(runs[1].level == 1);
	CHECK(runs[1].glued);
	CHECK(runs[1].gap_em == lab::typeset::FORMULA_GAP_EM);
	CHECK(runs[1].color == lab::typeset::Inks{}.formula);
	CHECK(runs[2].text == "3");
	CHECK(runs[2].level == 2);
	CHECK_FALSE(runs[2].raised);
	CHECK(runs[2].glued);
	// words about it in the line's ink; a name the table lacks is its words alone; a brace not a name's is text
	const auto line = lab::typeset::markup("add {name:no_such_thing|stuff} and {x}", table);
	REQUIRE(line.size() == 1);
	CHECK(line[0].text == "add stuff and {x}");
	CHECK(line[0].hover.empty());
}
