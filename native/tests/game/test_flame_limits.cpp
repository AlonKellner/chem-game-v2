// A flame's limits (GAME_SPEC §7, A flame's limits; §13, The Bunsen burner; Stage 531): where a Bunsen's flame holds on its
// mouth, strikes back down its barrel, or is out, its gas going unburnt into the room.
#include "chem/builtin_ids.hpp"
#include "lab/flame.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"

#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace fl = lab::flame;

namespace {

std::unique_ptr<lab::Lab> open(const std::string &burner = "", double air_mol = 1000.0) {
	std::string why;
	auto made = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": )" + std::to_string(air_mol) + R"(}, "items": [
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25)" +
					R"(, "at": [40, 20])" + burner + R"(},
		{"id": "lamp", "kind": "spirit_burner", "at": [46, 20]},
		{"id": "salt", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [20, 10], "contents": {"water": {"g": 50}, "sodium_chloride": {"g": 5}}},
		{"id": "pot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 10], "contents": {"water": {"g": 150}}}]})",
			why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

std::string refused(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_FALSE_MESSAGE(l.command(command, why), command);
	return l.refusal().value_or(lab::Reason{}).id;
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(std::llround(seconds * 60.0)), why), why);
	REQUIRE(!l.failed());
}

void set(lab::Lab &l, double valve, double collar) {
	must(l, R"({"do": "collar", "burner": "burner", "to": )" + std::to_string(collar) + "}");
	must(l, R"({"do": "valve", "burner": "burner", "to": )" + std::to_string(valve) + "}");
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

fl::Holds at(double valve, double air, double ml_min) { return fl::holds(fl::stream_at(fl::gas_at(valve, air, ml_min), ml_min)); }

} // namespace

TEST_CASE("measured: a natural gas flame strikes back and blows off at Vozone's gradients, his tubes of 7, 10 and 14 mm one line each, and at its most within a fifth of the 400 1/s the literature gives methane (Stage 531)") {
	// his fits' values over the mixtures he burned (eqs 3.6 and 3.10 with no hydrogen), 1/s
	struct Point {
		double phi, back, off;
	};
	for (const Point &p : { Point{ 0.8, 285.72, 778.8 }, Point{ 1.0, 461.0, 1986.0 }, Point{ 1.2, 331.72, 3193.2 } }) {
		CHECK(fl::strikes_back_per_s(p.phi) == doctest::Approx(p.back).epsilon(1e-6));
		CHECK(fl::blows_off_per_s(p.phi) == doctest::Approx(p.off).epsilon(1e-6));
	}
	double most = 0.0, richest = 0.0;
	for (int i = 0; i <= 300; ++i) {
		const double phi = 0.5 + 0.005 * i;
		most = std::max(most, fl::strikes_back_per_s(phi));
		richest = fl::strikes_back_per_s(phi) > 0.0 ? phi : richest;
		CHECK((fl::blows_off_per_s(phi) == 0.0 || fl::blows_off_per_s(phi) > fl::strikes_back_per_s(phi) || phi < 0.75));
	}
	CHECK(most == doctest::Approx(400.0).epsilon(0.2));
	CHECK(richest < 1.4); // (a richer mixture's flame is slower than any stream)
	// the gradient of a stream in a tube, 8 u / D: a Bunsen's wide open, from its gas, its air and its bore
	const fl::Bunsen &b = fl::bunsen();
	const fl::Gas gas = fl::gas_at(1.0, 1.0, b.gas_ml_min);
	const fl::Stream s = fl::stream_at(gas, b.gas_ml_min);
	const double m3_s = b.gas_ml_min * 1e-6 / 60.0 * (1.0 + 0.85 * b.air_per_mol), mean = m3_s / (0.25 * 3.14159265358979 * b.bore * b.bore);
	CHECK(s.per_s == doctest::Approx(8.0 * mean / b.bore).epsilon(1e-6));
	CHECK(s.phi == doctest::Approx(1.0 / 0.85));
}

