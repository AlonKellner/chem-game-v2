// The heat knobs of walls, a bath, a probe and a burner (GAME_SPEC §13.19, Stage 271; docs/TDD_271_KNOBS_C.md): each off
// to its ideal limit, held to what that limit makes exact: a massless wall (its glass keeps its temperature, what crosses
// it passes on), glass of no resistance, no film between the glass and what it holds, a hot floor by convection alone, an
// isothermal vessel (a bath at the room's temperature takes its reactions' heat), a massless thermometer (it reads what
// its bulb touches at once and takes nothing), a spirit burner's whole heat into the vessel over it.
#include "lab/knobs.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

namespace {

using nlohmann::json;

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the room at 20 C, a 250 mL beaker "hot" of 100 g of water at `celsius` (its knobs `knobs`: an object, or none) and a
// burner of 1927 C
std::string bench(double celsius, const std::string &knobs = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "hot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [4, 7], "celsius": )" +
			std::to_string(celsius) + R"(, "contents": {"water": {"g": 100}})" + (knobs.empty() ? "" : R"(, "knobs": )" + knobs) + R"(},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})";
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } }.dump());
}

void knob(lab::Lab &l, const std::string &id, bool on, const std::string &item = "") {
	json c{ { "do", "knob" }, { "id", id }, { "on", on } };
	if (!item.empty()) {
		c["item"] = item;
	}
	ok(l, c.dump());
}

// the burner under the beaker, its valve open
void heat(lab::Lab &l) {
	ok(l, R"({"do": "heat", "burner": "burner", "vessel": "hot"})");
	ok(l, R"({"do": "valve", "burner": "burner", "to": 1})");
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}

// the heat into an item's cell from `with` over the last step, W
double heat_from(lab::Lab &l, const std::string &id, const std::string &with) {
	double w = 0.0;
	for (const lab::FlowDebug &f : l.debug(id).flows) {
		w += f.process == "heat" && f.with == with ? f.watts : 0.0;
	}
	return w;
}

double spread(const std::vector<double> &v) {
	REQUIRE(!v.empty());
	return *std::max_element(v.begin(), v.end()) - *std::min_element(v.begin(), v.end());
}

} // namespace

TEST_CASE("knobs: with the glass's heat capacity off, a hot beaker's glass keeps its temperature and its water cools through it to the room; on again, the glass rejoins and nothing passes it by (Stage 271)") {
	auto off = open(bench(80.0, R"({"wall.capacity": false})"));
	auto on = open(bench(80.0));
	wait(*off, 1.0);
	const std::vector<double> glass = item(*off, "hot").wall_c;
	for (lab::Lab *l : { off.get(), on.get() }) {
		wait(*l, 599.0);
	}
	const lab::ItemView x = item(*off, "hot"), y = item(*on, "hot");
	MESSAGE("ten minutes: the water " << x.celsius << " C with a massless wall, " << y.celsius << " C with its glass; the glass kept at " << glass.front() << " C, through it to the room "
									  << -heat_from(*off, "hot", "room") << " W");
	REQUIRE(x.wall_c.size() == glass.size());
	for (size_t k = 0; k < glass.size(); ++k) {
		CHECK(std::fabs(x.wall_c[k] - glass[k]) < 1e-6);
	}
	CHECK(x.celsius < 75.0);
	// (Stage 441) with its glass's heat its water no longer keeps the warmer: its glass, cooler than its water, takes its
	// steam as dew, the latent heat with it (a massless wall kept at 80 C takes none); 67 C before dew, 62.5 C with it
	CHECK(y.celsius < 75.0);
	const double massless = heat_from(*off, "hot", "room");
	CHECK(massless < 0.0);
	CHECK_FALSE(off->failed());
	// on again: its glass warms or cools by what it touches, and nothing passes it by
	knob(*off, "wall.capacity", true, "hot");
	wait(*off, 30.0);
	CHECK(std::fabs(item(*off, "hot").wall_c.front() - glass.front()) > 0.01);
	// (Stage 589) but what its water radiates out of its mouth to the room's surfaces: a few hundredths of what its glass
	// let through massless (0.24 W against 7.9)
	const double through = heat_from(*off, "hot", "room");
	CHECK(through <= 0.0);
	CHECK(through > 0.05 * massless);
	// with the room's loss off too, nothing leaves its water
	auto kept = open(bench(80.0, R"({"wall.capacity": false, "loss.room": false, "exchange.diffusion": false, "exchange.buoyancy": false})"));
	wait(*kept, 60.0);
	const double began = item(*kept, "hot").celsius;
	wait(*kept, 600.0);
	CHECK(std::fabs(item(*kept, "hot").celsius - began) < 0.01);
}

