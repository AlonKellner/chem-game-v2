// The gas syringe (GAME_SPEC §13, Stage 79): a graduated glass barrel whose plunger is a piston (chem/world.hpp), held
// by a hand toward a volume on its scale with at most a hand's force, or free; its nozzle capped, on a vessel's mouth,
// or joined to another syringe's by a tube; read by its scale and its pressure; saved and loaded, it goes on as it was.
#include "lab/glassware.hpp"
#include "lab/instruments.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

void no(lab::Lab &l, const std::string &c) {
	std::string why;
	CHECK_MESSAGE(!l.command(c, why), c);
}

lab::ItemView item(lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}

std::string syringe(const std::string &id, int col, double ml, bool capped, const std::string &contents = "") {
	return R"({"id": ")" + id + R"(", "at": [)" + std::to_string(col) + R"(, 4], "kind": "vessel", "volume_ml": 100, "wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": )" +
		   std::to_string(ml) + (capped ? R"(, "capped": true)" : "") + (contents.empty() ? "" : R"(, "contents": )" + contents) + "}";
}

std::string bench(const std::string &items) {
	return R"({"format": "chem-bench/2", "room": {"celsius": 25, "air_mol": 1000}, "items": [)" + items + "]}";
}

std::string bench_file(const char *path) {
	std::ifstream f(std::string(CHEM_REPO_ROOT) + "/" + path);
	std::stringstream s;
	s << f.rdbuf();
	return s.str();
}

} // namespace

TEST_CASE("glassware: a gas syringe's plunger runs over its nominal volume from fully in, its bore a 120 mm scale's (Stage 79)") {
	const lab::glass::Vessel *g = lab::glass::find("gas_syringe", 100.0);
	REQUIRE(g != nullptr);
	CHECK(g->syringe);
	CHECK(g->plunger_area() == doctest::Approx(100.0 / 12.0).epsilon(1e-6));
	CHECK(g->volume_below(g->plunger_most) - g->volume_below(g->plunger_least) == doctest::Approx(100.0).epsilon(1e-6));
	CHECK(g->plunger_most - g->plunger_least == doctest::Approx(12.0).epsilon(1e-4));
	CHECK(g->plunger_most < g->height);
	MESSAGE("dead volume " << g->volume_below(g->plunger_least) << " mL, fully in at " << g->plunger_least << " cm");
	CHECK(g->volume_below(g->plunger_least) < 1.0);
}

TEST_CASE("syringe lab: a capped syringe of air held and pushed in: its pressure times its volume stands (Boyle); let go, it springs back to about where it was (Stage 79)") {
	auto l = open(bench(syringe("s", 4, 100.0, true)));
	const lab::ItemView start = item(*l, "s");
	CHECK(start.syringe);
	CHECK(start.sealed);
	CHECK(start.plunger_ml == doctest::Approx(100.0).epsilon(1e-9));
	const lab::glass::Vessel *g = lab::glass::find("gas_syringe", 100.0);
	const double dead = g->volume_below(g->plunger_least);
	ok(*l, R"({"do": "plunger", "item": "s", "ml": 60})");
	ok(*l, R"({"do": "wait", "seconds": 60})");
	const lab::ItemView pushed = item(*l, "s");
	CHECK(pushed.plunger_held);
	CHECK(pushed.plunger_ml == doctest::Approx(60.0).epsilon(1e-6));
	CHECK(pushed.read_ml.has_value());
	CHECK(*pushed.read_ml == doctest::Approx(60.0));
	// its gas's volume is its scale's and the dead volume under it
	CHECK(pushed.pressure_kpa * (60.0 + dead) == doctest::Approx(start.pressure_kpa * (100.0 + dead)).epsilon(1e-3));
	CHECK(pushed.plunger_force_n < 0.0);
	MESSAGE("60 mL: " << pushed.pressure_kpa << " kPa, the hand " << -pushed.plunger_force_n << " N");
	ok(*l, R"({"do": "plunger", "item": "s", "free": true})");
	ok(*l, R"({"do": "wait", "seconds": 30})");
	const lab::ItemView back = item(*l, "s");
	CHECK_FALSE(back.plunger_held);
	CHECK(back.plunger_force_n == 0.0);
	CHECK(back.plunger_ml > 97.0);
	CHECK(back.plunger_ml <= 100.0);
	MESSAGE("let go: " << back.plunger_ml << " mL");
}

