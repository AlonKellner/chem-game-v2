// A filter's cake and a bed as the screen is told them (GAME_SPEC §11 A wet solid, §13 pouring and filtering; Stage 773):
// a vessel's `pores_ml` is what its bed keeps by Stage 1167's rule (test_wet_solid.cpp), and a pour and a tip go by it; a
// drained filter paper holds its own pores' water, and a residue on it its cake's.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <vector>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

namespace {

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

lab::ItemView item(lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}

double grams(lab::Lab &l, const std::string &id, const std::string &species) {
	for (const lab::SubstanceView &s : item(l, id).contents) {
		if (s.species == species) {
			return s.g;
		}
	}
	return 0.0;
}

// what is dissolved in it: every species but the water, the chalk and the air's
double dissolved_g(lab::Lab &l, const std::string &id) {
	double g = 0.0;
	for (const lab::SubstanceView &s : item(l, id).contents) {
		if (s.species.find("sodium") != std::string::npos || s.species.find("chlor") != std::string::npos) {
			g += s.g;
		}
	}
	return g;
}

// the liquid its settled bed's pores keep, mL, as the view tells it (Stage 1167's bed_keeps_m3)
double pores_ml(const lab::ItemView &v) {
	return v.pores_ml;
}

// a beaker of 40 mL of water with a gram of chalk (as the lab's own, coarse grains), over an empty one
std::string wet_bench(double chalk_g, const std::string &more = "") {
	char text[1024];
	std::snprintf(text, sizeof text, R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "wet", "at": [4, 8], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
			"contents": {"water": {"g": 40}%s%s}},
		{"id": "beaker", "at": [10, 8], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80}]})",
			chalk_g > 0.0 ? (", \"calcium_carbonate\": {\"g\": " + std::to_string(chalk_g) + ", \"particles\": " + std::to_string(static_cast<long>(chalk_g * 50000)) + "}").c_str() : "",
			more.c_str());
	return text;
}

// stirred up, then left to settle
void settle(lab::Lab &l) {
	std::string why;
	must(l, R"({"do": "stir", "vessel": "wet", "on": true})");
	REQUIRE(l.advance(60 * 10, why));
	must(l, R"({"do": "stir", "vessel": "wet", "on": false})");
	REQUIRE(l.advance(60 * 120, why));
	REQUIRE(item(l, "wet").suspended < 1e-3);
}

std::string funnel_bench() {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "funnel", "kind": "vessel", "glassware": "filter_funnel", "volume_ml": 100, "wall": "glass", "wall_g": 40, "at": [3, 2]},
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 7]},
		{"id": "water", "glassware": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [16, 7], "contents": {"water": {"g": 30}}},
		{"id": "oxide", "glassware": "beaker", "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [20, 7], "contents": {"copper_oxide": {"g": 1.0, "particles": 700000}}}]})";
}

// waits until the funnel stops dripping (its liquid the same over 10 s), at most 10 minutes
void drain(lab::Lab &l) {
	double was = -1.0;
	for (int k = 0; k < 60; ++k) {
		must(l, R"({"do": "wait", "seconds": 10})");
		const double now = item(l, "funnel").liquid_ml;
		if (std::fabs(now - was) < 1e-4) {
			return;
		}
		was = now;
	}
}

// Whatman grade 1's sheet (Cytiva's datasheet): 180 um thick, 87 g/m^2; cellulose 1.5 g/cm^3: a 110 mm circle's pores, mL
double paper_pores_ml() {
	const double r = 5.5, t = 180e-4, fibres = 87e-4 / 1.5;
	return 3.14159265358979 * r * r * (t - fibres);
}

// a hand at a person's pace over the screen: it glides to a name over half a second, its button as it is, every frame drawn
struct Cursor {
	lab::Ui &ui;
	float x = 960.0f, y = 540.0f;
	bool down = false;

	void frames(int n) {
		for (int f = 0; f < n; ++f) {
			ui.frame(1.0 / 60.0);
		}
	}
	void glide(const std::string &what) {
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(ui, what, x, y, down, way), "not on the screen: " << what);
		for (const std::array<float, 2> &to : way) {
			const float fx = x, fy = y;
			for (int f = 1; f <= 30; ++f) {
				const float s = static_cast<float>(f) / 30.0f;
				x = fx + (to[0] - fx) * s;
				y = fy + (to[1] - fy) * s;
				ui.pointer(x, y, down);
				frames(1);
			}
		}
	}
	void button(bool to) {
		down = to;
		ui.pointer(x, y, down);
		frames(10);
	}
};

} // namespace

