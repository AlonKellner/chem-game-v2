// The notebook's acid chart (GAME_SPEC §13.30, §18 AB1, docs/TDD_1368_ACID_CHART.md): a row an acid or a base of the
// tables, its forms' shares against pH, each pKa the engine's own, made at build (data/acid_chart.json); rows shown only
// for what was met, an indicator's colour change marked once the indicator was.
#include "lab/acid_chart.hpp"
#include "lab/compendium.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

const lab::AcidRow *row_of(const lab::AcidChart &c, const std::string &id) {
	const auto at = std::find_if(c.rows.begin(), c.rows.end(), [&](const lab::AcidRow &r) { return r.id == id; });
	return at != c.rows.end() ? &*at : nullptr;
}

const lab::AcidChart &fresh() {
	static const lab::AcidChart made = [] {
		lab::AcidChart c;
		std::string why;
		REQUIRE_MESSAGE(lab::make_acid_chart(lab::builtin_table(), chem::builtin_reactions(), lab::builtin_acid_constants(), c, why), why);
		return c;
	}();
	return made;
}

std::optional<lab::a11y::Element> element(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

// a beaker of 100 g of water holding `contents` (mol each) at 25 C, after a lab second: its pH and what it holds
struct Live {
	double ph = 0.0;
	std::map<std::string, double> mol;
};
Live live(const std::map<std::string, double> &contents) {
	nlohmann::json c{ { "water", { { "g", 100 } } } };
	for (const auto &[id, mol] : contents) {
		c[id] = { { "mol", mol } };
	}
	const nlohmann::json bench{ { "format", "chem-bench/2" }, { "room", { { "celsius", 25 } } },
		{ "items", nlohmann::json::array({ { { "id", "beaker" }, { "at", { 0, 0 } }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 100 },
				{ "contents", c } } }) } };
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 1})", why), why);
	Live out;
	for (const lab::ItemView &x : l->view().items) {
		if (x.id != "beaker") {
			continue;
		}
		REQUIRE(x.ph.has_value());
		out.ph = *x.ph;
		for (const lab::SubstanceView &s : x.contents) {
			out.mol[s.species] += s.mol;
		}
	}
	return out;
}

} // namespace

TEST_CASE("the acid chart: data/acid_chart.json is the engine's equilibria made again (AB1); AB1 fires on a corrupted chart (Stage 1368)") {
	const lab::AcidChart &file = lab::builtin_acid_chart();
	const lab::AcidChart &made = fresh();
	for (const lab::AcidRow &r : made.rows) {
		std::string line = r.id + ":";
		for (const lab::AcidStep &s : r.steps) {
			char text[96];
			std::snprintf(text, sizeof text, " %s %.3f%s%s", s.base.c_str(), s.pka, s.measured ? (" (measured " + std::to_string(s.measured->pka) + ")").c_str() : "", s.colour ? " colour" : "");
			line += text;
		}
		MESSAGE(line);
	}
	REQUIRE(file.rows.size() >= 10);
	const std::string ab1 = lab::check_AB1(file, made);
	CHECK_MESSAGE(ab1.empty(), ab1 << " (make it again: chem_tool acid-chart --write data/acid_chart.json)");
	lab::AcidChart read;
	std::string why;
	REQUIRE(lab::parse_acid_chart(lab::acid_chart_json(made), read, why));
	CHECK(read == made);
	// the self-test: each corruption fires
	lab::AcidChart bad = file;
	bad.rows[0].steps[0].pka += 0.05;
	CHECK(lab::check_AB1(bad, made).rfind("AB1", 0) == 0);
	bad = file;
	bad.rows.pop_back();
	CHECK(lab::check_AB1(bad, made).rfind("AB1", 0) == 0);
	bad = file;
	std::swap(bad.rows[0].forms.front(), bad.rows[0].forms.back());
	CHECK(lab::check_AB1(bad, made).rfind("AB1", 0) == 0);
	bad = file;
	bad.rows[1].steps[0].colour = !bad.rows[1].steps[0].colour;
	CHECK(lab::check_AB1(bad, made).rfind("AB1", 0) == 0);
	bad = file;
	const auto with_measured = std::find_if(bad.rows.begin(), bad.rows.end(), [](const lab::AcidRow &r) { return r.steps[0].measured.has_value(); });
	REQUIRE(with_measured != bad.rows.end());
	with_measured->steps[0].measured->pka += 0.1;
	CHECK(lab::check_AB1(bad, made).rfind("AB1", 0) == 0);
	const std::string exact = lab::check_AB1(file, made, 0.0);
	CHECK_MESSAGE(exact.empty(), exact); // (the file is the making's, to the digit it keeps)
}

