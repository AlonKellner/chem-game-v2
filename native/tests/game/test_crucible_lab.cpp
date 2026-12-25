// Magnesium burned in a crucible (GAME_SPEC §13, the crucible; §7; Stage 111): a porcelain crucible and its lid over a
// gas burner, magnesium ribbon in it burning to its oxide where air reaches it and to its nitride where it does not.
#include "lab/glassware.hpp"
#include "lab/instruments.hpp"
#include "lab/lab.hpp"
#include "lab/walls.hpp"
#include "lab/notebook.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <algorithm>
#include <cmath>
#include <tuple>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

// a crucible of 0.25 g of magnesium ribbon (its area as 3900 grains: spheres of three times its 0.15 mm), its lid, a
// burner, a balance
std::string bench() {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "crucible", "kind": "vessel", "glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 22, "at": [12, 7],
				"contents": {"magnesium": {"g": 0.25, "particles": 3900}}},
			{"id": "lid", "kind": "stopper", "lid_mm": 52, "bore_mm": 10, "bore_length_mm": 3, "wall": "porcelain", "wall_g": 8, "hold_n": 0.08, "at": [18, 13]},
			{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25},
			{"id": "scale", "kind": "balance", "model": "top_loading", "at": [1, 12]}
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
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(std::llround(seconds * 60.0)), why), why);
	REQUIRE(!l.failed());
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

double mol_in(const lab::ItemView &v, const char *species) {
	double m = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		m += s.species == species ? s.mol : 0.0;
	}
	return m;
}

void report(const lab::Lab &l, const char *when) {
	const lab::ItemView c = item(l, "crucible");
	std::printf("%-26s %7.1f C (floor %7.1f C)  Mg %.5f  MgO %.5f  Mg3N2 %.6f  O2 %.2e mol\n", when, c.celsius, c.wall_c.empty() ? 0.0 : c.wall_c[0], mol_in(c, "magnesium"), mol_in(c, "magnesium_oxide"),
			mol_in(c, "magnesium_nitride"), mol_in(c, "oxygen"));
}

// the ribbon over a full flame for four minutes, then either lifted for ten seconds and shut again or left shut, and ten
// minutes on: the crucible after it, the flare's milligrams and the most nitride it held on the way
lab::ItemView burn(bool lift, double &flare_mg, double &most_nitride) {
	auto l = open(bench());
	must(*l, R"({"do": "attach", "item": "lid", "to": "crucible"})");
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "crucible"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	run(*l, 240.0); // (Stage 514: the Bunsen's own heat takes it past 700 C in four minutes; before, in half of one)
	if (lift) {
		const double before = mol_in(item(*l, "crucible"), "magnesium");
		must(*l, R"({"do": "detach", "item": "lid"})");
		run(*l, 10.0);
		flare_mg = (before - mol_in(item(*l, "crucible"), "magnesium")) * 24.305e3;
		must(*l, R"({"do": "attach", "item": "lid", "to": "crucible"})");
	}
	for (int k = 0; k < 60; ++k) {
		run(*l, 10.0);
		most_nitride = std::max(most_nitride, mol_in(item(*l, "crucible"), "magnesium_nitride"));
	}
	report(*l, lift ? "lifted, after ten minutes" : "shut, after ten minutes");
	return item(*l, "crucible");
}

} // namespace

