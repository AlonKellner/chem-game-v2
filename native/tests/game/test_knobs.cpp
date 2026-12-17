// The physics knobs (GAME_SPEC §13.19, Stage 269; docs/TDD_269_KNOBS.md): data/knobs.json is what the lab acts on;
// a bench's or an item's knob, or the `knob` command, turns a phenomenon off to its ideal limit; each knob alone is
// held to the closed form it makes exact; every knob set on is a lab with none, saved and digested as before.
#include "lab/knobs.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

// a hot beaker of water, a beaker at the room's, a bottle of water and a burner; `bench_extra`: the bench's own fields,
// `hot_extra`: the hot beaker's
std::string bench(const std::string &bench_extra = "", const std::string &hot_extra = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},)" + bench_extra + R"(
		"items": [
			{"id": "hot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [4, 7], "celsius": 80,
				"contents": {"water": {"g": 100}})" + hot_extra + R"(},
			{"id": "cold", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 7],
				"contents": {"water": {"g": 100}}},
			{"id": "bottle", "kind": "vessel", "volume_ml": 500, "wall": "glass", "glassware": "bottle", "wall_g": 250, "at": [16, 6],
				"contents": {"water": {"g": 200}}},
			{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}
		]})";
}

// every knob set, at `on`
// every knob at `on` (an item's: the process's alone, Stage 362: the model's are the bench's)
std::string all_knobs(bool on, bool item = false) {
	json k = json::object();
	for (const char *id : lab::knobs::KNOB_IDS) {
		if (!item || !lab::knobs::is_model(id)) {
			k[id] = on;
		}
	}
	return k.dump();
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

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}

// what an item holds, g: every layer's, its wall's not
double held_g(const lab::ItemView &x) {
	double g = 0.0;
	for (const lab::SubstanceView &s : x.contents) {
		g += s.wall ? 0.0 : s.g;
	}
	for (const std::vector<lab::LayerView> *side : { &x.layers, &x.layers_right }) {
		for (const lab::LayerView &layer : *side) {
			for (const lab::SubstanceView &s : layer.contents) {
				g += s.wall ? 0.0 : s.g;
			}
		}
	}
	return g;
}

// (Stage 181) the lab's world, as its save holds it, but the bench it was opened from and its build
json world_of(const lab::Lab &l) {
	json s = json::parse(l.save());
	s.erase("bench");
	s.erase("build");
	return s;
}

// a double a save holds as its bits ("f" and sixteen hex digits)
double unbits(const json &j) {
	const std::string t = j.get<std::string>();
	REQUIRE(t.size() == 17);
	uint64_t u = std::stoull(t.substr(1), nullptr, 16);
	double v = 0.0;
	std::memcpy(&v, &u, sizeof v);
	return v;
}

// every object in `j` that has `key`, depth first
void each_with(const json &j, const std::string &key, const std::function<void(const json &)> &f) {
	if (j.is_object()) {
		if (j.contains(key)) {
			f(j);
		}
		for (const auto &[k, v] : j.items()) {
			each_with(v, key, f);
		}
	} else if (j.is_array()) {
		for (const json &v : j) {
			each_with(v, key, f);
		}
	}
}

} // namespace