TEST_CASE("the acid chart: its rows are the tables' proton transfers, each pKa the tables' free energy, beside the measured where data/ holds one (Stage 1368)") {
	const lab::AcidChart &file = lab::builtin_acid_chart();
	const chem::SpeciesTable &t = lab::builtin_table();
	// the chains the user named: phosphoric acid's four forms, ammonium and ammonia; carbonic acid's from dissolved CO2
	const lab::AcidRow *phosphoric = row_of(file, "phosphoric_acid_aq"), *ammonium = row_of(file, "ammonium_ion"), *carbonic = row_of(file, "carbon_dioxide_aq");
	REQUIRE(phosphoric);
	REQUIRE(ammonium);
	REQUIRE(carbonic);
	CHECK(phosphoric->forms == std::vector<std::string>{ "phosphoric_acid_aq", "dihydrogen_phosphate_ion", "hydrogen_phosphate_ion", "phosphate_ion" });
	CHECK(ammonium->forms == std::vector<std::string>{ "ammonium_ion", "ammonia_aq" });
	CHECK(carbonic->forms == std::vector<std::string>{ "carbon_dioxide_aq", "bicarbonate_ion", "carbonate_ion" });
	REQUIRE(row_of(file, "acetic_acid_aq"));
	REQUIRE(row_of(file, "phenolphthalein_aq"));
	std::set<std::string> forms;
	for (const lab::AcidRow &r : file.rows) {
		REQUIRE(r.forms.size() == r.steps.size() + 1);
		CHECK(r.formulas.size() == r.forms.size());
		for (size_t k = 0; k < r.steps.size(); ++k) {
			const lab::AcidStep &s = r.steps[k];
			INFO(r.id << ": " << s.acid << " to " << s.base);
			CHECK(s.acid == r.forms[k]);
			CHECK(s.base == r.forms[k + 1]);
			CHECK(forms.insert(s.acid).second);
			// the base is the acid less a hydrogen ion and with as much water as its oxygen gained: one charge down, its
			// hydrogen down by one less twice the water
			const chem::SpeciesDef &a = t.species(t.find(s.acid)), &b = t.species(t.find(s.base));
			CHECK(b.charge == a.charge - 1);
			int dh = 0, doxygen = 0, other = 0;
			for (int e = 0; e < t.element_count(); ++e) {
				const int d = b.atoms[static_cast<size_t>(e)] - a.atoms[static_cast<size_t>(e)];
				(t.element(e).symbol == "H" ? dh : t.element(e).symbol == "O" ? doxygen : other) += d;
			}
			CHECK(other == 0);
			CHECK(dh == 2 * doxygen - 1);
			// its pKa: the free energies of data/species.json at 25 C, over RT ln 10 (as the tables' own tests compute a
			// constant), to the third decimal
			const chem::SpeciesDef &h = t.species(t.find("hydrogen_ion")), &w = t.species(t.find("water"));
			const auto g = [](const chem::SpeciesDef &d) { return d.hf - chem::T0 * d.s0; };
			const double pka = (g(b) + g(h) - g(a) - doxygen * g(w)) / (chem::GAS_CONSTANT * chem::T0 * std::log(10.0));
			CHECK(std::fabs(s.pka - pka) < 6e-4);
			if (s.measured) { // the gap to the source, never fitted: within the tables' own tests' spread
				MESSAGE(s.acid << ": engine pKa " << s.pka << ", measured " << s.measured->pka << " (" << s.measured->ref << "), gap " << s.pka - s.measured->pka);
				CHECK(std::fabs(s.pka - s.measured->pka) < 0.04);
				CHECK_FALSE(s.measured->ref.empty());
			}
		}
		// no row of a metal's hydroxo ions: those are the metal chart's
		for (const std::string &f : r.forms) {
			CHECK(f.find("copper") == std::string::npos);
			CHECK(f.find("iron") == std::string::npos);
			CHECK(f.find("alumin") == std::string::npos);
			CHECK(f.find("zinc") == std::string::npos);
		}
	}
	for (size_t k = 1; k < file.rows.size(); ++k) {
		CHECK(file.rows[k - 1].steps[0].pka <= file.rows[k].steps[0].pka); // (by their first pKa)
	}
	// every measured constant of data/acid_constants.json is a step's
	const nlohmann::json constants = nlohmann::json::parse(lab::builtin_acid_constants());
	for (const nlohmann::json &c : constants.at("constants")) {
		const std::string id = c.at("id").get<std::string>();
		INFO(id);
		CHECK(forms.count(id) > 0);
	}
	// the colour changes: the indicators' (phenolphthalein's second step, bromothymol blue's, methyl red's, Eriochrome
	// Black T's two) and chromate's yellow to orange, by the optics' own spectra; never a colourless acid's
	std::set<std::string> coloured;
	for (const lab::AcidRow &r : file.rows) {
		for (const lab::AcidStep &s : r.steps) {
			if (s.colour) {
				coloured.insert(s.acid);
			}
		}
	}
	// (by the rule, not a list: an indicator the tables gain later is coloured by it too)
	for (const char *id : { "phenolphthalein_ion", "bromothymol_blue_ion", "methyl_red_aq", "ebt_h2", "ebt_h1", "hydrogen_chromate_ion" }) {
		INFO(id);
		CHECK(coloured.count(id) == 1);
	}
	for (const char *id : { "phenolphthalein_aq", "acetic_acid_aq", "phosphoric_acid_aq", "dihydrogen_phosphate_ion", "carbon_dioxide_aq", "bicarbonate_ion", "ammonium_ion", "hydrogen_sulfate_ion", "edta_h4" }) {
		INFO(id);
		CHECK(coloured.count(id) == 0);
	}
	// the shares: whole at every pH, and two neighbours equal at their step's pKa
	for (const lab::AcidRow &r : file.rows) {
		for (double ph = 0.0; ph <= 14.0; ph += 0.5) {
			const std::vector<double> share = lab::form_shares(r, ph);
			REQUIRE(share.size() == r.forms.size());
			double sum = 0.0;
			for (const double v : share) {
				CHECK(v >= 0.0);
				sum += v;
			}
			CHECK(sum == doctest::Approx(1.0).epsilon(1e-12));
		}
		for (size_t k = 0; k < r.steps.size(); ++k) {
			const std::vector<double> share = lab::form_shares(r, r.steps[k].pka);
			CHECK(share[k] == doctest::Approx(share[k + 1]).epsilon(1e-9));
		}
	}
	const std::vector<double> acetic = lab::form_shares(*row_of(file, "acetic_acid_aq"), 3.767);
	CHECK(acetic[1] / acetic[0] == doctest::Approx(0.1).epsilon(1e-6)); // (a unit under its pKa: a tenth as base)
}