TEST_CASE("crucible: over a burner its lid on, the ribbon burns as air comes through the lid's gap; the nitride it makes where the oxygen runs out burns to oxide while the crucible is hot (Stage 111)") {
	double flare = 0.0, nitride_shut = 0.0, nitride_lifted = 0.0;
	const lab::ItemView shut = burn(false, flare, nitride_shut);
	const lab::ItemView lifted = burn(true, flare, nitride_lifted);
	MESSAGE("lifted for ten seconds, " << flare << " mg of magnesium burned; the most nitride: shut " << nitride_shut << " mol, lifted " << nitride_lifted << " mol");
	const double all = 0.25 / 24.305;
	CHECK(mol_in(lifted, "magnesium_nitride") < 1e-6); // (what it made has burned to oxide by the end)
	// (Stage 514) never lifted, its floor near 800 C: more than half of it oxide by fourteen minutes, the rest slower and
	// slower, as a crucible's lid is lifted for
	CHECK(mol_in(shut, "magnesium_oxide") > 0.5 * all);
	CHECK(mol_in(shut, "magnesium") > 0.08 * all); // (Stage 589: its walls radiate to it: 9.9 % left, where 10 % and more)
	CHECK(shut.wall_c.front() > 700.0);
	CHECK(shut.wall_c.front() < 900.0);
	CHECK(nitride_lifted > 0.0); // (some nitride where the flare used the oxygen up)
}

// (Stage 924, known wrong: the user, 2026-12-24, inbox request 1247, option A) with round floors the crucible stands some
// 60 K cooler -- its floor 714.0 C where main has 773.9, its gas 702.9 where main has 738.4 -- and magnesium, which has no
// ignition of its own in the kernel but a rate that rises with the heat, stops flaring: lifted for ten seconds it burns
// 3.0 mg where main burns 82.7, and ten minutes on 0.00452 mol of the 0.01029 is still metal (main 0.00042). Nothing of
// the geometry looks wrong: the floor ring is the glass to its foot at 0.396 cm, 1.89 cm3 of it with a 9.57 cm2 outside.
// Main passes these three rows by standing at the hotter of two temperatures, not by burning a ribbon as a ribbon burns:
// real magnesium lights near 650 C and then carries its own flame at over 2000 C, and both temperatures are above that.
// Their limits are not touched. The flare stage (magnesium's ignition, with the three converge tests that are named for a
// flare and check no burning: ledger reported:1798130161) takes should_fail off.
TEST_CASE("crucible: its lid lifted ten seconds over a full flame, the ribbon flares and is nearly all oxide ten minutes on (Stage 111)" * doctest::should_fail()) {
	double flare = 0.0, nitride_lifted = 0.0;
	const lab::ItemView lifted = burn(true, flare, nitride_lifted);
	MESSAGE("lifted for ten seconds, " << flare << " mg of magnesium burned (main 82.7); "
			<< mol_in(lifted, "magnesium") << " mol of metal left (main 0.00042), its floor " << lifted.wall_c.front() << " C (main 770.0)");
	const double all = 0.25 / 24.305;
	CHECK(flare > 30.0); // (a flare: in ten seconds three times what the gap lets burn in a minute, 11 mg)
	// (Stage 514, on Stage 533's cooler flare: lifted once, for ten seconds, the flare leaves some 11 mg of the 250, and shut
	// again the floor is near 790 C, its gas 670 C: that burns by a milligram a minute and less, 5 mg there ten minutes on;
	// held open until it is done, as the experiment has it, all of it is oxide: bench/verify/magnesium_oxide)
	// (Stage 589) open, what burns radiates out of its mouth: its gas cooler as the lid goes back, 9.7 mg left
	CHECK(mol_in(lifted, "magnesium") < 0.05 * all);
	CHECK(mol_in(lifted, "magnesium_oxide") == doctest::Approx(all).epsilon(0.05));
}

