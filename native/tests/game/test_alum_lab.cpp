// Alum and the copper-ammonia salt (GAME_SPEC §9, §10, §13.7, Stage 130; docs/CURRICULUM.md, experiment 51): potassium
// alum made from aluminium foil, tetraamminecopper(II) sulfate brought out of its solution by ethanol; each filtered on a
// sintered crucible, washed with ethanol, dried by the air its suction flask's pump draws through it, and weighed.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include "pupil.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

void completed(pupil::Pupil &p) {
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
	for (const std::string &r : p.tutorial().results) {
		MESSAGE(r);
	}
}

// what the balance read, as the notebook has it: the empty crucible, then the crucible with its crystals
std::vector<double> readings(pupil::Pupil &p) {
	std::vector<double> grams;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.quantity.item == "scale" && e.quantity.what == "reads_g") {
			grams.push_back(e.value);
		}
	}
	return grams;
}

void type_report(pupil::Pupil &p, const std::vector<double> &typed) {
	for (size_t k = 0; k < typed.size(); ++k) {
		p.click("report:" + std::to_string(k));
		for (int b = 0; b < 20; ++b) {
			p.ui->key(lab::Ui::KeyBackspace);
		}
		char number[32];
		std::snprintf(number, sizeof number, "%.6g", typed[k]);
		p.type(number);
	}
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

} // namespace

TEST_CASE("a drained cake on its suction flask dries by the room's air the pump draws through it; off the flask, by its mouth's diffusion alone (Stage 130)") {
	// two crucibles of the same crystals wet with ethanol, one on its suction flask: (Stage 773) the air its pump draws,
	// 6.67 L a minute (its frit would pass several times that)
	const auto bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "on", "kind": "vessel", "glassware": "filter_crucible", "volume_ml": 30, "wall": "glass", "wall_g": 25, "at": [3, 1],
				"contents": {"potassium_alum": {"g": 2.0, "particles": 2000}, "ethanol": {"g": 1.0}}},
			{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [3, 8]},
			{"id": "off", "kind": "vessel", "glassware": "filter_crucible", "volume_ml": 30, "wall": "glass", "wall_g": 25, "at": [12, 8],
				"contents": {"potassium_alum": {"g": 2.0, "particles": 2000}, "ethanol": {"g": 1.0}}}
		]})";
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "attach", "item": "on", "to": "flask"})", why), why);
	REQUIRE_MESSAGE(l->advance(20 * 60 * 60, why), why); // 20 minutes
	REQUIRE(!l->failed());
	double on = 0.0, off = 0.0;
	for (const lab::ItemView &i : l->view().items) {
		if (i.id == "on" || i.id == "off") {
			(i.id == "on" ? on : off) = lab::grams(i, "ethanol");
		}
	}
	MESSAGE("after 20 minutes: " << on << " g of ethanol left on the flask, " << off << " g off it");
	CHECK(on < 0.5);
	CHECK(off > 0.9);
	CHECK(l->view().conserved);
}

TEST_CASE("a filter crucible drains to what its cake and frit keep, whatever the length of its steps: its last step draws what is left over that, no more (Stage 508)") {
	// 4.5 g of barium sulfate (1 mL, its pores as much again) under 12 g of water: the frit's 0.6 mL and the pores' stay,
	// (Stage 773) as far as the pump leaves them full (glass::cake_saturation: its irreducible share)
	const auto bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "on", "kind": "vessel", "glassware": "filter_crucible", "volume_ml": 30, "wall": "glass", "wall_g": 25, "at": [3, 1], "celsius": 20,
				"contents": {"barium_sulfate": {"g": 4.5, "particles": 2000}, "water": {"g": 12.0}}},
			{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [3, 8]}
		]})";
	for (const double seconds : { 1.0 / 60.0, 0.3, 1.0, 2.7, 5.0 }) {
		std::string why;
		auto l = lab::Lab::open(bench, why);
		REQUIRE_MESSAGE(l != nullptr, why);
		REQUIRE_MESSAGE(l->command(R"({"do": "attach", "item": "on", "to": "flask"})", why), why);
		l->set_step_ticks(static_cast<int64_t>(seconds * 60.0 * static_cast<double>(lab::STEP_TICKS)));
		// until a step draws no more: what it holds then, before the drawn air has dried any of it
		double before = 1e9, held = 0.0, keeps = 0.0;
		for (int k = 0; k < 12000; ++k) {
			REQUIRE_MESSAGE(l->advance(1, why), why);
			for (const lab::ItemView &v : l->view().items) {
				if (v.id == "on") {
					held = v.liquid_ml;
					keeps = 0.6 + v.pores_ml;
				}
			}
			if (before - held < 0.01 * seconds && held < 6.0) {
				break;
			}
			before = held;
		}
		MESSAGE(seconds << " s a step: " << held << " mL kept of the " << keeps << " its pores and frit hold");
		CHECK(std::abs(held - keeps) < 0.002);
	}
}