TEST_CASE("filter cake: poured off by hand, a settled bed of chalk keeps what its view tells its pores keep and the rest all runs; it waits until none but that runs; with no chalk only the lip's film stays (Stage 773)") {
	std::string why;
	auto l = open(wet_bench(1.0));
	settle(*l);
	must(*l, R"({"do": "hold", "item": "wet", "over": "beaker"})");
	const double chalk = grams(*l, "wet", "calcium_carbonate"), pores = pores_ml(item(*l, "wet"));
	MESSAGE("chalk " << chalk << " g, its bed " << item(*l, "wet").solid_ml << " mL of solid: its pores keep " << pores << " mL");
	REQUIRE(pores > 0.3);
	must(*l, R"({"do": "pour", "from": "wet", "rate": 1.0})");
	bool ran = false, stopped = false, began = false;
	double left = 0.0, at_bed = 0.0;
	int stopped_at = 0, began_at = 0;
	for (int k = 0; k < 60 * 60 && !began; ++k) {
		const lab::ItemView v = item(*l, "wet");
		ran = ran || v.pours_ml_s > 1e-3;
		if (ran && !stopped && !(v.pours_ml_s > 1e-3)) {
			stopped = true; // its free water gone: what stays is what its bed holds
			stopped_at = k;
			left = v.liquid_ml;
		}
		if (v.pours_solid_ml_s > 0.0) {
			began = true;
			began_at = k;
			at_bed = v.liquid_ml;
		}
		REQUIRE(l->advance(1, why));
	}
	REQUIRE(stopped);
	REQUIRE(began);
	MESSAGE("its free water gone at " << stopped_at << " s: " << left << " mL of water left of 40 (its pores " << pores << "); its bed begins to run at " << began_at << " s with " << at_bed << " mL (the room took the rest)");
	CHECK(left >= pores * (1.0 - 0.02));
	CHECK(left < pores + 0.1); // the free water all ran
	CHECK(at_bed <= left);
	REQUIRE(l->advance(60 * 30, why));
	CHECK(grams(*l, "beaker", "calcium_carbonate") == doctest::Approx(chalk).epsilon(1e-3));
	CHECK(item(*l, "wet").held_ml() < 0.5); // (then all of it, its pores' water with it)
	CHECK_FALSE(l->failed());

	auto plain = open(wet_bench(0.0));
	must(*plain, R"({"do": "hold", "item": "wet", "over": "beaker"})");
	must(*plain, R"({"do": "pour", "from": "wet", "rate": 1.0})");
	REQUIRE(plain->advance(60 * 30, why));
	MESSAGE("water alone: " << item(*plain, "wet").liquid_ml << " mL left");
	CHECK(item(*plain, "wet").liquid_ml < 0.1);
}

TEST_CASE("filter cake: a script's pour of all a settled bed's liquid leaves what its view tells its pores keep (Stage 773)") {
	auto l = open(wet_bench(1.0));
	settle(*l);
	const double pores = pores_ml(item(*l, "wet")), water = item(*l, "wet").liquid_ml;
	must(*l, R"({"do": "pour", "from": "wet", "to": "beaker", "all": true})");
	const double left = item(*l, "wet").liquid_ml;
	MESSAGE("poured all: " << left << " mL left of " << water << " (its pores " << pores << "); " << item(*l, "beaker").liquid_ml << " mL poured");
	CHECK(left == doctest::Approx(pores).epsilon(0.02));
	CHECK(item(*l, "beaker").liquid_ml == doctest::Approx(water - pores).epsilon(0.01));
	CHECK_FALSE(l->failed());
}