// (Stage 924) THE FLARE, TIMED, as the tutorial itself waits for it. The three rows above read the crucible after a
// fixed run and so they say WHAT it reached, never HOW LONG it took; the goldens cannot see it either, because a
// reading is taken when a step gives way, so the same oxide reached far later reads almost the same. That is how a
// crucible that no longer lights went unnoticed until its pace cap caught it.
// This asks the question the player asks. magnesium_oxide's step 10 ("The flare: Wait while it burns") holds until the
// crucible keeps under 5 mg of magnesium (`below_g` 0.005, data/tutorials/magnesium_oxide.json), so the time to reach
// 5 mg with the lid off IS the length of that step, and the length of that step is what a player waits through.
// THE LIMIT IS MAIN'S OWN AND WAS WRITTEN BEFORE THIS BRANCH WAS RUN ON IT. In main's play at this branch's merge
// base (da959a7ec, `chem_tool pace magnesium_oxide -v`), step 10 took two samples -- the guide samples a waiting step
// every 60 s of the lab's time -- so main crosses 5 mg within 120 s of the lid coming off. The limit below is 180 s,
// that bound and half again. It is not widened for anything this branch does.
// WHERE IT STANDS. On this branch alone it FAILS, and it should: the crucible does not light, and the step runs to the
// hour this case allows for measuring it. It carries no should_fail, because it is not a row to be marked and quietly
// unmarked -- q1513 (the inbox, 2026-12-25, option A) has 924 landing carried by Stage 1356, magnesium's own ignition,
// and the pair is what is gated. This is the case 1356 turns green, and the one that would have caught this a day
// earlier had it existed.
TEST_CASE("crucible: the flare is over within main's own minutes -- 5 mg of magnesium left, as the tutorial's own step waits for (Stage 924)") {
	auto l = open(bench());
	must(*l, R"({"do": "attach", "item": "lid", "to": "crucible"})");
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "crucible"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	run(*l, 240.0); // (Stage 514: four minutes under a full flame takes it past 700 C, as the tutorial has it)
	const double hot = item(*l, "crucible").wall_c.front();
	must(*l, R"({"do": "detach", "item": "lid"})"); // (step 9: the lid off, and it STAYS off through step 10)
	const double left_at_5mg = 0.005 / 24.305; // mol of magnesium: the tutorial's own below_g
	double waited = 0.0;
	const double most = 3600.0; // (an hour: long enough that a crucible which never lights is measured, not timed out)
	while (waited < most && mol_in(item(*l, "crucible"), "magnesium") > left_at_5mg) {
		run(*l, 5.0);
		waited += 5.0;
	}
	const lab::ItemView c = item(*l, "crucible");
	MESSAGE("the lid off at " << hot << " C, under 5 mg of magnesium after " << waited << " s of the lab's time (main, at "
							  << "the merge base, within 120 s); " << 1e3 * 24.305 * mol_in(c, "magnesium") << " mg left, its floor "
							  << c.wall_c.front() << " C");
	CHECK(waited <= 180.0);
}

TEST_CASE("measured: a hot vessel's mouth exchanges its gas by buoyancy at Epstein's Froude number, 0.055 for a thin opening; Heiselberg measured 0.050 in air at full scale (Stage 111)") {
	// (Epstein 1988, as Cooper, NISTIR 5384, Eqs. 16 and 51, and Heiselberg 2009 quote it: Q = Fr D^2 (g D drho / rho_mean)^1/2;
	// Heiselberg 2009, full-scale air, 0.035 <= L/D <= 0.115: Fr about 0.050)
	CHECK(lab::walls::exchange_fr(0.0) == doctest::Approx(0.055).epsilon(1e-3));
	CHECK(lab::walls::exchange_fr(0.6) == doctest::Approx(0.095).epsilon(0.02)); // (its peak, as Heiselberg and Li read it)
	CHECK(lab::walls::exchange_fr(0.1) == doctest::Approx(0.050).epsilon(0.17)); // (Heiselberg's air, within its spread)
	// a 1.128 m opening (a 1 m square's), 15.3 K over 293.15 K: Q = Fr D^2 (g D dT / T_mean)^1/2
	const double below = 101325.0 * 0.028964 / (8.314462618 * (293.15 + 15.3)), above = 101325.0 * 0.028964 / (8.314462618 * 293.15);
	const double q = lab::walls::exchange_flow(1.128, 0.0, below, above);
	const double expected = 0.055 * 1.128 * 1.128 * std::sqrt(9.80665 * 1.128 * 15.3 / (293.15 + 7.65));
	CHECK(q == doctest::Approx(expected).epsilon(1e-6));
	CHECK(lab::walls::exchange_flow(1.128, 0.0, above, below) == 0.0); // (its lighter gas above: none)
	// Cooper's combined flow (NISTIR 5384; CFAST, NIST TN 1889v1 Eq. 4.10): the exchange falls linearly with the
	// pressure a net outflow takes, to nothing at dP_flood = C_s^2 g drho D^5 / (2 A^2), C_s 0.754; an orifice's flow
	// (C_D 0.61) at that pressure floods it
	const double d = 0.03, flood = 0.61 * 0.754 * std::sqrt(9.80665 * (above - below) * std::pow(d, 5.0) / below);
	CHECK(lab::walls::exchange_left(0.0, d, below, above) == 1.0);
	CHECK(lab::walls::exchange_left(0.5 * flood, d, below, above) == doctest::Approx(0.75));
	CHECK(lab::walls::exchange_left(flood, d, below, above) == 0.0);
	CHECK(lab::walls::exchange_left(2.0 * flood, d, below, above) == 0.0);
}