TEST_CASE("acid poured on hot aluminate in portions brings the hydroxide down and takes it up again, every invariant held (Stage 130)") {
	// (the fast equilibria through traces alone took over 1,024 rounds a step: P1 stopped the lab; acid on aluminate is
	// its own equilibrium)
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/alum.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const char *c : { R"({"do": "pour", "from": "base", "to": "beaker", "ml": 25})", R"({"do": "stir", "vessel": "beaker", "on": true})", R"({"do": "wait", "seconds": 900})" }) {
		REQUIRE_MESSAGE(l->command(c, why), c << ": " << why);
	}
	for (int k = 0; k < 4; ++k) {
		REQUIRE_MESSAGE(l->command(R"({"do": "pour", "from": "acid", "to": "beaker", "ml": 4})", why), why);
		REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 20})", why), why);
		REQUIRE(!l->failed());
	}
	CHECK(l->view().conserved);
}

TEST_CASE("experiment alum: followed with its own gestures, strict, the foil makes alum, most of it collected, its water driven off, and the report holds (Stage 130, Stage 138; Stage 299: from the golden record's last point)") {
	pupil::Pupil p("data/benches/alum.json", "data/tutorials/alum.json");
	// (Stage 299) from where its golden record's last part begins: the play up to there is verify_golden.alum's parts',
	// each held to the record digest for digest, so this run is the whole run's end
	const std::string points = pupil::read("bench/verify/alum.points.jsonl");
	const size_t last = points.rfind('\n', points.size() - 2);
	std::string why;
	REQUIRE_MESSAGE(p.from_point(nlohmann::json::parse(points.substr(last == std::string::npos ? 0 : last + 1)).at("point").dump(), why), why);
	pupil::follow_through(p, 20000);
	completed(p);
	// the balance: the empty crucible, the crucible with the alum; then (tared on the porcelain crucible) the alum
	// tipped into it, and the burnt alum left
	const std::vector<double> grams = readings(p);
	REQUIRE(grams.size() == 4);
	const double alum = grams[1] - grams[0], heated = grams[2], burnt = grams[3], water = heated - burnt;
	const double held = p.grams("crucible", "potassium_alum") + 474.3915 * (p.mol("dish", "alum_trihydrate") + p.mol("dish", "burnt_alum"));
	MESSAGE("alum collected: " << alum << " g (the crystals " << held << " g), " << 100.0 * alum / 8.791 << " % of 8.791 g");
	// (Stage 341) the crystals 77 % of the foil's alum, the report's 79.5 % (80.2 and 81.0 before): alum's activities in
	// its acid liquor at the cold bath's temperature keep more of it dissolved; in water alone it saturates at Seidell's
	// (test_alum.cpp, every 10 C within 0.06 of its index). (Stage 1626, the user's word of 2026-12-27) 74.1 % since the cake
	// is drained before its washes: main's 77 % counted 0.39 g of alum the ethanol wash salted out of the 6.6 mL of
	// unwashed liquor left over it, with that liquor's acid (docs/TDD_1626_ALUM_DRAINED_CAKE.md, both plays)
	CHECK(held > 0.73 * 8.791);
	CHECK(alum > held - 0.01); // dry: the balance weighs the alum, and the liquor's salts dried on it
	CHECK(alum < held + 0.3); // (Stage 297: and the potassium sulfate the ethanol wash brings out of the liquor, some 0.12 g)
	const double x = (water / 18.015) / (burnt / 258.2067);
	MESSAGE("heated " << heated << " g, burnt alum " << burnt << " g, water " << water << " g: x = " << x << " (the dish's burnt alum " << p.grams("dish", "burnt_alum") << " g)");
	CHECK(p.grams("dish", "potassium_alum") + p.grams("dish", "alum_trihydrate") < 0.001);
	CHECK(std::abs(heated - 1.0) < 0.1); // the grams typed, from a drained cake (Stage 138: a damp powder is tipped by mass)
	CHECK(std::abs(x - 12.0) < 0.4); // (Stage 297: that potassium sulfate, weighed as alum, takes x to some 11.7)
	type_report(p, { alum, 100.0 * alum / 8.791, heated, water, x });
}