TEST_CASE("filter cake: half a wet bed tipped out takes half what its view tells its pores keep, its salt in the liquid's proportion (Stage 773)") {
	auto l = open(wet_bench(1.0, R"(, "sodium_chloride_aq": {"mol": 0.02})"));
	settle(*l);
	// (Stage 1689) grains under free-standing water are a slurry, not tipped: the water is poured off first, as the pore test above does,
	// and the checks are of what the tip itself brings, from what the bed keeps
	must(*l, R"({"do": "pour", "from": "wet", "to": "beaker", "all": true})");
	const lab::ItemView before = item(*l, "wet");
	const double pores = pores_ml(before), water = grams(*l, "wet", "water"), salt = dissolved_g(*l, "wet"), chalk = grams(*l, "wet", "calcium_carbonate");
	const double water0 = grams(*l, "beaker", "water"), salt0 = dissolved_g(*l, "beaker"), liquid0 = item(*l, "beaker").liquid_ml;
	REQUIRE(salt > 0.01);
	must(*l, R"({"do": "tip", "from": "wet", "to": "beaker", "species": "calcium_carbonate", "g": )" + std::to_string(0.5 * chalk) + "}");
	const double moved = grams(*l, "beaker", "water") - water0, salt_moved = dissolved_g(*l, "beaker") - salt0;
	MESSAGE("tipped " << grams(*l, "beaker", "calcium_carbonate") << " g of " << chalk << " g of chalk: " << item(*l, "beaker").liquid_ml - liquid0 << " mL of liquid with it ("
					   << moved << " g of water of " << water << ", its pores " << pores << " mL), " << salt_moved << " g of salt of " << salt);
	CHECK(grams(*l, "beaker", "calcium_carbonate") == doctest::Approx(0.5 * chalk).epsilon(1e-6));
	CHECK(item(*l, "beaker").liquid_ml - liquid0 == doctest::Approx(0.5 * pores).epsilon(0.02));
	CHECK(salt_moved / salt == doctest::Approx(moved / water).epsilon(0.01));
	CHECK(grams(*l, "wet", "water") + moved == doctest::Approx(water).epsilon(1e-9));
	CHECK_FALSE(l->failed());
}

TEST_CASE("filter cake: a filter funnel drained keeps its paper's pores' water, and a residue's on it too, which its view tells (Stage 773)") {
	const lab::glass::Vessel *g = lab::glass::find("filter_funnel", 100);
	REQUIRE(g != nullptr);
	SUBCASE("water alone") {
		auto l = open(funnel_bench());
		must(*l, R"({"do": "attach", "item": "funnel", "to": "flask"})");
		must(*l, R"({"do": "pour", "from": "water", "to": "funnel", "all": true})");
		drain(*l);
		const double left = item(*l, "funnel").liquid_ml;
		MESSAGE("drained: " << left << " mL in the paper (its pores " << paper_pores_ml() << " mL); " << item(*l, "flask").liquid_ml << " mL of filtrate");
		CHECK(left >= g->holds_ml * (1.0 - 0.02));
		CHECK(left <= g->holds_ml + 0.1); // (and at most a drop at its stem's tip)
		CHECK_FALSE(l->failed());
	}
	SUBCASE("a residue on it") {
		auto l = open(funnel_bench());
		must(*l, R"({"do": "attach", "item": "funnel", "to": "flask"})");
		must(*l, R"({"do": "pour", "from": "water", "to": "funnel", "all": true})");
		must(*l, R"({"do": "tip", "from": "oxide", "to": "funnel", "all": true})");
		drain(*l);
		const lab::ItemView v = item(*l, "funnel");
		MESSAGE("drained with " << v.solid_ml << " mL of oxide: " << v.liquid_ml << " mL in the paper and its residue");
		CHECK(v.liquid_ml >= g->drained_ml(v.solid_ml) * (1.0 - 0.02)); // (a heap's packing: as much pore as grain)
		CHECK(v.liquid_ml <= g->drained_ml(v.solid_ml) + 0.1); // (and at most a drop at its stem's tip)
		CHECK(g->holds_ml + v.pores_ml == doctest::Approx(g->drained_ml(v.solid_ml)).epsilon(0.02)); // (its cake's, as its drain keeps them)
		CHECK_FALSE(l->failed());
	}
}