TEST_CASE("knobs: with the glass's heat capacity off, a burner under a beaker heats its water through its floor, the floor's glass as it was (Stage 271)") {
	auto l = open(bench(20.0, R"({"wall.capacity": false})"));
	heat(*l);
	wait(*l, 1.0);
	const double floor = item(*l, "hot").wall_c.front(), began = item(*l, "hot").celsius;
	wait(*l, 60.0);
	const lab::ItemView x = item(*l, "hot");
	MESSAGE("a minute on the burner: the water " << began << " C to " << x.celsius << " C, the floor's glass " << floor << " C to " << x.wall_c.front() << " C");
	CHECK(x.celsius > began + 5.0);
	CHECK(std::fabs(x.wall_c.front() - floor) < 1e-6);
	CHECK_FALSE(l->failed());
}

TEST_CASE("knobs: with the glass's own conduction off, a beaker heated from below has one temperature along its glass; on, its floor runs hotter than its rim (Stage 271)") {
	auto off = open(bench(20.0, R"({"wall.conduction": false})"));
	auto on = open(bench(20.0));
	for (lab::Lab *l : { off.get(), on.get() }) {
		heat(*l);
		wait(*l, 60.0);
	}
	MESSAGE("a minute on the burner: along its glass " << spread(item(*off, "hot").wall_c) << " K apart with no resistance, " << spread(item(*on, "hot").wall_c) << " K with its own");
	CHECK(spread(item(*off, "hot").wall_c) < 0.01);
	CHECK(spread(item(*on, "hot").wall_c) > 1.0);
	CHECK_FALSE(off->failed());
}

TEST_CASE("knobs: with the film between glass and contents off, a cooling beaker's floor is at its water's temperature (its glass of no resistance too: to its lowest water's); on, it lags (Stage 271)") {
	auto both = open(bench(80.0, R"({"wall.film": false, "wall.conduction": false})"));
	auto film = open(bench(80.0, R"({"wall.film": false})"));
	auto on = open(bench(80.0));
	for (lab::Lab *l : { both.get(), film.get(), on.get() }) {
		wait(*l, 120.0);
	}
	const auto gap = [](const lab::Lab &l) { return std::fabs(item(l, "hot").wall_c.front() - item(l, "hot").celsius); };
	MESSAGE("two minutes cooling: the floor's glass to its water " << gap(*both) << " K with neither film nor glass, " << gap(*film) << " K with no film, " << gap(*on) << " K with both");
	CHECK(gap(*both) < 0.05); // (the floor at its lowest water's: the water's own layers part by a few hundredths)
	CHECK(gap(*film) < gap(*on));
	CHECK(gap(*on) > 0.05);
	CHECK_FALSE(both->failed());
}

TEST_CASE("knobs: with boiling at a hot floor off, a beaker on a burner passes its heat by convection alone: its floor runs hotter once its water boils (Stage 271)") {
	auto off = open(bench(95.0, R"({"boil.floor": false})"));
	auto on = open(bench(95.0));
	for (lab::Lab *l : { off.get(), on.get() }) {
		heat(*l);
		wait(*l, 120.0);
	}
	const lab::ItemView x = item(*off, "hot"), y = item(*on, "hot");
	MESSAGE("two minutes on the burner: the floor " << x.wall_c.front() << " C over water at " << x.celsius << " C by convection alone, " << y.wall_c.front() << " C over " << y.celsius
													<< " C boiling");
	CHECK(y.celsius > 99.0);
	CHECK(x.wall_c.front() > y.wall_c.front() + 2.0);
	CHECK_FALSE(off->failed());
}