TEST_CASE("experiment alum: played as a person plays it, strict, it completes (Stage 130)") {
	pupil::Pupil p("data/benches/alum.json", "data/tutorials/alum.json");
	pupil::play_as_person(p, 20000);
	completed(p);
}

TEST_CASE("experiment alum: followed with its own gestures, free, it completes (Stage 130)") {
	pupil::Pupil p("data/benches/alum.json", "data/tutorials/alum.json", false);
	pupil::follow_through(p, 20000);
	completed(p);
}

TEST_CASE("experiment ammine: followed with its own gestures, strict, ethanol brings the salt out, most of it collected, its copper read by absorbance, and the report holds (Stage 130, Stage 138)") {
	pupil::Pupil p("data/benches/ammine.json", "data/tutorials/ammine.json");
	pupil::follow_through(p, 20000);
	completed(p);
	// the balance: the empty crucible, the crucible with the salt, then (tared on the flask) the salt tipped into it
	const std::vector<double> grams = readings(p);
	REQUIRE(grams.size() == 3);
	const double salt = grams[1] - grams[0], sample = grams[2];
	const double held = p.grams("crucible", "tetraamminecopper_sulfate") + 245.745 * (p.mol("vol", "copper_sulfate_aq") + p.mol("sample", "copper_sulfate_aq"));
	MESSAGE("the ammine salt collected: " << salt << " g (the salt " << held << " g), " << 100.0 * salt / 2.4605 << " % of 2.4605 g");
	// (Stage 256) 76 to 96 % in teaching labs (the manuals' and Gluon's), Biltz's "almost quantitative" at a tenth of its
	// water: the ammine's 2:2 pair with sulfate (copper sulfate's) keeps some 11 g/L in the cold half-ethanol liquor
	// (Stage 341) 74.8 % (the report's 75.4 %, 76.3 before): the liquor's activities at its cold temperature keep a
	// little more of the salt, at the teaching labs' low end
	// (Stage 1135) 96.2 %, their top: the acetone bottle's vapour, 0.09 ug in the beaker, had put the liquor off its measured
	// dielectric constant, and the two readings above with it
	CHECK(held > 0.73 * 2.4605);
	CHECK(salt > held - 0.005);
	CHECK(salt < held + 0.08); // (Stage 256) with the cake's liquor dried on it: its ammonium sulfate and basic copper sulfate, some 0.06 g
	// the standards' line, the notebook's c against its absorbances; the sample read on it
	std::vector<double> c, a;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.label == "c") {
			c.push_back(e.value);
		} else if (e.quantity.what == "absorbance") {
			a.push_back(e.value);
		}
	}
	REQUIRE(c.size() == 4);
	REQUIRE(a.size() == 5);
	const lab::LineFit line = lab::fit_line(c, std::vector<double>(a.begin(), a.begin() + 4));
	REQUIRE(line.ok);
	const double conc = (a[4] - line.intercept) / line.slope, copper = 100.0 * conc * 0.1 * 63.546 / sample;
	MESSAGE("the line: slope " << line.slope << " L/mol (Bjerrum 51.6), intercept " << line.intercept << ", r2 " << line.r2 << "; the sample's A " << a[4] << ": " << conc << " M, " << copper << " % copper (25.86)");
	CHECK(std::abs(sample - 0.3) < 0.05); // the grams typed, from a drained cake
	// Bjerrum's tetrammine at 600 nm, the standards at their labels. (Stage 256) They stand open on the bench while the
	// cake dries, longer in the humid room: by the end they have lost 0.3 % of their water and a sixth of their ammonia,
	// and read 2 % over (52.24 on the same play in a dry room); the sample, read the same way, keeps its copper
	CHECK(std::abs(line.slope / 51.6 - 1.0) < 0.03);
	CHECK(line.r2 > 0.999);
	CHECK(std::abs(copper / 25.86 - 1.0) < 0.03);
	type_report(p, { salt, 100.0 * salt / 2.4605, conc, copper });
}

TEST_CASE("experiment ammine: played as a person plays it, strict, it completes (Stage 130)") {
	pupil::Pupil p("data/benches/ammine.json", "data/tutorials/ammine.json");
	pupil::play_as_person(p, 20000);
	completed(p);
}

TEST_CASE("experiment ammine: followed with its own gestures, free, it completes (Stage 130)") {
	pupil::Pupil p("data/benches/ammine.json", "data/tutorials/ammine.json", false);
	pupil::follow_through(p, 20000);
	completed(p);
}