TEST_CASE("syringe lab: a hand pushes with at most its force: held toward nothing, the capped syringe stops where its air holds the hand (Stage 79)") {
	auto l = open(bench(syringe("s", 4, 100.0, true)));
	ok(*l, R"({"do": "plunger", "item": "s", "ml": 0})");
	ok(*l, R"({"do": "wait", "seconds": 60})");
	const lab::ItemView v = item(*l, "s");
	CHECK(lab::instruments::hand_force() == 79.8); // a thumb's average maximum on a plunger (Astin 1999, by Vo et al. 2016)
	CHECK(-v.plunger_force_n == doctest::Approx(lab::instruments::hand_force()));
	CHECK(v.plunger_ml > 45.0);
	CHECK(v.plunger_ml < 60.0);
	MESSAGE("the hand's most: " << v.plunger_ml << " mL at " << v.pressure_kpa << " kPa");
}

TEST_CASE("syringe lab: an open syringe's plunger moves as the hand takes it, its air in and out at the room's pressure; capped, uncapped, refused where it is no syringe (Stage 79)") {
	auto l = open(bench(syringe("s", 4, 20.0, false) + "," +
						R"({"id": "beaker", "at": [12, 4], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80})"));
	CHECK_FALSE(item(*l, "s").sealed);
	ok(*l, R"({"do": "plunger", "item": "s", "ml": 80})");
	ok(*l, R"({"do": "wait", "seconds": 10})");
	CHECK(item(*l, "s").plunger_ml == doctest::Approx(80.0).epsilon(1e-6));
	CHECK(item(*l, "s").pressure_kpa == doctest::Approx(101.325).epsilon(1e-6));
	ok(*l, R"({"do": "cap", "item": "s", "to": 0})");
	CHECK(item(*l, "s").sealed);
	ok(*l, R"({"do": "cap", "item": "s", "to": 1})");
	CHECK_FALSE(item(*l, "s").sealed);
	no(*l, R"({"do": "plunger", "item": "beaker", "ml": 10})");
	no(*l, R"({"do": "plunger", "item": "s", "ml": 120})");
	no(*l, R"({"do": "tube", "item": "s", "to": "s"})");
	no(*l, R"({"do": "tube", "item": "s", "to": "beaker"})");
}

TEST_CASE("syringe lab: two syringes of air joined by a tube: one pushed in, the other moves out with it, a little short; untubed, each its own (Stage 79)") {
	auto l = open(bench(syringe("one", 4, 50.0, false) + "," + syringe("two", 10, 50.0, false)));
	ok(*l, R"({"do": "tube", "item": "one", "to": "two"})");
	CHECK(item(*l, "one").sealed);
	CHECK(item(*l, "one").tube >= 0);
	ok(*l, R"({"do": "plunger", "item": "one", "ml": 20})");
	ok(*l, R"({"do": "wait", "seconds": 90})"); // (the push's heat gone back to the room)
	const double one = item(*l, "one").plunger_ml, two = item(*l, "two").plunger_ml;
	MESSAGE("one at " << one << " mL, two at " << two << " mL");
	CHECK(one == doctest::Approx(20.0).epsilon(1e-6));
	// together they hold their air as it was, within what friction lets their pressure stand off the room's (each
	// plunger holds 1 N on its bore: about 1.2 %; the push's heat first moved the other out, and friction holds it)
	const lab::glass::Vessel *g = lab::glass::find("gas_syringe", 100.0);
	const double band = g->plunger_friction / (g->plunger_area() * 1e-4) / 101325.0;
	CHECK(std::fabs(one + two - 100.0) <= (100.0 + 2.0 * g->volume_below(g->plunger_least)) * band * 1.2); // (at rest it stands at the band's edge)
	CHECK(two > 75.0);
	ok(*l, R"({"do": "untube", "item": "two"})");
	CHECK_FALSE(item(*l, "one").sealed);
	CHECK(item(*l, "one").tube == -1);
}

TEST_CASE("syringe lab: two syringes of water joined by a tube: one pushed in, its water runs into the other, which moves out as far (Stage 79)") {
	const std::string water = R"({"water": {"g": 49.5}})";
	auto l = open(bench(syringe("one", 4, 50.0, false, water) + "," + syringe("two", 10, 50.0, false, water)));
	ok(*l, R"({"do": "tube", "item": "one", "to": "two"})");
	ok(*l, R"({"do": "wait", "seconds": 5})");
	const double one0 = item(*l, "one").plunger_ml, two0 = item(*l, "two").plunger_ml;
	ok(*l, R"({"do": "plunger", "item": "one", "ml": 30})");
	ok(*l, R"({"do": "wait", "seconds": 10})");
	const lab::ItemView one = item(*l, "one"), two = item(*l, "two");
	MESSAGE("one " << one0 << " -> " << one.plunger_ml << " mL, two " << two0 << " -> " << two.plunger_ml << " mL; water in two " << two.liquid_ml << " mL");
	CHECK(one.plunger_ml == doctest::Approx(30.0).epsilon(1e-6));
	CHECK(two.plunger_ml - two0 == doctest::Approx(one0 - one.plunger_ml).epsilon(0.02));
	CHECK(two.liquid_ml > one.liquid_ml);
}