TEST_CASE("knobs: with a reaction's heat off, a vessel is isothermal: a hot beaker comes to the room's temperature at once and a neutralisation stays there, its heat the bath's; on again, the bath takes nothing (Stage 271)") {
	auto hot = open(bench(80.0, R"({"reaction.heat": false})"));
	wait(*hot, 5.0);
	CHECK(item(*hot, "hot").celsius == doctest::Approx(20.0).epsilon(1e-4));
	const std::string acid_base = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, )";
	const std::string items = R"("items": [
		{"id": "acid", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [4, 7], "contents": {"water": {"g": 48.1}, "sulfuric_acid_aq": {"mol": 0.05}}},
		{"id": "base", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 7], "contents": {"water": {"g": 100}, "sodium_hydroxide_aq": {"mol": 0.1}}}]})";
	auto iso = open(acid_base + R"("knobs": {"reaction.heat": false}, )" + items);
	auto warm = open(acid_base + items);
	for (lab::Lab *l : { iso.get(), warm.get() }) {
		ok(*l, R"({"do": "pour", "from": "base", "to": "acid", "ml": 100})");
		wait(*l, 30.0);
	}
	const double held = item(*iso, "acid").celsius, rose = item(*warm, "acid").celsius;
	MESSAGE("half a minute after the base: " << held << " C isothermal, " << rose << " C as it is");
	CHECK(std::fabs(held - 20.0) < 0.05);
	CHECK(rose > 25.0);
	CHECK_FALSE(iso->failed());
	knob(*iso, "reaction.heat", true);
	wait(*iso, 5.0);
	CHECK(heat_from(*iso, "acid", "(thermostat)") == 0.0);
}

TEST_CASE("knobs: with a thermometer's own heat off, one stood in hot water reads its water at once and takes none of its heat; on, it lags (Stage 271)") {
	const json bench_json = json::parse(read("data/benches/thermometer.json"));
	json off_json = bench_json;
	off_json["knobs"] = { { "probe.capacity", false } };
	auto off = open(off_json.dump());
	auto on = open(bench_json.dump());
	for (lab::Lab *l : { off.get(), on.get() }) {
		wait(*l, 5.0);
		ok(*l, R"({"do":"stand","item":"thermo","in":"hot"})");
		wait(*l, 2.0);
	}
	const lab::ItemView x = item(*off, "thermo"), y = item(*on, "thermo"), water = item(*off, "hot");
	MESSAGE("two seconds in the hot water (" << water.celsius << " C): it reads " << x.reads_c << " C massless, " << y.reads_c << " C with its own heat");
	CHECK(x.reads_c == doctest::Approx(water.celsius).epsilon(0.01));
	CHECK(y.reads_c < water.celsius - 5.0);
	CHECK(heat_from(*off, "hot", "thermo") == 0.0);
	CHECK_FALSE(off->failed());
}

TEST_CASE("knobs: with a burner's losses off, a spirit burner's plume and light warm nothing of the room: the flask over it takes more of its heat (Stage 271)") {
	const json bench_json = json::parse(read("data/benches/combustion.json"));
	json off_json = bench_json;
	off_json["knobs"] = { { "burner.losses", false } };
	auto off = open(off_json.dump());
	auto on = open(bench_json.dump());
	for (lab::Lab *l : { off.get(), on.get() }) {
		ok(*l, R"({"do": "heat", "burner": "lamp", "vessel": "flask"})");
		ok(*l, R"({"do": "light", "burner": "lamp"})");
		wait(*l, 120.0);
	}
	const double warmer = item(*off, "flask").celsius, as_is = item(*on, "flask").celsius;
	MESSAGE("two minutes over the lamp: the flask's water " << warmer << " C with no losses, " << as_is << " C with its plume and light");
	CHECK(warmer > as_is + 1.0);
	CHECK(heat_from(*off, "lamp", "air") == 0.0);
	CHECK(heat_from(*off, "lamp", "room") == 0.0);
	CHECK(heat_from(*on, "lamp", "air") < 0.0);
	CHECK_FALSE(off->failed());
}

