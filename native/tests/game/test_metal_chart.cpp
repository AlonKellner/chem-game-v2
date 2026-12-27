// The notebook's metal chart (GAME_SPEC §13.29, §18 MC1, docs/TDD_1173_REACTION_LOG_AND_METAL_CHART.md): a row a metal
// ion the engine brings out of water as a solid, its pH edges from the engine's own speciation at 0.01 mol/kg and 25 C,
// made at build (data/metal_chart.json); rows shown only for metals met.
#include "lab/compendium.hpp"
#include "lab/lab.hpp"
#include "lab/metal_chart.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include "chem/species.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <optional>
#include <set>
#include <string>

namespace {

const lab::MetalRow *row_of(const lab::MetalChart &c, const std::string &ion) {
	const auto at = std::find_if(c.rows.begin(), c.rows.end(), [&](const lab::MetalRow &r) { return r.id == ion; });
	return at != c.rows.end() ? &*at : nullptr;
}

const lab::MetalChart &fresh() {
	static const lab::MetalChart made = [] {
		lab::MetalChart c;
		std::string why;
		REQUIRE_MESSAGE(lab::make_metal_chart(lab::builtin_table(), chem::builtin_reactions(), c, why), why);
		return c;
	}();
	return made;
}

// a beaker of 100 g of water holding a metal ion's nitrate at 0.01 mol/kg, `base` mol/kg of sodium hydroxide added
// (negative: nitric acid), at 25 C: the lab's own vessel, its pH and whether the solid is in it, after a lab second
struct Live {
	double ph = 0.0;
	double solid_mol = 0.0;
};
Live live(const lab::MetalRow &row, double base) {
	const chem::SpeciesTable &t = lab::builtin_table();
	const int charge = t.species(t.find(row.id)).charge;
	const double kg = 0.1, acid = std::max(0.0, -base) * kg, oh = std::max(0.0, base) * kg;
	nlohmann::json contents{ { "water", { { "g", 100 } } }, { row.id, { { "mol", lab::MetalChart::MOLALITY * kg } } },
		{ "nitrate_ion", { { "mol", lab::MetalChart::MOLALITY * kg * charge + acid } } } };
	if (acid > 0.0) {
		contents["hydrogen_ion"] = { { "mol", acid } };
	}
	if (oh > 0.0) {
		contents["sodium_ion"] = { { "mol", oh } };
		contents["hydroxide_ion"] = { { "mol", oh } };
	}
	const nlohmann::json bench{ { "format", "chem-bench/2" }, { "room", { { "celsius", 25 } } },
		{ "items", nlohmann::json::array({ { { "id", "beaker" }, { "at", { 0, 0 } }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 },
				{ "contents", contents } } }) } };
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 1})", why), why);
	const lab::LabView v = l->view();
	Live out;
	for (const lab::ItemView &x : v.items) {
		if (x.id != "beaker") {
			continue;
		}
		REQUIRE(x.ph.has_value());
		out.ph = *x.ph;
		for (const lab::SubstanceView &c : x.contents) {
			out.solid_mol += c.species == row.solid ? c.mol : 0.0;
		}
	}
	return out;
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

} // namespace