TEST_CASE("syringe lab: two syringes of water on a hose: pushed in or pulled out, the other follows as far either way; the push, which drives water into the hose's bore, takes all a hand has, the pull, which draws the hose's air first, less (Stage 79; Stage 98: the hose a real tube with the room's air in it)") {
	// (the hose's 3.8 mL of air gives next to nothing at these pressures: the other plunger moves as far, to 2 %)
	const auto run = [](int to, double &force, double &a, double &b) {
		auto l = open(bench_file("data/benches/syringes.json"));
		ok(*l, R"({"do": "wait", "seconds": 5})");
		const double b0 = item(*l, "water_b").plunger_ml;
		ok(*l, R"({"do": "plunger", "item": "water_a", "ml": )" + std::to_string(to) + "}");
		std::string why;
		REQUIRE(l->advance(1, why));
		force = item(*l, "water_a").plunger_force_n;
		ok(*l, R"({"do": "wait", "seconds": 2})");
		a = item(*l, "water_a").plunger_ml;
		b = item(*l, "water_b").plunger_ml - b0;
	};
	double push = 0, pull = 0, pushed = 0, pulled = 0, in = 0, out = 0;
	run(30, push, pushed, in);
	run(50, pull, pulled, out);
	MESSAGE("in by 10 mL: " << push << " N, the other " << in << " mL; out by 10 mL: " << pull << " N, the other " << out << " mL");
	CHECK(push < 0.0);
	CHECK(pull > 0.0);
	CHECK(-push == doctest::Approx(79.8).epsilon(1e-6)); // a hand's most: water into 4 mm of bore, at once
	CHECK(pull < 0.6 * -push); // (Stage 79's tube, an edge with no volume, took the same force either way)
	CHECK(pushed == doctest::Approx(30.0).epsilon(1e-6));
	CHECK(pulled == doctest::Approx(50.0).epsilon(1e-6));
	CHECK(in == doctest::Approx(10.0).epsilon(0.02));
	CHECK(-out == doctest::Approx(10.0).epsilon(0.02));
}

TEST_CASE("syringe lab: a free syringe on a flask's mouth takes the gas the flask gives: one space, sealed, at the room's pressure; detached, its nozzle open (Stage 79)") {
	auto l = open(bench(syringe("s", 4, 0.0, false) + "," +
						R"({"id": "flask", "at": [12, 4], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 120, "celsius": 25})"));
	ok(*l, R"({"do": "attach", "item": "s", "to": "flask"})");
	CHECK(item(*l, "s").place == "on");
	CHECK(item(*l, "flask").sealed);
	no(*l, R"({"do": "cap", "item": "s", "to": 0})");
	// the flask warmed: its air expands into the syringe
	ok(*l, R"({"do": "wait", "seconds": 5})");
	const double before = item(*l, "s").plunger_ml;
	ok(*l, R"({"do": "detach", "item": "s"})");
	CHECK_FALSE(item(*l, "flask").sealed);
	CHECK_FALSE(item(*l, "s").sealed);
	CHECK(before >= 0.0);
}

TEST_CASE("syringe lab: saved and loaded, a held syringe goes on as it was, digest for digest (Stage 79)") {
	auto l = open(bench(syringe("one", 4, 50.0, false) + "," + syringe("two", 10, 50.0, false) + "," + syringe("s", 16, 80.0, true)));
	ok(*l, R"({"do": "tube", "item": "one", "to": "two"})");
	ok(*l, R"({"do": "plunger", "item": "one", "ml": 30})");
	ok(*l, R"({"do": "plunger", "item": "s", "ml": 60})");
	ok(*l, R"({"do": "wait", "seconds": 0.5})");
	std::string why;
	auto copy = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(copy != nullptr, why);
	CHECK(copy->digest() == l->digest());
	ok(*l, R"({"do": "wait", "seconds": 2})");
	ok(*copy, R"({"do": "wait", "seconds": 2})");
	CHECK(copy->digest() == l->digest());
	CHECK(item(*copy, "two").plunger_ml == doctest::Approx(item(*l, "two").plunger_ml).epsilon(1e-12));
	CHECK(item(*copy, "s").plunger_held);
}

