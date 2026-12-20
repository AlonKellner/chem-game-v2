// A spirit burner's wick and its fuels (GAME_SPEC §13, The spirit burner; Stage 587): its wick turned up or down on the
// burner's slider (the `valve` command), its burning surface the wick's top and sides, Spalding's rate going as the
// radius of a sphere of that surface; its bottle filled with ethanol, methanol or propan-2-ol, each its own film.
#include "chem/builtin_ids.hpp"
#include "chem/species.hpp"
#include "lab/flame.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace {

std::string bench(const std::string &burner = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30)" + burner + R"(, "at": [10, 12]}]})";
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

lab::ItemView lamp(const lab::Lab &l) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == "lamp") {
			return i;
		}
	}
	FAIL("no lamp");
	return lab::ItemView{};
}

// what its bottle and wick hold of its fuel, liquid and vapour, g
double fuel_g(const lab::Lab &l) {
	const lab::ItemView v = lamp(l);
	double g = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		g += s.species == v.fuel || s.species == v.fuel + "_vapour" ? s.g : 0.0;
	}
	return g;
}

// its burning over a minute lit, g/s
double burns(lab::Lab &l) {
	must(l, R"({"do": "light", "burner": "lamp"})");
	run(l, 20.0);
	REQUIRE(lamp(l).lit);
	const double before = fuel_g(l);
	run(l, 60.0);
	return (before - fuel_g(l)) / 60.0;
}

} // namespace

TEST_CASE("spirit burner: its wick as it is made burns at Spalding's rate to the bit; turned up it burns faster, down slower, as its surface's sphere (Stage 587)") {
	const lab::flame::Spirit &s = lab::flame::spirit();
	CHECK(lab::flame::wick_share(s, s.wick_mm) == 1.0);
	// (the wick's top and sides, pi r^2 + 2 pi r h, as a sphere's 4 pi R^2: the rate goes as R)
	const double r = s.wick_radius * 1e3;
	for (const double h : { 1.0, 2.5, 7.0, 9.0 }) {
		CHECK(lab::flame::wick_share(s, h) == doctest::Approx(std::sqrt(r * r / 4.0 + r * h / 2.0) / std::sqrt(r * r / 4.0 + r * s.wick_mm / 2.0)).epsilon(1e-12));
	}
	auto made = open(bench());
	const double rate = burns(*made);
	CHECK(rate == doctest::Approx(lab::flame::wick_kg_s(s) * 1000.0).epsilon(1e-3));
	CHECK(lamp(*made).wick_mm == s.wick_mm);
	// a bench that names its wick at the height it is made at burns as one that names none, to the bit
	auto named = open(bench(R"(, "wick_mm": 4.5)"));
	CHECK(burns(*named) == rate);
	auto high = open(bench(R"(, "wick_mm": 9)")), low = open(bench(R"(, "wick_mm": 1)"));
	const double up = burns(*high), down = burns(*low);
	MESSAGE("a minute's burning, g: 1 mm " << down * 60.0 << ", 4.5 mm " << rate * 60.0 << ", 9 mm " << up * 60.0);
	CHECK(up / rate == doctest::Approx(lab::flame::wick_share(s, 9.0)).epsilon(5e-3));
	CHECK(down / rate == doctest::Approx(lab::flame::wick_share(s, 1.0)).epsilon(5e-3));
	CHECK(lamp(*high).burning > lamp(*made).burning); // (its flame drawn taller)
	std::string why;
	CHECK(lab::Lab::open(bench(R"(, "wick_mm": 12)"), why) == nullptr);
}