TEST_CASE("the metal chart: data/metal_chart.json is the engine's speciation made again (MC1); MC1 fires on a corrupted edge (Stage 1173)") {
	const lab::MetalChart &file = lab::builtin_metal_chart();
	const lab::MetalChart &made = fresh();
	for (const lab::MetalRow &r : made.rows) {
		char line[200];
		std::snprintf(line, sizeof line, "%-14s %-20s forms pH %6.3f (base %+.5f)  dissolves %s%s", r.id.c_str(), r.solid.c_str(), r.forms_ph, r.forms_base_mol,
				r.dissolves_ph ? std::to_string(*r.dissolves_ph).c_str() : "never", r.ammonia ? "  ammonia" : "");
		MESSAGE(line);
	}
	REQUIRE(file.rows.size() >= 8);
	CHECK(lab::check_MC1(file, made).empty());
	lab::MetalChart read;
	std::string why;
	REQUIRE(lab::parse_metal_chart(lab::metal_chart_json(made), read, why));
	CHECK(read == made);
	// the self-test: each corruption fires
	lab::MetalChart bad = file;
	bad.rows[0].forms_ph += 0.05;
	CHECK(lab::check_MC1(bad, made).rfind("MC1", 0) == 0);
	bad = file;
	const auto amphoteric = std::find_if(bad.rows.begin(), bad.rows.end(), [](const lab::MetalRow &r) { return r.dissolves_ph.has_value(); });
	REQUIRE(amphoteric != bad.rows.end());
	*amphoteric->dissolves_ph -= 0.2;
	CHECK(lab::check_MC1(bad, made).rfind("MC1", 0) == 0);
	amphoteric->dissolves_ph.reset();
	CHECK(lab::check_MC1(bad, made).rfind("MC1", 0) == 0);
	bad = file;
	bad.rows.pop_back();
	CHECK(lab::check_MC1(bad, made).rfind("MC1", 0) == 0);
	bad = file;
	bad.rows[1].ammonia = !bad.rows[1].ammonia;
	CHECK(lab::check_MC1(bad, made).rfind("MC1", 0) == 0);
	// what the puzzles read off it: iron(III)'s rust first, copper's blue, aluminium's and zinc's white again in strong
	// base, copper's ammine; each row's edges in order
	const lab::MetalRow *copper = row_of(file, "copper_ion"), *aluminium = row_of(file, "aluminium_ion"), *zinc = row_of(file, "zinc_ion"), *iron = row_of(file, "iron_iii_ion");
	REQUIRE(copper);
	REQUIRE(aluminium);
	REQUIRE(zinc);
	REQUIRE(iron);
	CHECK(copper->solid == "copper_hydroxide");
	CHECK(copper->ammonia);
	CHECK(aluminium->dissolves_ph.has_value());
	CHECK(zinc->dissolves_ph.has_value());
	CHECK(iron->forms_ph < copper->forms_ph);
	CHECK_FALSE(iron->dissolves_ph.has_value());
	for (const lab::MetalRow &r : file.rows) {
		CHECK(r.forms_ph > 0.0);
		CHECK(r.forms_ph < lab::MetalChart::MOST_PH);
		CHECK(r.dissolves_ph.value_or(lab::MetalChart::MOST_PH) > r.forms_ph);
	}
}

TEST_CASE("the metal chart: copper's and aluminium's edges are the lab's own live speciation, within 0.05 pH (Stage 1173)") {
	const lab::MetalChart &file = lab::builtin_metal_chart();
	for (const char *ion : { "copper_ion", "aluminium_ion" }) {
		const lab::MetalRow *r = row_of(file, ion);
		REQUIRE(r);
		// just short of the edge: no solid, under its pH; past it: the solid, at about its pH (a tenth of the metal out)
		const Live before = live(*r, r->forms_base_mol - 0.002), after = live(*r, r->forms_base_mol + 0.002);
		MESSAGE(ion, ": forms at pH ", r->forms_ph, "; live ", before.ph, " (", before.solid_mol, " mol solid), ", after.ph, " (", after.solid_mol, " mol solid)");
		CHECK(before.solid_mol < lab::MetalChart::SOLID_SHARE * lab::MetalChart::MOLALITY * 0.1);
		CHECK(after.solid_mol > lab::MetalChart::SOLID_SHARE * lab::MetalChart::MOLALITY * 0.1);
		CHECK(before.ph < r->forms_ph + 0.05);
		CHECK(after.ph > r->forms_ph - 0.05);
		// and each mixture's pH, the generator's solve against the lab's vessel
		for (const double base : { r->forms_base_mol - 0.002, r->forms_base_mol + 0.002 }) {
			double ph = 0.0, share = 0.0;
			std::string why;
			REQUIRE_MESSAGE(lab::metal_mixture(lab::builtin_table(), chem::builtin_reactions(), r->id, r->solid, base, ph, share, why), why);
			CHECK(live(*r, base).ph == doctest::Approx(ph).epsilon(0.05 / ph));
		}
		if (r->dissolves_base_mol) { // aluminium's white gone again in strong base
			const Live gone = live(*r, *r->dissolves_base_mol + 0.02), still = live(*r, *r->dissolves_base_mol - 0.002);
			MESSAGE(ion, ": dissolves at pH ", *r->dissolves_ph, "; live ", still.ph, " (", still.solid_mol, "), ", gone.ph, " (", gone.solid_mol, ")");
			CHECK(still.solid_mol > lab::MetalChart::SOLID_SHARE * lab::MetalChart::MOLALITY * 0.1);
			CHECK(gone.solid_mol < lab::MetalChart::SOLID_SHARE * lab::MetalChart::MOLALITY * 0.1);
			CHECK(gone.ph > *r->dissolves_ph - 0.05);
		}
	}
	CHECK(row_of(file, "aluminium_ion")->dissolves_ph.has_value());
}