TEST_CASE("syringe ui: the plunger's handle is a control on the bench: held and dragged down at a person's pace, the hand pushes the plunger toward it; let go, it is free (Stage 79)") {
	std::string why;
	auto ui = lab::Ui::open(bench(syringe("s", 6, 80.0, true)), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	const auto view = [&]() {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "s") {
				return v;
			}
		}
		FAIL("no syringe");
		return lab::ItemView{};
	};
	float hx = 0, hy = 0, tx = 0, ty = 0;
	REQUIRE(reach::locate(*ui, "plunger:s", hx, hy));
	REQUIRE(reach::locate(*ui, "plunger:s@50", tx, ty));
	CHECK(ty > hy); // in is down
	ui->pointer(hx, hy, false);
	ui->pointer(hx, hy, true);
	CHECK(view().plunger_held);
	// down to 50 mL over a second and a half, then held there for two
	for (int k = 1; k <= 90; ++k) {
		ui->pointer(hx, hy + (ty - hy) * static_cast<float>(k) / 90.0f, true);
		ui->frame(1.0 / 60.0);
	}
	for (int k = 0; k < 120; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const lab::ItemView held = view();
	CHECK(held.plunger_held);
	CHECK(held.plunger_ml == doctest::Approx(50.0).epsilon(0.02));
	CHECK(held.pressure_kpa > 140.0);
	ui->pointer(tx, ty, false);
	for (int k = 0; k < 120; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const lab::ItemView let = view();
	CHECK_FALSE(let.plunger_held);
	CHECK(let.plunger_ml > 75.0);
	MESSAGE("held at " << held.plunger_ml << " mL, " << held.pressure_kpa << " kPa; let go, back to " << let.plunger_ml << " mL");
	// the drawing's bodies: its plunger and its handle among them
	const lab::DrawList &d = ui->draw();
	(void)d;
}

TEST_CASE("syringe ui: pushed in and let go at a person's pace, the plunger is seen going back in every frame, and taken hold of on its way where it is seen (Stage 1892)") {
	std::string why;
	auto ui = lab::Ui::open(bench(syringe("s", 6, 80.0, true)), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	const auto view = [&]() {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "s") {
				return v;
			}
		}
		FAIL("no syringe");
		return lab::ItemView{};
	};
	namespace L = lab::optics_layout;
	const auto seen = [&]() { // (its plunger's top as it is drawn, px)
		const int b = lab::optics_part(ui->optics(), "s/plunger");
		REQUIRE(b >= 0);
		return ui->optics().table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4 + 1];
	};
	float hx = 0, hy = 0, tx = 0, ty = 0;
	REQUIRE(reach::locate(*ui, "plunger:s", hx, hy));
	REQUIRE(reach::locate(*ui, "plunger:s@50", tx, ty));
	ui->frame(1.0 / 120.0);
	const float grip = hy - seen(); // (the handle, under the plunger's top)
	ui->pointer(hx, hy, false);
	ui->pointer(hx, hy, true);
	float most_in = 0.0f, was = seen();
	for (int k = 1; k <= 180; ++k) { // (down to 50 mL in a second and a half, a hundred and twentieth of a second a frame)
		ui->pointer(hx, hy + (ty - hy) * static_cast<float>(k) / 180.0f, true);
		ui->frame(1.0 / 120.0);
		most_in = std::max(most_in, std::fabs(seen() - was));
		was = seen();
	}
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 120.0);
	}
	REQUIRE(view().plunger_held);
	const float in = seen();
	ui->pointer(tx, ty, false); // let go: its air flings it out
	float most = 0.0f;
	was = in;
	int frames = 0;
	double apart = 0.0;
	std::string each;
	while (frames < 120 && in - seen() < 0.6f * (in - (hy - grip))) {
		ui->frame(1.0 / 120.0);
		++frames;
		const float now = seen();
		each += " " + std::to_string(static_cast<int>(std::lround(was - now)));
		most = std::max(most, std::fabs(now - was));
		was = now;
		apart = view().plunger_ml;
	}
	MESSAGE("pushed in by at most " << most_in << " px a frame; let go, out by at most " << most << " px a frame of " << in - (hy - grip) << ":" << each << "; the lab's then at " << apart << " mL");
	CHECK(frames < 120);
	CHECK(most < 0.2f * (in - (hy - grip)));
	// and on its way, pressed where it is seen: held
	ui->pointer(hx, seen() + grip, false);
	ui->pointer(hx, seen() + grip, true);
	CHECK(view().plunger_held);
}

TEST_CASE("syringe lab: a plunger locked stays where the hand leaves it, held by its clamp; unlocked, it springs back (Stage 79)") {
	auto l = open(bench(syringe("s", 4, 100.0, true)));
	ok(*l, R"({"do": "plunger", "item": "s", "lock": true})");
	ok(*l, R"({"do": "plunger", "item": "s", "ml": 70})");
	ok(*l, R"({"do": "wait", "seconds": 10})");
	ok(*l, R"({"do": "plunger", "item": "s", "free": true})");
	ok(*l, R"({"do": "wait", "seconds": 20})");
	const lab::ItemView locked = item(*l, "s");
	CHECK(locked.plunger_locked);
	CHECK_FALSE(locked.plunger_hand);
	CHECK(locked.plunger_ml == doctest::Approx(70.0).epsilon(1e-3));
	CHECK(locked.pressure_kpa > 140.0);
	no(*l, R"({"do": "plunger", "item": "s", "lock": 1})");
	ok(*l, R"({"do": "plunger", "item": "s", "lock": false})");
	ok(*l, R"({"do": "wait", "seconds": 20})");
	CHECK(item(*l, "s").plunger_ml > 97.0);
}

