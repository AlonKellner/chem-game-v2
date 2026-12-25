// (Stage 1329, GAME_SPEC §13.25) Putting a vessel into the hood and taking it out again, at a person's pace: the
// player picks the beaker up, carries it across the bench and sets it down inside the hood, a frame at a time. What it
// gives off stops reaching the room from the moment it is standing there, and begins again when it is carried out.
// q1334's part C1 asks that the player know by where it stands, so the hood is on the screen to be found by name.
#include "lab/lab.hpp"
#include "lab/verify.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

using json = nlohmann::json;

namespace {

constexpr double FRAME = 1.0 / 60.0;

std::unique_ptr<lab::Pupil> bench_with_beaker(int col) {
	const json beaker = { { "id", "beaker" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 },
		{ "wall", "glass" }, { "wall_g", 40 }, { "at", { col, 10 } },
		{ "contents", { { "water", { { "g", 200 } } }, { "ammonia_aq", { { "mol", 2.0 } } } } } };
	const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } },
		{ "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", json::array({ beaker }) } };
	const json never = { { { "text", "never" }, { "when", { { "item", "beaker" }, { "submitted", true } } } } };
	const json step = { { "title", "A step" }, { "text", "The step's text." }, { "checks", never }, { "play", json::array() } };
	std::string why;
	std::unique_ptr<lab::Pupil> p = lab::Pupil::open(bench.dump(), json{ { "format", "chem-tutorial/1" }, { "steps", { step } } }.dump(), false, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	p->ui->set_strict(false);
	return p;
}

double room_ammonia(const lab::Pupil &p) {
	const auto &air = p.ui->lab().view().air_mol;
	return air.count("ammonia") != 0 ? air.at("ammonia") : 0.0;
}

double hood_ammonia(const lab::Pupil &p) {
	const auto &air = p.ui->lab().view().hood_mol;
	return air.count("ammonia") != 0 ? air.at("ammonia") : 0.0;
}

// the hand takes the beaker and walks it to (x, y), a frame at a time, then sets it down
void carry_to(lab::Pupil &p, float to_x, float to_y) {
	float x = 0, y = 0;
	REQUIRE(p.ui->locate("item:beaker", x, y));
	p.ui->pointer(x, y, true, 0);
	p.ui->pointer(x, y, false, 0); // (a click picks it up, Stage 27)
	p.frame(FRAME);
	for (int k = 1; k <= 30; ++k) { // a half-second walk across the bench, the hand moving each frame
		const float t = static_cast<float>(k) / 30.0f;
		p.ui->pointer(x + (to_x - x) * t, y + (to_y - y) * t, false, 0);
		p.frame(FRAME);
	}
	p.ui->pointer(to_x, to_y, true, 0);
	p.ui->pointer(to_x, to_y, false, 0); // (a click puts it down where the hand is)
	p.frame(FRAME);
}

} // namespace

TEST_CASE("the hood: the player finds it on the screen, around the cells it stands over (Stage 1329)") {
	const std::unique_ptr<lab::Pupil> p = bench_with_beaker(2);
	float x = 0, y = 0;
	REQUIRE(p->ui->locate("hood", x, y)); // it is drawn, and found by name as everything on the screen is
	// it is over the right of the bench, past where the beaker stands
	float bx = 0, by = 0;
	REQUIRE(p->ui->locate("item:beaker", bx, by));
	CHECK(x > bx);
}

TEST_CASE("the hood: carried in, what a beaker gives off stops reaching the room; carried out, it begins again (Stage 1329)") {
	const std::unique_ptr<lab::Pupil> p = bench_with_beaker(2);
	REQUIRE(p->ui->lab().view().hood_from >= 0);

	// standing in the room, it fouls the room's air
	for (int k = 0; k < 600; ++k) {
		p->frame(FRAME);
	}
	const double room_before = room_ammonia(*p);
	CHECK(room_before > 0.0);

	// carried into the hood and set down there
	float hx = 0, hy = 0;
	REQUIRE(p->ui->locate("hood", hx, hy));
	carry_to(*p, hx, hy);
	const lab::ItemView *beaker = nullptr;
	for (const lab::ItemView &v : p->ui->lab().view().items) {
		if (v.id == "beaker") {
			beaker = &v;
		}
	}
	REQUIRE(beaker != nullptr);
	float px = 0, py = 0;
	p->ui->locate("item:beaker", px, py);
	MESSAGE("what the screen says of the carry: \"" << p->ui->message() << "\"");
	MESSAGE("the hood is at " << hx << ", " << hy << " (cols " << p->ui->lab().view().hood_from << " to "
							  << p->ui->lab().view().hood_to << " of " << p->ui->lab().view().cols << ", " << p->ui->lab().view().rows
							  << " rows); the beaker is at col " << beaker->col << " row " << beaker->row << ", on screen " << px
							  << ", " << py << ", " << beaker->w << " squares wide");
	CHECK(beaker->col >= p->ui->lab().view().hood_from); // it is standing inside it now

	const double room_at_entry = room_ammonia(*p), hood_at_entry = hood_ammonia(*p);
	for (int k = 0; k < 600; ++k) {
		p->frame(FRAME);
	}
	// the room gains little or nothing more while it stands in the hood (what is already in the room leaves by the
	// vent, so the room may even fall); the hood's own air is where it goes
	CHECK(room_ammonia(*p) <= room_at_entry * 1.02);
	CHECK(hood_ammonia(*p) > hood_at_entry);

	// carried out again, and the room begins to gain once more
	const double room_out = room_ammonia(*p);
	float bx = 0, by = 0;
	REQUIRE(p->ui->locate("item:beaker", bx, by));
	carry_to(*p, bx - 20.0f * static_cast<float>(p->ui->lab().view().hood_from), by);
	for (const lab::ItemView &v : p->ui->lab().view().items) {
		if (v.id == "beaker") {
			beaker = &v;
		}
	}
	CHECK(beaker->col < p->ui->lab().view().hood_from);
	const double room_back = room_ammonia(*p);
	for (int k = 0; k < 600; ++k) {
		p->frame(FRAME);
	}
	MESSAGE("the room held ", room_before, " mol, ", room_out, " leaving the hood, ", room_ammonia(*p), " back outside it");
	CHECK(room_ammonia(*p) > room_back);
}

