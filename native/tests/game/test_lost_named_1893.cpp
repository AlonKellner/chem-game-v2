// (Stage 1893, GAME_SPEC §13.5 "A sorting goal"; the review after landing, F36) the card under the goal strip says which rectangle is lost,
// and where both are, both: read from what is drawn, the bench played by commands.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <string>

namespace {

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return {};
}
// `cup` stood in the rectangle's place `n`, from its left
void put(lab::Ui &ui, const std::string &cup, const std::string &place, int n) {
	const lab::ItemView c = item(ui.lab(), cup), r = item(ui.lab(), place);
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(nlohmann::json{ { "do", "move" }, { "items", { cup } }, { "by", { r.col + 1 + 4 * n - c.col, r.row + 1 - c.row } } }.dump(), why), why);
	for (int f = 0; f < 60; ++f) {
		ui.frame(1.0 / 60.0);
	}
}
std::string drawn(lab::Ui &ui) {
	const lab::DrawList &d = ui.draw();
	std::string all;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			all += std::string(d.text.data() + c.first, static_cast<size_t>(c.count)) + " ";
		}
	}
	return all;
}
size_t times(const std::string &all, const std::string &what) {
	size_t n = 0;
	for (size_t at = all.find(what); at != std::string::npos; at = all.find(what, at + 1)) {
		++n;
	}
	return n;
}

} // namespace

TEST_CASE("sorting goal: the card says which rectangle is lost, by its name; both lost, both are said and what to do once (Stage 1893)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/hold_salt.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	// (cups 1, 3 and 5 hold salt: two of them and a third that does not, in the first rectangle)
	put(*ui, "cup_1", "place_salt", 0);
	put(*ui, "cup_3", "place_salt", 1);
	put(*ui, "cup_2", "place_salt", 2);
	std::string all = drawn(*ui);
	CHECK_MESSAGE(times(all, "cups of salt water: 2 of these") == 1, all);
	CHECK_MESSAGE(times(all, "Start the puzzle") == 1, all);
	CHECK_MESSAGE(times(all, "cups of water: 2 of these") == 0, all);
	put(*ui, "cup_4", "place_water", 0);
	put(*ui, "cup_6", "place_water", 1);
	put(*ui, "cup_5", "place_water", 2);
	all = drawn(*ui);
	CHECK_MESSAGE(times(all, "cups of salt water: 2 of these") == 1, all);
	CHECK_MESSAGE(times(all, "cups of water: 2 of these") == 1, all);
	CHECK_MESSAGE(times(all, "Start the puzzle") == 1, all);
}
