// A reaction's page (Stage 1873, GAME_SPEC §13.28; docs/TDD_1873_REACTION_PAGE.md): opened from a row of the log, it says the
// name, the equation, how fast, what it does, why, its substances; and nothing its bench keeps to be found out.
#include "lab/a11y.hpp"
#include "lab/compendium_page.hpp"
#include "lab/lab.hpp"
#include "lab/reaction_log.hpp"
#include "lab/reaction_names.hpp"
#include "lab/sign_cards.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "look_b_read.hpp"
#include "pupil.hpp"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

std::string chalk(const std::string &more) {
	return R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, )" + more + R"("items": [
		{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
			"contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
		{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9,
			"contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}],
		"setup": [{"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 6}]})";
}

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	explicit Hand(const std::string &bench) {
		std::string why;
		ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		pause(2.0);
	}
	void pause(double seconds) {
		for (int k = 0; k < static_cast<int>(seconds * 60.0); ++k) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	}
	const lab::a11y::Element *element(const std::string &name) {
		tree = ui->elements();
		const auto it = std::find_if(tree.begin(), tree.end(), [&](const lab::a11y::Element &e) { return e.name == name; });
		return it == tree.end() ? nullptr : &*it;
	}
	// the notebook's log opened, the row of chalk in acid pressed (the newest, where none tells it)
	void press_row() {
		REQUIRE(ui->press("notebook"));
		pause(1.0);
		REQUIRE(ui->press("notebook:tab:reactions"));
		pause(1.0);
		REQUIRE(element("notebook:reaction:0") != nullptr);
		std::string pressed = "notebook:reaction:0";
		for (const lab::a11y::Element &e : tree) {
			if (e.name.starts_with("notebook:reaction:") && has(e.value, "CaCO3(s) + 2 HCl")) {
				pressed = e.name;
			}
		}
		row = element(pressed)->value;
		MESSAGE(row);
		REQUIRE(ui->press(pressed));
		pause(1.5);
	}
	std::vector<lab::a11y::Element> tree;
	std::string row;
};

} // namespace

TEST_CASE("reaction page: every reaction of the tables has one, its facts sourced, its equation's two sides its substances (Stage 1873)") {
	const lab::Tables tables = lab::builtin_tables();
	const lab::page::Works works;
	for (const chem::Reaction &r : tables.reactions) {
		CAPTURE(std::string(r.id()));
		lab::page::ReactionPage p;
		REQUIRE(lab::page::reaction_page(*r.table(), tables.reactions, nullptr, works, r.id(), p));
		CHECK(!p.takes.empty());
		CHECK(!p.makes.empty());
		CHECK(!p.why.empty());
		CHECK(p.does.size() == 4);
		CHECK(has(p.equation, " -> "));
		CHECK(lab::page::check_PG1(p.facts, works) == "");
	}
	lab::page::ReactionPage none;
	CHECK_FALSE(lab::page::reaction_page(lab::builtin_table(), tables.reactions, nullptr, works, "no_such", none));
}

TEST_CASE("reaction page: what it does to an open vessel, in words (Stage 1873)") {
	const lab::Tables tables = lab::builtin_tables();
	const auto does = [&](const char *id) {
		lab::page::ReactionPage p;
		REQUIRE(lab::page::reaction_page(lab::builtin_table(), tables.reactions, nullptr, lab::page::Works{}, id, p));
		CHECK(has(p.estimate, " kJ/mol")); // (its heat always told, whether or not a fact can cite it: here no sources are given)
		return p.does[1] + "; " + p.does[2].substr(0, p.does[2].find(',')) + "; " + p.does[3];
	};
	const auto volume = [&](const char *id) {
		lab::page::ReactionPage p;
		REQUIRE(lab::page::reaction_page(lab::builtin_table(), tables.reactions, nullptr, lab::page::Works{}, id, p));
		return p.does[0];
	};
	CHECK(volume("carbon_dioxide_dissolution") == "volume: 24.1 L of gas taken up a mole, at 20 \xC2\xB0" "C; the rest grows"); // (not "it grows")
	CHECK(has(volume("zinc_in_acid"), " L of gas made a mole"));
	CHECK(!has(volume("iron_rusts"), "L of gas"));
	CHECK(has(does("malachite_dissolution"), "temperature: it rises")); // (one of its heats is cited to no work of the game's list)
	CHECK(does("zinc_in_acid") == "mass: it falls as the gas leaves; temperature: it rises; pH: it rises");
	CHECK(does("water_vaporization") == "mass: it falls as the gas leaves; temperature: it falls; pH: no acid or base is made or taken up");
	CHECK(does("iron_rusts") == "mass: as it was; temperature: it rises; pH: it rises");
}

TEST_CASE("reaction page: a mass a second is said in the unit that gives it 1 to 999 (Stage 1873)") {
	CHECK(lab::signs::rate_said(2.4e-3) == "2.40 mg/s");
	CHECK(lab::signs::rate_said(35.0e-6) == "35.0 \u00b5g/s");
	CHECK(lab::signs::rate_said(1.25) == "1.25 g/s");
	CHECK(lab::signs::rate_said(1200.0) == "1.20 kg/s");
	CHECK(lab::signs::rate_said(0.9999) == "1.00 g/s");
	CHECK(lab::signs::rate_said(999.0e-9) == "999 ng/s");
	CHECK(lab::signs::rate_said(0.0) == "0 g/s");
}

TEST_CASE("reaction page: a row of the log pressed opens it, back closes it; how fast it goes now is the sign's own (Stage 1873)") {
	Hand hand(chalk(""));
	hand.press_row();
	const lab::a11y::Element *page = hand.element("page:reaction:calcium_carbonate_dissolution");
	REQUIRE_MESSAGE(page != nullptr, hand.row);
	CHECK(has(hand.row, "Chalk and acid"));
	CHECK(page->label == "Chalk and acid");
	const std::string equation = hand.row.substr(0, hand.row.find(';'));
	CHECK_MESSAGE(page->value == equation, page->value); // (the row's own equation, as the sign writes it)
	const lab::a11y::Element *now = hand.element("page:now");
	REQUIRE(now != nullptr);
	CHECK(now->value == "it runs nowhere on the bench"); // (its acid was gone in two seconds)
	// its heat is the row's own number
	const std::string heat = hand.row.substr(hand.row.find("heat ") + 5, hand.row.find(" kJ/mol") - hand.row.find("heat ") - 5);
	const auto drawn = [&](const std::string &part) {
		const lab::DrawList &list = hand.ui->draw();
		return std::any_of(list.commands.begin(), list.commands.end(), [&](const lab::DrawCommand &c) { return c.type == lab::DrawCommand::Text && has(list.text.c_str() + c.first, part); });
	};
	CAPTURE(heat);
	CHECK(drawn(heat + " kJ/mol, given off"));
	CHECK(drawn("in ions:"));
	CHECK(drawn("the other way: Chalk from bicarbonate"));
	CHECK_FALSE(drawn("run backward"));
	CHECK(drawn(": reactions you have met ("));
	// back is to the reactions met, never to the compounds; a row there opens the page again
	REQUIRE(hand.ui->press("page:back"));
	hand.pause(1.0);
	CHECK(hand.element("page:reaction:calcium_carbonate_dissolution") == nullptr);
	CHECK(drawn("reactions you have met ("));
	CHECK_FALSE(drawn("compounds you have met"));
	REQUIRE(hand.element("tables:reactions") != nullptr);
	CHECK((hand.element("tables:reactions")->state & lab::a11y::On) != 0u);
	std::string met;
	hand.element("");
	for (const lab::a11y::Element &e : hand.tree) {
		met = e.name.starts_with("met:") && e.value == equation ? e.name : met;
	}
	REQUIRE(!met.empty());
	{ // (its equation with its arrow, a drawn mark: a line and its head)
		const lab::a11y::Element row = *hand.element(met);
		const lab::DrawList &list = hand.ui->draw();
		CHECK(std::any_of(list.commands.begin(), list.commands.end(), [&](const lab::DrawCommand &c) {
			return c.type == lab::DrawCommand::Line && c.y == c.h && c.w - c.x < 40.0f && c.x > row.x && c.w < row.x + row.w && c.y > row.y && c.y < row.y + row.h;
		}));
	}
	REQUIRE(hand.ui->press(met));
	hand.pause(1.0);
	CHECK(hand.element("page:reaction:calcium_carbonate_dissolution") != nullptr);
	// one that runs on, and backward: named so, as fast as its sign says
	REQUIRE(hand.ui->press("page:back"));
	hand.pause(1.0);
	met.clear();
	hand.element("");
	for (const lab::a11y::Element &e : hand.tree) {
		met = e.name.starts_with("met:") && e.value == "CO2(aq) -> CO2(g)" ? e.name : met;
	}
	REQUIRE(!met.empty());
	REQUIRE(hand.ui->press(met));
	hand.pause(1.0);
	page = hand.element("page:reaction:carbon_dioxide_dissolution");
	REQUIRE(page != nullptr);
	CHECK(page->label == "Carbon dioxide fizzing out");
	CHECK(page->value == "CO2(aq) -> CO2(g)");
	now = hand.element("page:now");
	REQUIRE(now != nullptr);
	CHECK_MESSAGE(has(now->value, "g/s used up"), now->value);
	CHECK_MESSAGE(has(now->value, "mmol/s"), now->value);
	CHECK_MESSAGE(has(now->value, "takes"), now->value);
	CHECK(drawn("the other way: Carbon dioxide dissolving"));
}

TEST_CASE("reaction page: its heat has its source, or is said to be estimated: eleven of them (Stage 1873)") {
	std::string why;
	const auto sources = chemdata::read_sources(pupil::read("data/sources.json"), chemdata::OFFICIAL, why);
	REQUIRE_MESSAGE(sources, why);
	lab::page::Works works;
	REQUIRE_MESSAGE(lab::page::read_works(pupil::read("data/references.json"), works, why), why);
	const lab::Tables tables = lab::builtin_tables();
	std::vector<std::string> estimated;
	int bare = 0; // (those a term of whose heat has no work of its own at its "thermo/hf_kj": what the page once left off)
	for (const chem::Reaction &r : tables.reactions) {
		lab::page::ReactionPage p;
		REQUIRE(lab::page::reaction_page(*r.table(), tables.reactions, &*sources, works, r.id(), p));
		CHECK(lab::page::check_PG1(p.facts, works) == "");
		bare += std::any_of(r.terms().begin(), r.terms().end(), [&](const chem::Term &t) {
			const std::string path = "species.json/species/" + std::string(r.table()->species(t.species).id) + "/thermo/hf_kj";
			return !lab::page::sourced(lab::page::Source{ path, sources->of(path) }, works);
		});
		const bool given = std::any_of(p.facts.begin(), p.facts.end(), [](const lab::page::Fact &f) { return f.id == "heat"; });
		CHECK_MESSAGE(given != !p.estimate.empty(), std::string(r.id()));
		if (!given) {
			estimated.emplace_back(r.id());
			MESSAGE(std::string(r.id()) << ": " << p.estimate << (p.left_off.empty() ? std::string() : " (" + p.left_off[0] + ")"));
			CHECK(has(p.estimate, "estimated"));
		}
	}
	MESSAGE(bare << " of " << tables.reactions.size() << " have a term with no work at its own heat of formation");
	CHECK(estimated == std::vector<std::string>{ "methyl_red_change", "methyl_orange_change", "pink_rock_salt_dissolution", "propane_freezing", "butane_freezing", "methanol_freezing",
			"isopropanol_freezing", "solid_propane_sublimation", "solid_butane_sublimation", "solid_methanol_sublimation", "solid_isopropanol_sublimation" }); // (no heat of melting of these four is in the data: the build estimates it)
}

TEST_CASE("reaction page: a row's page is of the row's reaction, every term of it, the way it ran (Stage 1873)") {
	const lab::Tables tables = lab::builtin_tables();
	const auto page = [&](const lab::LoggedReaction &row) {
		lab::page::ReactionPage p;
		REQUIRE(lab::page::reaction_page(lab::builtin_table(), tables.reactions, nullptr, lab::page::Works{}, row.main, p, &row));
		return p;
	};
	lab::LoggedReaction row;
	row.equation = "CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)";
	row.ionic = "CaCO3(s) + 2 H+(aq) -> Ca2+(aq) + CO2(g) + H2O(l)";
	row.main = "calcium_carbonate_dissolution"; // (to bicarbonate: no gas in it)
	row.heat_j_mol = -15400.0;
	lab::page::ReactionPage p = page(row);
	CHECK(p.as_seen == row.equation);
	CHECK(p.equation == row.ionic);
	CHECK(p.whole);
	CHECK(has(p.does[0], "24.1 L of gas made a mole")); // (the gas its equation shows)
	CHECK(p.does[1] == "mass: it falls as the gas leaves");
	CHECK(p.acid == -2);
	CHECK(p.estimate == "\xE2\x88\x92" "15.4 kJ/mol, given off");
	row.ionic.clear(); // (an older file's row: the step that names it, and not said to be the whole)
	p = page(row);
	CHECK_FALSE(p.whole);
	CHECK(has(p.equation, "HCO3-"));
	row.backward = true; // (and the way it ran)
	p = page(row);
	CHECK(has(p.equation.substr(p.equation.find(" -> ")), "CaCO3(s)"));
	CHECK(p.acid == 1);
}

TEST_CASE("reaction page: a log's row whose second line wraps keeps its height: no row runs into the next (Stage 1873)") {
	std::string bench = chalk("");
	const std::string at = R"("id": "flask",)";
	bench.replace(bench.find(at), at.size(), at + R"( "label": "the beaker of chalk and acid I set out first",)");
	Hand hand(bench);
	REQUIRE(hand.ui->press("notebook"));
	hand.pause(1.0);
	REQUIRE(hand.ui->press("notebook:tab:reactions"));
	hand.pause(2.0);
	std::vector<lab::a11y::Element> rows;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name.starts_with("notebook:reaction:")) {
			rows.push_back(e);
		}
	}
	REQUIRE(rows.size() > 1);
	const lab::DrawList drawn = hand.ui->draw();
	for (size_t k = 0; k + 1 < rows.size(); ++k) {
		CHECK(rows[k].y + rows[k].h <= rows[k + 1].y + 0.5f);
	}
	// and its lines, by where each begins (a count under the line is smaller), stand a line apart
	std::vector<float> lines;
	for (const lab::DrawCommand &c : drawn.commands) {
		if (c.type == lab::DrawCommand::Text && c.x >= rows[0].x - 1.0f && c.x < rows[0].x + 16.0f && c.h > 11.0f && c.y > rows[0].y && c.y < rows.back().y + rows.back().h) {
			lines.push_back(c.y);
		}
	}
	std::sort(lines.begin(), lines.end());
	REQUIRE(lines.size() > 2 * rows.size()); // (one wrapped at the least)
	for (size_t k = 0; k + 1 < lines.size(); ++k) {
		CHECK_MESSAGE(lines[k + 1] - lines[k] > 15.0f, lines[k] << ", then " << lines[k + 1]);
	}
}

TEST_CASE("reaction page: a bench that hides its products has a page that names none; a secret bench's has none (Stage 1873)") {
	SUBCASE("products hidden") {
		Hand hand(chalk(R"("products_hidden": true, )"));
		hand.press_row();
		const lab::a11y::Element *page = hand.element("page:reaction:calcium_carbonate_dissolution");
		REQUIRE(page != nullptr);
		CHECK(page->label == "Acid dissolves a solid");
		CHECK(page->value.ends_with(" -> ?"));
		for (const lab::a11y::Element &e : hand.tree) {
			if (e.name.starts_with("page:")) {
				CHECK_MESSAGE(!has(e.name + e.label + e.value, "bicarbonate"), e.name);
				CHECK_MESSAGE(!has(e.name + e.label + e.value, "calcium_ion"), e.name);
			}
		}
	}
	SUBCASE("secret") {
		Hand hand(chalk(R"("limits": {"secret": true}, )"));
		hand.press_row();
		CHECK(hand.element("page:reaction:calcium_carbonate_dissolution") == nullptr);
	}
}

TEST_CASE("reaction page: the log keeps which reaction names a row, and an older file's rows are read and written as they were (Stage 1873)") {
	lab::ReactionLog log;
	lab::LoggedReaction r;
	r.equation = "CaCO3(s) + 2 H+(aq) -> Ca2+(aq) + CO2(g) + H2O(l)";
	log.rows = { r };
	CHECK_FALSE(lab::log_json(log)[0].contains("reaction"));
	CHECK_FALSE(lab::reaction_shown_as(log, "", {}));
	log.rows[0].main = "calcium_carbonate_dissolution";
	log.rows[0].backward = true;
	log.rows[0].ionic = r.equation;
	lab::ReactionLog again;
	std::string why;
	REQUIRE_MESSAGE(lab::log_from_json(lab::log_json(log), again, why), why);
	CHECK(again.rows[0].main == log.rows[0].main);
	CHECK(again.rows[0].backward);
	CHECK(again.rows[0].ionic == r.equation);
	CHECK(lab::reaction_shown_as(again, "calcium_carbonate_dissolution", {}) == lab::Hidden::None);
	CHECK_FALSE(lab::reaction_shown_as(again, "iron_rusts", {}));
}

TEST_CASE("reaction page: in a puzzle it keeps what its bench keeps, no other list's button is lit, and back is to the reactions met alone (Stage 1873)") {
	Hand hand(R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": []})");
	std::string why;
	const auto file = [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); };
	REQUIRE_MESSAGE(hand.ui->experiments(pupil::read("data/experiments.json"), why, file), why);
	REQUIRE_MESSAGE(hand.ui->puzzles(pupil::read("data/puzzles.json"), why, file), why);
	hand.pause(0.2);
	REQUIRE_MESSAGE(hand.ui->choose("four_salts", why), why);
	hand.pause(0.5);
	for (const char *from : { "hcl", "naoh" }) {
		REQUIRE_MESSAGE(hand.ui->lab().command(std::string(R"({"do": "pour", "from": ")") + from + R"(", "to": "cup_nacl", "ml": 20})", why), why);
	}
	hand.pause(1.5);
	REQUIRE(hand.ui->press("notebook"));
	hand.pause(1.0);
	REQUIRE(hand.ui->press("notebook:tab:reactions"));
	hand.pause(1.0);
	REQUIRE(hand.ui->press("notebook:reaction:0"));
	hand.pause(1.5);
	hand.element("");
	const auto page = std::find_if(hand.tree.begin(), hand.tree.end(), [](const lab::a11y::Element &e) { return e.name.starts_with("page:reaction:"); });
	REQUIRE(page != hand.tree.end());
	CHECK_MESSAGE(page->value.ends_with(" -> ?"), page->value);
	const auto lit = [&](const char *name) {
		const lab::a11y::Element *e = hand.element(name);
		return e != nullptr && (e->state & lab::a11y::On) != 0u;
	};
	REQUIRE(hand.element("tables:compounds") != nullptr);
	CHECK(hand.element("tables:reactions") == nullptr);
	CHECK_FALSE(lit("tables:compounds"));
	REQUIRE(hand.ui->press("page:back"));
	hand.pause(1.0);
	CHECK_FALSE(lit("tables:compounds"));
	hand.element("");
	int met = 0;
	for (const lab::a11y::Element &e : hand.tree) {
		met += e.name.starts_with("met:");
		CHECK_FALSE(e.name.starts_with("compendium:"));
		if (e.name.starts_with("met:")) {
			CHECK_MESSAGE(e.value.ends_with(" -> ?"), e.value);
		}
	}
	CHECK(met > 0);
}

TEST_CASE("reaction page: every word of it is read on its white card, and of the reactions met it goes back to (Stage 1873, Stage 1875)") {
	Hand hand(chalk(""));
	hand.press_row();
	const auto read = [&](const std::string &where) {
		const lab::DrawList &d = hand.ui->draw();
		const auto panel = std::find_if(d.commands.begin(), d.commands.end(), [](const lab::DrawCommand &c) {
			return c.type == lab::DrawCommand::Rect && c.color == lab::look_b::CARD && c.h > 500.0f && c.x > 1000.0f;
		});
		REQUIRE_MESSAGE(panel != d.commands.end(), where);
		look_b_read::readable(d, panel->x, panel->y, panel->w, where);
	};
	REQUIRE(hand.element("page:now") != nullptr);
	read("the page");
	REQUIRE(hand.ui->press("page:back"));
	hand.pause(1.5);
	read("the reactions met");
}