TEST_CASE("limits: a burner whose air goes with its gas never strikes back nor blows off, at any valve and of any rating; its air wide open it strikes back under an eighth of its valve, half open never (Stage 531)") {
	for (const double ml : { 35.0, fl::bunsen().gas_ml_min }) {
		double under = 0.0;
		for (int i = 1; i <= 1000; ++i) {
			const double v = i / 1000.0;
			CHECK(at(v, v, ml) == fl::Holds::Port);
			CHECK(at(v, 0.5, ml) == fl::Holds::Port);
			CHECK(at(v, 0.0, ml) == fl::Holds::Port); // (all fuel: a diffusion flame)
			CHECK(at(v, 1.0, ml) != fl::Holds::BlowsOff); // (the mains' pressure is too little for it)
			under = at(v, 1.0, ml) == fl::Holds::StrikesBack ? v : under;
		}
		MESSAGE("a burner of " << ml << " mL/min: strikes back under " << under);
		CHECK(under > 0.08);
		CHECK(under < 0.125);
	}
	CHECK(fl::holds(fl::Stream{}) == fl::Holds::Port);
	CHECK(fl::holds(fl::Stream{ 1.0, 2500.0 }) == fl::Holds::BlowsOff);
	CHECK(fl::holds(fl::Stream{ 1.0, 1500.0 }) == fl::Holds::Port);
	CHECK(fl::holds(fl::Stream{ 1.0, 300.0 }) == fl::Holds::StrikesBack);
}

TEST_CASE("limits: turned low with its air open a Bunsen strikes back: said once, it burns the same gas inside its barrel, shows no flame and gives no light, and what stands over it takes less; it stays there however it is turned, until its gas is shut and opened (Stage 531)") {
	auto held = open(), back = open();
	for (lab::Lab *l : { held.get(), back.get() }) {
		must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	}
	set(*held, 0.15, 1.0);
	set(*back, 0.15, 1.0);
	must(*back, R"({"do": "valve", "burner": "burner", "to": 0.05})");
	CHECK(item(*back, "burner").struck_back);
	must(*back, R"({"do": "valve", "burner": "burner", "to": 0.15})");
	run(*held, 5.0);
	run(*back, 5.0);
	const double light = item(*back, "burner").light_kj;
	const auto low = item(*held, "burner"), down = item(*back, "burner");
	MESSAGE("at its mouth " << low.vessel_w << " W of " << low.released_w << " into the beaker; down its barrel " << down.vessel_w << " of " << down.released_w);
	CHECK(low.flame_shows());
	CHECK(down.struck_back);
	CHECK_FALSE(down.flame_shows());
	CHECK_FALSE(down.blown_out);
	CHECK(down.released_w == doctest::Approx(low.released_w).epsilon(1e-6));
	CHECK(down.vessel_w > 0.0);
	CHECK(down.vessel_w < 0.75 * low.vessel_w);
	CHECK(light == 0.0);
	CHECK(refused(*back, R"({"do": "light", "burner": "burner"})") == "burns_in_its_barrel");
	CHECK(refused(*back, R"({"do": "snuff", "burner": "burner"})") == "burns_in_its_barrel");
	CHECK(refused(*back, R"({"do": "flame_test", "burner": "burner", "from": "salt"})") == "burner_not_lit");
	// all its heat is accounted for
	must(*back, R"({"do": "valve", "burner": "burner", "to": 1})");
	const auto b0 = item(*back, "burner");
	CHECK(b0.struck_back);
	run(*back, 10.0);
	const auto b1 = item(*back, "burner");
	CHECK(b1.vessel_kj + b1.plume_kj + b1.light_kj - b0.vessel_kj - b0.plume_kj - b0.light_kj == doctest::Approx(b1.released_kj - b0.released_kj).epsilon(0.01));
	must(*back, R"({"do": "valve", "burner": "burner", "to": 0})");
	CHECK_FALSE(item(*back, "burner").struck_back);
	must(*back, R"({"do": "valve", "burner": "burner", "to": 0.5})");
	CHECK(item(*back, "burner").flame_shows());
	int said = 0;
	for (const lab::Notice &n : back->view().notices) {
		said += n.says.find("strikes back") != std::string::npos ? 1 : 0;
	}
	CHECK(said == 1);
}

