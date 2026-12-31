// The pH meter in the sorting puzzles (GAME_SPEC §13.7 Puzzles, §13.10 secret; Stage 1419, P16 approved by the user,
// 2026-12-25): puzzles 37, 38 and 41 read their cups as a pH meter does (their benches' readings are an instrument's);
// 44 and 45, whose lesson is the dye, read no pH at all, by meter or as told; nor does 50 (Stage 1761), where all four cups
// are acid and a meter would tell the strong from the weak, which is the puzzle.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <regex>
#include <string>

namespace {

std::unique_ptr<lab::Ui> open_puzzle(const std::string &id) {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/" + id + ".json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	return ui;
}

// the hand: to the cup over half a second, the right button, then what its details say
std::string details_by_hand(lab::Ui &ui, const std::string &item) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui.locate("item:" + item, x, y), item);
	for (int f = 1; f <= 30; ++f) {
		const float s = static_cast<float>(f) / 30.0f;
		ui.pointer(960.0f + (x - 960.0f) * s, 540.0f + (y - 540.0f) * s, false);
		ui.frame(1.0 / 60.0);
	}
	ui.pointer(x, y, true, lab::Ui::ModRight);
	ui.frame(1.0 / 60.0);
	ui.pointer(x, y, false, lab::Ui::ModRight);
	std::string rows;
	for (int f = 0; f < 10; ++f) {
		ui.frame(1.0 / 60.0);
		for (const lab::a11y::Element &e : ui.elements()) {
			rows = e.name == "readout:rows" ? e.value : rows;
		}
	}
	ui.key(lab::Ui::KeyEscape);
	ui.frame(1.0 / 60.0);
	return rows;
}

} // namespace

TEST_CASE("puzzle meter: at a person's pace: in 37, 38 and 41 a cup's details read its pH by the meter; in 44, 45 and 50 no pH is read or told (Stage 1419, Stage 1761)") {
	const std::regex meter("pH meter [0-9]+\\.[0-9]+"), any_ph("pH (meter )?-?[0-9]");
	for (const char *puzzle : { "acid_or_water", "acid_water_base", "four_clear_cups" }) {
		CAPTURE(puzzle);
		auto ui = open_puzzle(puzzle);
		const std::string cup = std::string(puzzle) == "four_clear_cups" ? "cup_a" : "c1";
		const std::string rows = details_by_hand(*ui, cup);
		CHECK_MESSAGE(std::regex_search(rows, meter), rows);
		CHECK(ui->lab().view().secret); // (still secret: what it holds is not told)
	}
	for (const char *puzzle : { "two_dyes", "one_dye_a_little_base", "rust_tells" }) {
		CAPTURE(puzzle);
		auto ui = open_puzzle(puzzle);
		const std::string cup = std::string(puzzle) == "two_dyes" ? "c3" : "cup_2"; // (an acid cup; 50's are all acid, and a meter would tell strong from weak)
		const std::string rows = details_by_hand(*ui, cup);
		CHECK_MESSAGE(!std::regex_search(rows, any_ph), rows);
		CHECK(ui->lab().view().limits.withholds("ph"));
		ui->draw();
		CHECK_FALSE(std::regex_search(ui->draw().text, any_ph));
	}
}