namespace {

void completed(pupil::Pupil &p) {
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
	for (const std::string &r : p.tutorial().results) {
		MESSAGE(r);
	}
}

void type_report(pupil::Pupil &p, const std::vector<double> &typed) {
	for (size_t k = 0; k < typed.size(); ++k) {
		if (!p.ui->tutorial()->report()[k].choices.empty()) {
			continue;
		}
		p.click("report:" + std::to_string(k));
		for (int b = 0; b < 20; ++b) {
			p.ui->key(lab::Ui::KeyBackspace);
		}
		char number[32];
		std::snprintf(number, sizeof number, "%.6g", typed[k]);
		p.type(number);
	}
}

} // namespace

TEST_CASE("experiment magnesium_oxide: followed with its own gestures, strict, the crucible's gain gives Mg : O one to one, and the report holds (Stage 111)") {
	pupil::Pupil p("data/benches/magnesium_oxide.json", "data/tutorials/magnesium_oxide.json");
	pupil::follow_through(p, 3600);
	completed(p);
	std::vector<double> grams;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.quantity.what == "reads_g") {
			grams.push_back(e.value);
		}
	}
	REQUIRE(grams.size() >= 3);
	const double mg = grams[1] - grams[0], o = grams[2] - grams[1], ratio = (mg / 24.305) / (o / 15.999);
	MESSAGE("magnesium " << mg << " g, oxygen " << o << " g: Mg : O " << ratio);
	CHECK(ratio == doctest::Approx(1.0).epsilon(0.05));
	type_report(p, { mg, o, ratio });
	p.click("report:3:0"); // MgO
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment magnesium_oxide: played as a person plays it, strict, it completes (Stage 111)") {
	pupil::Pupil p("data/benches/magnesium_oxide.json", "data/tutorials/magnesium_oxide.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment magnesium_oxide: followed with its own gestures, free, it completes (Stage 111)") {
	pupil::Pupil p("data/benches/magnesium_oxide.json", "data/tutorials/magnesium_oxide.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}

TEST_CASE("measured: a porcelain crucible is CoorsTek's 66136, 50 mm across its top and 31 mm high, of their porcelain, 2.40 g/cm^3 and 5.0 W/m K (Stage 111)") {
	const lab::glass::Vessel *g = lab::glass::find("crucible", 30.0);
	REQUIRE(g != nullptr);
	CHECK(g->diameter == doctest::Approx(5.0).epsilon(1e-6)); // cm
	CHECK(g->height == doctest::Approx(3.1).epsilon(1e-6));
	MESSAGE("its inside to the brim: " << g->volume_below(g->height) << " mL");
	CHECK(g->volume_below(g->height) == doctest::Approx(30.0).epsilon(0.15));
	CHECK(lab::instruments::wall_density("porcelain") == doctest::Approx(2.40));
}

TEST_CASE("a speck of liquid leaves a vessel's mouth as it is with none: what it holds must outlast the vapour over it to hold its gas at saturation (Stage 548)") {
	// hydrogen in three open flasks, 2 mg of water in each as vapour: one with no more, one with a quantum of sulfuric acid,
	// whose hold on water leaves a speck of liquid that never dries, one with 20 g of water. The speck kept its flask to
	// diffusion too. (Stage 721, the user: "narrow the wet vessel rule as recommended": only the liquid's own vapour keeps
	// to diffusion; every other gas, this hydrogen, crosses a wet vessel's mouth by buoyancy as a dry one's. So the wet
	// flask's hydrogen goes as the dry one's, a little faster (its water's vapour, rising to saturation, pushes gas out),
	// and the speck's is the dry one's). (Stage 753, inbox q586) The rule is held under its own assumption, each flask's gas
	// mixed: under 753's layers a flask's hydrogen set out lies at its top and leaves faster than mixed, and a warm wet
	// flask's is mixed by its convection (data/simplifications.json, layer_mixing_ignores_stability), so the wet flask's
	// would be held to a mixing this test is not about. Mixed as the game mixes it: each flask set out stoppered, its
	// stopper taken off after its first step (a layer's gases named in a cell that holds them already are mixed)
	const auto left = [](const std::string &more, bool mixed = true) {
		auto l = open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "stopper", "kind": "stopper", "wall": "latex", "wall_g": 8, "hold_n": 30, "loss": 0.1, "at": [20, 7]},
			{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [12, 7],
				"contents": {"hydrogen": {"g": 0.015}, )" + more + "}}]}");
		if (mixed) {
			must(*l, R"({"do": "attach", "item": "stopper", "to": "flask"})");
			run(*l, 1.0 / 60.0);
			must(*l, R"({"do": "detach", "item": "stopper"})");
		}
		run(*l, 10.0);
		const lab::ItemView flask = item(*l, "flask");
		MESSAGE(more << ": " << lab::grams(flask, "hydrogen") << " g of hydrogen after 10 s, " << lab::grams(flask, "water") << " g of water, " << lab::grams(flask, "steam") << " of steam");
		CHECK(l->view().conserved);
		return std::tuple{ lab::grams(flask, "hydrogen"), lab::grams(flask, "water"), flask.gas_ml, lab::grams(flask, "steam") };
	};
	const auto dry = left(R"("water": {"g": 0.002})"), speck = left(R"("water": {"g": 0.002}, "sulfuric_acid_aq": {"mol": 1e-12})"), wet = left(R"("water": {"g": 20})");
	const auto [dry_h, dry_w, dry_ml, dry_steam] = dry;
	const auto [speck_h, speck_w, speck_ml, speck_steam] = speck;
	const auto [wet_h, wet_w, wet_ml, wet_steam] = wet;
	CHECK(dry_w == 0.0);
	CHECK(speck_w > 0.0);
	CHECK(speck_w < 1e-8);
	// (Stage 721) the wet flask's hydrogen, expected from the dry one's: the mouth's buoyant exchange carries the same
	// volume a second out of each (its law reads the mouth, not the gas behind it), so a share of its gas goes as exp(-Q t
	// / V), V its gas's volume: the dry flask's share left raised to V_dry / V_wet. And the water's vapour, rising to
	// saturation, pushes out as much gas as it adds, its hydrogen at its share: (1 - the steam it gained over the gas's
	// moles). Left out: the exchange's drive reads the gas without its vapour (some 2 % of it at 20 C, 18 g/mol against the
	// mixture's 10), its speed as the root of the density's deficit, so about 1 % of the rate, some 1 % of what is left.
	// Held to 3 %, set from that before the numbers were read
	const double h0 = 0.015, gas_mol = 101325.0 * wet_ml * 1e-6 / (8.314462618 * 293.15);
	const double expected = h0 * std::pow(dry_h / h0, dry_ml / wet_ml) * (1.0 - (wet_steam - 0.002) / 18.015 / gas_mol);
	MESSAGE("the wet flask's hydrogen: " << wet_h << " g, expected " << expected << " g (gas " << wet_ml << " mL against the dry one's " << dry_ml << ")");
	CHECK(wet_h < dry_h); // (the narrowed rule: as from a dry flask, and a little faster)
	CHECK(wet_h == doctest::Approx(expected).epsilon(0.03));
	CHECK(std::fabs(speck_h - dry_h) < 1e-3 * dry_h); // (a few quanta: the dry one's, not a wet one's)
	// (Stage 753) the dry flask set out as it is, its hydrogen laid at its top: at its mouth the pure gas, which leaves
	// faster than the same gas mixed
	const double laid_h = std::get<0>(left(R"("water": {"g": 0.002})", false));
	MESSAGE("the dry flask's hydrogen laid: " << laid_h << " g, mixed: " << dry_h << " g");
	CHECK(laid_h < dry_h);
}

