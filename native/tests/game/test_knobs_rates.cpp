// The kinetics and mixing knobs (GAME_SPEC §13.19, Stage 270; docs/TDD_270_KNOBS_B.md): each off to its ideal limit,
// held to what that limit makes exact: a grain's pace its surface's alone, a supersaturated solution's first crystal
// at once, no crystal bred by stirring, no stirring by bubbles, a vessel's miscible liquids one layer, nothing dissolved
// across its layers by diffusion, a pour landing as a layer, grains settled at once, a split vessel's sides kept apart.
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

// a bench of the room at 20 C and `items`
std::string bench(const std::string &items) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + items + "]}";
}

// a 250 mL beaker `id` at column `col` holding `contents`, its knobs `knobs` (an object, or none)
std::string beaker(const std::string &id, int col, const std::string &contents, const std::string &knobs = "") {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [)" + std::to_string(col) +
			R"(, 7], "contents": )" + contents + (knobs.empty() ? "" : R"(, "knobs": )" + knobs) + "}";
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

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}

// what of `species` (and its phase, `phase`; 0: any) an item holds in its contents and every layer, mol; its particles
struct Held {
	double mol = 0.0;
	int64_t particles = 0;
};
Held held(const lab::ItemView &x, const std::string &species, char phase = 0) {
	Held h;
	const auto add = [&](const std::vector<lab::SubstanceView> &contents) {
		for (const lab::SubstanceView &s : contents) {
			if (s.species == species && (phase == 0 || s.phase == phase) && !s.wall) {
				h.mol += s.mol;
				h.particles += s.particles;
			}
		}
	};
	add(x.contents);
	for (const std::vector<lab::LayerView> *side : { &x.layers, &x.layers_right }) {
		for (const lab::LayerView &layer : *side) {
			add(layer.contents);
		}
	}
	return h;
}

// its layers that hold liquid
size_t liquid_layers(const std::vector<lab::LayerView> &layers) {
	return static_cast<size_t>(std::count_if(layers.begin(), layers.end(), [](const lab::LayerView &l) { return l.liquid_ml > 0.0; }));
}

// what of `species` the topmost liquid holds, mol: its topmost layer's that holds liquid (none: its contents', mixed)
double top_layer_mol(const lab::ItemView &x, const std::string &species) {
	const auto of = [&](const std::vector<lab::SubstanceView> &contents) {
		double mol = 0.0;
		for (const lab::SubstanceView &s : contents) {
			mol += s.species == species ? s.mol : 0.0;
		}
		return mol;
	};
	for (const lab::LayerView &layer : x.layers) {
		if (layer.liquid_ml > 0.0) {
			return of(layer.contents);
		}
	}
	return of(x.contents);
}


const std::string SALT = R"({"water": {"g": 100}, "sodium_chloride": {"g": 5, "particles": 50}})";
// (the seed bench's solution: 1.06 times copper sulfate's solubility at 20 C, clear for days by itself)
const std::string SUPERSATURATED = R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.06559}})";
const std::string SEEDED = R"({"water": {"g": 50}, "copper_sulfate_aq": {"mol": 0.06559}, "copper_sulfate_pentahydrate": {"g": 0.01, "particles": 1}})";

} // namespace

TEST_CASE("knobs: with transport to a grain off, salt crystals dissolve at their surface's pace alone: as fast still as stirred, faster than still with it on (Stage 270)") {
	// (a mixed column, no stirrer's heat: the two beakers differ by their stirring alone)
	const std::string limits = R"({"kinetics.transport": false, "mixing.column": false, "stir.heat": false})";
	auto off = open(bench(beaker("still", 4, SALT, limits) + "," + beaker("stirred", 10, SALT, limits)));
	auto on = open(bench(beaker("still", 4, SALT, R"({"mixing.column": false, "stir.heat": false})") + "," + beaker("stirred", 10, SALT, R"({"mixing.column": false, "stir.heat": false})")));
	for (lab::Lab *l : { off.get(), on.get() }) {
		ok(*l, R"({"do": "stir", "vessel": "stirred", "on": true})");
		wait(*l, 30);
	}
	const double still_off = held(item(*off, "still"), "sodium_chloride", 's').mol, stirred_off = held(item(*off, "stirred"), "sodium_chloride", 's').mol;
	const double still_on = held(item(*on, "still"), "sodium_chloride", 's').mol, stirred_on = held(item(*on, "stirred"), "sodium_chloride", 's').mol;
	const double began = 5.0 / 58.44;
	MESSAGE("salt dissolved in 30 s, transport off: still " << began - still_off << " mol, stirred " << began - stirred_off << " mol; on: still " << began - still_on
								<< " mol, stirred " << began - stirred_on << " mol");
	CHECK(std::fabs(still_off - stirred_off) <= 1e-9 * began);
	CHECK(began - still_off > 1.5 * (began - still_on));
	CHECK(began - stirred_on > began - still_on);
}

