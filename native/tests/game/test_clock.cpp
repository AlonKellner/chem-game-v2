// The clock (Stage 115; GAME_SPEC §3, §13.1): the lab's time in ticks of 1/60 us, each step adding its own length; at
// 1x and faster a step is 1/60 s, slower the speed's share of it; what is timed is timed by the clock. The screen's
// speed a slider from a millionth to a million times real time; a hand at work keeps the clock at 1x at most.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> bench(const char *name = "data/benches/demo.json") {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(read(name), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &i : v.items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return v.items.front();
}

constexpr int64_t T = lab::STEP_TICKS;

} // namespace

TEST_CASE("clock: a step of 1/60 s is a million ticks; a shorter step adds its own; saved and loaded, the clock and the digest are as they were, and a lab of whole sixtieths saves as before (Stage 115)") {
	auto l = bench();
	std::string why;
	CHECK(l->ticks() == 0);
	CHECK(l->step_ticks() == T);
	const std::string whole = l->save();
	CHECK(whole.find("\"ticks\"") == std::string::npos); // (no clock of its own in the save while it is the steps')
	REQUIRE(l->advance(10, why));
	CHECK(l->ticks() == 10 * T);
	CHECK(l->view().ticks == 10 * T);
	l->set_step_ticks(1000); // a thousandth of the speed
	REQUIRE(l->advance(5, why));
	CHECK(l->step() == 15);
	CHECK(l->ticks() == 10 * T + 5000);
	const std::string saved = l->save();
	std::unique_ptr<lab::Lab> again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->ticks() == l->ticks());
	CHECK(again->digest() == l->digest());
	// a step's length is no state: the loaded lab steps at 1/60 s until told; the two again alike at the same steps (what
	// a process keeps of its own, a conduction's factor, is kept for the step's length it was for)
	again->set_step_ticks(1000);
	REQUIRE(l->advance(3, why));
	REQUIRE(again->advance(3, why));
	CHECK(again->digest() == l->digest());
	// another lab at the same step whose clock is the steps' is not the same lab
	auto other = bench();
	REQUIRE(other->advance(18, why));
	CHECK(other->digest() != l->digest());
}

TEST_CASE("clock: slowed a thousandfold, a timer runs down by the clock, a wait is its seconds of the clock, a logger writes on the clock's whole seconds and a notice part holds its seconds (Stage 115)") {
	auto l = bench();
	std::string why;
	l->set_step_ticks(T / 1000); // each step 1/60 ms
	must(*l, R"({"do": "part", "kind": "timer", "at": [0, 0]})");
	must(*l, R"({"do": "set", "part": "timer1", "seconds": 0.01})");
	CHECK(item(l->view(), "timer1").part.preset == 600000); // 0.01 s, to the tick
	must(*l, R"({"do": "wait", "seconds": 0.005})"); // 300 steps
	CHECK(l->step() == 300);
	CHECK(l->ticks() == 300000);
	CHECK(item(l->view(), "timer1").part.left == 300000);
	CHECK_FALSE(item(l->view(), "timer1").part.out);
	must(*l, R"({"do": "wait", "seconds": 0.005})");
	CHECK(item(l->view(), "timer1").part.left == 0);
	CHECK(item(l->view(), "timer1").part.out);
	// a logger every second writes once a second of the clock, however many steps that is: at the step that reaches it
	l->set_step_ticks(T / 4);
	must(*l, R"({"do": "log", "item": "flask", "what": "celsius", "every": 1, "label": "T"})");
	must(*l, R"({"do": "wait", "seconds": 3})");
	int logged = 0;
	for (const lab::NoteEntry &e : l->view().notebook) {
		if (e.label == "T") {
			CHECK(e.ticks % static_cast<int64_t>(lab::TICKS_PER_SECOND) < T / 4);
			++logged;
		}
	}
	CHECK(logged == 3);
	// a notice part that hears of the timer's end holds two seconds of the clock: 480 steps of a quarter-sixtieth
	must(*l, R"({"do": "part", "kind": "notice", "at": [1, 0]})");
	must(*l, R"({"do": "set", "part": "notice1", "level": "detail", "item": "timer1", "seconds": 2})");
	CHECK(item(l->view(), "notice1").part.hold == 2 * static_cast<int64_t>(lab::TICKS_PER_SECOND));
	must(*l, R"({"do": "reset", "timer": "timer1"})");
	must(*l, R"({"do": "wait", "seconds": 0.02})"); // five steps: the timer at zero in the third, heard in the fourth
	CHECK(item(l->view(), "notice1").part.out);
	REQUIRE(l->advance(470, why));
	CHECK(item(l->view(), "notice1").part.out);
	REQUIRE(l->advance(20, why));
	CHECK_FALSE(item(l->view(), "notice1").part.out);
}

namespace {

void press(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(ui, what, x, y), what);
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
}

std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	ui->frame(1.0 / 60.0);
	return ui;
}

} // namespace