TEST_CASE("spirit burner: its wick turned on the burner's slider while it burns, the rate follows, and a save keeps the wick (Stage 587)") {
	const lab::flame::Spirit &s = lab::flame::spirit();
	auto l = open(bench());
	const double rate = burns(*l);
	CHECK(lamp(*l).valve == doctest::Approx((s.wick_mm - s.wick_least_mm) / (s.wick_most_mm - s.wick_least_mm)).epsilon(1e-12));
	must(*l, R"({"do": "valve", "burner": "lamp", "to": 1})");
	CHECK(lamp(*l).wick_mm == s.wick_most_mm);
	run(*l, 20.0);
	const double before = fuel_g(*l);
	run(*l, 60.0);
	CHECK((before - fuel_g(*l)) / 60.0 / rate == doctest::Approx(lab::flame::wick_share(s, s.wick_most_mm)).epsilon(5e-3));
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(lamp(*again).wick_mm == s.wick_most_mm);
	run(*l, 5.0);
	run(*again, 5.0);
	CHECK(l->digest() == again->digest());
}

namespace {

// Spalding's transfer number of a liquid fuel by the game's table at Kanury's conditions (Arpaci and Selamet's print of
// his table: 20 C, air's oxygen 0.232 by mass, the film's c_p 0.31 cal/g C): its vapour's lower heat of burning, its
// heat to boil at its boiling point (the table's: its vapour's and liquid's enthalpies carried there by their c_p) and
// its liquid's warming from the room to it
double spalding(const std::string &liquid, double boils_k) {
	const chem::SpeciesTable &t = chem::builtin_species();
	const chem::SpeciesDef &l = t.species(t.find(liquid)), &g = t.species(t.find(liquid + "_vapour"));
	const double kg_mol = static_cast<double>(t.molar_mass_ug(t.find(liquid))) * 1e-9;
	double c = 0.0, h = 0.0, o = 0.0;
	for (int e = 0; e < t.element_count(); ++e) {
		const double n = static_cast<double>(l.atoms[static_cast<size_t>(e)]);
		c = t.element(e).symbol == "C" ? n : c;
		h = t.element(e).symbol == "H" ? n : h;
		o = t.element(e).symbol == "O" ? n : o;
	}
	const double co2 = t.species(chem::builtin::carbon_dioxide).hf, steam = t.species(t.find("steam")).hf;
	const double heat = (g.hf - c * co2 - h / 2.0 * steam) / kg_mol; // J/kg of vapour
	const double oxygen = (c + h / 4.0 - o / 2.0) * 0.031998 / kg_mol; // kg of oxygen a kg
	const double room = 293.15, film_cp = 0.31 * 4184.0;
	const double boil = (g.hf - l.hf + (g.cp - l.cp) * (boils_k - 298.15)) / kg_mol;
	return (0.232 * heat / oxygen - film_cp * (boils_k - room)) / (boil + l.cp / kg_mol * (boils_k - room));
}

} // namespace

TEST_CASE("estimated: methanol's and propan-2-ol's transfer numbers are Spalding's by the game's table at Kanury's conditions, scaled to his ethanol's 3.25 (Stage 587)") {
	// (their boiling points the NIST WebBook's averages: 351.4, 337.8, 355.5 K)
	const double ethanol = spalding("ethanol", 351.4), scale = lab::flame::spirit().b_number / ethanol;
	MESSAGE("ethanol's by the table " << ethanol << ", Kanury's " << lab::flame::spirit().b_number << " (" << scale << " of it)");
	CHECK(scale == doctest::Approx(1.10).epsilon(0.02)); // (his some tenth over what the table gives: the method's error)
	REQUIRE(lab::flame::spirit_of("methanol") != nullptr);
	REQUIRE(lab::flame::spirit_of("isopropanol") != nullptr);
	CHECK(lab::flame::spirit_of("methanol")->b_number == doctest::Approx(scale * spalding("methanol", 337.8)).epsilon(5e-4));
	CHECK(lab::flame::spirit_of("isopropanol")->b_number == doctest::Approx(scale * spalding("isopropanol", 355.5)).epsilon(5e-4));
	CHECK(lab::flame::spirit_of("ethanol") == &lab::flame::spirit());
	CHECK(lab::flame::spirit_of("hexane") == nullptr);
}