TEST_CASE("the acid chart: its shares are the lab's own live speciation at 0.01 mol/kg, within what the activities move them (Stage 1368)") {
	// The chart is the ideal dilute solution's (each step's ratio 10^(pH - pKa)); the lab's vessel holds its ions'
	// activities (Pitzer's), which move a step's crossing by their charges. Set before the numbers, from Davies' estimate
	// at each mixture's ionic strength: acetic acid half neutralised (0.005), a step between charges 0 and 1, moves its
	// base's share by about 0.02 (limit 0.03); dihydrogen and hydrogen phosphate half and half (0.02), between charges 1
	// and 2, by about 0.10 (limit 0.13).
	const lab::AcidChart &file = lab::builtin_acid_chart();
	struct Case {
		const char *row;
		size_t step;
		std::map<std::string, double> contents;
		double limit;
	};
	const Case cases[] = {
		{ "acetic_acid_aq", 0, { { "acetic_acid_aq", 0.0005 }, { "acetate_ion", 0.0005 }, { "sodium_ion", 0.0005 } }, 0.03 },
		{ "phosphoric_acid_aq", 1, { { "dihydrogen_phosphate_ion", 0.0005 }, { "hydrogen_phosphate_ion", 0.0005 }, { "sodium_ion", 0.0015 } }, 0.13 },
	};
	for (const Case &c : cases) {
		const lab::AcidRow *r = row_of(file, c.row);
		REQUIRE(r);
		const Live v = live(c.contents);
		double all = 0.0;
		for (const std::string &f : r->forms) {
			all += v.mol.count(f) > 0 ? v.mol.at(f) : 0.0;
		}
		REQUIRE(all > 0.0);
		const std::vector<double> chart = lab::form_shares(*r, v.ph);
		const std::string &base = r->forms[c.step + 1];
		const double lab_share = (v.mol.count(base) > 0 ? v.mol.at(base) : 0.0) / all;
		MESSAGE(c.row << ": the lab's pH " << v.ph << " (pKa " << r->steps[c.step].pka << "), " << base << " " << lab_share << " of the row's; the chart at that pH " << chart[c.step + 1]);
		CHECK(std::fabs(lab_share - chart[c.step + 1]) < c.limit);
		CHECK(std::fabs(v.ph - r->steps[c.step].pka) < 0.3);
	}
}