TEST_CASE("knobs: with a first crystal's barrier off, a supersaturated solution's excess comes out at its first step, each quantum a crystal of its own, and it stays saturated; on, it stays clear (Stage 270)") {
	auto l = open(bench(beaker("clear", 4, SUPERSATURATED) + "," + beaker("free", 10, SUPERSATURATED, R"({"kinetics.nucleation": false})")));
	wait(*l, 0.1);
	const Held first = held(item(*l, "free"), "copper_sulfate_pentahydrate", 's');
	const double quanta = first.mol / 1e-12;
	MESSAGE("a step: " << first.mol << " mol of crystals in " << first.particles << " (" << quanta << " quanta)");
	CHECK(first.mol > 1e-3); // (the excess of 1.06 times its solubility in 50 g: about 4 mmol)
	CHECK(static_cast<double>(first.particles) == doctest::Approx(quanta).epsilon(1e-4)); // (and the few its growth took)
	CHECK(held(item(*l, "clear"), "copper_sulfate_pentahydrate", 's').mol == 0.0);
	wait(*l, 600);
	const Held clear = held(item(*l, "clear"), "copper_sulfate_pentahydrate", 's'), free = held(item(*l, "free"), "copper_sulfate_pentahydrate", 's');
	MESSAGE("ten minutes: barrier on " << clear.mol << " mol of crystals, off " << free.mol << " mol in " << free.particles << " crystals");
	CHECK(clear.mol == 0.0);
	// (saturated as it cools back to the room from what its crystals gave out: what more comes out, a few percent)
	CHECK(free.mol >= first.mol);
	CHECK(free.mol < 1.1 * first.mol);
	CHECK_FALSE(l->failed());
}

TEST_CASE("knobs: with crystals bred by stirring off, a stirred seed grows alone: its one crystal stays one; on, the stirring breeds thousands (Stage 270)") {
	auto l = open(bench(beaker("bred", 4, SEEDED) + "," + beaker("alone", 10, SEEDED, R"({"kinetics.secondary": false})")));
	ok(*l, R"({"do": "stir", "vessel": "bred", "on": true})");
	ok(*l, R"({"do": "stir", "vessel": "alone", "on": true})");
	wait(*l, 600);
	const Held bred = held(item(*l, "bred"), "copper_sulfate_pentahydrate", 's'), alone = held(item(*l, "alone"), "copper_sulfate_pentahydrate", 's');
	MESSAGE("ten minutes stirred: bred " << bred.particles << " crystals, " << bred.mol << " mol; alone " << alone.particles << " crystals, " << alone.mol << " mol");
	CHECK(alone.particles == 1);
	CHECK(alone.mol > 0.01 / 249.69);
	CHECK(bred.particles > 1000);
}

