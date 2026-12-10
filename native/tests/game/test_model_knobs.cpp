// The model's knobs in the lab (GAME_SPEC §13.19 "Model knobs"; Stage 362, docs/TDD_362_MODEL_KNOBS.md): an ideal
// solution (S1 activity.electrolyte, S2 activity.liquids, S3 activity.born) the whole bench's, its tables the model's,
// switched between steps; never an item's or an area's; a preset of them; a pair's ideal lab on them; the study aids
// answering by them.
#include "lab/calculator.hpp"
#include "lab/knobs.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"

#include "chem/builtin_ids.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

// a beaker of 100 g of water and 50 g of potassium chloride's crystals (more than either model dissolves), stirred
std::string bench(const std::string &bench_extra = "", const std::string &beaker_extra = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 25, "air_mol": 1000},)" + bench_extra + R"(
		"items": [
			{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [4, 7], "celsius": 25,
				"contents": {"water": {"g": 100}, "potassium_chloride": {"g": 50}})" + beaker_extra + R"(}
		]})";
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

// the grams of potassium chloride's crystals left in the beaker
double crystals_g(const lab::Lab &l) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &x) { return x.id == "beaker"; });
	REQUIRE(at != v.items.end());
	double g = 0.0;
	for (const lab::SubstanceView &s : at->contents) {
		g += s.species == "potassium_chloride" ? s.g : 0.0;
	}
	return g;
}

// the model's solubility of potassium chloride at 25 C, mol/kg (the calculator's, on the tables given)
double solubility(const lab::Tables &t) {
	const auto r = std::find_if(t.reactions.begin(), t.reactions.end(), [](const chem::Reaction &x) { return x.id() == "potassium_chloride_crystallization"; });
	REQUIRE(r != t.reactions.end());
	return lab::calc::solubility(*t.species, *r, chem::builtin::potassium_chloride_aq, 298.15);
}

} // namespace

TEST_CASE("model knobs: S1-S3 are the model's, the group \"model\", in a preset of their own and the textbook's; a lab with none runs on the tables it was opened on (Stage 362)") {
	for (const char *id : { "activity.electrolyte", "activity.liquids", "activity.born" }) {
		const lab::knobs::Def *d = lab::knobs::find(id);
		REQUIRE(d != nullptr);
		CHECK(lab::knobs::is_model(*d));
		CHECK(lab::knobs::group_of(*d) == "model");
		for (const char *preset : { "ideal_solution", "textbook" }) {
			const lab::knobs::Preset *p = lab::knobs::find_preset(preset);
			REQUIRE(p != nullptr);
			CHECK(std::find(p->off.begin(), p->off.end(), id) != p->off.end());
		}
	}
	CHECK_FALSE(lab::knobs::is_model("loss.room"));
	auto l = open(bench());
	CHECK(l->model_tables().species == l->tables().species);
}

TEST_CASE("model knobs: with the electrolyte's part off, the bench's tables are an ideal solution's: the calculator's solubility of potassium chloride is gamma's share of the real one's, and its crystals dissolve to less (Stage 362)") {
	auto real = open(bench());
	auto ideal = open(bench(R"("knobs": {"activity.electrolyte": false},)"));
	CHECK(ideal->tables().species == real->tables().species); // (what it was opened on, and a save names)
	CHECK(ideal->model_tables().species != ideal->tables().species);
	CHECK(ideal->model_tables().species->solution().a_phi == 0.0);
	CHECK(ideal->model_tables().species->solution().pairs.empty());
	const double m_real = solubility(real->model_tables()), m_ideal = solubility(ideal->model_tables());
	MESSAGE("KCl's solubility at 25 C: " << m_real << " mol/kg, ideally " << m_ideal);
	CHECK(m_real == doctest::Approx(4.8).epsilon(0.05)); // (the measured 4.81; the model's 4.99, Pitzer's)
	CHECK(m_ideal > 0.45 * m_real); // (gamma at saturation about 0.59)
	CHECK(m_ideal < 0.7 * m_real);
	for (lab::Lab *l : { real.get(), ideal.get() }) {
		ok(*l, R"({"do": "stir", "vessel": "beaker", "on": true})");
		ok(*l, R"({"do": "wait", "seconds": 120})");
	}
	const double dissolved_real = 50.0 - crystals_g(*real), dissolved_ideal = 50.0 - crystals_g(*ideal);
	MESSAGE("dissolved in two minutes: " << dissolved_real << " g, ideally " << dissolved_ideal << " g");
	CHECK(dissolved_ideal < 0.8 * dissolved_real);
	CHECK(dissolved_ideal < m_ideal * 0.1 * 74.551 * 1.01); // (at most its saturation's in 100 g of water)
}