TEST_CASE("a speck of water in a bed heats its crucible's wall no more than none: a film wets the wall by what it covers (Stage 548)") {
	// 2 g of barium sulfate over a burner, dry, and with a quantum of sulfuric acid whose water stays: the wall beside the
	// bed was heated as by a pool of its height
	const auto after = [](const std::string &more) {
		auto l = open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "crucible", "kind": "vessel", "glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 22, "at": [12, 7],
				"contents": {"barium_sulfate": {"g": 2.0, "particles": 100000})" + more + R"(}},
			{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})");
		must(*l, R"({"do": "heat", "burner": "burner", "vessel": "crucible"})");
		must(*l, R"({"do": "valve", "burner": "burner", "to": 0.3})");
		run(*l, 30.0);
		CHECK(l->view().conserved);
		const lab::ItemView crucible = item(*l, "crucible");
		MESSAGE((more.empty() ? "dry" : more) << ": " << crucible.celsius << " C after 30 s, " << lab::grams(crucible, "water") << " g of water");
		return std::pair{ crucible.celsius, lab::grams(crucible, "water") };
	};
	const auto dry = after(""), speck = after(R"(, "water": {"g": 1e-9}, "sulfuric_acid_aq": {"mol": 1e-12})");
	CHECK(dry.first > 40.0);
	CHECK(speck.second > 0.0);
	CHECK(speck.second < 1e-8);
	CHECK(std::fabs(speck.first - dry.first) < 0.1);
}