TEST_CASE("the acid chart: a row only for what was met, an indicator's colour change marked once the indicator was (Stage 1368)") {
	const lab::AcidChart &file = lab::builtin_acid_chart();
	const chem::SpeciesTable &t = lab::builtin_table();
	lab::compendium::Memory memory;
	CHECK(lab::acid_rows_met(file, memory.met, t).empty());
	CHECK(memory.meet(t, "acetic_acid_aq"));
	memory.met.insert("no_such_species"); // (an id kept from another table: no row)
	std::vector<const lab::AcidRow *> rows = lab::acid_rows_met(file, memory.met, t);
	REQUIRE(rows.size() == 1);
	CHECK(rows[0]->id == "acetic_acid_aq");
	CHECK(lab::colour_changes_met(file, memory.met, t).empty());
	std::string said = lab::acid_row_said(*rows[0], {});
	CHECK(said.rfind("acetic acid: CH3COOH below pH 4.77, CH3COO- above; pKa 4.77", 0) == 0);
	CHECK(said.find("measured 4.76 (nist2026srd46)") != std::string::npos);
	CHECK(said.find("colour") == std::string::npos);
	// a formula unit read off a card is its ions: sodium bicarbonate brings carbonic acid's row
	REQUIRE(t.has(t.find("sodium_bicarbonate_aq")));
	CHECK(memory.meet(t, "sodium_bicarbonate_aq"));
	rows = lab::acid_rows_met(file, memory.met, t);
	CHECK(std::any_of(rows.begin(), rows.end(), [](const lab::AcidRow *r) { return r->id == "carbon_dioxide_aq"; }));
	// phenolphthalein met: its own row, and its change from 8.5 to 10.5 (its second step's pKa 9.50, plus or minus one)
	// marked on every row met
	CHECK(memory.meet(t, "phenolphthalein_aq"));
	const std::vector<lab::ColourChange> changes = lab::colour_changes_met(file, memory.met, t);
	REQUIRE(changes.size() == 1);
	CHECK(changes[0].row->id == "phenolphthalein_aq");
	CHECK(changes[0].step->acid == "phenolphthalein_ion");
	CHECK(changes[0].from == doctest::Approx(changes[0].step->pka - 1.0));
	CHECK(changes[0].to == doctest::Approx(changes[0].step->pka + 1.0));
	said = lab::acid_row_said(*row_of(file, "acetic_acid_aq"), changes);
	CHECK(said.find("changes colour: phenolphthalein from pH 8.5 to 10.5") != std::string::npos);
	// kept apart from the metal chart: a metal met brings no acid row
	lab::compendium::Memory copper;
	CHECK(copper.meet(t, "copper_ion"));
	CHECK(lab::acid_rows_met(file, copper.met, t).empty());
}