TEST_CASE("model knobs: set by the command mid-run the world is read by the model's tables from the next step; set on again, by the tables it was opened on; saved and loaded across, the lab goes on as it was (Stage 362)") {
	auto l = open(bench());
	ok(*l, R"({"do": "stir", "vessel": "beaker", "on": true})");
	ok(*l, R"({"do": "wait", "seconds": 10})");
	const chem::SpeciesTable *opened = l->tables().species;
	ok(*l, R"({"do": "preset", "id": "ideal_solution", "on": false})");
	CHECK(l->view().knobs.size() == 5); // (Stage 386: and K6, the salt effect; Stage 402: S5, Kohlrausch's limit)
	const chem::SpeciesTable *ideal = l->model_tables().species;
	CHECK(ideal != opened);
	CHECK(ideal->solution().liquid_pairs.empty());
	CHECK(ideal->solution().water_dielectric == 0.0);
	ok(*l, R"({"do": "wait", "seconds": 10})");
	CHECK_FALSE(l->failed()); // (every invariant held across the switch: the lab checks each step)
	std::string why;
	std::unique_ptr<lab::Lab> loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->model_tables().species != loaded->tables().species);
	CHECK(loaded->model_tables().species->solution().a_phi == 0.0);
	ok(*l, R"({"do": "knob", "id": "activity.liquids", "on": true})"); // (one part on again: another model)
	ok(*loaded, R"({"do": "knob", "id": "activity.liquids", "on": true})");
	CHECK(l->model_tables().species != ideal);
	CHECK_FALSE(l->model_tables().species->solution().liquid_pairs.empty());
	for (lab::Lab *x : { l.get(), loaded.get() }) {
		ok(*x, R"({"do": "wait", "seconds": 10})");
	}
	CHECK(loaded->digest() == l->digest());
	ok(*l, R"({"do": "preset", "id": "ideal_solution", "on": true})");
	CHECK(l->view().knobs.empty());
	CHECK(l->model_tables().species == opened);
	ok(*l, R"({"do": "wait", "seconds": 5})");
	CHECK_FALSE(l->failed());
	// a copy holds its model's tables with it
	std::unique_ptr<lab::Lab> copy = loaded->copy();
	loaded.reset();
	ok(*copy, R"({"do": "wait", "seconds": 5})");
	CHECK(copy->model_tables().species->solution().a_phi == 0.0);
}

TEST_CASE("model knobs: an item's or an area's model knob is refused with a reason, from the bench and by the command; an item's or an area's preset leaves them to the bench (Stage 362)") {
	std::string why;
	CHECK(lab::Lab::open(bench("", R"(, "knobs": {"activity.electrolyte": false})"), why) == nullptr);
	CHECK(why.find("activity.electrolyte") != std::string::npos);
	CHECK(lab::Lab::open(bench(R"("areas": [{"at": [2, 5], "size": [6, 6], "knobs": {"activity.born": false}}],)"), why) == nullptr);
	CHECK(why.find("activity.born") != std::string::npos);
	auto l = open(bench(R"("areas": [{"at": [2, 5], "size": [6, 6]}],)"));
	CHECK_FALSE(l->command(R"({"do": "knob", "id": "activity.electrolyte", "on": false, "item": "beaker"})", why));
	CHECK(l->refusal().value_or(lab::Reason{}).id == "model_knob_bench");
	CHECK_FALSE(l->command(R"({"do": "knob", "id": "activity.liquids", "on": false, "area": 0})", why));
	CHECK(l->refusal().value_or(lab::Reason{}).id == "model_knob_bench");
	ok(*l, R"({"do": "preset", "id": "textbook", "on": false, "area": 0})");
	ok(*l, R"({"do": "preset", "id": "ideal_solution", "on": false, "item": "beaker"})"); // (the model's: none of its own; Stage 386: K6 its own)
	CHECK(l->view().knobs.empty());
	CHECK(l->model_tables().species == l->tables().species);
	const lab::LabView after = l->view();
	REQUIRE(after.areas.size() == 1);
	for (const auto &[id, on] : after.areas.front().knobs) {
		CHECK_FALSE(lab::knobs::is_model(id));
	}
	CHECK(l->save().find("activity.") == std::string::npos);
}

TEST_CASE("model knobs: a pair's ideal lab on the ideal solution's preset runs on the ideal tables, the real lab on those it was opened on (Stage 362)") {
	auto l = open(bench());
	ok(*l, R"({"do": "shadow", "preset": "ideal_solution"})");
	REQUIRE(l->ideal() != nullptr);
	CHECK(l->model_tables().species == l->tables().species);
	CHECK(l->ideal()->model_tables().species != l->tables().species);
	CHECK(l->ideal()->model_tables().species->solution().a_phi == 0.0);
	ok(*l, R"({"do": "stir", "vessel": "beaker", "on": true})");
	ok(*l, R"({"do": "wait", "seconds": 60})");
	CHECK_FALSE(l->failed());
	CHECK(crystals_g(*l->ideal()) > crystals_g(*l)); // (less dissolves in the ideal lab)
}
