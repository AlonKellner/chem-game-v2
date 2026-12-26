// What a gas does to the person at the bench (GAME_SPEC §13.24, Stage 1220): the limits as NIOSH prints them, and the
// law that turns the air breathed into the lungs' bar.
#include "lab/breath.hpp"

#include <doctest/doctest.h>

#include <string>

namespace {

const lab::breath::Limits &gas(const std::string &id) {
	const lab::breath::Limits *g = lab::breath::of(id);
	REQUIRE_MESSAGE(g != nullptr, (id + " has no limits of its own"));
	return *g;
}

} // namespace

// (docs/DATA_SOURCES.md "What a gas does to the person at the bench (Stage 1220)") each gas's page's own two lines
TEST_CASE("measured: NIOSH's limits for the gases the lab makes, as its Pocket Guide prints them (Stage 1220)") {
	// ammonia, npgd0028: "TWA 25 ppm (18 mg/m3) ST 35 ppm (27 mg/m3)", IDLH "300 ppm"
	CHECK(gas("ammonia").rel_ppm == doctest::Approx(25.0));
	CHECK(gas("ammonia").stel_ppm == doctest::Approx(35.0));
	CHECK(gas("ammonia").idlh_ppm == doctest::Approx(300.0));
	// chlorine, npgd0115: "C 0.5 ppm (1.45 mg/m3) [15-minute]", IDLH "10 ppm": a ceiling and no mean of its own, so it
	// stands as both (the game's choice, docs/DATA_SOURCES.md)
	CHECK(gas("chlorine").rel_ppm == doctest::Approx(0.5));
	CHECK(gas("chlorine").stel_ppm == doctest::Approx(0.5));
	CHECK(gas("chlorine").idlh_ppm == doctest::Approx(10.0));
	// sulfur dioxide, npgd0575: "TWA 2 ppm (5 mg/m3) ST 5 ppm (13 mg/m3)", IDLH "100 ppm"
	CHECK(gas("sulfur_dioxide").rel_ppm == doctest::Approx(2.0));
	CHECK(gas("sulfur_dioxide").stel_ppm == doctest::Approx(5.0));
	CHECK(gas("sulfur_dioxide").idlh_ppm == doctest::Approx(100.0));
	// bromine, npgd0064: "TWA 0.1 ppm (0.7 mg/m3) ST 0.3 ppm (2 mg/m3)", IDLH "3 ppm"
	CHECK(gas("bromine_vapour").rel_ppm == doctest::Approx(0.1));
	CHECK(gas("bromine_vapour").stel_ppm == doctest::Approx(0.3));
	CHECK(gas("bromine_vapour").idlh_ppm == doctest::Approx(3.0));
	// (Stage 1364) hydrogen chloride, npgd0332: "C 5 ppm (7 mg/m3)", IDLH "50 ppm"
	CHECK(gas("hydrogen_chloride").rel_ppm == doctest::Approx(5.0));
	CHECK(gas("hydrogen_chloride").stel_ppm == doctest::Approx(5.0));
	CHECK(gas("hydrogen_chloride").idlh_ppm == doctest::Approx(50.0));
	// every gas's limits in their own order, and none of them none
	for (const lab::breath::Limits &g : lab::breath::gases()) {
		CHECK_MESSAGE(g.rel_ppm > 0.0, g.id);
		CHECK_MESSAGE(g.stel_ppm >= g.rel_ppm, g.id);
		CHECK_MESSAGE(g.idlh_ppm > g.stel_ppm, g.id);
	}
	// a gas the lab makes that NIOSH gives no limits for harms nothing (the room's own air, the burner's exhaust)
	CHECK(lab::breath::of("carbon_dioxide") == nullptr);
	CHECK(lab::breath::of("steam") == nullptr);
	CHECK(lab::breath::of("oxygen") == nullptr);
}

TEST_CASE("breath: air at a gas's IDLH empties the lungs' bar in the law's thirty seconds, twice as far over twice as fast, and nothing under its short-term limit (Stage 1220)") {
	const lab::breath::Limits &a = gas("ammonia");
	const double empty = lab::breath::law().empty_s;
	CHECK(empty == doctest::Approx(30.0));
	// at the IDLH: the whole bar over empty_s
	CHECK(lab::breath::harm_rate(a, a.idlh_ppm) == doctest::Approx(1.0 / empty));
	// twice as far over its short-term limit: twice as fast
	const double over = a.idlh_ppm - a.stel_ppm;
	CHECK(lab::breath::harm_rate(a, a.stel_ppm + 2.0 * over) == doctest::Approx(2.0 / empty));
	CHECK(lab::breath::harm_rate(a, a.stel_ppm + 0.5 * over) == doctest::Approx(0.5 / empty));
	// at and under the short-term limit: nothing
	CHECK(lab::breath::harm_rate(a, a.stel_ppm) == 0.0);
	CHECK(lab::breath::harm_rate(a, a.rel_ppm) == 0.0);
	CHECK(lab::breath::harm_rate(a, 0.0) == 0.0);
	// each gas at its own IDLH is the same breath: the limits are the gas's, the law one
	for (const lab::breath::Limits &g : lab::breath::gases()) {
		CHECK_MESSAGE(lab::breath::harm_rate(g, g.idlh_ppm) == doctest::Approx(1.0 / empty), g.id);
	}
}

TEST_CASE("breath: under the long-term limits the lungs' bar fills again, whole in ten minutes, and between the limits it stands; the room's bar is the gases' shares of their own long-term limits (Stage 1220)") {
	const lab::breath::Limits &a = gas("ammonia");
	const double recover = lab::breath::law().recover_s;
	CHECK(recover == doctest::Approx(600.0));
	// clean air, or air under the limits: it fills, whole in recover_s
	CHECK(lab::breath::lungs_rate(0.0, 0.0) == doctest::Approx(-1.0 / recover));
	CHECK(lab::breath::lungs_rate(0.0, 0.99) == doctest::Approx(-1.0 / recover));
	// many gases under their limits are still one person's lungs: no faster than one
	CHECK(lab::breath::lungs_rate(0.0, 0.5) == doctest::Approx(-1.0 / recover));
	// at or over the long-term limits, nothing over a short-term one: it stands
	CHECK(lab::breath::lungs_rate(0.0, 1.0) == 0.0);
	CHECK(lab::breath::lungs_rate(0.0, 1.4) == 0.0);
	// anything harming wins: the bar falls, by the whole harm
	CHECK(lab::breath::lungs_rate(1.0 / 30.0, 12.0) == doctest::Approx(1.0 / 30.0));
	// the room's bar: a gas at its long-term limit is the whole of it, and gases add (the additive rule)
	CHECK(lab::breath::room_share(a, a.rel_ppm) == doctest::Approx(1.0));
	CHECK(lab::breath::room_share(a, 0.5 * a.rel_ppm) == doctest::Approx(0.5));
	CHECK(lab::breath::room_share(a, 0.0) == 0.0);
	const lab::breath::Limits &c = gas("chlorine");
	CHECK(lab::breath::room_share(a, 0.5 * a.rel_ppm) + lab::breath::room_share(c, 0.5 * c.rel_ppm) == doctest::Approx(1.0));
}