TEST_CASE("knobs: data/knobs.json is the knobs the lab acts on, in its order, each with its code, its label and what off means; every one may change at any time (Stage 269)") {
	const std::vector<lab::knobs::Def> &c = lab::knobs::catalogue();
	REQUIRE(c.size() == lab::knobs::KNOBS);
	for (size_t k = 0; k < c.size(); ++k) {
		CHECK(c[k].id == lab::knobs::KNOB_IDS[k]);
		CHECK_FALSE(c[k].code.empty());
		CHECK_FALSE(c[k].label.empty());
		CHECK_FALSE(c[k].off.empty());
		const bool model = c[k].code.front() == 'S' || c[k].code.front() == 'V';
		const bool reading = c[k].code.front() == 'I';
		// (Stage 362: the model's, S; Stage 370: V; Stage 402: S5 a process of the model's group, a vessel's; Stage 405:
		// the readings' own, I, what is read)
		CHECK(c[k].kind == (reading ? "observation" : model && c[k].acts_on == "world" ? "model" : "process"));
		CHECK((lab::knobs::group_of(c[k]) == "model") == model);
		CHECK((lab::knobs::group_of(c[k]) == "readings") == reading);
		CHECK((c[k].when == "anytime" || (model && c[k].when == "warns"))); // (Stage 370: a switch warned of, never refused)
		CHECK(lab::knobs::find(c[k].id) == &c[k]);
	}
	CHECK(lab::knobs::find("loss.nowhere") == nullptr);
}

TEST_CASE("knobs: a bench's or an item's knob of no such id, or not on or off, is refused with a reason; so is the command's (Stage 269)") {
	std::string why;
	CHECK(lab::Lab::open(bench(R"("knobs": {"loss.nowhere": false},)"), why) == nullptr);
	CHECK(why.find("loss.nowhere") != std::string::npos);
	CHECK(lab::Lab::open(bench("", R"(, "knobs": {"stir.heat": 0})"), why) == nullptr);
	CHECK(lab::Lab::open(bench("", R"(, "knobs": {"stir.nowhere": true})"), why) == nullptr);
	CHECK(why.find("stir.nowhere") != std::string::npos);
	auto l = open(bench());
	CHECK_FALSE(l->command(R"({"do": "knob", "id": "loss.nowhere", "on": false})", why));
	CHECK(l->refusal().value_or(lab::Reason{}).id == "no_such_knob");
	CHECK_FALSE(l->command(R"({"do": "knob", "id": "loss.room", "on": false, "item": "nothing"})", why));
	CHECK(l->refusal().value_or(lab::Reason{}).id == "no_such_item_knob");
	CHECK_FALSE(l->command(R"({"do": "knob", "id": "loss.room"})", why)); // (the format's: "on" is required)
	CHECK_FALSE(l->failed());
}

TEST_CASE("knobs: every knob set on, the bench's and an item's, from the bench or by the command, and one set off and on again before a step, is a lab with none: saved and digested as before (Stage 269)") {
	const std::string on = all_knobs(true);
	auto none = open(bench());
	auto set = open(bench(R"("knobs": )" + on + ",", R"(, "knobs": )" + all_knobs(true, true)));
	auto toggled = open(bench());
	for (const char *id : lab::knobs::KNOB_IDS) {
		const bool model = lab::knobs::is_model(id); // (Stage 362: the bench's alone)
		ok(*set, json{ { "do", "knob" }, { "id", id }, { "on", true } }.dump());
		if (!model) {
			ok(*set, json{ { "do", "knob" }, { "id", id }, { "on", true }, { "item", "cold" } }.dump());
		}
		ok(*toggled, json{ { "do", "knob" }, { "id", id }, { "on", false } }.dump());
		if (!model) {
			ok(*toggled, json{ { "do", "knob" }, { "id", id }, { "on", false }, { "item", "hot" } }.dump());
			ok(*toggled, json{ { "do", "knob" }, { "id", id }, { "on", true }, { "item", "hot" } }.dump());
		}
		ok(*toggled, json{ { "do", "knob" }, { "id", id }, { "on", true } }.dump());
	}
	CHECK(none->save().find("\"knobs\"") == std::string::npos);
	for (lab::Lab *l : { none.get(), set.get(), toggled.get() }) {
		ok(*l, R"({"do": "stir", "vessel": "hot", "on": true})");
		ok(*l, R"({"do": "wait", "seconds": 20})");
	}
	CHECK(world_of(*set) == world_of(*none));
	CHECK(world_of(*toggled) == world_of(*none));
	CHECK(set->digest() == none->digest());
	CHECK(toggled->digest() == none->digest());
}

