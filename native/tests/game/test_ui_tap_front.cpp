// (Stage 1386, GAME_SPEC §13 water tap, seen from the front; docs/TDD_1386_TAP_FACING.md) a person's hand at the tap that
// faces them: what is drawn is what a press takes (the inbox's q1399; session Screen's four tests): a vessel dropped under
// it stands there; what is carried over the vessel under it pairs with that vessel, not the tap; the vessel in front of its
// pillar takes a press, the tap is taken by its pillar where nothing is in front of it; its tap opened by hand turns and
// runs over frames, never at once (SM1)
#include "lab/conditions.hpp"
#include "lab/hand.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

using nlohmann::json;

namespace {

json vessel(const std::string &id, double ml, int col, int row, double water_g = 0.0) {
	json v = { { "id", id }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", ml }, { "wall", "glass" }, { "wall_g", ml >= 1000 ? 350 : 100 }, { "at", { col, row } } };
	if (water_g > 0.0) {
		v["contents"] = { { "water", { { "g", water_g } } } };
	}
	return v;
}

// the user's tap bench's way: its tap at [16, 12] as a bench from before has it (its spout at column 22)
struct Bench {
	std::unique_ptr<lab::Ui> ui;
	lab::hand::Point at{ 960.0f, 1000.0f };
	uint32_t nth = 0;
	explicit Bench(json items) {
		items.push_back({ { "id", "water_tap" }, { "kind", "water_tap" }, { "at", { 16, 12 } } });
		const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", items } };
		std::string why;
		ui = lab::Ui::open(bench.dump(), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		frames(10);
	}
	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(lab::hand::FRAME_S);
		}
	}
	void go(float x, float y, bool down) { // a person's reach, a frame at a time
		for (const lab::hand::Point &p : lab::hand::reach(at, { x, y }, { 24.0f, 0.0, nth++ })) {
			ui->pointer(p.x, p.y, down);
			frames(1);
			at = p;
		}
	}
	void press(float x, float y, int mods = 0) {
		go(x, y, false);
		frames(8);
		ui->pointer(x, y, true, mods);
		frames(4);
		ui->pointer(x, y, false, mods);
		frames(8);
	}
	lab::ItemView item(const std::string &id) const {
		const lab::LabView view = ui->lab().view();
		const lab::ItemView *v = lab::item_of(view, id);
		REQUIRE_MESSAGE(v != nullptr, id);
		return *v;
	}
	lab::hand::Point where(const std::string &name) const {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(ui->locate(name, x, y), name);
		return { x, y };
	}
	float pillar_x() const { return where("item:water_tap").x; } // (its nozzle and its pillar at its middle)
	// a row's middle on the screen, found as a hand finds it: down the bench's left edge until the pointer names it
	float row_y(int row) const {
		const std::string tail = "," + std::to_string(row);
		float first = -1.0f, last = -1.0f;
		for (float y = 0.0f; y < 1080.0f; y += 1.0f) {
			const std::string n = ui->name_at(where("item:water_tap").x - 560.0f, y);
			if (n.rfind("square:", 0) == 0 && n.size() > tail.size() && n.compare(n.size() - tail.size(), tail.size(), tail) == 0) {
				first = first < 0.0f ? y : first;
				last = y;
			}
		}
		REQUIRE_MESSAGE(first >= 0.0f, "row " << row);
		return 0.5f * (first + last);
	}
};

} // namespace

TEST_CASE("tap facing: the vessel standing in its sink takes a press over its pillar; the pillar takes it where nothing stands before it (Stage 1386)") {
	Bench b({ vessel("beaker_250ml", 250, 21, 16) });
	REQUIRE(b.item("water_tap").col == 20);
	const float x = b.pillar_x();
	CHECK(x > b.where("item:beaker_250ml").x - 60.0f); // (its pillar is behind the beaker's body)
	const float on_beaker = b.where("item:beaker_250ml").y;
	CHECK(b.ui->name_at(x, on_beaker) == "item:beaker_250ml");
	const float between = b.row_y(15); // (under what hangs, over the beaker: the pillar alone)
	CHECK(b.ui->name_at(x, between) == "item:water_tap");
	// under the beaker's body as it is drawn (its glass at its own size, 11.75 px a cm), the pillar is seen again
	float below = on_beaker;
	while (below < 1080.0f && b.ui->name_at(x, below) == "item:beaker_250ml") {
		below += 1.0f;
	}
	below += 24.0f;
	CHECK(b.ui->name_at(x, below) == "item:water_tap");
	CHECK(b.ui->name_at(x - 40.0f, between) != "item:water_tap"); // (beside its pillar: the bench)
	// pressed there with the right button, the tap is chosen (Stage 27): its control is the tap's
	b.press(x, between, lab::Ui::ModRight);
	float vx = 0.0f, vy = 0.0f;
	CHECK(b.ui->locate("valve:water_tap@0.5", vx, vy));
}

