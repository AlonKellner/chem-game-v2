// (Stage 1863, GAME_SPEC §13.18 "An instrument stays on its own squares") what is put onto a drying oven goes to it, as onto a
// balance: the oven was taken across the bench to the dish, and back as the dish was taken off.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::unique_ptr<lab::Lab> opened() {
	std::ifstream in("data/benches/separate.json");
	std::stringstream text;
	text << in.rdbuf();
	std::string why;
	auto l = lab::Lab::open(text.str(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
lab::ItemView seen(const lab::Lab &l, const std::string &id) {
	const lab::LabView now = l.view();
	for (const lab::ItemView &v : now.items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}
void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

} // namespace

TEST_CASE("oven: a dish put onto it goes to it, and taken out leaves it where it stood (Stage 1863)") {
	auto l = opened();
	const lab::ItemView oven = seen(*l, "oven"), dish = seen(*l, "dish");
	REQUIRE(oven.place == "bench");
	ok(*l, R"({"do": "heat", "burner": "oven", "vessel": "dish", "onto": true})");
	const lab::ItemView in = seen(*l, "dish");
	CHECK(seen(*l, "oven").place == "under");
	CHECK(in.col == oven.col + (oven.w - dish.w) / 2);
	CHECK(in.row + in.h == oven.row + oven.h);

	// set down again on the oven's own squares: refused, and it is in the oven still
	std::string why;
	CHECK_FALSE(l->command(R"({"do": "place", "item": "dish", "at": [)" + std::to_string(in.col + 1) + ", " + std::to_string(in.row) + "]}", why));
	CHECK(seen(*l, "oven").place == "under");

	ok(*l, R"({"do": "place", "item": "dish", "at": [)" + std::to_string(dish.col) + ", " + std::to_string(dish.row) + "]}");
	const lab::ItemView out = seen(*l, "oven");
	CHECK(out.place == "bench");
	CHECK(out.col == oven.col);
	CHECK(out.row == oven.row);
	CHECK(seen(*l, "dish").col == dish.col);
}

TEST_CASE("oven: taken from under a dish on its own squares, it stands beside it and not in it (Stage 1863)") {
	auto l = opened();
	ok(*l, R"({"do": "heat", "burner": "oven", "vessel": "dish", "onto": true})");
	ok(*l, R"({"do": "unheat", "burner": "oven"})");
	const lab::ItemView oven = seen(*l, "oven"), dish = seen(*l, "dish");
	REQUIRE(oven.place == "bench");
	CHECK((oven.col >= dish.col + dish.w || dish.col >= oven.col + oven.w || oven.row >= dish.row + dish.h || dish.row >= oven.row + oven.h));
}

TEST_CASE("oven: without \"onto\" the oven goes under the dish where that stands, as a journal before has it (Stage 1863)") {
	auto l = opened();
	const lab::ItemView dish = seen(*l, "dish");
	ok(*l, R"({"do": "heat", "burner": "oven", "vessel": "dish"})");
	CHECK(seen(*l, "oven").place == "under");
	CHECK(seen(*l, "dish").col == dish.col);
	CHECK(seen(*l, "dish").row == dish.row);
}