TEST_CASE("knobs: with the room's loss and the mouth's exchange off, a hot beaker keeps its heat and its water for an hour, wall and contents at one temperature; on, it cools and dries; the bench's knob is every vessel's (Stage 269)") {
	const std::string off = R"(, "knobs": {"loss.room": false, "exchange.diffusion": false, "exchange.buoyancy": false})";
	auto kept = open(bench("", off));
	auto lost = open(bench());
	for (lab::Lab *l : { kept.get(), lost.get() }) {
		ok(*l, R"({"do": "wait", "seconds": 60})"); // (its head gas saturated, its wall come to its water)
	}
	const lab::ItemView began = item(*kept, "hot"), began_lost = item(*lost, "hot");
	for (lab::Lab *l : { kept.get(), lost.get() }) {
		ok(*l, R"({"do": "wait", "seconds": 3540})");
	}
	const lab::ItemView ended = item(*kept, "hot"), ended_lost = item(*lost, "hot");
	MESSAGE("an hour off: " << began.celsius << " C to " << ended.celsius << " C, " << held_g(began) << " g to " << held_g(ended) << " g; on: " << began_lost.celsius << " C to "
							<< ended_lost.celsius << " C, " << held_g(began_lost) << " g to " << held_g(ended_lost) << " g");
	CHECK(began.celsius > 79.0);
	CHECK(std::fabs(ended.celsius - began.celsius) < 0.01);
	CHECK(std::fabs(held_g(ended) - held_g(began)) < 1e-6);
	for (const double wall : ended.wall_c) {
		CHECK(std::fabs(wall - ended.celsius) < 0.01);
	}
	CHECK(ended_lost.celsius < 50.0);
	CHECK(held_g(ended_lost) < held_g(began_lost) - 0.2);
	CHECK_FALSE(kept->failed());
	// the bench's knob: the beaker at the room's keeps its own water too; set by command, no heat leaves the hot one for
	// the room or its air (what its wall took from the room for a minute it takes back from its water: no loss)
	auto bench_off = open(bench(R"("knobs": {"exchange.diffusion": false, "exchange.buoyancy": false},)"));
	const double cold_g = held_g(item(*bench_off, "cold"));
	ok(*bench_off, R"({"do": "wait", "seconds": 60})");
	const double cold_after = held_g(item(*bench_off, "cold"));
	ok(*bench_off, R"({"do": "knob", "id": "loss.room", "on": false})");
	ok(*bench_off, R"({"do": "wait", "seconds": 600})");
	CHECK(std::fabs(held_g(item(*bench_off, "cold")) - cold_after) < 1e-6);
	CHECK(cold_after <= cold_g);
	for (const lab::FlowDebug &f : bench_off->debug("hot").flows) {
		CHECK_MESSAGE((f.process != "heat" || (f.with != "room" && f.with != "air")), f.with << ": " << f.watts << " W");
	}
}

TEST_CASE("knobs: with a stirrer's heat off, a stirred beaker turns as before and its stirrer's work warms nothing: no work flows into it (Stage 269)") {
	auto l = open(bench("", R"(, "knobs": {"stir.heat": false})"));
	ok(*l, R"({"do": "stir", "vessel": "hot", "on": true})");
	ok(*l, R"({"do": "stir", "vessel": "cold", "on": true})");
	ok(*l, R"({"do": "wait", "seconds": 5})");
	const auto work = [&](const std::string &id) {
		double w = 0.0;
		for (const lab::FlowDebug &f : l->debug(id).flows) {
			w += f.process == "work" ? f.watts : 0.0;
		}
		return w;
	};
	MESSAGE("a stirrer's work: " << work("cold") << " W into the beaker it may warm, " << work("hot") << " W into the one it may not");
	CHECK(work("cold") == doctest::Approx(0.01).epsilon(1e-4));
	CHECK(work("hot") == 0.0);
	CHECK(item(*l, "hot").swirl_j > 0.0);
	CHECK(item(*l, "hot").swirl_j == doctest::Approx(item(*l, "cold").swirl_j).epsilon(0.05));
	// on again: it warms it as any stirrer does
	ok(*l, R"({"do": "knob", "id": "stir.heat", "on": true, "item": "hot"})");
	ok(*l, R"({"do": "wait", "seconds": 1})");
	CHECK(work("hot") == doctest::Approx(0.01).epsilon(1e-4));
	CHECK(l->save().find("\"knobs\"") == std::string::npos);
}

