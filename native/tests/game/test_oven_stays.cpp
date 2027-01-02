// (Stage 1863, GAME_SPEC §13.18 "An instrument stays on its own squares") what is put onto a drying oven goes to it, as onto a
// balance: the oven was taken across the bench to the dish, and back as the dish was taken off.
#include "pupil.hpp"

#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> opened() {
	const std::string text = pupil::read("data/benches/separate.json");
	std::string why;
	auto l = lab::Lab::open(text, why);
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

TEST_CASE("oven: by the hand at a person's pace, the dish picked up and the oven clicked, and the dish taken out again, the oven keeps its squares in every frame (Stage 1863)") {
	// (main: `heat` without `onto`, so the oven goes to the dish, gliding since Stage 1803: nothing changes at once, and it moves.
	// An oven under a dish is said to be on its own squares wherever the dish is: what fails there is that the dish is not on them)
	const std::string tutorial = R"({"format": "chem-tutorial/1", "title": "Into the oven and out", "bench": "../benches/separate.json", "steps": [
		{"title": "In", "text": "Pick up the dish and click the oven.", "checks": [{"text": "in the oven", "when": {"item": "oven", "under": "dish"}}], "play": [{"drag": ["item:dish", "item:oven"]}]},
		{"title": "Out", "text": "Pick up the dish and click a free square.", "checks": [{"text": "out of the oven", "when": {"not": {"item": "oven", "under": "dish"}}}], "play": [{"drag": ["item:dish", "square:33,22"]}]}]})";
	std::string why;
	auto p = lab::Pupil::open(pupil::read("data/benches/separate.json"), tutorial, true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	const lab::ItemView stood = seen(p->ui->lab(), "oven"), dish = seen(p->ui->lab(), "dish");
	REQUIRE(stood.place == "bench");
	int frames = 0, in = 0, moved = 0, dish_off = 0;
	std::string first;
	p->on_frame = [&](double seconds) {
		p->ui->frame(seconds);
		++frames;
		const lab::ItemView oven = seen(p->ui->lab(), "oven"), held = seen(p->ui->lab(), "dish");
		const bool has = oven.place == "under";
		in += has ? 1 : 0;
		if (oven.col != stood.col || oven.row != stood.row) {
			++moved;
			first = first.empty() ? "frame " + std::to_string(frames) + ", " + oven.place + ": at " + std::to_string(oven.col) + "," + std::to_string(oven.row) : first;
		}
		if (has && (held.col != stood.col + (stood.w - dish.w) / 2 || held.row + held.h != stood.row + stood.h)) {
			++dish_off;
		}
	};
	const bool done = lab::play_as_person(*p, 120.0, why);
	CHECK_MESSAGE(done, why);
	MESSAGE(frames << " frames, the dish in the oven in " << in << " of them; the oven off its squares in " << moved << ", the dish off the oven in " << dish_off);
	CHECK(in > 0);
	CHECK_MESSAGE(moved == 0, first);
	CHECK(dish_off == 0);
	CHECK(seen(p->ui->lab(), "oven").place == "bench");
	const lab::ItemView out = seen(p->ui->lab(), "dish");
	CHECK(out.place == "bench");
	CHECK(out.col + out.w <= stood.col);
}
