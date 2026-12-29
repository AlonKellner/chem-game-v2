// What a hot thing does to the hands that hold it (GAME_SPEC §13.24 "Safety", Stage 1551,
// docs/TDD_1551_THE_BURN.md): the skin's contact temperature against what it touches, weighted by the two bodies'
// thermal effusivities, and the Henriques-Moritz damage integral at it. The hands' bar is one less that damage, so it
// empties at necrosis; gloves take it all away, a declared simplification as the mask's is (Stage 1550).
#include "lab/burn.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/quantity.hpp"
#include "lab/shock.hpp"
#include "lab/tables.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <optional>
#include <string>

namespace {

double b_of(const char *id) {
	const lab::burn::Material *m = lab::burn::of(id);
	REQUIRE(m != nullptr);
	return lab::burn::effusivity(m->conductivity, m->specific_heat, m->density);
}

// 2a's own bench, cut to the hot beaker and the gear: the puzzle's water at its own temperature, in a 250 mL beaker
std::string bench(double celsius, bool gear = true) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], )" + std::string(gear ? R"("gear": ["gloves"], )" : "") +
		   R"("room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "hot", "at": [6, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker",
		 "wall_g": 80, "celsius": )" +
		   std::to_string(celsius) + R"(, "contents": {"water": {"g": 150}}}]})";
}

void ok(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), why);
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(60 * seconds), why), why);
}

double hands_of(const lab::Lab &l) {
	lab::Quantity q;
	q.what = "hands";
	const std::optional<double> v = lab::measure(l.view(), q);
	REQUIRE(v.has_value());
	return *v;
}

} // namespace

TEST_CASE("burn: the skin settles between itself and what it touches, by their thermal inertia (Stage 1551)") {
	// CENELEC Guide 29 §3.3 names the thermal inertia k rho c; the contact temperature weighs by its square root
	const lab::burn::Skin &s = lab::burn::skin();
	const double b_skin = lab::burn::effusivity(s.conductivity, s.specific_heat, s.density);
	CHECK(b_skin == doctest::Approx(1509.0).epsilon(0.01));

	// the ORDERING the guide's own thresholds rest on: at ONE surface temperature, metal gives the skin the most and
	// plastic the least, which is why Table A.1's thresholds run metal 51 C, glass 56 C, plastics and wood 60 C
	const double steel = lab::burn::contact_celsius(60.0, b_of("steel"));
	const double glass = lab::burn::contact_celsius(60.0, b_of("glass"));
	const double plastic = lab::burn::contact_celsius(60.0, b_of("plastic"));
	CHECK(steel > glass);
	CHECK(glass > plastic);
	MESSAGE("at 60 C: steel gives the skin " << steel << " C, glass " << glass << " C, plastic " << plastic << " C");
	// none of them above what it touches, and none below the hand's own
	for (const double c : { steel, glass, plastic }) {
		CHECK(c <= 60.0);
		CHECK(c >= s.hand_celsius);
	}
}

TEST_CASE("burn: held to CENELEC Guide 29's own burn thresholds (Stage 1551)") {
	// Table A.1 is the guide's own measurement, not this law's: at each material group's threshold the damage over
	// that contact period must be real but well short of the bar's half, a burn's ONSET being far from necrosis
	struct Row {
		const char *material, *group;
	};
	for (const Row r : { Row{ "steel", "uncoated_metal" }, Row{ "glass", "ceramics_glass_stone" },
						 Row{ "plastic", "plastics" } }) {
		const double surface = lab::burn::threshold_celsius(r.group, 60.0);
		CHECK(surface > 0.0);
		const double omega = lab::burn::hands_rate(r.material, surface) * 60.0;
		CHECK(omega > 0.0);
		CHECK(omega < 0.5);
		MESSAGE(std::string(r.group) << ": the guide's 1 min threshold " << surface << " C, this law's damage over it "
									 << omega);
	}
	// the table's own rows, and the interpolation the guide says shall be made between them
	CHECK(lab::burn::threshold_celsius("ceramics_glass_stone", 60.0) == doctest::Approx(56.0));
	CHECK(lab::burn::threshold_celsius("ceramics_glass_stone", 600.0) == doctest::Approx(48.0));
	CHECK(lab::burn::threshold_celsius("ceramics_glass_stone", 28800.0) == doctest::Approx(43.0));
	const double between = lab::burn::threshold_celsius("ceramics_glass_stone", 330.0);
	CHECK(between < 56.0);
	CHECK(between > 48.0);
	// shorter than the table reaches: its first row stands (the guide's figures for those are drawings, not numbers)
	CHECK(lab::burn::threshold_celsius("ceramics_glass_stone", 10.0) == doctest::Approx(56.0));
	// a group it has no row for cannot say
	CHECK(lab::burn::threshold_celsius("nothing_like_it", 60.0) == doctest::Approx(0.0));
}