TEST_CASE("the hood: a burner carried into it sends its burnt gas up the duct, and out of it into the room (Stage 1329)") {
	// a burner's zone reaches the air by its place, not through any vessel's mouth: it is the path q1334's part D
	// names first, and carrying the burner is what proves the rule is asked again and not only at the bench's opening
	const json burner = { { "id", "burner" }, { "kind", "burner" }, { "at", { 2, 10 } }, { "on", true }, { "celsius", 20 }, { "conductance", 20.0 } };
	const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } },
		{ "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", json::array({ burner }) } };
	const json never = { { { "text", "never" }, { "when", { { "item", "burner" }, { "submitted", true } } } } };
	const json step = { { "title", "A step" }, { "text", "The step's text." }, { "checks", never }, { "play", json::array() } };
	std::string why;
	const std::unique_ptr<lab::Pupil> p = lab::Pupil::open(bench.dump(), json{ { "format", "chem-tutorial/1" }, { "steps", { step } } }.dump(), false, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	p->ui->set_strict(false);
	REQUIRE(p->ui->lab().view().hood_from >= 0);

	const auto room_co2 = [&] {
		const auto &air = p->ui->lab().view().air_mol;
		return air.count("carbon_dioxide") != 0 ? air.at("carbon_dioxide") : 0.0;
	};
	const auto hood_co2 = [&] {
		const auto &air = p->ui->lab().view().hood_mol;
		return air.count("carbon_dioxide") != 0 ? air.at("carbon_dioxide") : 0.0;
	};

	for (int k = 0; k < 600; ++k) { // burning in the room: the room takes what it makes
		p->frame(FRAME);
	}
	const double room_before = room_co2();
	CHECK(room_before > 0.0);

	float hx = 0, hy = 0;
	REQUIRE(p->ui->locate("hood", hx, hy));
	carry_to(*p, hx, hy);
	const double room_at_entry = room_co2(), hood_at_entry = hood_co2();
	for (int k = 0; k < 600; ++k) {
		p->frame(FRAME);
	}
	MESSAGE("the room held ", room_before, " mol before, ", room_at_entry, " on entry, ", room_co2(), " after; the hood ", hood_co2());
	CHECK(hood_co2() > hood_at_entry); // its burnt gas is in the hood now
	CHECK(room_co2() <= room_at_entry * 1.02); // and the room gains no more of it
}

TEST_CASE("the hood: a vessel MOVED into it gives off into the hood, and moved out into the room again (Stage 1329)") {
	// The same rule as the carry above, asked of the lab alone. A drag ends in this one command, so this case tests
	// what the rule does and the carry above tests that a hand can reach it: when the screen's drag was leaving the
	// beaker in the hand, this case is what said whether the fault was the screen's or the hood's.
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
		"items": [{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 120,
		 "at": [2, 10], "contents": {"water": {"g": 200}, "ammonia_aq": {"mol": 2.0}}}]})",
			why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(l->view().hood_from >= 0);
	const auto room = [&] {
		const auto &air = l->view().air_mol;
		return air.count("ammonia") != 0 ? air.at("ammonia") : 0.0;
	};
	const auto in_hood = [&] {
		const auto &air = l->view().hood_mol;
		return air.count("ammonia") != 0 ? air.at("ammonia") : 0.0;
	};
	const auto run = [&](double seconds) {
		REQUIRE_MESSAGE(l->advance(static_cast<int64_t>(seconds * 60.0), why), why);
	};

	run(300.0); // in the room: the air fouls
	const double fouled = room();
	CHECK(fouled > 0.0);

	// moved inside the hood, by the one command a drag ends in
	REQUIRE_MESSAGE(l->command(json{ { "do", "place" }, { "item", "beaker" }, { "at", json::array({ 40, 10 }) } }.dump(), why), why);
	const double room_at_entry = room(), hood_at_entry = in_hood();
	run(300.0);
	MESSAGE("in the room " << room_at_entry << " -> " << room() << " mol; in the hood " << hood_at_entry << " -> " << in_hood());
	CHECK(in_hood() > hood_at_entry); // what it gives off now goes into the hood
	CHECK(room() <= room_at_entry * 1.02); // and the room gains little or nothing (its own vent takes what it had)

	// and out again: the room begins to gain once more
	REQUIRE_MESSAGE(l->command(json{ { "do", "place" }, { "item", "beaker" }, { "at", json::array({ 2, 10 }) } }.dump(), why), why);
	const double room_out = room();
	run(300.0);
	CHECK(room() > room_out);
}