TEST_CASE("measured: a spirit burner of methanol or propan-2-ol lights over its autoignition (CAMEO's 464 and 399 C) and radiates 0.22 of what it burns (Stage 587)") {
	CHECK(lab::flame::spirit_of("methanol")->autoignition == doctest::Approx(464.0 + 273.15));
	CHECK(lab::flame::spirit_of("isopropanol")->autoignition == doctest::Approx(399.0 + 273.15));
	CHECK(lab::flame::spirit_of("methanol")->radiant_fraction == 0.22);
	CHECK(lab::flame::spirit_of("isopropanol")->radiant_fraction == 0.22);
}

TEST_CASE("spirit burner: of methanol or propan-2-ol it burns at its own Spalding's rate, and alone, radiating nothing, its flame stands at its fuel's adiabatic flame temperature (Stage 587)") {
	struct Case {
		const char *fuel;
		double adiabatic_k; // (data/flame.json "field" "fuels": the liquid's, Cantera with NASA Glenn's data)
	};
	for (const Case c : { Case{ "methanol", 2151.0 }, Case{ "isopropanol", 2210.0 } }) {
		CAPTURE(c.fuel);
		const lab::flame::Spirit &s = *lab::flame::spirit_of(c.fuel);
		auto l = open(bench(std::string(R"(, "fuel": ")") + c.fuel + R"(")"));
		CHECK(lamp(*l).fuel == c.fuel);
		CHECK(fuel_g(*l) == doctest::Approx(30.0).epsilon(1e-4)); // (methanol's vapour, twice ethanol's, some of it in its wick)
		const double rate = burns(*l);
		MESSAGE(std::string(c.fuel) << " burns " << rate * 60.0 << " g a minute (ethanol's " << lab::flame::wick_kg_s(lab::flame::spirit()) * 6e4 << ")");
		CHECK(rate == doctest::Approx(lab::flame::wick_kg_s(s) * 1000.0).epsilon(1e-3));
		auto alone = open(bench(std::string(R"(, "radiant_fraction": 0, "fuel": ")") + c.fuel + R"(")"));
		must(*alone, R"({"do": "light", "burner": "lamp"})");
		run(*alone, 30.0);
		double sum = 0.0;
		for (int k = 0; k < 60; ++k) {
			run(*alone, 0.5);
			sum += lamp(*alone).celsius + 273.15;
		}
		MESSAGE("its zone at " << sum / 60.0 << " K");
		CHECK(sum / 60.0 == doctest::Approx(c.adiabatic_k).epsilon(0.01));
		// (its save keeps its fuel)
		std::string why;
		auto again = lab::Lab::load(l->save(), why);
		REQUIRE_MESSAGE(again != nullptr, why);
		CHECK(lamp(*again).fuel == c.fuel);
	}
	std::string why;
	CHECK(lab::Lab::open(bench(R"(, "fuel": "water")"), why) == nullptr);
}

TEST_CASE("ui: a spirit burner chosen, its wick is its slider, in mm, its match and cap under it; a person turns it up at their pace (Stage 587)") {
	std::string why;
	auto ui = lab::Ui::open(bench(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	float x = 0, y = 0;
	REQUIRE(ui->locate("item:lamp", x, y));
	ui->pointer(x, y, false, lab::Ui::ModRight); // (an item chosen by the right button)
	ui->pointer(x, y, true, lab::Ui::ModRight);
	ui->pointer(x, y, false, lab::Ui::ModRight);
	ui->frame(1.0 / 60.0);
	const lab::flame::Spirit &s = lab::flame::spirit();
	const double made = (s.wick_mm - s.wick_least_mm) / (s.wick_most_mm - s.wick_least_mm);
	float sx = 0, sy = 0, ex = 0, ey = 0, lx = 0, ly = 0;
	REQUIRE(ui->locate("valve:lamp@" + std::to_string(made), sx, sy));
	REQUIRE(ui->locate("valve:lamp@1", ex, ey));
	REQUIRE(ui->locate("light:lamp", lx, ly));
	CHECK(ly > sy + 15.0f); // (its match under its slider, not on it)
	ui->pointer(sx, sy, false);
	ui->pointer(sx, sy, true);
	for (int k = 1; k <= 40; ++k) {
		ui->pointer(sx + (ex - sx) * static_cast<float>(k) / 40.0f, sy, true);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(ex, ey, false);
	CHECK(lamp(ui->lab()).wick_mm == doctest::Approx(s.wick_most_mm).epsilon(0.02));
	// lit with its match, its wick high, it burns faster than as it was made
	ui->pointer(lx, ly, false);
	ui->pointer(lx, ly, true);
	ui->pointer(lx, ly, false);
	REQUIRE_MESSAGE(ui->lab().advance(20 * 60, why), why);
	CHECK(lamp(ui->lab()).lit);
	CHECK(lamp(ui->lab()).burning > 1.2);
}

TEST_CASE("spirit burner: of each fuel, its wick up and lit, it burns steadily frame to frame once it has settled, alone and under a flask: what it burns (its flame's size) never jumps (SM1) (Stage 620)") {
	for (const std::string fuel : { "", "methanol", "isopropanol" }) {
		for (const bool flask : { false, true }) {
			CAPTURE(fuel);
			CAPTURE(flask);
			const std::string lamp_json = R"({"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [10, 12])" + (fuel.empty() ? std::string() : R"(, "fuel": ")" + fuel + R"(")") + "}";
			const std::string flask_json = R"(, {"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 110, "at": [29, 22], "contents": {"water": {"g": 100}}})";
			const std::string text = R"({"format": "chem-bench/2", "grid": [48, 32], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + lamp_json + (flask ? flask_json : std::string()) + "]}";
			auto l = open(text);
			if (flask) {
				must(*l, R"({"do": "heat", "burner": "lamp", "vessel": "flask"})");
			}
			must(*l, R"({"do": "light", "burner": "lamp"})");
			must(*l, R"({"do": "valve", "burner": "lamp", "to": 1})");
			run(*l, 120.0);
			std::vector<double> b;
			for (int k = 0; k < 240; ++k) {
				std::string why;
				REQUIRE_MESSAGE(l->advance(1, why), why);
				b.push_back(lamp(*l).burning);
			}
			double mean = 0.0, step = 0.0, lo = b.front(), hi = b.front();
			for (size_t k = 0; k < b.size(); ++k) {
				mean += b[k] / static_cast<double>(b.size());
				lo = std::min(lo, b[k]);
				hi = std::max(hi, b[k]);
				step = k > 0 ? std::max(step, std::abs(b[k] - b[k - 1])) : step;
			}
			MESSAGE((fuel.empty() ? std::string("ethanol") : fuel) << std::string(flask ? " under a flask" : " alone") << ": burning " << mean << " (" << lo << " to " << hi << "), its biggest step a frame " << step / mean << " of it");
			CHECK(mean > 0.3);
			CHECK(step <= 0.02 * mean);
		}
	}
}