TEST_CASE("the metal chart: a row only for a metal met, copper's ammonia note once ammonia was, a measured pH shown with its source (Stage 1173)") {
	const lab::MetalChart &file = lab::builtin_metal_chart();
	const chem::SpeciesTable &t = lab::builtin_table();
	// what was met is the compendium's memory (Stage 1277): a metal met where a met species holds its element
	lab::compendium::Memory memory;
	CHECK(lab::rows_met(file, memory.met, t).empty());
	CHECK(memory.meet(t, "copper_sulfate_aq"));
	memory.met.insert("no_such_species"); // (an id kept from another table: no row)
	std::vector<const lab::MetalRow *> rows = lab::rows_met(file, memory.met, t);
	REQUIRE(rows.size() == 1);
	CHECK(rows[0]->id == "copper_ion");
	CHECK(lab::row_said(*rows[0], false).find("ammonia") == std::string::npos);
	CHECK(lab::row_said(*rows[0], true).find("dissolves in much ammonia") != std::string::npos);
	char edge[32];
	std::snprintf(edge, sizeof edge, "pH %.1f", rows[0]->forms_ph);
	CHECK(lab::row_said(*rows[0], false).find(edge) != std::string::npos);
	CHECK_FALSE(lab::met_formula(memory.met, "NH3", t));
	CHECK(memory.meet(t, "aluminium_chloride_aq"));
	REQUIRE(t.has(t.find("ammonia_aq")));
	CHECK(memory.meet(t, "ammonia_aq"));
	CHECK(lab::met_formula(memory.met, "NH3", t)); // (the ammonia note's condition)
	rows = lab::rows_met(file, memory.met, t);
	CHECK(rows.size() == 2); // (ammonia's nitrogen and hydrogen are no metal's)
	const auto al = std::find_if(rows.begin(), rows.end(), [](const lab::MetalRow *r) { return r->id == "aluminium_ion"; });
	REQUIRE(al != rows.end());
	CHECK((*al)->forms_ph < rows[0]->forms_ph + 10.0);
	CHECK(lab::row_said(**al, true).find("dissolves again at pH") != std::string::npos);
	// a measured pH beside a row, with its source (data/ holds none yet: a row given one)
	lab::MetalRow measured = *rows[0];
	measured.measured = lab::MeasuredPh{ 5.4, "somebook1999" };
	CHECK(lab::row_said(measured, false).find("measured: pH 5.4 (somebook1999)") != std::string::npos);
	lab::MetalChart chart;
	chart.rows.push_back(measured);
	lab::MetalChart back;
	std::string why;
	REQUIRE(lab::parse_metal_chart(lab::metal_chart_json(chart), back, why));
	REQUIRE(back.rows.size() == 1);
	CHECK(back.rows[0].measured == measured.measured);
	for (const lab::MetalRow &r : file.rows) {
		CHECK_FALSE(r.measured.has_value()); // (the build's: no measured precipitation pH in data/)
	}
}