TEST_CASE("tap facing: by the keys, a square of what hangs over the sink is the tap, the menu key chooses it, and the sink's square with a beaker in it is the beaker (Stage 1386, §13.18)") {
	Bench b({ vessel("beaker_250ml", 250, 21, 16) });
	b.ui->focus("square:21,13"); // (what hangs over the sink: its footprint's lower row)
	b.frames(4);
	CHECK(b.ui->focus_means() == "item:water_tap");
	b.ui->key(lab::Ui::KeyRight); // along it, the arrows' way
	b.frames(4);
	CHECK(b.ui->focused() == "square:22,13");
	CHECK(b.ui->focus_means() == "item:water_tap");
	b.ui->key(lab::Ui::KeyMenu); // the menu key: a right press at the focus, the tap chosen
	b.frames(8);
	float vx = 0.0f, vy = 0.0f;
	CHECK(b.ui->locate("valve:water_tap@0.5", vx, vy));
	b.ui->focus("square:22,18"); // (in the sink, on the beaker)
	b.frames(4);
	CHECK(b.ui->focus_means() == "item:beaker_250ml");
}

TEST_CASE("tap facing: a beaker carried at a person's pace, held down, onto the squares under the tap stands there and is filled from it (Stage 1386)") {
	Bench b({ vessel("beaker_1000ml", 1000, 6, 16) });
	const lab::hand::Point from = b.where("item:beaker_1000ml");
	b.go(from.x, from.y, false);
	b.frames(8);
	b.ui->pointer(b.at.x, b.at.y, true); // pressed on the beaker
	b.frames(6);
	b.go(b.pillar_x(), b.row_y(19), true); // carried under the tap's nozzle, held down
	b.frames(8);
	b.ui->pointer(b.at.x, b.at.y, false); // let go there
	b.frames(30);
	const lab::ItemView v = b.item("beaker_1000ml");
	CAPTURE(b.ui->message());
	CHECK(v.place == "bench");
	CHECK(v.col <= 22);
	CHECK(v.col + v.w > 22);
	CHECK(b.item("water_tap").runs_into == "beaker_1000ml");
}

TEST_CASE("tap facing: water carried over the beaker under the tap, at its pillar, is offered to that beaker and poured into it (Stage 1386)") {
	Bench b({ vessel("beaker_250ml", 250, 21, 16), vessel("water", 250, 40, 16, 40.0) });
	const lab::hand::Point from = b.where("item:water");
	b.press(from.x, from.y); // taken in hand
	const float x = b.pillar_x(), y = b.where("item:beaker_250ml").y - 20.0f;
	b.go(x, y, false); // over the beaker, where the pillar stands behind it
	b.frames(40);
	float px = 0.0f, py = 0.0f;
	REQUIRE_MESSAGE(b.ui->locate("panel:pour", px, py), "nothing offered: " << b.ui->message());
	b.press(px, py);
	b.frames(600);
	CHECK(b.item("beaker_250ml").liquid_ml > 30.0);
	CHECK(b.item("water_tap").cap == 0.0); // (the tap was never what it paired with)
}

TEST_CASE("tap facing: its tap opened by a person's hand on its control turns and runs over frames, never at once, and shut stops over frames (Stage 1386, SM1)") {
	Bench b({ vessel("beaker_1000ml", 1000, 20, 16) });
	REQUIRE(b.item("water_tap").runs_into == "beaker_1000ml");
	b.press(b.pillar_x(), b.row_y(15), lab::Ui::ModRight); // the tap chosen by its pillar
	const lab::hand::Point shut = b.where("valve:water_tap@0"), open = b.where("valve:water_tap@1");
	b.go(shut.x, shut.y, false);
	b.frames(8);
	b.ui->pointer(shut.x, shut.y, true);
	double last_cap = b.item("water_tap").cap, last_ml = b.item("beaker_1000ml").liquid_ml, most_turn = 0.0, most_fill = 0.0;
	const auto watch = [&] {
		const double cap = b.item("water_tap").cap, ml = b.item("beaker_1000ml").liquid_ml;
		most_turn = std::max(most_turn, std::fabs(cap - last_cap));
		most_fill = std::max(most_fill, ml - last_ml);
		last_cap = cap;
		last_ml = ml;
	};
	for (const lab::hand::Point &p : lab::hand::reach(shut, open, { 24.0f, 0.0, 7 })) { // dragged open, a frame at a time
		b.ui->pointer(p.x, p.y, true);
		b.frames(1);
		watch();
	}
	b.ui->pointer(open.x, open.y, false);
	for (int k = 0; k < 120; ++k) {
		b.frames(1);
		watch();
	}
	CHECK(b.item("water_tap").cap > 0.9);
	CHECK(b.item("beaker_1000ml").liquid_ml > 50.0);
	CHECK(most_turn < 0.25); // (its lever turns as the hand drags it)
	CHECK(most_fill < 100.0 * lab::hand::FRAME_S * 1.5); // (its water comes at its flow, never at once)
}
