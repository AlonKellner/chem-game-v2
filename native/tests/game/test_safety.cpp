// A safety burner (GAME_SPEC §13, The safety burner; §7, A flame's limits; Stage 608): a gas burner's flame-failure
// device. A thermocouple's tip in its flame's foot holds its gas's valve open while it is hot; its button pushes the
// valve open, and once the tip is hot enough it holds it; its flame out, the tip cools and the valve shuts its gas.
#include "lab/a11y.hpp"
#include "lab/flame.hpp"
#include "lab/flame_data.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <memory>
#include <string>

namespace {

std::string bench(const std::string &make = "bunsen", bool safety = true) {
	return R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "burner", "kind": "burner", "make": ")" + make + R"(", "safety": )" + (safety ? "true" : "false") + R"(, "celsius": 1927, "conductance": 0.25, "at": [28, 24]}
		]})";
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
	REQUIRE(!l.failed());
}

bool refused(lab::Lab &l, const std::string &command) {
	std::string why;
	const bool done = l.command(command, why);
	MESSAGE(command << ": " << why);
	return !done;
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no " << id);
	return lab::ItemView{};
}

// waits a second at a time until `done` (at most `most` seconds): the seconds it took, or -1
template <class F>
double until(lab::Lab &l, F done, double most) {
	for (double t = 1.0; t <= most; t += 1.0) {
		must(l, R"({"do": "wait", "seconds": 1})");
		if (done()) {
			return t;
		}
	}
	return -1.0;
}

constexpr double F_TO_K(double f) { return (f - 32.0) / 1.8 + 273.15; }

} // namespace

TEST_CASE("measured: a flame-failure valve takes hold where a heater's thermocouple's did, past 300 to 525 F, and lets go under 250 F (CPSC staff's tank-top heater study) (Stage 608)") {
	const lab::flame::Safety &s = lab::flame::safety();
	CHECK(s.engage_k == doctest::Approx(F_TO_K(0.5 * (300.0 + 525.0))).epsilon(1e-12));
	CHECK(s.drop_k == doctest::Approx(F_TO_K(250.0)).epsilon(1e-12));
	CHECK(s.engage_k > s.drop_k);
	// its tip: a cap of Inconel 600, a heat capacity of a fraction of a joule a kelvin
	CHECK(s.capacity > 0.1);
	CHECK(s.capacity < 1.0);
}

TEST_CASE("safety: its tip in a Bunsen's flame wide open holds its valve within seconds; its flame out, it lets go within the gas code's 90 s for a gas lighter than air, sooner in its gas's cold stream than in still air (Stage 608)") {
	const lab::flame::Safety &s = lab::flame::safety();
	const lab::flame::Bunsen &b = lab::flame::bunsen();
	const lab::flame::Gas gas = lab::flame::gas_at(b, 1.0, 1.0, b.gas_ml_min);
	const lab::flame::Flame f = lab::flame::burnt(b, gas, lab::flame::methane_j_mol(lab::builtin_table()), 0.1, 293.15, b.gap);
	MESSAGE("its flame " << f.kelvin << " K at " << f.speed << " m/s: h " << lab::flame::tip_w_m2_k(s, 600.0, f.kelvin, f.speed) << " W/m^2 K; in still air at 600 K " << lab::flame::tip_w_m2_k(s, 600.0, 293.15, 0.0));
	double tip = 293.15, held = -1.0;
	for (int t = 1; t <= 600; ++t) {
		tip = lab::flame::tip_after(s, tip, f.kelvin, f.speed, 293.15, 1.0);
		if (held < 0.0 && tip >= s.engage_k) {
			held = t;
		}
	}
	MESSAGE("its tip holds its valve after " << held << " s; it stands at " << tip - 273.15 << " C");
	CHECK(held >= 2.0);
	CHECK(held <= 30.0);
	CHECK(tip > 600.0); // (a thermocouple's tip in a flame glows)
	CHECK(tip < f.kelvin);
	// out: in still air, and in its gas's cold stream
	const auto drops = [&](double speed) {
		double t = tip;
		for (int n = 1; n <= 600; ++n) {
			t = lab::flame::tip_after(s, t, 293.15, speed, 293.15, 1.0);
			if (t < s.drop_k) {
				return static_cast<double>(n);
			}
		}
		return -1.0;
	};
	const double still = drops(0.0), stream = drops(f.speed * 293.15 / f.kelvin);
	MESSAGE("its valve shuts " << still << " s after its flame is out in still air, " << stream << " s in its gas's cold stream");
	CHECK(still > 0.0);
	CHECK(still <= 90.0); // (CSA B149.1: within 90 s of a flame's failure for a gas lighter than air)
	CHECK(stream > 0.0);
	CHECK(stream < still);
	// stepped in one long step or in many short, the same tip
	CHECK(lab::flame::tip_after(s, tip, 293.15, 0.0, 293.15, 10.0) == doctest::Approx(lab::flame::tip_after(s, lab::flame::tip_after(s, tip, 293.15, 0.0, 293.15, 5.0), 293.15, 0.0, 293.15, 5.0)).epsilon(1e-3));
}