namespace {

// hands at random on a bench's syringes, several jerked every step (to an end or anywhere, let go, locked, capped, the
// bench's own moves): instant reversals of the force on the plungers, every invariant held on every step
void random_hands_on(const std::string &json, const char *bench, const std::vector<std::string> &ids, const std::vector<std::string> &moves, unsigned seed, int steps, bool caps = true);

void random_hands(const char *bench, const std::vector<std::string> &ids, const std::vector<std::string> &moves, unsigned seed, int steps) {
	random_hands_on(bench_file(bench), bench, ids, moves, seed, steps);
}

// (`caps` false: its cap stays as the bench has it)
void random_hands_on(const std::string &json, const char *bench, const std::vector<std::string> &ids, const std::vector<std::string> &moves, unsigned seed, int steps, bool caps) {
	std::string why;
	auto l = lab::Lab::open(json, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(true);
	std::mt19937 rng(seed);
	std::vector<std::string> done;
	for (int i = 0; i < steps; ++i) {
		for (int h = 0; h < 3; ++h) {
			const std::string &id = ids[rng() % ids.size()];
			const unsigned r = rng() % 16;
			std::string c = r == 0   ? R"({"do":"plunger","free":true,"item":")" + id + "\"}"
					: r == 1		 ? std::string(R"({"do":"plunger","lock":)") + (rng() % 2 ? "true" : "false") + R"(,"item":")" + id + "\"}"
					: r == 2 && caps ? std::string(R"({"do":"cap","to":)") + (rng() % 2 ? "1" : "0") + R"(,"item":")" + id + "\"}"
					: r == 3 && !moves.empty() ? moves[rng() % moves.size()]
					: r < 10				   ? R"({"do":"plunger","item":")" + id + "\",\"ml\":" + (rng() % 2 ? "0" : "100") + "}"
											   : R"({"do":"plunger","item":")" + id + "\",\"ml\":" + std::to_string(rng() % 101) + "}";
			std::string ignored;
			if (l->command(c, ignored)) {
				done.push_back(std::to_string(l->step()) + " " + c);
			}
		}
		if (!l->advance(1, why) || l->failed()) {
			for (size_t k = done.size() > 8 ? done.size() - 8 : 0; k < done.size(); ++k) {
				MESSAGE(done[k]);
			}
			const lab::LabView seen = l->view(); // (what the lab said last: the invariant that failed, inside a command's own step)
			for (size_t k = seen.notices.size() > 3 ? seen.notices.size() - 3 : 0; k < seen.notices.size(); ++k) {
				MESSAGE(seen.notices[k].says);
			}
			FAIL(bench << ", seed " << seed << ", step " << l->step() << ": " << why);
		}
	}
}

} // namespace

TEST_CASE("syringe lab: hands jerked at random on the four setups, with tubes joined and undone, the baths and a flask: every invariant on every step (Stage 79)") {
	const std::vector<std::string> six = { "water", "air", "water_a", "water_b", "air_a", "air_b" };
	random_hands("data/benches/syringes.json", six, {}, 11, 1500);
	random_hands("data/benches/syringes.json", six,
			{ R"({"do":"untube","item":"water_a"})", R"({"do":"untube","item":"air_a"})", R"({"do":"tube","item":"water_a","to":"water_b"})", R"({"do":"tube","item":"air_a","to":"air_b"})",
					R"({"do":"tube","item":"water","to":"air"})", R"({"do":"untube","item":"water"})", R"({"do":"tube","item":"water_b","to":"air_a"})", R"({"do":"untube","item":"water_b"})" },
			12, 1500);
	random_hands("data/benches/charles.json", { "s" },
			{ R"({"do":"stand","item":"s","in":"cold"})", R"({"do":"stand","item":"s","in":"hot"})", R"({"do":"place","item":"s","at":[6,6]})" }, 13, 1500);
	random_hands("data/benches/molar_volume.json", { "s" },
			{ R"({"do":"attach","item":"s","to":"flask"})", R"({"do":"detach","item":"s"})", R"({"do":"tip","from":"jar","to":"flask","species":"malachite","all":true})" }, 14, 1500);
}