TEST_CASE("knobs: with bubbles stirring off, a lump of magnesium in acid dissolves slower, its hydrogen stirring nothing; with transport off too, the bubbles change nothing (Stage 270)") {
	// (a lump of magnesium in 1 M hydrochloric acid: transport carries the acid to it, the hydrogen it makes rises through
	// the acid)
	const std::string soda = R"({"water": {"g": 48.2}, "hydrochloric_acid_aq": {"mol": 0.05}, "magnesium": {"g": 0.1, "particles": 1}})";
	const auto run = [&](const std::string &transport) {
		auto l = open(bench(beaker("fizzes", 4, soda, transport) + "," + beaker("still", 10, soda, transport.empty() ? R"({"kinetics.bubbling": false})" : R"({"kinetics.transport": false, "kinetics.bubbling": false})")));
		wait(*l, 20);
		return l;
	};
	auto on = run(""), surface = run(R"({"kinetics.transport": false})");
	const auto left = [](const lab::Lab &l, const std::string &id) { return held(item(l, id), "magnesium", 's').mol; };
	MESSAGE("magnesium left in 20 s: bubbles stirring " << left(*on, "fizzes") << " mol, not " << left(*on, "still") << " mol; transport off: " << left(*surface, "fizzes") << " mol, "
										   << left(*surface, "still") << " mol");
	CHECK(left(*on, "still") > left(*on, "fizzes"));
	CHECK(left(*surface, "still") == left(*surface, "fizzes"));
	CHECK(std::fabs(item(*surface, "still").celsius - item(*surface, "fizzes").celsius) < 1e-9); // (two beakers: their temperatures read alike to rounding)
}

TEST_CASE("knobs: with layers in a vessel off, the layers bench's two solutions are one at its first step and stay one, heated from below; liquids that do not mix still part (Stage 270)") {
	auto l = open(read("data/benches/layers.json"));
	REQUIRE(liquid_layers(item(*l, "beaker").layers) == 2);
	knob(*l, "mixing.column", false, "beaker");
	wait(*l, 0.1);
	CHECK(liquid_layers(item(*l, "beaker").layers) <= 1);
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "beaker"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	for (int k = 0; k < 6; ++k) {
		wait(*l, 10);
		CHECK(liquid_layers(item(*l, "beaker").layers) <= 1);
	}
	// oil and water: two liquids that do not mix stand as two
	auto oil = open(read("data/benches/oil_and_water.json"));
	knob(*oil, "mixing.column", false);
	ok(*oil, R"({"do": "pour", "from": "oil", "to": "blue", "all": true})");
	wait(*oil, 60);
	const lab::ItemView blue = item(*oil, "blue");
	CHECK(liquid_layers(blue.layers) == 2);
	CHECK(std::any_of(blue.layers.begin(), blue.layers.end(), [](const lab::LayerView &layer) { return layer.apart; }));
	CHECK_FALSE(l->failed());
}

TEST_CASE("knobs: with diffusion between layers off, the layers bench's green layer takes none of the blue's copper in ten minutes; on, it takes some (Stage 270)") {
	auto on = open(read("data/benches/layers.json"));
	auto off = open(read("data/benches/layers.json"));
	knob(*off, "mixing.diffusion", false, "beaker");
	wait(*on, 600);
	wait(*off, 600);
	const double up_on = top_layer_mol(item(*on, "beaker"), "copper_ion"), up_off = top_layer_mol(item(*off, "beaker"), "copper_ion");
	MESSAGE("copper in the top layer in ten minutes: diffusion on " << up_on << " mol, off " << up_off << " mol: ");
	CHECK(up_on > 0.0);
	CHECK(up_off == 0.0);
	CHECK(liquid_layers(item(*off, "beaker").layers) >= 2);
}

TEST_CASE("knobs: with a pour's stream off, the green poured fast into the blue lands as a layer on it, nothing of the blue taken up into it; on, its stream mixes them (Stage 270)") {
	const auto poured = [&](bool stream) {
		auto l = open(read("data/benches/layers.json"));
		knob(*l, "mixing.diffusion", false, "blue"); // (what crosses after it lands: none either way)
		if (!stream) {
			knob(*l, "mixing.jet", false, "blue");
		}
		ok(*l, R"({"do": "pour", "from": "green", "to": "blue", "ml": 60})");
		wait(*l, 5);
		return item(*l, "blue");
	};
	const lab::ItemView mixed = poured(true), laid = poured(false);
	MESSAGE("copper in the top layer after a fast pour: stream on " << top_layer_mol(mixed, "copper_ion") << " mol in " << liquid_layers(mixed.layers)
															  << " layers; off " << top_layer_mol(laid, "copper_ion") << " mol in " << liquid_layers(laid.layers) << " layers");
	CHECK(liquid_layers(laid.layers) >= 2);
	CHECK(top_layer_mol(laid, "copper_ion") < 1e-6 * 0.112); // (what its landing's shares left by a quantum's rounding: a part in a hundred million)
	CHECK(top_layer_mol(mixed, "copper_ion") != 0.0);
}