TEST_CASE("clock: the speed's slider: its stops and its places from a millionth to a million, a frame's steps at each, and the time shown (Stage 115)") {
	std::unique_ptr<lab::Ui> ui = screen();
	for (const double s : { 1e-6, 1e-3, 1.0, 10.0, 60.0, 600.0, 1e6 }) {
		press(*ui, "speed:" + std::to_string(s));
		CHECK(ui->speed() == s);
	}
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	REQUIRE(reach::locate(*ui, "speed:1e-06", x0, y0));
	REQUIRE(reach::locate(*ui, "speed:1e+06", x1, y1));
	CHECK(x1 - x0 > 290.0f);
	// a place between the stops: its speed to two figures, each place faster than the one before
	double last = 0.0;
	for (int k = 1; k < 60; ++k) {
		const float x = x0 + (x1 - x0) * static_cast<float>(k) / 60.0f;
		ui->pointer(x, y0, true);
		ui->pointer(x, y0, false);
		CHECK(ui->speed() > last);
		last = ui->speed();
	}
	// dragged: the speed follows the pointer
	ui->pointer(x0, y0, true);
	ui->pointer((x0 + x1) / 2.0f, y0, true);
	CHECK(ui->speed() == 1.0);
	ui->pointer((x0 + x1) / 2.0f, y0, false);
	// a frame of a sixtieth of a second: one step of a sixtieth at 1x; at a thousandth, one step of a thousandth of it
	const int64_t at = ui->lab().ticks();
	ui->frame(1.0 / 60.0);
	CHECK(ui->lab().ticks() == at + T);
	press(*ui, "speed:0.001");
	for (int f = 0; f < 10; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(ui->lab().ticks() == at + T + 10 * (T / 1000));
	// at 600x, ten seconds a frame (Stage 117: in whole guided steps, at most ten seconds each, so at most one past them)
	press(*ui, "speed:600");
	const int64_t fast = ui->lab().ticks();
	ui->frame(1.0 / 60.0);
	CHECK(ui->lab().ticks() >= fast + 600 * T);
	CHECK(ui->lab().ticks() < fast + 1200 * T);
}

TEST_CASE("clock: a pour by hand keeps the clock at real time at most, at any speed chosen; let go, the speed is the one chosen (Stage 115)") {
	std::unique_ptr<lab::Ui> ui = screen();
	const auto at = [&](const std::string &what, float &x, float &y) { REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what); };
	float x = 0, y = 0, tx = 0, ty = 0;
	// the flask and the acid's bottle on the bench, the bottle picked up and carried over the flask
	for (const auto &[what, to] : { std::pair<const char *, const char *>{ "item:flask", "square:11,8" }, { "item:acid", "square:4,8" } }) {
		at(what, x, y);
		at(to, tx, ty);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		ui->pointer(tx, ty, false);
		ui->pointer(tx, ty, true);
		ui->pointer(tx, ty, false);
		ui->frame(1.0 / 60.0);
	}
	press(*ui, "speed:600");
	at("item:acid", x, y);
	at("item:flask", tx, ty);
	ui->pointer(x, y, true); // picked up
	ui->pointer(x, y, false);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(x + (tx - x) * static_cast<float>(k) / 20.0f, y + (ty - y) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(tx, ty, true); // held over the flask: pouring by hand
	// a sixtieth of a second a frame: 1x, not 600x. (Stage 172: at a hand's pace the acid runs within these two seconds,
	// where it had not yet reached the lip; while it runs the lab's own steps are shorter than a frame's span and
	// taken whole, so a frame holds a little under or over its sixtieth and the frames together what they span.)
	const int64_t P = static_cast<int64_t>(lab::HAND_POUR_PACE); // (a hand's pour: the clock of a hand at 1x, times its pace)
	const int64_t began = ui->lab().ticks();
	bool ran = false;
	for (int f = 0; f < 120; ++f) {
		const int64_t before = ui->lab().ticks();
		ui->frame(1.0 / 60.0);
		const int64_t took = ui->lab().ticks() - before;
		for (const lab::ItemView &v : ui->lab().view().items) {
			ran = ran || (v.id == "acid" && v.pours_ml_s > 0.0);
		}
		if (!ran) {
			CHECK(took == P * T); // (Stage 1673; the user, 2026-12-27, play note 8: "pouring should be twice as fast in all aspects")
		}
		CHECK(took <= 2 * P * T);
	}
	CHECK(ran);
	CHECK(ui->lab().ticks() - began >= 119 * P * T);
	CHECK(ui->lab().ticks() - began <= 121 * P * T);
	CHECK(ui->speed() == 600.0); // what was chosen stays chosen
	ui->pointer(tx, ty, false); // let go: it turns back upright, then is in the hand again
	for (int f = 0; f < 240; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const int64_t before = ui->lab().ticks();
	ui->frame(1.0 / 60.0);
	CHECK(ui->lab().ticks() - before >= 600 * T); // (Stage 117: in whole guided steps of at most ten seconds)
	CHECK(ui->lab().ticks() - before < 1200 * T);
}