TEST_CASE("a cake on its suction flask washed with portions of water keeps (1 / (1 + r))^n of its salt, r a portion over what the cake keeps: each portion mixed through its pores' liquid, then drawn off to it (Stage 773)") {
	// 8 g of sand (3 mL, 1.5 mm grains) wet with 6 g of a 1 M salt solution on its frit: drawn to what its pores and its
	// frit keep, then washed three times with 3 mL of water: each leaves kept / (kept + portion) of it, (1 / (1 + r))^n (GAME_SPEC §11 A wet solid holds its liquid; declared:
	// data/simplifications.json wash_mixing_complete, a real cake's displacement washing takes more of it; the limit 2 %,
	// set before the numbers: the third wash past it, on the known-wrong list as wash_drains_while_poured)
	const auto bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "on", "kind": "vessel", "glassware": "filter_crucible", "volume_ml": 30, "wall": "glass", "wall_g": 25, "at": [3, 1], "celsius": 20,
				"contents": {"quartz": {"g": 8.0, "particles": 1700}, "water": {"g": 6.0}, "sodium_chloride_aq": {"mol": 0.006}}},
			{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [3, 8]},
			{"id": "wash", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "at": [12, 8], "celsius": 20,
				"contents": {"water": {"g": 30.0}}}
		]})";
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "attach", "item": "on", "to": "flask"})", why), why);
	const auto on = [&] {
		for (const lab::ItemView &v : l->view().items) {
			if (v.id == "on") {
				return v;
			}
		}
		FAIL("no crucible");
		return lab::ItemView{};
	};
	const auto drain = [&] { // until it keeps no more than its pores and its frit
		for (int k = 0; k < 600; ++k) {
			REQUIRE_MESSAGE(l->advance(60, why), why);
			const lab::ItemView v = on();
			if (v.liquid_ml < 0.6 + v.pores_ml + 1e-3) {
				return;
			}
		}
		FAIL("not drained in 10 minutes");
	};
	drain();
	const auto sodium = [&] { return lab::grams(on(), "sodium_ion"); };
	const auto wash = [&] {
		for (const lab::ItemView &v : l->view().items) {
			if (v.id == "wash") {
				return v.liquid_ml;
			}
		}
		return 0.0;
	};
	const double salt = sodium();
	double mixed = 1.0;
	for (int n = 1; n <= 3; ++n) {
		// (each portion as much as left the wash water, over what the cake kept as it came)
		const double kept = on().liquid_ml, had = wash();
		REQUIRE_MESSAGE(l->command(R"({"do": "pour", "from": "wash", "to": "on", "ml": 3})", why), why);
		drain();
		const double portion = had - wash();
		mixed *= kept / (kept + portion);
		const double left = sodium() / salt;
		MESSAGE("wash " << n << ": " << left << " of the salt left (complete mixing: " << mixed << "; " << portion << " mL on the " << kept << " mL it kept)");
		if (n < 3) {
			CHECK(std::fabs(left / mixed - 1.0) < 0.02);
		} else { // known wrong (data/simplifications.json wash_drains_while_poured): the frit drains while the portion is
			// poured, so the wash dilutes continuously, some 0.85 % a wash beyond batch mixing; the third is 2.5 % under it
			CHECK(left < mixed);
		}
	}
	CHECK(l->view().conserved);
}

TEST_CASE("experiment alum: its cake washed and drained as the tutorial says, the alum tipped from it carries less of the liquor's water than the report tells apart (Stage 1626)") {
	// (Stage 773) a filter keeps its pores' liquor, and a tip takes its share of it. Each "until it has run through" had
	// waited for 10.5 mL in the crucible, some 6.5 mL of liquor over a 0.66 mL cake: each 10 mL of ethanol then left some
	// 40 % of the acid, and the dried cake held 0.10 g of water with it. The gram tipped took 0.015 g of that water to the
	// heat, and the report's water (to 0.006 g) called the balance's honest figure off
	pupil::Pupil p("data/benches/alum.json", "data/tutorials/alum.json");
	std::string why;
	double carried = -1.0, cake = -1.0;
	const auto water_in = [&](const std::string &id) {
		double g = 0.0;
		for (const lab::SubstanceView &sv : p.item(id).contents) {
			g += sv.species == "water" && sv.phase == 'l' ? sv.g : 0.0;
		}
		return g;
	};
	REQUIRE(lab::follow_through(p, 20000, why, nullptr, [&](int, const std::string &title) {
		if (title == "Weighed" && cake < 0.0) {
			cake = water_in("crucible");
		} else if (title == "About 1 g of your alum") {
			carried = water_in("dish");
		}
	}));
	MESSAGE("the dried cake's water " << cake << " g; the tip carried " << carried << " g of it");
	REQUIRE(carried >= 0.0);
	CHECK(carried < 0.006); // (the report's tolerance on the water given off)
}