TEST_CASE("the acid chart: at a person's pace: the acids tab shows a row once vinegar is handled, its curves and pKa, and phenolphthalein's change once it is (Stage 1368)") {
	std::string why;
	const char *const bench = R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "sour", "at": [4, 4], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"water": {"g": 100}, "acetic_acid_aq": {"mol": 0.01}}},
		{"id": "pink", "at": [9, 4], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"water": {"g": 100}, "phenolphthalein_aq": {"mol": 0.0001}}}]})";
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
		for (int f = 1; f <= 30; ++f) { // (the hand there over half a second)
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
	click("notebook:tab:acids");
	CHECK_FALSE(element(*ui, "notebook:acid:acetic_acid_aq")); // (nothing met yet)
	// the tab after the metals', a 40 by 30 close where it fits, neither over another element of the panel on any tab
	const std::optional<lab::a11y::Element> tab = element(*ui, "notebook:tab:acids"), metals = element(*ui, "notebook:tab:metals");
	REQUIRE(tab);
	REQUIRE(metals);
	CHECK(tab->x >= metals->x + metals->w);
	// (Screen) the close where 1173 put it, at the tabs' row's top right; the three new tabs short words at 16 px, each
	// drawn wholly within its tab, the row ending before the close; the tree says each tab whole
	{
		const std::optional<lab::a11y::Element> close = element(*ui, "notebook:close"), planner = element(*ui, "notebook:tab:planner");
		REQUIRE(close);
		REQUIRE(planner);
		CHECK(close->y == doctest::Approx(tab->y));
		CHECK(tab->x + tab->w <= close->x);
		const lab::DrawList &d = ui->draw();
		float after = planner->x + planner->w;
		for (const auto &[name, word] : std::vector<std::pair<std::string, std::string>>{ { "reactions", "log" }, { "metals", "metal" }, { "acids", "pH" } }) {
			const std::optional<lab::a11y::Element> t = element(*ui, "notebook:tab:" + name);
			REQUIRE(t);
			INFO(name << " at " << t->x << " (" << t->w << " wide)");
			CHECK(t->label == name);
			CHECK(t->x >= after);
			after = t->x + t->w;
			int drawn = 0;
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type == lab::DrawCommand::Text && c.x >= t->x && c.x < t->x + t->w && c.y >= t->y && c.y <= t->y + t->h && std::string(d.text.c_str() + c.first) == word) {
					++drawn;
					CHECK(c.h == doctest::Approx(16.0));
					CHECK(c.x + static_cast<float>(lab::typeset::width(word, 16.0f)) <= t->x + t->w);
				}
			}
			CHECK(drawn == 1);
		}
		CHECK(after <= close->x);
	}
	for (const char *t : { "notebook:tab:notebook", "notebook:tab:calculator", "notebook:tab:reference", "notebook:tab:planner", "notebook:tab:reactions", "notebook:tab:metals", "notebook:tab:acids" }) {
		click(t);
		const std::optional<lab::a11y::Element> close = element(*ui, "notebook:close");
		REQUIRE(close);
		CHECK(close->w >= 40.0f);
		CHECK(close->h >= 30.0f);
		CHECK(close->label == "close");
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == close->name || e.group != close->group || e.w <= 0.0f || e.name == "notebook:list") {
				continue;
			}
			INFO(t << ": " << e.name << " at " << e.x << ", " << e.y << " (" << e.w << " by " << e.h << ")");
			CHECK_FALSE((e.x < close->x + close->w && close->x < e.x + e.w && e.y < close->y + close->h && close->y < e.y + e.h));
		}
	}
	click("notebook");
	click("item:sour"); // (the vessel handled: picked up)
	click("item:sour"); // (and put back where it stood)
	click("notebook");
	click("notebook:tab:acids");
	const std::optional<lab::a11y::Element> row = element(*ui, "notebook:acid:acetic_acid_aq");
	REQUIRE(row);
	CHECK(row->role == lab::a11y::Role::Row);
	CHECK(row->label == "acetic acid");
	CHECK(row->value.rfind("acetic acid: CH3COOH below pH 4.77", 0) == 0);
	CHECK(row->value.find("pKa 4.77") != std::string::npos);
	CHECK(row->value.find("colour") == std::string::npos);
	// drawn in it: its pKa's number over its tick, the axis's 0, 7 and 14, its two forms' curves (lines across the plot)
	const auto drawn = [&](const lab::a11y::Element &in, std::set<std::string> &texts, int &lines) {
		const lab::DrawList &d = ui->draw();
		texts.clear();
		lines = 0;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.y < in.y || c.y > in.y + in.h + 4.0f) {
				continue;
			}
			if (c.type == lab::DrawCommand::Text) {
				texts.insert(std::string(d.text.c_str() + c.first));
			} else if (c.type == lab::DrawCommand::Line && c.x >= in.x && c.w <= in.x + in.w) {
				++lines;
			}
		}
	};
	std::set<std::string> texts;
	int lines = 0;
	drawn(*row, texts, lines);
	CHECK(texts.count("4.77") == 1);
	CHECK(texts.count("14") == 1);
	CHECK(lines >= 2 * 20); // (each form's curve, in pieces across 0 to 14)
	// phenolphthalein handled: its own row, and its change marked on vinegar's
	click("notebook");
	click("item:pink");
	click("item:pink");
	{
		const std::vector<std::string> met = ui->met_substances();
		INFO("met: " << [&] { std::string all; for (const std::string &m : met) { all += m + " "; } return all; }());
		CHECK(std::find(met.begin(), met.end(), "phenolphthalein_aq") != met.end());
	}
	click("notebook");
	click("notebook:tab:acids");
	REQUIRE(element(*ui, "notebook:acid:phenolphthalein_aq"));
	const std::optional<lab::a11y::Element> marked = element(*ui, "notebook:acid:acetic_acid_aq");
	REQUIRE(marked);
	CHECK(marked->value.find("changes colour: phenolphthalein from pH 8.5 to 10.5") != std::string::npos);
	drawn(*marked, texts, lines);
	CHECK(texts.count("phenolphthalein") == 1);
	// kept with progress: another screen given it shows the rows with nothing handled
	std::unique_ptr<lab::Ui> other = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(other != nullptr, why);
	REQUIRE_MESSAGE(other->set_progress(ui->progress(), why), why);
	ui.swap(other);
	hx = 960.0f;
	hy = 540.0f;
	click("notebook");
	click("notebook:tab:acids");
	CHECK(element(*ui, "notebook:acid:acetic_acid_aq").has_value());
	// scrolled by the wheel, eased: no frame moves a row by more than a quarter notch
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "notebook:list", x, y));
	ui->pointer(x, y, false);
	ui->frame(1.0 / 60.0);
	const float top = element(*ui, "notebook:acid:acetic_acid_aq")->y;
	ui->zoom(x, y, 0.9f); // (a notch down)
	float was = top, most = 0.0f;
	for (int f = 0; f < 60; ++f) {
		ui->frame(1.0 / 60.0);
		const std::optional<lab::a11y::Element> e = element(*ui, "notebook:acid:acetic_acid_aq");
		if (!e) {
			break; // (scrolled out of the list's whole sight)
		}
		most = std::max(most, std::fabs(e->y - was));
		was = e->y;
	}
	CHECK(most <= 15.0f);
}