TEST_CASE("syringe lab: hands jerked at random on a sealed syringe of two layered solutions under air, and on one brim-full of them: its layers at its pressure through every push and pull, every invariant on every step (Stage 88)") {
	// green nickel sulfate solution over the denser blue copper sulfate (the layers bench's), in a capped syringe: with
	// 30 mL of air over them, and with none
	const auto layered = [](double plunger_ml) {
		return R"({"format": "chem-bench/2", "room": {"celsius": 25, "air_mol": 1000}, "items": [{"id": "s", "at": [6, 4], "kind": "vessel", "volume_ml": 100, "wall": "glass",
			"glassware": "gas_syringe", "wall_g": 60, "plunger_ml": )" +
			   std::to_string(plunger_ml) + R"(, "capped": true, "layers": [{"water": {"g": 25.0}, "nickel_sulfate_aq": {"mol": 0.020}}, {"water": {"g": 25.0}, "copper_sulfate_aq": {"mol": 0.035}}]}]})";
	};
	// (its cap stays on: an open syringe of layered liquids pushed home is Stage 79's to finish, docs/TDD_88_PRESSURE.md)
	random_hands_on(layered(80.0), "layered under air", { "s" }, {}, 21, 1200, false);
	random_hands_on(layered(51.5), "layered, brim-full", { "s" }, {}, 22, 1200, false);
}

TEST_CASE("syringe lab: a syringe stood in a beaker of water has its nozzle in the water: pulled, it draws the water up; pushed, it gives it back; set on the bench again, its nozzle is in the air (Stage 94)") {
	auto l = open(bench(syringe("s", 2, 5, false) +
						R"(, {"id": "beaker", "at": [8, 4], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"water": {"g": 150}}})"));
	l->set_checking(true);
	ok(*l, R"({"do":"wait","seconds":1})");
	CHECK_FALSE(item(*l, "s").sealed); // on the bench, open to the room
	const double water = item(*l, "beaker").liquid_ml;
	ok(*l, R"({"do":"stand","item":"s","in":"beaker"})");
	ok(*l, R"({"do":"wait","seconds":1})");
	CHECK(item(*l, "s").sealed); // sealed from the room by the water its nozzle stands in
	CHECK_FALSE(item(*l, "beaker").sealed);
	ok(*l, R"({"do":"plunger","item":"s","ml":60})");
	ok(*l, R"({"do":"wait","seconds":15})");
	const double drawn = item(*l, "s").liquid_ml;
	MESSAGE("pulled from 5 to 60 mL: " << drawn << " mL of water drawn up, " << item(*l, "beaker").liquid_ml << " mL left of " << water << "; its air at " << item(*l, "s").pressure_kpa << " kPa");
	CHECK(item(*l, "s").plunger_ml == doctest::Approx(60.0).epsilon(1e-6));
	CHECK(drawn > 53.0); // the 55 mL pulled, less what its 5 mL of air grows holding the water up
	CHECK(drawn < 55.0);
	CHECK(drawn + item(*l, "beaker").liquid_ml == doctest::Approx(water).epsilon(2e-3));
	CHECK(item(*l, "s").pressure_kpa < 101.3); // under the room's by the water it holds up
	CHECK(item(*l, "s").pressure_kpa > 99.5);
	ok(*l, R"({"do":"plunger","item":"s","ml":5})");
	ok(*l, R"({"do":"wait","seconds":15})");
	CHECK(item(*l, "s").liquid_ml < 0.5); // given back
	CHECK(item(*l, "beaker").liquid_ml == doctest::Approx(water).epsilon(3e-3));
	// saved with its nozzle in the water and loaded, it goes on as it was
	const std::string saved = l->save();
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	ok(*again, R"({"do":"plunger","item":"s","ml":30})");
	ok(*again, R"({"do":"wait","seconds":10})");
	CHECK(item(*again, "s").liquid_ml > 23.0);
	// lifted out and set on the bench: its nozzle in the air, what it holds its own
	ok(*l, R"({"do":"plunger","item":"s","free":true})");
	ok(*l, R"({"do":"place","item":"s","at":[2,4]})");
	ok(*l, R"({"do":"wait","seconds":1})");
	CHECK_FALSE(item(*l, "s").sealed);
}