TEST_CASE("a speck of water in a beaker heats what stands in it no more than none: its base meets the liquid by what that covers (Stage 562)") {
	// 40 g of water at 80 C in a small beaker, standing in a wide one that holds air alone, the air and a speck of water a
	// quantum of sulfuric acid keeps, or 100 g of water
	const auto after = [](const std::string &holds) {
		auto l = open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "bath", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 300, "at": [12, 7], "contents": {)" + holds + R"(}},
			{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 25, "celsius": 80, "at": [20, 7], "contents": {"water": {"g": 40}}}],
			"setup": [{"do": "stand", "item": "dish", "in": "bath"}]})");
		run(*l, 60.0);
		CHECK(l->view().conserved);
		MESSAGE((holds.empty() ? "dry" : holds) << ": " << item(*l, "dish").celsius << " C after 60 s, " << lab::grams(item(*l, "bath"), "water") << " g of water round it");
		return std::pair{ item(*l, "dish").celsius, lab::grams(item(*l, "bath"), "water") };
	};
	const auto dry = after(""), speck = after(R"("sulfuric_acid_aq": {"mol": 1e-12}, "water": {"g": 1e-9})"), wet = after(R"("water": {"g": 100})");
	CHECK(speck.second > 0.0);
	CHECK(speck.second < 1e-8);
	CHECK(wet.first < dry.first - 2.0);
	CHECK(std::fabs(speck.first - dry.first) < 0.01 * (dry.first - wet.first));
}