TEST_CASE("limits: blown out with its gas on, a Bunsen's gas goes unburnt into the room's air and heats nothing, every balance kept; lit, it burns again; shut and opened, it lights as ever (Stage 531)") {
	auto l = open();
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	run(*l, 2.0);
	CHECK(refused(*l, R"({"do": "light", "burner": "burner"})") == "burner_lit_already");
	must(*l, R"({"do": "snuff", "burner": "burner"})");
	CHECK(item(*l, "burner").blown_out);
	CHECK_FALSE(item(*l, "burner").flame_shows());
	CHECK(refused(*l, R"({"do": "snuff", "burner": "burner"})") == "burner_out_already");
	CHECK(refused(*l, R"({"do": "flame_test", "burner": "burner", "from": "salt"})") == "burner_not_lit");
	const double released = item(*l, "burner").released_kj;
	run(*l, 10.0);
	CHECK(item(*l, "burner").released_kj == released);
	CHECK(item(*l, "burner").vessel_w == 0.0);
	CHECK(item(*l, "burner").celsius < 60.0);
	must(*l, R"({"do": "light", "burner": "burner"})");
	run(*l, 2.0);
	CHECK(item(*l, "burner").released_w > 900.0);
	CHECK(item(*l, "burner").flame_shows());
	must(*l, R"({"do": "snuff", "burner": "burner"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 0})");
	CHECK(refused(*l, R"({"do": "light", "burner": "burner"})") == "not_spirit_burner"); // (its gas shut: it lights as its valve opens)
	must(*l, R"({"do": "valve", "burner": "burner", "to": 0.5})");
	run(*l, 1.0);
	CHECK(item(*l, "burner").released_w > 400.0);
}

TEST_CASE("limits: a Bunsen that has burned the last of the room's oxygen goes out, and says so (Stage 531)") {
	auto l = open("", 0.5);
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	for (int i = 0; i < 120 && !item(*l, "burner").blown_out; ++i) {
		run(*l, 1.0);
	}
	CHECK(item(*l, "burner").blown_out);
	bool said = false;
	for (const lab::Notice &n : l->view().notices) {
		said = said || n.says.find("too little oxygen") != std::string::npos;
	}
	CHECK(said);
}

TEST_CASE("limits: with the knob off a Bunsen burns at its mouth whatever its gas and air, one struck back comes up again, and on it strikes back; saved struck back or out and loaded, it goes on to the same digest (Stage 531)") {
	auto l = open();
	set(*l, 0.05, 1.0);
	CHECK(item(*l, "burner").struck_back);
	must(*l, R"({"do": "knob", "id": "burner.limits", "on": false})");
	run(*l, 1.0);
	CHECK(item(*l, "burner").flame_shows());
	must(*l, R"({"do": "knob", "id": "burner.limits", "on": true})");
	run(*l, 1.0);
	CHECK(item(*l, "burner").struck_back);
	for (const bool out : { false, true }) {
		if (out) {
			must(*l, R"({"do": "valve", "burner": "burner", "to": 0})");
			must(*l, R"({"do": "valve", "burner": "burner", "to": 0.6})");
			must(*l, R"({"do": "snuff", "burner": "burner"})");
		}
		run(*l, 1.0);
		std::string why;
		auto again = lab::Lab::load(l->save(), why);
		REQUIRE_MESSAGE(again != nullptr, why);
		CHECK(again->digest() == l->digest());
		CHECK(item(*again, "burner").struck_back == !out);
		CHECK(item(*again, "burner").blown_out == out);
		run(*l, 2.0);
		run(*again, 2.0);
		CHECK(again->digest() == l->digest());
		CHECK(again->save() == l->save());
	}
}

TEST_CASE("limits: on the screen a Bunsen with its gas on is lit and blown out by its two buttons, its readout saying where its flame is; with its gas shut it has neither (Stage 531)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto click = [&](const std::string &what) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what);
		CHECK_MESSAGE(ui->name_at(x, y).rfind(what.substr(0, what.find('@')), 0) == 0, what << " is " << ui->name_at(x, y));
		ui->pointer(x, y, false);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	};
	const auto burner = [&] { return item(ui->lab(), "burner"); };
	float x = 0.0f, y = 0.0f;
	click("item:burner");
	CHECK_FALSE(ui->locate("light:burner", x, y));
	click("valve:burner@0.8");
	CHECK(reach::locate(*ui, "flame:burner", x, y));
	click("snuff:burner");
	CHECK(burner().blown_out);
	CHECK_FALSE(ui->locate("flame:burner", x, y));
	click("light:burner");
	CHECK(burner().flame_shows());
	click("collar:burner@1");
	click("valve:burner@0.05");
	CHECK(burner().struck_back);
	CHECK_FALSE(ui->locate("flame:burner", x, y));
}