TEST_CASE("knobs: a lab with a massless wall and an isothermal vessel, saved mid-run and loaded, goes on as the lab it was (Stage 271)") {
	auto l = open(bench(80.0, R"({"wall.capacity": false})"));
	heat(*l);
	wait(*l, 10.0);
	knob(*l, "reaction.heat", false);
	wait(*l, 5.0);
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->digest() == l->digest());
	for (lab::Lab *x : { l.get(), loaded.get() }) {
		wait(*x, 5.0);
		knob(*x, "reaction.heat", true);
		knob(*x, "wall.capacity", true, "hot");
		wait(*x, 5.0);
	}
	CHECK(loaded->digest() == l->digest());
}

namespace {

// (Stage 302) a spirit burner's account of its heat, kJ: released, into the vessel, its plume's, its light's
struct Account {
	double released = 0.0, vessel = 0.0, plume = 0.0, light = 0.0;
};
Account account(const lab::Lab &l) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &x) { return x.id == "lamp"; });
	REQUIRE(at != v.items.end());
	return Account{ at->released_kj, at->vessel_kj, at->plume_kj, at->light_kj };
}

} // namespace

TEST_CASE("knobs: with a burner's hot exhaust off too, its gases give the flask their heat before they leave: with no losses the flask takes all but a tenth of what its burning released; the burner's account adds up and is saved (Stage 302)") {
	const json bench_json = json::parse(read("data/benches/combustion.json"));
	json ideal_json = bench_json, losses_json = bench_json;
	ideal_json["knobs"] = { { "burner.losses", false }, { "burner.exhaust", false }, { "loss.room", false }, { "wall.capacity", false } };
	losses_json["knobs"] = { { "burner.losses", false }, { "loss.room", false }, { "wall.capacity", false } };
	auto ideal = open(ideal_json.dump());
	auto losses = open(losses_json.dump());
	auto as_is = open(bench_json.dump());
	for (lab::Lab *l : { ideal.get(), losses.get(), as_is.get() }) {
		ok(*l, R"({"do": "heat", "burner": "lamp", "vessel": "flask"})");
		ok(*l, R"({"do": "light", "burner": "lamp"})");
		wait(*l, 120.0);
		CHECK_FALSE(l->failed());
	}
	const Account i = account(*ideal), h = account(*losses), r = account(*as_is);
	MESSAGE("two minutes: the flask took " << 100.0 * i.vessel / i.released << " % of what the ideal burner released (exhaust cooled), " << 100.0 * h.vessel / h.released
										   << " % with its exhaust hot, " << 100.0 * r.vessel / r.released << " % as it is (plume " << 100.0 * r.plume / r.released << " %, light "
										   << 100.0 * r.light / r.released << " %)");
	for (const Account &a : { i, h, r }) {
		CHECK(a.released > 1.0);
		CHECK(a.vessel > 0.0);
		CHECK(a.vessel + a.plume + a.light < a.released); // (its gases and its own parts take the rest)
	}
	CHECK(i.vessel / i.released > 0.85);
	CHECK(i.vessel / i.released > h.vessel / h.released + 0.1); // (the exhaust's heat, kept)
	CHECK(item(*ideal, "flask").celsius > item(*losses, "flask").celsius + 1.0);
	CHECK(i.plume == 0.0);
	CHECK(i.light == 0.0);
	CHECK(r.plume > 0.0);
	CHECK(r.light > 0.0);
	// saved mid-burn and loaded: the same lab, its account with it
	std::string why;
	auto loaded = lab::Lab::load(ideal->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->digest() == ideal->digest());
	for (lab::Lab *l : { ideal.get(), loaded.get() }) {
		wait(*l, 10.0);
	}
	CHECK(loaded->digest() == ideal->digest());
	CHECK(account(*loaded).vessel == account(*ideal).vessel);
	CHECK(account(*loaded).released == account(*ideal).released);
	// the exhaust's knob set on at the bench is a lab with none, digest for digest
	json on_json = bench_json;
	on_json["knobs"] = { { "burner.exhaust", true } };
	auto on = open(on_json.dump());
	auto none = open(bench_json.dump());
	for (lab::Lab *l : { on.get(), none.get() }) {
		ok(*l, R"({"do": "heat", "burner": "lamp", "vessel": "flask"})");
		ok(*l, R"({"do": "light", "burner": "lamp"})");
		wait(*l, 30.0);
	}
	CHECK(on->digest() == none->digest());
}