TEST_CASE("knobs: with a pump's losses off, a bell jar's pump runs as an ideal pump (efficiency 1), its jar pumped down as before; on again, its own; stopped, as one that never was (Stage 269)") {
	const std::string jar = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "jar", "kind": "vessel", "volume_ml": 3000, "wall": "glass", "glassware": "bell_jar", "wall_g": 900, "at": [8, 7]}]})";
	auto ideal = open(jar), lossy = open(jar);
	ok(*ideal, R"({"do": "knob", "id": "pump.efficiency", "on": false, "item": "jar"})");
	const auto efficiency = [](const lab::Lab &l) {
		double e = -1.0;
		// (an edge's pump: [sweep, least, efficiency, work])
		each_with(json::parse(l.save()), "pump", [&](const json &p) {
			if (p.at("pump").is_array() && p.at("pump").size() == 4 && p.at("pump").at(2).is_string()) {
				e = unbits(p.at("pump").at(2));
			}
		});
		return e;
	};
	for (lab::Lab *l : { ideal.get(), lossy.get() }) {
		ok(*l, R"({"do": "cap", "item": "jar", "to": 0})");
		ok(*l, R"({"do": "pump", "item": "jar", "on": true})");
		ok(*l, R"({"do": "wait", "seconds": 10})");
	}
	MESSAGE("ten seconds pumped: " << item(*ideal, "jar").pressure_kpa << " kPa (ideal), " << item(*lossy, "jar").pressure_kpa << " kPa");
	CHECK(efficiency(*ideal) == 1.0);
	CHECK(efficiency(*lossy) == 0.25);
	CHECK(item(*ideal, "jar").pressure_kpa < 50.0);
	CHECK(item(*ideal, "jar").pressure_kpa == doctest::Approx(item(*lossy, "jar").pressure_kpa).epsilon(1e-3));
	ok(*ideal, R"({"do": "knob", "id": "pump.efficiency", "on": true, "item": "jar"})");
	ok(*ideal, R"({"do": "wait", "seconds": 1})");
	CHECK(efficiency(*ideal) == 0.25);
	ok(*ideal, R"({"do": "knob", "id": "pump.efficiency", "on": false, "item": "jar"})");
	ok(*ideal, R"({"do": "wait", "seconds": 1})");
	CHECK(efficiency(*ideal) == 1.0);
	ok(*ideal, R"({"do": "pump", "item": "jar", "on": false})");
	CHECK(efficiency(*ideal) == 0.25);
}

TEST_CASE("knobs: with glass bursting off, a capped bottle heated holds past its glass's burst; a stopper still pops at its hold; on again, it gives way where it would have (Stage 269)") {
	auto l = open(bench());
	ok(*l, R"({"do": "knob", "id": "safety.burst", "on": false, "item": "bottle"})");
	ok(*l, R"({"do": "cap", "item": "bottle", "to": 0})");
	CHECK(std::isinf(item(*l, "bottle").gives_way_kpa));
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "bottle"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	double highest = 0.0;
	// (Stage 441: its steam held by its cooler upper walls, where it condenses: some 440 kPa at full flame, not more)
	for (int s = 0; s < 120 && highest < 420.0; ++s) {
		ok(*l, R"({"do": "wait", "seconds": 15})");
		highest = std::max(highest, item(*l, "bottle").pressure_kpa);
	}
	MESSAGE("the capped bottle held to " << highest << " kPa (its glass bursts past 401 kPa)");
	CHECK(highest > 420.0);
	CHECK_FALSE(item(*l, "bottle").burst);
	CHECK(item(*l, "bottle").sealed);
	// its knob on again: past its burst, it gives way at the next step
	ok(*l, R"({"do": "knob", "id": "safety.burst", "on": true, "item": "bottle"})");
	CHECK(item(*l, "bottle").gives_way_kpa == doctest::Approx(401.325));
	ok(*l, R"({"do": "wait", "seconds": 1})");
	CHECK(item(*l, "bottle").burst);
	CHECK_FALSE(l->failed());
}