TEST_CASE("burn: the law is steep, and nothing under the hand's own warmth hurts it (Stage 1551)") {
	CHECK(lab::burn::damage_rate(20.0) == doctest::Approx(0.0));
	CHECK(lab::burn::damage_rate(lab::burn::skin().hand_celsius) == doctest::Approx(0.0));
	// at the hand's own temperature and below, nothing; above, it climbs ferociously -- ten kelvin is a thousandfold
	const double at_45 = lab::burn::damage_rate(45.0);
	const double at_55 = lab::burn::damage_rate(55.0);
	CHECK(at_45 > 0.0);
	CHECK(at_55 > at_45 * 100.0);
	MESSAGE("the skin at 45 C takes " << at_45 << " a second, at 55 C " << at_55);
}

TEST_CASE("burn: a bare hand on 2a's hot beaker loses half its bar in seconds (Stage 1551)") {
	const double rate = lab::burn::hands_rate("glass", 78.0);
	CHECK(rate > 0.0);
	const double half_s = 0.5 / rate;
	MESSAGE("78 C glass: the skin at " << lab::burn::contact_celsius(78.0, b_of("glass")) << " C, half the bar at "
									   << half_s << " s, empty at " << 1.0 / rate << " s");
	// the stage's own point: a bare hand cannot hold 2a's beaker for the length of its carry
	CHECK(half_s > 1.0);  // not instant: a player has a moment to notice and let go
	CHECK(half_s < 30.0); // and not so slow that carrying it bare costs nothing
	// hotter burns faster, by a lot
	CHECK(lab::burn::hands_rate("glass", 90.0) > rate * 10.0);
}