TEST_CASE("measured: a filter paper's pores hold its water: Whatman grade 1, 180 um thick at 87 g/m^2, of cellulose at 1.5 g/cm^3, its pores 68 % of it (Stage 773)") {
	// Cytiva's Whatman grade 1 (its datasheet; Sigma-Aldrich's and Fisher Scientific's listings): a nominal thickness of
	// 180 um and a basis weight of 87 g/m^2; drained, its pores are what of the sheet its fibres do not fill
	const lab::glass::Vessel *g = lab::glass::find("filter_funnel", 100);
	REQUIRE(g != nullptr);
	const double porosity = 1.0 - 87e-4 / (180e-4 * 1.5);
	CHECK(porosity == doctest::Approx(0.678).epsilon(1e-3));
	CHECK(g->holds_ml == doctest::Approx(paper_pores_ml()).epsilon(1e-9));
	CHECK(g->holds_ml == doctest::Approx(1.16).epsilon(0.005)); // (a 110 mm circle)
	CHECK(g->cake_porosity == doctest::Approx(0.5)); // (its residue a heap's: as much pore as grain)
}

TEST_CASE("filter cake: at a person's pace, a drained paper funnel carried over a dish is scraped into it, its residue's kept water with it, though it holds more than a drop (Stage 773)") {
	std::string why;
	const std::string bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "funnel", "kind": "vessel", "glassware": "filter_funnel", "volume_ml": 100, "wall": "glass", "wall_g": 40, "at": [3, 2]},
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 7]},
		{"id": "water", "glassware": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [16, 7], "contents": {"water": {"g": 30}}},
		{"id": "oxide", "glassware": "beaker", "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [20, 7], "contents": {"copper_oxide": {"g": 1.0, "particles": 700000}}},
		{"id": "dish", "glassware": "beaker", "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [24, 7]}]})";
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	lab::Lab &l = ui->lab();
	must(l, R"({"do": "attach", "item": "funnel", "to": "flask"})");
	must(l, R"({"do": "pour", "from": "water", "to": "funnel", "all": true})");
	must(l, R"({"do": "tip", "from": "oxide", "to": "funnel", "all": true})");
	drain(l);
	ui->frame(1.0 / 60.0);

	const lab::glass::Vessel *g = lab::glass::find("filter_funnel", 100);
	REQUIRE(g != nullptr);
	const lab::ItemView before = item(l, "funnel");
	const double allowance = std::max(g->drained_ml(before.solid_ml), g->holds_ml + before.pores_ml) + 0.1;
	const double oxide = grams(l, "funnel", "copper_oxide");
	MESSAGE("drained: " << before.liquid_ml << " mL of liquid against an allowance of " << allowance << " mL (the paper " << g->holds_ml << ", the residue's pores " << before.pores_ml << "); " << oxide << " g of oxide");
	REQUIRE(before.liquid_ml > 0.1); // (more than the old rule allowed)
	REQUIRE(before.liquid_ml <= allowance);
	REQUIRE(oxide == doctest::Approx(1.0).epsilon(1e-3));

	// picked up off the flask, carried with the button held over the dish, and let go there
	Cursor hand{ *ui };
	hand.glide("item:funnel");
	hand.button(true);
	hand.glide("item:dish");
	hand.button(false);
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui->locate("panel:tip:copper_oxide", x, y), "let go over the dish, nothing asks to tip the residue: the funnel is on item " << item(l, "funnel").on);
	hand.glide("panel:tip:copper_oxide");
	hand.button(true);
	hand.button(false);

	const lab::ItemView funnel = item(l, "funnel"), dish = item(l, "dish");
	MESSAGE("scraped: " << grams(l, "dish", "copper_oxide") << " g of oxide and " << dish.liquid_ml << " mL of its water (" << grams(l, "dish", "water") << " g) into the dish; " << funnel.liquid_ml << " mL left in the paper");
	CHECK(grams(l, "dish", "copper_oxide") == doctest::Approx(oxide).epsilon(1e-6));
	CHECK(grams(l, "funnel", "copper_oxide") < 1e-6);
	// its kept water: the residue's pores' share goes with it (Lab::Impl::wet_with), the paper keeps its own
	CHECK(dish.liquid_ml == doctest::Approx(before.pores_ml).epsilon(0.05));
	CHECK(funnel.liquid_ml == doctest::Approx(before.liquid_ml - before.pores_ml).epsilon(0.05));
	CHECK_FALSE(l.failed());
}