TEST_CASE("zz620 probe") {
	std::ifstream in("data/benches/combustion.json");
	std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	const std::string lampkey = "\"kind\": \"spirit_burner\",";
	text.insert(text.find(lampkey) + lampkey.size(), " \"fuel\": \"isopropanol\",");
	std::string why;
	{
		auto l = open(text);
		must(*l, R"({"do":"place","item":"lamp","at":[26, 26]})");
		must(*l, R"({"do":"heat","burner":"lamp","vessel":"flask"})");
		must(*l, R"({"do": "light", "burner": "lamp"})");
		must(*l, R"({"do": "valve", "burner": "lamp", "to": 1})");
		{
			auto g = open(text);
			must(*g, R"({"do":"place","item":"lamp","at":[26, 26]})");
			must(*g, R"({"do":"heat","burner":"lamp","vessel":"flask"})");
			must(*g, R"({"do": "light", "burner": "lamp"})");
			must(*g, R"({"do": "valve", "burner": "lamp", "to": 1})");
			must(*g, R"({"do": "wait", "seconds": 120})");
			std::string seen;
			for (int k = 0; k < 40; ++k) {
				REQUIRE(g->advance(1, why));
				char b[32];
				std::snprintf(b, sizeof b, "%.2f ", lamp(*g).burning);
				seen += b;
			}
			MESSAGE("lab, after a wait of 120 s, a tick a step: " << seen);
		}
		{
			auto g = open(text);
			must(*g, R"({"do":"place","item":"lamp","at":[26, 26]})");
			must(*g, R"({"do":"heat","burner":"lamp","vessel":"flask"})");
			must(*g, R"({"do": "light", "burner": "lamp"})");
			must(*g, R"({"do": "valve", "burner": "lamp", "to": 1})");
			must(*g, R"({"do": "wait", "seconds": 120})");
			lab::Lab::RunOptions o;
			o.longest = g->step_ticks();
			o.whole = true;
			std::string seen, steps;
			for (int k = 0; k < 60; ++k) {
				const int64_t before = g->step();
				REQUIRE(g->run(g->step_ticks(), why, o));
				char b[32];
				std::snprintf(b, sizeof b, "%.2f ", lamp(*g).burning);
				seen += b;
				std::snprintf(b, sizeof b, "%lld ", static_cast<long long>(g->step() - before));
				steps += b;
			}
			MESSAGE("lab, after a wait, frames in guided steps: " << seen);
			MESSAGE("  its steps a frame: " << steps);
		}
		for (const int64_t len : { 250000, 500000, 1000000, 2000000 }) {
			auto g = open(text);
			must(*g, R"({"do":"place","item":"lamp","at":[26, 26]})");
			must(*g, R"({"do":"heat","burner":"lamp","vessel":"flask"})");
			must(*g, R"({"do": "light", "burner": "lamp"})");
			must(*g, R"({"do": "valve", "burner": "lamp", "to": 1})");
			must(*g, R"({"do": "wait", "seconds": 120})");
			g->set_step_ticks(len);
			std::string seen;
			for (int k = 0; k < 40; ++k) {
				REQUIRE(g->advance(1, why));
				char b[32];
				std::snprintf(b, sizeof b, "%.2f ", lamp(*g).burning);
				seen += b;
			}
			MESSAGE("lab, after a wait, steps of " << len << " ticks: " << seen);
		}
		for (const bool checking : { false, true }) {
			auto g = open(text);
			must(*g, R"({"do":"place","item":"lamp","at":[26, 26]})");
			must(*g, R"({"do":"heat","burner":"lamp","vessel":"flask"})");
			must(*g, R"({"do": "light", "burner": "lamp"})");
			must(*g, R"({"do": "valve", "burner": "lamp", "to": 1})");
			must(*g, R"({"do": "wait", "seconds": 120})");
			std::string seen;
			for (int k = 0; k < 40; ++k) {
				g->set_checking(checking);
				REQUIRE(g->advance(1, why));
				g->set_checking(false);
				char b[32];
				std::snprintf(b, sizeof b, "%.2f ", lamp(*g).burning);
				seen += b;
			}
			MESSAGE("lab, checking " << checking << ": " << seen);
		}
		for (const int64_t f : { 4, 8 }) {
			auto g = open(text);
			must(*g, R"({"do":"place","item":"lamp","at":[26, 26]})");
			must(*g, R"({"do":"heat","burner":"lamp","vessel":"flask"})");
			must(*g, R"({"do": "light", "burner": "lamp"})");
			must(*g, R"({"do": "valve", "burner": "lamp", "to": 1})");
			lab::Lab::RunOptions o;
			o.longest = f * g->step_ticks();
			o.whole = true;
			for (int k = 0; k < 7200 / f; ++k) {
				REQUIRE(g->run(f * g->step_ticks(), why, o));
			}
			std::string seen;
			for (int k = 0; k < 40; ++k) {
				REQUIRE(g->run(f * g->step_ticks(), why, o));
				char b[32];
				std::snprintf(b, sizeof b, "%.2f ", lamp(*g).burning);
				seen += b;
			}
			MESSAGE("lab, guided from the start, at most " << f << " frames a step: " << seen);
		}
		for (const int n : { 1, 2, 4, 8, 16 }) {
			std::string seen;
			for (int k = 0; k < 30; ++k) {
				REQUIRE(l->advance(n, why));
				char b[32];
				std::snprintf(b, sizeof b, "%.2f ", lamp(*l).burning);
				seen += b;
			}
			MESSAGE("lab, " << n << " ticks an advance: " << seen);
		}
		const int64_t frame = l->step_ticks();
		std::string seen, guided;
		for (int k = 0; k < 30; ++k) {
			lab::Lab::RunOptions o;
			o.longest = frame;
			o.whole = true;
			REQUIRE(l->run(frame, why, o));
			char b[96];
			double share = 0.0;
			const std::string reason = l->guide_reason(&share);
			std::snprintf(b, sizeof b, "%.2f ", lamp(*l).burning);
			seen += b;
			std::snprintf(b, sizeof b, "[%lld %s %.2f] ", static_cast<long long>(l->guide()), reason.c_str(), share);
			guided += k < 8 ? b : "";
		}
		MESSAGE("lab, a frame in its guide's steps: " << seen);
		MESSAGE("its guide: " << guided << " (a frame " << frame << " ticks)");
	}
	{
		auto ui = lab::Ui::open(text, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		MESSAGE("ui threaded " << ui->threaded() << ", speed " << ui->speed());
		{
			auto twin = lab::Lab::open(text, why, ui->lab().tables());
			REQUIRE_MESSAGE(twin != nullptr, why);
			must(*twin, R"({"do":"place","item":"lamp","at":[26, 26]})");
			must(*twin, R"({"do":"heat","burner":"lamp","vessel":"flask"})");
			must(*twin, R"({"do": "light", "burner": "lamp"})");
			must(*twin, R"({"do": "valve", "burner": "lamp", "to": 1})");
			must(*twin, R"({"do": "wait", "seconds": 120})");
			std::string seen;
			for (int k = 0; k < 40; ++k) {
				REQUIRE(twin->advance(1, why));
				char b[32];
				std::snprintf(b, sizeof b, "%.2f ", lamp(*twin).burning);
				seen += b;
			}
			MESSAGE("a lab on the screen's tables, a tick a step: " << seen);
		}
		for (const char *c : { R"({"do":"place","item":"lamp","at":[26, 26]})", R"({"do":"heat","burner":"lamp","vessel":"flask"})", R"({"do":"light","burner":"lamp"})", R"({"do":"valve","burner":"lamp","to":1.0})", R"({"do":"wait","seconds":120})" }) {
			REQUIRE_MESSAGE(ui->lab().command(c, why), why);
		}
		{
			std::string seen;
			for (int k = 0; k < 40; ++k) {
				REQUIRE(ui->lab().advance(1, why));
				char b[32];
				std::snprintf(b, sizeof b, "%.2f ", lamp(ui->lab()).burning);
				seen += b;
			}
			MESSAGE("the screen's lab, a tick a step, no frame: " << seen);
		}
		std::string seen;
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
			for (const lab::ItemView &v : ui->lab().view().items) {
				if (v.id == "lamp" && k % 2 == 0) {
					char b[32];
					std::snprintf(b, sizeof b, "%.2f ", v.burning);
					seen += b;
				}
			}
		}
		MESSAGE("ui, a frame a step: " << seen);
		ui->set_threaded(false);
		ui->lab().set_journal(nullptr);
		seen.clear();
		std::string guided;
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
			for (const lab::ItemView &v : ui->lab().view().items) {
				if (v.id == "lamp" && k % 2 == 0) {
					char b[32];
					std::snprintf(b, sizeof b, "%.2f ", v.burning);
					seen += b;
				}
			}
			double share = 0.0;
			const std::string reason = ui->lab().guide_reason(&share);
			char b[96];
			std::snprintf(b, sizeof b, "[%lld %s %.2f] ", static_cast<long long>(ui->lab().guide()), reason.c_str(), share);
			guided += k < 10 ? b : "";
		}
		MESSAGE("ui unthreaded: " << seen);
		MESSAGE("its guide: " << guided);
	}
}