TEST_CASE("syringe lab: two syringes of water on a hose, one six squares over the other: with the hose's air between them they stand; the hose filled by a push, the water's weight is more than both plungers' friction holds, and it runs down to the lower one (Stage 94; Stage 98: the hose a real tube)") {
	const auto water = [](const char *id, int col, int row) {
		return std::string(R"({"id": ")") + id + R"(", "at": [)" + std::to_string(col) + ", " + std::to_string(row) +
			   R"(], "kind": "vessel", "volume_ml": 100, "wall": "glass", "glassware": "gas_syringe", "wall_g": 60, "plunger_ml": 50, "contents": {"water": {"g": 50.3}}})";
	};
	const auto hose_ml = [](lab::Lab &l) {
		const lab::LabView v = l.view();
		REQUIRE(v.tubings.size() == 1);
		CHECK(v.tubings[0].flexible);
		return v.tubings[0].liquid_ml;
	};
	// side by side they stand as they are: no weight between them
	{
		auto l = open(bench(water("a", 2, 4) + ", " + water("b", 6, 4)));
		l->set_checking(true);
		ok(*l, R"({"do":"tube","item":"a","to":"b"})");
		ok(*l, R"({"do":"wait","seconds":20})");
		CHECK(item(*l, "a").plunger_ml == doctest::Approx(50.0).epsilon(2e-3));
		CHECK(item(*l, "b").plunger_ml == doctest::Approx(50.0).epsilon(2e-3));
		// (Stage 100) what the hose's mouths drew in of the water lies in it, held by their pull, the same at each (let
		// out again as fast as it came, the two plungers stood 0.7 uL apart and every step went to the nested solve)
		CHECK(hose_ml(*l) > 0.005);
		CHECK(hose_ml(*l) < 0.02);
		CHECK(item(*l, "a").plunger_ml == doctest::Approx(item(*l, "b").plunger_ml).epsilon(1e-6));
	}
	// one high over the other, as far as 30 cm of hose lets them stand: 6 squares of 3.4 cm, 2.0 kPa of water once the
	// hose is full of it, against 0.7 kPa of friction (0.3 N on each plunger's 8.3 cm2)
	auto l = open(R"({"format": "chem-bench/2", "grid": [28, 24], "room": {"celsius": 25, "air_mol": 1000}, "items": [)" + water("high", 2, 0) + ", " + water("low", 6, 6) + "]}");
	l->set_checking(true);
	CHECK(lab::glass::square_cm() == doctest::Approx(40.0 / 11.75).epsilon(1e-12)); // the screen's square over its scale
	ok(*l, R"({"do":"tube","item":"high","to":"low"})");
	// the hose holds the room's air: the water does not get past it by itself, and they stand
	ok(*l, R"({"do":"wait","seconds":20})");
	CHECK(item(*l, "high").plunger_ml == doctest::Approx(50.0).epsilon(2e-3));
	CHECK(item(*l, "low").plunger_ml == doctest::Approx(50.0).epsilon(2e-3));
	CHECK(hose_ml(*l) < 0.1);
	// the high one pushed in by 15 mL: its water fills the hose (3.8 mL) and the rest goes into the low one
	ok(*l, R"({"do":"plunger","item":"high","ml":35})");
	ok(*l, R"({"do":"wait","seconds":10})");
	CHECK(item(*l, "high").plunger_ml == doctest::Approx(35.0).epsilon(1e-6));
	CHECK(hose_ml(*l) == doctest::Approx(3.77).epsilon(0.01));
	CHECK(item(*l, "low").plunger_ml > 64.0);
	// let go: a siphon between two plungers. It runs down until the high one is empty
	ok(*l, R"({"do":"plunger","item":"high","free":true})");
	ok(*l, R"({"do":"wait","seconds":60})");
	const double high = item(*l, "high").plunger_ml, low = item(*l, "low").plunger_ml;
	MESSAGE("a minute after it was let go: the high one at " << high << " mL, the low one at " << low << " mL, " << hose_ml(*l) << " mL in the hose");
	CHECK(high < 1.0);
	CHECK(low > 99.0);
	ok(*l, R"({"do":"wait","seconds":30})");
	CHECK(item(*l, "high").plunger_ml == doctest::Approx(high).epsilon(5e-3)); // and stands
	CHECK_FALSE(l->failed());
}

TEST_CASE("syringe lab: a syringe stood in a beaker of copper sulfate solution draws the solution, its salt with its water, at the beaker's own strength (Stage 94)") {
	auto l = open(bench(syringe("s", 2, 5, false) +
						R"(, {"id": "beaker", "at": [8, 4], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"water": {"g": 150}, "copper_sulfate_aq": {"mol": 0.015}}})"));
	l->set_checking(true);
	const auto dissolved = [&](const std::string &id) { // mol of what is dissolved in it
		double mol = 0.0;
		for (const lab::SubstanceView &x : item(*l, id).contents) {
			mol += x.phase == 'a' ? x.mol : 0.0;
		}
		return mol;
	};
	const auto water = [&](const std::string &id) { // g
		double g = 0.0;
		for (const lab::SubstanceView &x : item(*l, id).contents) {
			g += x.species == "water" && x.phase == 'l' ? x.g : 0.0;
		}
		return g;
	};
	ok(*l, R"({"do":"wait","seconds":1})");
	const double strength = dissolved("beaker") / water("beaker");
	REQUIRE(strength > 0.0);
	ok(*l, R"({"do":"stand","item":"s","in":"beaker"})");
	ok(*l, R"({"do":"wait","seconds":1})");
	ok(*l, R"({"do":"plunger","item":"s","ml":60})");
	ok(*l, R"({"do":"wait","seconds":15})");
	MESSAGE("drawn: " << item(*l, "s").liquid_ml << " mL, " << water("s") << " g of water with " << dissolved("s") << " mol dissolved; the beaker's strength " << strength << " mol/g, the syringe's "
					  << (water("s") > 0.0 ? dissolved("s") / water("s") : 0.0));
	CHECK(item(*l, "s").liquid_ml > 53.0);
	CHECK(item(*l, "s").liquid_ml < 55.0);
	CHECK(water("s") > 50.0);
	CHECK(dissolved("s") / water("s") == doctest::Approx(strength).epsilon(2e-3)); // the salt came with the water
	CHECK(dissolved("beaker") / water("beaker") == doctest::Approx(strength).epsilon(2e-3)); // and what is left is as it was
	ok(*l, R"({"do":"plunger","item":"s","ml":5})");
	ok(*l, R"({"do":"wait","seconds":15})");
	CHECK(item(*l, "s").liquid_ml < 0.5); // given back
	CHECK(dissolved("beaker") / water("beaker") == doctest::Approx(strength).epsilon(2e-3));
}

// (The user's playtest of Stage 94, 2026-11-29: "an uncapped syringe is placed as stand-in in the charles scene, the
// target vessel become smaller, and a strange diagonal line is drawn near it and the syringe"; moved to the other
// bath, the first stayed small. The first conduit makes gravity's reservoir, each end of a crossing gets an edge to
// it, and the view took any vessel with an edge to a reservoir that is not the room's or a burner's for a condenser:
// drawn 44 by 120 with its outlet, a slanted bar.)
TEST_CASE("syringe ui: an uncapped syringe stood in one bath of charles and then in the other, at a person's pace: every vessel is drawn at its own size all along, none as a condenser, the syringe in the bath it stands in (Stage 94)") {
	std::string why;
	auto ui = lab::Ui::open(bench_file("data/benches/charles.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	const auto does = [&](const char *c) {
		std::string refused;
		REQUIRE_MESSAGE(ui->lab().command(c, refused), c << ": " << refused);
	};
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	// the sizes of the bodies that bend, as the screen composes them (the head's upright rectangles), sorted; and how
	// many stand in another
	struct Drawn {
		std::vector<std::pair<double, double>> sizes;
		int within = 0;
	};
	const auto drawn = [&]() {
		Drawn d;
		const lab::OpticsScene &s = ui->optics();
		const size_t block = static_cast<size_t>(lab::optics_layout::SHAPE_BLOCK) * 4; // (Stage 127: the head's own size)
		for (size_t b = 0; b < s.lies.size() / block; ++b) {
			const double *lie = &s.lies[b * block];
			const float *r = &s.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + static_cast<int>(b) * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4];
			if (lie[10] > 0.0 && lie[11] > 0.0 && r[0] + r[2] > 255.0f && r[0] < 3000.0f) { // (Stage 246: not the cabinet's, left of the bench; Stage 679: in its panel's space)
				d.sizes.emplace_back(lie[10], lie[11]);
				d.within += lie[39] > 0.5 ? 1 : 0;
			}
		}
		std::sort(d.sizes.begin(), d.sizes.end());
		return d;
	};
	const auto same = [&](const Drawn &now, const Drawn &then) {
		REQUIRE(now.sizes.size() == then.sizes.size());
		for (size_t k = 0; k < now.sizes.size(); ++k) {
			CHECK(now.sizes[k].first == doctest::Approx(then.sizes[k].first).epsilon(1e-6));
			CHECK(now.sizes[k].second == doctest::Approx(then.sizes[k].second).epsilon(1e-6));
		}
		for (const lab::ItemView &v : ui->lab().view().items) {
			CHECK_MESSAGE(!v.condenser, v.id);
		}
	};
	frames(30);
	const Drawn first = drawn();
	REQUIRE(first.sizes.size() == 3); // the syringe and the two beakers
	CHECK(first.within == 0);
	does(R"({"do":"cap","item":"s","to":1})");
	frames(30);
	same(drawn(), first);
	does(R"({"do":"stand","item":"s","in":"cold"})");
	frames(120); // (two seconds: water comes up its nozzle, a crossing, gravity's reservoir made)
	double came_up = 0.0;
	for (const lab::ItemView &v : ui->lab().view().items) {
		came_up = v.id == "s" ? v.liquid_ml : came_up;
	}
	CHECK(came_up > 0.5); // (so the conduit ran: what made the reservoir)
	same(drawn(), first);
	CHECK(drawn().within == 1);
	does(R"({"do":"stand","item":"s","in":"hot"})");
	frames(120);
	same(drawn(), first);
	CHECK(drawn().within == 1);
	does(R"({"do":"place","item":"s","at":[6,6]})");
	frames(60);
	same(drawn(), first);
	CHECK(drawn().within == 0);
}