TEST_CASE("safety: its gas flows only while its button is held, until its thermocouple holds its valve; let go too soon, it shuts; blown out, its gas goes unburnt until its valve shuts it (Stage 608)") {
	auto l = open(bench());
	CHECK(item(*l, "burner").safety);
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*l, R"({"do": "wait", "seconds": 2})");
	lab::ItemView v = item(*l, "burner");
	CHECK(v.gas_shut);
	CHECK(!v.flame_shows());
	CHECK(v.released_w == 0.0);
	CHECK(refused(*l, R"({"do": "light", "burner": "burner"})"));
	// held: its gas to its mouth, unlit until a match is held to it
	must(*l, R"({"do": "button", "burner": "burner", "held": true})");
	CHECK(refused(*l, R"({"do": "button", "burner": "burner", "held": true})"));
	must(*l, R"({"do": "wait", "seconds": 1})");
	CHECK(item(*l, "burner").blown_out);
	must(*l, R"({"do": "light", "burner": "burner"})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	CHECK(item(*l, "burner").flame_shows());
	// let go at once: its tip not yet hot enough, its gas is shut
	must(*l, R"({"do": "button", "burner": "burner", "held": false})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	v = item(*l, "burner");
	CHECK(v.gas_shut);
	CHECK(!v.flame_shows());
	CHECK(v.released_w == 0.0);
	// held long enough: its thermocouple takes hold, and it burns on with its button let go
	must(*l, R"({"do": "button", "burner": "burner", "held": true})");
	must(*l, R"({"do": "light", "burner": "burner"})");
	const double holds = until(*l, [&] { return item(*l, "burner").safety_holds; }, 60.0);
	MESSAGE("held " << holds << " s: its thermocouple " << item(*l, "burner").tip_c << " C");
	CHECK(holds > 0.0);
	must(*l, R"({"do": "button", "burner": "burner", "held": false})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	v = item(*l, "burner");
	CHECK(v.flame_shows());
	CHECK(!v.gas_shut);
	CHECK(v.released_w > 500.0);
	MESSAGE("lit, its thermocouple " << v.tip_c << " C");
	// blown out: its gas unburnt into the room, until its valve shuts it
	must(*l, R"({"do": "snuff", "burner": "burner"})");
	CHECK(item(*l, "burner").blown_out);
	const double shut = until(*l, [&] { return item(*l, "burner").gas_shut; }, 120.0);
	MESSAGE("blown out, its valve shut its gas " << shut << " s later");
	CHECK(shut > 0.0);
	CHECK(shut <= 90.0);
	CHECK(!item(*l, "burner").blown_out);
	CHECK(!item(*l, "burner").flame_shows());
	// lit again: its button again
	CHECK(refused(*l, R"({"do": "light", "burner": "burner"})"));
}

TEST_CASE("safety: a burner without one has no button; one fitted to a Meker or a cartridge burner holds as a Bunsen's; saved and loaded mid-way, the same lab (Stage 608)") {
	auto plain = open(bench("bunsen", false));
	CHECK(!item(*plain, "burner").safety);
	CHECK(refused(*plain, R"({"do": "button", "burner": "burner", "held": true})"));
	must(*plain, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*plain, R"({"do": "wait", "seconds": 2})");
	CHECK(item(*plain, "burner").flame_shows());
	for (const char *make : { "meker", "cartridge" }) {
		auto l = open(bench(make));
		must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
		must(*l, R"({"do": "button", "burner": "burner", "held": true})");
		must(*l, R"({"do": "light", "burner": "burner"})");
		const double holds = until(*l, [&] { return item(*l, "burner").safety_holds; }, 60.0);
		MESSAGE(std::string(make) << ": held " << holds << " s");
		CHECK(holds > 0.0);
		must(*l, R"({"do": "button", "burner": "burner", "held": false})");
		must(*l, R"({"do": "wait", "seconds": 5})");
		CHECK(item(*l, "burner").flame_shows());
	}
	auto l = open(bench());
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	must(*l, R"({"do": "button", "burner": "burner", "held": true})");
	must(*l, R"({"do": "light", "burner": "burner"})");
	must(*l, R"({"do": "wait", "seconds": 3})");
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	CHECK(item(*again, "burner").button_held);
	CHECK(item(*again, "burner").tip_c == item(*l, "burner").tip_c);
	must(*l, R"({"do": "wait", "seconds": 20})");
	must(*again, R"({"do": "wait", "seconds": 20})");
	CHECK(again->digest() == l->digest());
	CHECK(again->save() == l->save());
}

TEST_CASE("safety: on the screen its button is held while the pointer is down on it and let go as it comes up; its readout says what holds its valve (Stage 608)") {
	std::string why;
	auto ui = lab::Ui::open(bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	float x = 0.0f, y = 0.0f;
	const auto at = [&](const std::string &what) {
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what);
		CHECK_MESSAGE(ui->name_at(x, y).rfind(what.substr(0, what.find('@')), 0) == 0, what << " is " << ui->name_at(x, y));
	};
	const auto click = [&](const std::string &what) {
		at(what);
		ui->pointer(x, y, false);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	};
	const auto burner = [&] { return item(ui->lab(), "burner"); };
	click("item:burner");
	click("valve:burner@0.8");
	at("button:burner");
	ui->pointer(x, y, false);
	ui->pointer(x, y, true); // (pressed, and held)
	ui->frame(1.0 / 60.0);
	CHECK(burner().button_held);
	CHECK(!burner().gas_shut);
	ui->pointer(x, y, false); // (let go)
	ui->frame(1.0 / 60.0);
	CHECK(!burner().button_held);
	CHECK(burner().gas_shut);
}

TEST_CASE("safety: from the keyboard a press on its button holds it until the next, the screen reader saying what holds its valve, and that its gas goes unburnt while it is held unlit (Stage 613)") {
	std::string why;
	auto ui = lab::Ui::open(bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	float x = 0.0f, y = 0.0f;
	const auto click = [&](const std::string &what) {
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what);
		ui->pointer(x, y, false);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	};
	const auto burner = [&] { return item(ui->lab(), "burner"); };
	const auto element = [&] {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == "button:burner") {
				return e;
			}
		}
		FAIL("no button:burner element");
		return lab::a11y::Element{};
	};
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
			ui->draw(); // (as a host: what the screen reader reads is the frame last drawn)
		}
	};
	click("item:burner");
	click("valve:burner@0.8");
	CHECK(element().value.find("shut") != std::string::npos);
	ui->focus("button:burner");
	ui->take_spoken();
	ui->key(lab::Ui::KeyEnter); // (pressed: held, and it stays so)
	frames(180); // (a focused value is said once it has held 1 s, 2 s after what was said last)
	CHECK(burner().button_held);
	CHECK(burner().blown_out);
	const lab::a11y::Element held = element();
	MESSAGE("held, unlit: " << held.label << " / " << held.value);
	CHECK(held.value.find("unburnt") != std::string::npos);
	CHECK((held.state & lab::a11y::On) != 0);
	const std::string said = ui->take_spoken();
	MESSAGE("said: " << said);
	CHECK(said.find("button held") == 0);
	CHECK(said.find("unburnt") != std::string::npos);
	REQUIRE(ui->press("light:burner"));
	frames(30);
	CHECK(burner().flame_shows());
	CHECK(element().value.find("flows") != std::string::npos);
	ui->focus("button:burner");
	ui->key(lab::Ui::KeyEnter); // (pressed again: let go, its thermocouple not yet holding)
	frames(2);
	CHECK(!burner().button_held);
	CHECK(burner().gas_shut);
	CHECK(element().value.find("shut") != std::string::npos);
	// held long enough from the keyboard: its thermocouple holds, and let go it burns on
	ui->key(lab::Ui::KeyEnter);
	frames(2);
	REQUIRE(ui->press("light:burner"));
	for (int s = 0; s < 30 && !burner().safety_holds; ++s) {
		frames(60);
	}
	CHECK(burner().safety_holds);
	CHECK(element().value.find("thermocouple holds") != std::string::npos);
	ui->focus("button:burner");
	ui->key(lab::Ui::KeyEnter);
	frames(60);
	CHECK(!burner().button_held);
	CHECK(burner().flame_shows());
}