TEST_CASE("knobs: a lab with knobs set, saved mid-run and loaded, goes on as the lab it was, its knobs and their masks with it, through a knob set on again (Stage 269)") {
	auto l = open(bench(R"("knobs": {"exchange.diffusion": false},)", R"(, "knobs": {"loss.room": false, "stir.heat": false})"));
	ok(*l, R"({"do": "stir", "vessel": "hot", "on": true})");
	ok(*l, R"({"do": "wait", "seconds": 10})");
	const json saved = json::parse(l->save());
	CHECK(saved.dump().find("\"knobs\"") != std::string::npos);
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->digest() == l->digest());
	for (lab::Lab *x : { l.get(), loaded.get() }) {
		ok(*x, R"({"do": "wait", "seconds": 5})");
		ok(*x, R"({"do": "knob", "id": "loss.room", "on": true, "item": "hot"})");
	}
	// saved between the command and its step: the masks it leaves are taken off at the loaded lab's first step too
	auto between = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(between != nullptr, why);
	for (lab::Lab *x : { l.get(), loaded.get(), between.get() }) {
		ok(*x, R"({"do": "wait", "seconds": 5})");
	}
	CHECK(loaded->digest() == l->digest());
	CHECK(between->digest() == l->digest());
}

TEST_CASE("knobs: data/knobs.json's presets name knobs there is, each set off by the command `preset` (the bench's or an item's) and on again, journalled once; one of no such id refused (Stage 271)") {
	REQUIRE(!lab::knobs::presets().empty());
	for (const lab::knobs::Preset &p : lab::knobs::presets()) {
		CHECK_FALSE(p.label.empty());
		CHECK_FALSE(p.purpose.empty());
		REQUIRE_FALSE(p.off.empty());
		for (const std::string &k : p.off) {
			CHECK_MESSAGE(lab::knobs::find(k) != nullptr, p.id << ": " << k);
		}
		CHECK(lab::knobs::find_preset(p.id) == &p);
	}
	const lab::knobs::Preset *losses = lab::knobs::find_preset("no_losses");
	REQUIRE(losses != nullptr);
	auto l = open(bench());
	auto none = open(bench());
	ok(*l, R"({"do": "preset", "id": "no_losses", "on": false})");
	CHECK(l->view().knobs.size() == losses->off.size());
	for (const std::string &k : losses->off) {
		CHECK(l->view().knobs.count(k) == 1);
	}
	ok(*l, R"({"do": "preset", "id": "isothermal", "on": false, "item": "hot"})");
	CHECK(l->save().find("reaction.heat") != std::string::npos);
	ok(*l, R"({"do": "preset", "id": "no_losses", "on": true})");
	ok(*l, R"({"do": "preset", "id": "isothermal", "on": true, "item": "hot"})");
	CHECK(l->view().knobs.empty());
	CHECK(l->save().find("\"knobs\"") == std::string::npos);
	for (lab::Lab *x : { l.get(), none.get() }) {
		ok(*x, R"({"do": "wait", "seconds": 5})");
	}
	CHECK(l->digest() == none->digest());
	std::string why;
	CHECK_FALSE(l->command(R"({"do": "preset", "id": "nowhere", "on": false})", why));
	CHECK(l->refusal().value_or(lab::Reason{}).id == "no_such_preset");
}