TEST_CASE("burn: the hands' bar falls while a hot thing is held, and fills once it is down (Stage 1551)") {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(bench(78.0), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	CHECK(hands_of(*l) == 1.0); // (Stage 1550: a whole bar reads exactly one)

	// standing on the bench it burns nobody, however hot
	run(*l, 10.0);
	CHECK(hands_of(*l) == 1.0);

	// taken into the hand, the bar falls
	ok(*l, R"({"do": "lift", "item": "hot"})");
	run(*l, 10.0);
	const double ten = hands_of(*l);
	CHECK(ten < 1.0); // it has begun
	run(*l, 50.0);
	const double held = hands_of(*l);
	CHECK(held < ten); // and it keeps falling while the thing is held
	MESSAGE("a bare hand on this bench's hot glass, by its WALL: ten seconds leaves " << ten << ", sixty leaves " << held);

	// set down, it fills again by the lungs' own law and not a second one
	ok(*l, R"({"do": "set_down", "item": "hot"})");
	run(*l, 10.0);
	CHECK(hands_of(*l) > held);
}

TEST_CASE("burn: gloves take the burn away, and only while they are worn (Stage 1551)") {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(bench(78.0), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	ok(*l, R"({"do": "wear", "gear": "gloves"})");
	ok(*l, R"({"do": "lift", "item": "hot"})");
	run(*l, 20.0);
	CHECK(hands_of(*l) == 1.0); // twenty seconds, gloved, and not a mark

	// taken off with the beaker still in the hand, the burn starts at once
	ok(*l, R"({"do": "take_off", "gear": "gloves"})");
	run(*l, 60.0);
	CHECK(hands_of(*l) < 0.5); // with the gloves off it burns, by the wall's own temperature
}

// (the inbox, 2026-12-27) puzzle 2a's review found that BARE HANDS ALSO SOLVE IT: with nothing on that bench able to
// hurt anyone, the gear was decoration. This is the test that says they no longer do.
// (Stage 1644) the title said this case proved bare hands cannot MEET 2a's goals. It does not: it reads the hands' bar
// after a chosen 12 s hold and nothing else, and at the time the goals were taken to ask a half of every bar. They ask
// 0.99, and the goal a burn breaks is broken by the worst reading and not by the bar at the end -- which is Stage 1644's
// whole subject, since the bars heal and the first version of this very test would have passed on a healed bench. What
// it does prove stands and is worth keeping: bare hands end the carry far down, gloved hands end it whole.
TEST_CASE("burn: bare hands end carry_safely's hold far down the bar, and gloved hands whole (Stage 1551)") {
	const auto carry = [](bool gloves) {
		std::string why;
		std::unique_ptr<lab::Lab> l = lab::Lab::open(pupil::read("data/puzzles/carry_safely.json"), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		if (gloves) {
			ok(*l, R"({"do": "wear", "gear": "gloves"})");
		}
		// the hot beaker carried to its mark, as a player carries it: lifted, held while they cross the lab, set down
		ok(*l, R"({"do": "lift", "item": "hot"})");
		run(*l, 12.0);
		ok(*l, R"({"do": "move", "items": ["hot"], "by": [23, 3]})"); // from [13, 11] to its mark at [36, 14]
		ok(*l, R"({"do": "set_down", "item": "hot"})");
		run(*l, 3.0); // the goal's own for_s, stood on the mark
		return hands_of(*l);
	};
	const double bare = carry(false);
	const double gloved = carry(true);
	MESSAGE("carry_safely's hot beaker: bare hands end at " << bare << ", gloved at " << gloved);
	// not what the goals ask (0.99, judged by the worst: Stage 1644), but what a bare-handed carry costs the bar
	CHECK(bare < 0.5);
	CHECK(gloved == 1.0);
}

// (Watch, 2026-12-27) the hand lies on the GLASS, not on what the glass holds: the reading "celsius" every vessel
// answers is its contents' (and a burner's is its flame zone's), so the burn must read the wall's own rings. And of
// those rings the floor is not a grip: over a flame it is the hottest by far, and nobody lifts a beaker by its floor.
TEST_CASE("burn: a hand takes the wall it grips, not the liquid inside nor the floor on the flame (Stage 1551)") {
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(pupil::read("data/puzzles/carry_safely.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const auto hands = [&] { return lab::measure(l->view(), lab::Quantity{ "", "hands", "" }).value_or(-1.0); };
	const auto celsius_of = [&](const char *id) { return lab::measure(l->view(), lab::Quantity{ id, "celsius", "" }).value_or(-999.0); };

	// the two glasses, said out loud: the gate test holds the LAW to CENELEC's Annex C borosilicate, while the lab
	// at run time uses its own glass species -- the same one the crack model uses. They are near but not the same.
	{
		const lab::Tables t = lab::builtin_tables();
		const lab::shock::Material *m = nullptr;
		for (const lab::shock::Material &c : lab::shock::materials()) {
			if (c.id == "glass") { m = &c; }
		}
		if (m != nullptr) {
			const lab::shock::Props pr = lab::shock::props(*m, *t.species);
			MESSAGE("the lab's glass: k " << pr.conductivity << ", rho " << pr.density << ", c " << pr.cp
										  << ", effusivity " << lab::shock::effusivity(pr)
										  << "; CENELEC's Annex C Pyrex: effusivity " << lab::burn::effusivity(1.13, 838.0, 2250.0));
		}
	}
	// 2a's design (data/sources.json) bounds the WALL under 83.8 C, "the figure Mishap sets from a measured carry in
	// Stage 1551". There is no reading for a wall's temperature, so this measures it through the law itself: hold the
	// beaker a moment, and the bar's own fall IS the damage rate, from which the skin's temperature and then the
	// wall's follow. (NASA OCHMO-TB-009, which that entry cites, puts glass at 70.4 C as burning skin in 10 s.)
	const double contents = celsius_of("hot");
	{
		std::unique_ptr<lab::Lab> probe = lab::Lab::open(pupil::read("data/puzzles/carry_safely.json"), why);
		REQUIRE(probe != nullptr);
		ok(*probe, R"({"do": "lift", "item": "hot"})");
		const double dt = 0.05;
		run(*probe, dt);
		const double left = lab::measure(probe->view(), lab::Quantity{ "", "hands", "" }).value_or(-1.0);
		const double rate = (1.0 - left) / dt;
		REQUIRE(rate > 0.0);
		const lab::burn::Skin &sk = lab::burn::skin();
		const double b_skin = lab::burn::effusivity(sk.conductivity, sk.specific_heat, sk.density);
		const double b_glass = lab::burn::effusivity(1.2, 799.99, 2230.0); // the lab's own glass, as the test above prints it
		const double skin_c = 75000.0 / (226.78 - std::log(rate)) - 273.15;
		const double wall_c = sk.hand_celsius + (skin_c - sk.hand_celsius) * (b_skin + b_glass) / b_glass;
		MESSAGE("2a's beaker: its water at " << contents << " C, its gripped WALL at " << wall_c
											 << " C (the skin then at " << skin_c << " C, the bar falling " << rate << " a second)");
		CHECK(wall_c < 83.8); // the bound 2a's own design entry sets
		CHECK(wall_c > 60.0); // and hot enough to be the burn the puzzle leans on
	}
	ok(*l, R"({"do": "lift", "item": "hot"})");
	run(*l, 20.0);
	const double hot_bar = hands();
	MESSAGE("2a's hot beaker by its wall: its contents at " << contents << " C, the bar after 20 s " << hot_bar);
	CHECK(hot_bar < 0.5); // it still burns, which is what puzzle 2a rests on
	ok(*l, R"({"do": "set_down", "item": "hot"})");

	// and the beaker that holds no hot thing does not burn at all, however long it is carried
	std::unique_ptr<lab::Lab> cold = lab::Lab::open(pupil::read("data/puzzles/carry_safely.json"), why);
	REQUIRE(cold != nullptr);
	ok(*cold, R"({"do": "lift", "item": "empty"})");
	run(*cold, 60.0);
	CHECK(lab::measure(cold->view(), lab::Quantity{ "", "hands", "" }).value_or(-1.0) == 1.0);
}

TEST_CASE("burn: every wall material of the shock table has a Table A.1 group with a one-minute threshold (Stage 1708)") {
	for (const lab::shock::Material &m : lab::shock::materials()) {
		const std::string g = lab::burn::wall_group(m.id);
		CHECK_MESSAGE(!g.empty(), "wall material " << m.id << " has no group in data/burn.json");
		CHECK_MESSAGE(lab::burn::threshold_celsius(g, 60.0) > 0.0, "group " << g << " of " << m.id << " has no threshold");
	}
	CHECK(lab::burn::lowest_threshold_celsius(60.0) == 51.0);
}