TEST_CASE("knobs: with grains settling off, a stirred powder lies on the floor at the first step after the stirrer stops; on, it settles over seconds (Stage 270)") {
	const std::string powder = R"({"water": {"g": 100}, "copper_oxide": {"g": 1, "particles": 700000}})";
	auto l = open(bench(beaker("settles", 4, powder) + "," + beaker("lies", 10, powder, R"({"mixing.settling": false})")));
	ok(*l, R"({"do": "stir", "vessel": "settles", "on": true})");
	ok(*l, R"({"do": "stir", "vessel": "lies", "on": true})");
	wait(*l, 30);
	const double held_up = item(*l, "lies").suspended;
	CHECK(held_up > 0.0);
	CHECK(item(*l, "settles").suspended == doctest::Approx(held_up).epsilon(1e-6));
	ok(*l, R"({"do": "stir", "vessel": "settles", "on": false})");
	ok(*l, R"({"do": "stir", "vessel": "lies", "on": false})");
	// as the liquid slows, what it holds up falls with it at once; on, it lags as the grains fall through the liquid
	double most_lag = 0.0;
	for (int k = 0; k < 120; ++k) {
		wait(*l, 0.5);
		const double lies = item(*l, "lies").suspended, settles = item(*l, "settles").suspended;
		CHECK(lies <= settles + 1e-6 * settles); // (Stage 316: each one's flocs are what it held up, so what holds them up differs by a part in a billion)
		most_lag = std::max(most_lag, settles - lies);
	}
	MESSAGE("held up stirred: " << held_up << "; the most the settling lags: " << most_lag << "; a minute on: " << item(*l, "settles").suspended << ", off " << item(*l, "lies").suspended);
	CHECK(most_lag > 0.01);
	CHECK(item(*l, "lies").suspended == 0.0);
}

TEST_CASE("knobs: with a split vessel's sides rejoining off, the sides bench's split beaker stays two sides once alike; on, it is one again (Stage 270)") {
	auto on = open(read("data/benches/sides.json"));
	auto off = open(read("data/benches/sides.json"));
	knob(*off, "mixing.sides", false, "split");
	REQUIRE_FALSE(item(*on, "split").layers_right.empty());
	wait(*on, 600);
	wait(*off, 600);
	MESSAGE("ten minutes: rejoining on, " << item(*on, "split").layers_right.size() << " layers on its right; off, " << item(*off, "split").layers_right.size());
	CHECK(item(*on, "split").layers_right.empty());
	CHECK_FALSE(item(*off, "split").layers_right.empty());
	// on again: one once alike
	knob(*off, "mixing.sides", true, "split");
	wait(*off, 60);
	CHECK(item(*off, "split").layers_right.empty());
}

TEST_CASE("knobs: a lab with every kinetics and mixing knob off, saved mid-run and loaded, goes on as the lab it was (Stage 270)") {
	const std::string limits = R"({"kinetics.transport": false, "kinetics.nucleation": false, "kinetics.secondary": false, "kinetics.bubbling": false, "mixing.diffusion": false, "mixing.jet": false, "mixing.settling": false})";
	auto l = open(bench(beaker("seeded", 4, SEEDED, limits) + "," + beaker("salt", 10, SALT, R"({"mixing.column": false, "kinetics.transport": false})")));
	ok(*l, R"({"do": "stir", "vessel": "seeded", "on": true})");
	wait(*l, 20);
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->digest() == l->digest());
	for (lab::Lab *x : { l.get(), loaded.get() }) {
		wait(*x, 20);
		knob(*x, "kinetics.transport", true, "salt");
		wait(*x, 5);
	}
	CHECK(loaded->digest() == l->digest());
	CHECK(loaded->save() == l->save());
}