TEST_CASE("the metal chart: at a person's pace: the metals tab shows a row once a vessel holding copper is handled, its pH bar and edges, kept with progress (Stage 1173)") {
	std::string why;
	const char *const bench = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "blue", "at": [4, 4], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"water": {"g": 100}, "copper_sulfate_aq": {"mol": 0.01}}}]})";
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	float hx = 960.0f, hy = 540.0f;
	const auto click = [&](const std::string &what) {
		float x = 0.0f, y = 0.0f;
		float cx = 0.0f, cy = 0.0f; // (Stage 779) a control in the clock's menu: the hand rests on its pill first, as a person's does
		if (!ui->locate(what, x, y) && ui->locate("booknote:clock", cx, cy)) {
			for (int f = 1; f <= 24; ++f) {
				const float s = static_cast<float>(f) / 24.0f;
				ui->pointer(hx + (cx - hx) * s, hy + (cy - hy) * s, false);
				ui->frame(1.0 / 60.0);
			}
			for (int f = 0; f < 24; ++f) {
				ui->frame(1.0 / 60.0);
			}
			hx = cx;
			hy = cy;
		}
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), "not on the screen: " << what);
		for (int f = 1; f <= 30; ++f) {
			const float s = static_cast<float>(f) / 30.0f;
			ui->pointer(hx + (x - hx) * s, hy + (y - hy) * s, false);
			ui->frame(1.0 / 60.0);
		}
		hx = x;
		hy = y;
		ui->pointer(x, y, true);
		ui->frame(1.0 / 60.0);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	};
	click("notebook");
	click("notebook:tab:metals");
	CHECK_FALSE(element(*ui, "notebook:metal:copper_ion")); // (no metal met yet)
	click("notebook");
	click("item:blue"); // (the vessel handled: chosen)
	click("notebook");
	click("notebook:tab:metals");
	const std::optional<lab::a11y::Element> row = element(*ui, "notebook:metal:copper_ion");
	REQUIRE(row);
	CHECK(row->value.rfind("copper(II): ", 0) == 0);
	CHECK(row->role == lab::a11y::Role::Row);
	// its bar: the solid's range shaded from its edge to the bar's end, the edge's number over it
	const lab::MetalRow *copper = row_of(lab::builtin_metal_chart(), "copper_ion");
	REQUIRE(copper);
	char edge[16];
	std::snprintf(edge, sizeof edge, "%.1f", copper->forms_ph);
	const lab::DrawList &d = ui->draw();
	bool number = false, fourteen = false;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.y >= row->y && c.y <= row->y + row->h + 4.0f) {
			const std::string text(d.text.c_str() + c.first);
			number = number || text == edge;
			fourteen = fourteen || text == "14";
		}
	}
	CHECK(number);
	CHECK(fourteen);
	const nlohmann::json p = nlohmann::json::parse(ui->progress());
	REQUIRE(p.contains("met")); // (the compendium's memory: the species met)
	const std::set<std::string> kept_met = p.at("met").get<std::set<std::string>>(); // (what the beaker showed: its ions)
	const std::vector<const lab::MetalRow *> kept_rows = lab::rows_met(lab::builtin_metal_chart(), kept_met, lab::builtin_table());
	CHECK(std::any_of(kept_rows.begin(), kept_rows.end(), [](const lab::MetalRow *r) { return r->id == "copper_ion"; }));
	// kept with progress: another screen given it shows copper's row with nothing handled; one given an older file
	// (no "met") shows none
	for (const bool kept : { true, false }) {
		std::unique_ptr<lab::Ui> other = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(other != nullptr, why);
		nlohmann::json given = p;
		if (!kept) {
			given.erase("met");
		}
		REQUIRE_MESSAGE(other->set_progress(given.dump(), why), why);
		CHECK(nlohmann::json::parse(other->progress()) == given); // (written back as it was)
		ui.swap(other);
		hx = 960.0f;
		hy = 540.0f;
		click("notebook");
		click("notebook:tab:metals");
		CHECK(element(*ui, "notebook:metal:copper_ion").has_value() == kept);
	}
}
