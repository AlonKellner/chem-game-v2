// Stage 1691 (GAME_SPEC §13.28 "A page's preview", §18 PV1, PG3; docs/TDD_1691_COMPENDIUM_PREVIEW.md; S4 of the screen-information
// redesign, q1792): a page for every species a layer can hold, and a preview card of its head that a name hovered anywhere can show.
// The preview is the page with its body left out (one code draws the head); an unmet species is drawn in the unmet look the
// predictor's calculator has; it is shown for any name, a secret bench's too (its absence would tell), while a secret bench's contents are never met by the hand's holding them. Played at a person's pace: the pointer goes where a
// hand goes, a frame at a time, and finds a thing only where the screen shows it.
#include "reference_tab.hpp"

#include "chem/species.hpp"
#include "lab/compendium.hpp"
#include "lab/compendium_page.hpp"
#include "lab/tables.hpp"

#include <set>

using namespace refbody;

namespace {

const Box TALL{ 1500.0f, 60.0f, 380.0f, 900.0f };

struct Drawn {
	std::string text;
	uint32_t color = 0;
	int style = 0;
};

// the texts of the commands first .. first + count
std::vector<Drawn> texts_in(const lab::DrawList &list, size_t first, size_t count) {
	std::vector<Drawn> out;
	for (size_t k = first; k < first + count && k < list.commands.size(); ++k) {
		const lab::DrawCommand &c = list.commands[k];
		if (c.type == lab::DrawCommand::Text) {
			out.push_back(Drawn{ list.text.c_str() + c.first, c.color, static_cast<int>(c.w) }); // (the Text command's w is 1 + its face: 1 regular, 2 bold)
		}
	}
	return out;
}

// a preview shown, and the commands it painted: from the card's own first command (its rectangle, as `preview_rect` gives it) to the list's end
struct Glance {
	lab::DrawList list;
	size_t first = 0, count = 0;
	Box box;
	bool shown = false;
};

Glance glance(Hand &hand, const std::string &species, float x, float y, double seconds = 0.5) {
	hand.ui->show_preview(species, x, y);
	hand.pause(seconds);
	Glance g;
	g.shown = hand.ui->preview_rect(g.box.x, g.box.y, g.box.w, g.box.h);
	g.list = hand.ui->draw();
	if (g.shown) {
		for (size_t k = g.list.commands.size(); k-- > 0;) {
			const lab::DrawCommand &c = g.list.commands[k];
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.x - g.box.x) < 0.01f && std::fabs(c.y - g.box.y) < 0.01f && std::fabs(c.w - g.box.w) < 0.01f && std::fabs(c.h - g.box.h) < 0.01f) {
				g.first = k;
				g.count = g.list.commands.size() - k;
				break;
			}
		}
	}
	return g;
}

// PV1 (§18): a preview shows exactly the page's head: each text it draws is a text the page draws, and none is of the page's body
// (its calculators, its sources, the reactions seen, a property's source marker, its section headings); "" where it holds
std::string check_PV1(const std::vector<Drawn> &preview, const std::vector<Drawn> &page) {
	static const char *const BODY[] = { "CALCULATORS", "SOURCES", "REACTIONS YOU HAVE SEEN", "PROPERTIES", "grams and moles", "making a solution", "dilution", "source", "OTHER STATES YOU HAVE MET" };
	for (const Drawn &p : preview) {
		for (const char *body : BODY) {
			if (p.text == body) {
				return "PV1: the preview draws \"" + p.text + "\", which is the page's body";
			}
		}
		if (std::none_of(page.begin(), page.end(), [&](const Drawn &q) { return q.text == p.text && q.style == p.style; })) {
			return "PV1: the preview draws \"" + p.text + "\", which the page does not draw so (same text, same face)";
		}
	}
	return {};
}

// PG3 (§18): of a species not yet met, the head of the preview is the ordered list HEAD of its texts (the title, the scientific name and the pieces of the
// formula, each repeat counted: the second 2 of H2O2), each in the unmet look (grey, plain); after them come the picture's own texts, among which none is in
// the accent that marks a met name, none is the phase's chip PHASE (Stage 1699: a hover says names and draws the diagram, its phase is the page's) and none is
// a word (three lowercase letters or more in a row: an element's symbol has one); "" where it holds. (A structure's atoms are drawn in the atoms' own colours,
// as the page draws them)
std::string check_PG3(const std::vector<Drawn> &preview, const std::vector<std::string> &head, const std::string &phase) {
	if (preview.empty()) {
		return "PG3: the preview draws no text";
	}
	if (preview.size() < head.size()) {
		return "PG3: the preview does not draw all the species' names and formula pieces";
	}
	for (size_t k = 0; k < head.size(); ++k) {
		const Drawn &p = preview[k];
		if (p.text != head[k]) {
			return "PG3: text " + std::to_string(k) + " of the head is \"" + p.text + "\", not \"" + head[k] + "\"";
		}
		if (p.color != lab::cards::UNMET || p.style != 1) {
			return "PG3: the name \"" + p.text + "\" is not in the unmet look (grey, plain)";
		}
	}
	for (size_t k = 0; k < preview.size(); ++k) {
		const Drawn &p = preview[k];
		if (p.text == phase) {
			return "PG3: \"" + p.text + "\" is a phase chip, drawn in a hover";
		}
		if (p.color == lab::cards::ACCENT) {
			return "PG3: \"" + p.text + "\" is drawn in a met name's accent";
		}
		size_t lower = 0;
		for (const char ch : p.text) {
			lower = ch >= 'a' && ch <= 'z' ? lower + 1 : 0;
			if (k >= head.size() && lower >= 3) {
				return "PG3: \"" + p.text + "\" is a stray word after the head's names";
			}
		}
	}
	return {};
}

// a species' head as a page says it: its title, its scientific name, the pieces its formula is drawn in, in order; and its phase's word
struct Names {
	std::vector<std::string> head;
	std::string phase;
};

Names names_of(const std::string &species) {
	lab::page::SubstancePage sub;
	REQUIRE(lab::page::substance_page(lab::builtin_table(), {}, nullptr, lab::page::Works{}, species, sub));
	Names out;
	out.head.push_back(sub.first);
	if (!sub.scientific.empty()) {
		out.head.push_back(sub.scientific);
	}
	for (const lab::typeset::Run &r : lab::typeset::formula_runs(sub.formula, 0, 0)) {
		if (!r.text.empty()) {
			out.head.push_back(r.text);
		}
	}
	out.phase = sub.phase == 's' ? "solid" : sub.phase == 'l' ? "liquid" : sub.phase == 'g' ? "gas" : "dissolved";
	return out;
}

std::string pg3(const std::vector<Drawn> &preview, const std::string &species) {
	const Names n = names_of(species);
	return check_PG3(preview, n.head, n.phase);
}

std::vector<Drawn> page_texts(Hand &hand, const std::string &species) {
	hand.ui->set_reference_tab(TALL.x, TALL.y, TALL.w, TALL.h, true);
	hand.remember(progress_of({ species, "water" }, {}));
	hand.pause(0.5);
	hand.press("compendium:open:" + species);
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == species);
	const lab::DrawList list = hand.ui->draw();
	return texts_in(list, 0, list.commands.size());
}

} // namespace

TEST_CASE("preview: the card is the one card look, and holds the page's head: each of its texts is the page's, none of the body, all within its rectangle (PV1) (Stage 1691)") {
	for (const std::string &species : { std::string("copper_sulfate"), std::string("water"), std::string("calcium_carbonate") }) {
		CAPTURE(species);
		Hand hand;
		const std::vector<Drawn> page = page_texts(hand, species);
		hand.press("page:back");
		hand.pause(0.5);
		Glance g = glance(hand, species, 500.0f, 200.0f);
		REQUIRE(g.shown);
		REQUIRE(g.count > 4);
		// the card look: a rounded rectangle and its rounded edge, no shadow (Stage 1652)
		const lab::DrawCommand &card = g.list.commands[g.first], &edge = g.list.commands[g.first + 1];
		CHECK(card.type == lab::DrawCommand::Rect);
		CHECK(card.width >= 2.0f);
		CHECK(card.count == 0);
		CHECK(edge.type == lab::DrawCommand::Outline);
		CHECK(edge.count > 0);
		// its head: the names, the formula and the diagram (Stage 1699: no properties, no chips); no body
		const std::vector<Drawn> texts = texts_in(g.list, g.first, g.count);
		REQUIRE_FALSE(texts.empty());
		const std::vector<lab::compendium::Row> rows = lab::compendium::rows(lab::builtin_table(), { species });
		REQUIRE(rows.size() == 1);
		CHECK(texts.front().text == rows[0].first);
		CHECK(check_PV1(texts, page) == "");
		CHECK(check_RB1(g.list, g.first, g.count, g.box) == "");
		int facts = 0;
		for (const Drawn &t : texts) {
			facts += t.text == "molar mass" || t.text == "density" || t.text == "\xCE\x94" "fH\xC2\xB0" ? 1 : 0;
		}
		CHECK(facts == 0); // (Stage 1699: "the table of properties belongs just in the compendium page itself")
		for (const Drawn &t : texts) {
			CHECK(t.text != "solid");
			CHECK(t.text != "liquid");
			CHECK(t.text != "gas");
			CHECK(t.text != "dissolved");
		}
		// shut: it goes
		hand.ui->show_preview("", 0.0f, 0.0f);
		hand.pause(0.5);
		float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
		CHECK_FALSE(hand.ui->preview_rect(x, y, w, h));
	}
}

TEST_CASE("preview: PV1 fires on a body text in it, a text the page does not draw, and a command outside its rectangle (Stage 1691)") {
	const std::vector<Drawn> page{ { "water", lab::cards::ACCENT, 2 }, { "H2O", lab::cards::INK, 1 } };
	CHECK(check_PV1({ { "water", lab::cards::ACCENT, 2 } }, page) == "");
	CHECK(check_PV1({ { "water", lab::cards::ACCENT, 2 }, { "CALCULATORS", lab::cards::DIM, 2 } }, page).rfind("PV1", 0) == 0);
	CHECK(check_PV1({ { "steam", lab::cards::ACCENT, 2 } }, page).rfind("PV1", 0) == 0);
	CHECK(check_PV1({ { "water", lab::cards::UNMET, 1 } }, page).rfind("PV1", 0) == 0); // (the page draws it in bold)
	lab::DrawList list;
	list.commands.push_back(lab::DrawCommand{ lab::DrawCommand::Rect, 0xffffffffu, 1, 0, 0, 10.0f, 10.0f, 50.0f, 50.0f });
	CHECK(check_RB1(list, 0, 1, Box{ 0.0f, 0.0f, 100.0f, 100.0f }) == "");
	list.commands.back().x = 80.0f;
	CHECK_FALSE(check_RB1(list, 0, 1, Box{ 0.0f, 0.0f, 100.0f, 100.0f }).empty());
}

TEST_CASE("preview: a species not yet met is in the unmet look (grey, plain), a met one in the accent, and a glance meets nothing (PG3) (Stage 1691)") {
	Hand hand;
	hand.remember(progress_of({ "water" }, {}));
	hand.pause(0.3);
	const std::vector<std::string> met_before = hand.ui->met_substances();
	REQUIRE(std::find(met_before.begin(), met_before.end(), "copper_sulfate") == met_before.end());
	Glance unmet = glance(hand, "copper_sulfate", 500.0f, 200.0f);
	REQUIRE(unmet.shown);
	const std::vector<Drawn> grey = texts_in(unmet.list, unmet.first, unmet.count);
	CHECK(pg3(grey, "copper_sulfate") == "");
	CHECK(grey.front().color == lab::cards::UNMET);
	Glance met = glance(hand, "water", 500.0f, 200.0f);
	REQUIRE(met.shown);
	const std::vector<Drawn> accent = texts_in(met.list, met.first, met.count);
	CHECK(accent.front().color == lab::cards::ACCENT);
	CHECK(accent.front().style == 2);
	CHECK_FALSE(pg3(accent, "water").empty());
	hand.ui->show_preview("", 0.0f, 0.0f);
	hand.pause(0.3);
	CHECK(hand.ui->met_substances() == met_before); // (a glance meets nothing)
}

TEST_CASE("preview: PG3 fires on a title in the accent, a bold title, a scientific name or a formula piece drawn as a met one is (INK), a missing name, a repeated piece in the accent, a stray word after the names, a chip and no text (Stage 1691, Stage 1699)") {
	const std::vector<std::string> head{ "copper(II) sulfate", "Cu", "S", "O", "4", "O", "4" }; // (a piece repeated, as H2O2's second 2 is)
	std::vector<Drawn> good;
	for (const std::string &t : head) {
		good.push_back(Drawn{ t, lab::cards::UNMET, 1 });
	}
	good.push_back(Drawn{ "Cu", lab::cards::INK, 1 }); // (the picture's own, in the atoms' colours)
	CHECK(check_PG3(good, head, "solid") == "");
	for (size_t k = 0; k < head.size(); ++k) {
		std::vector<Drawn> ink = good, bold = good;
		ink[k].color = lab::cards::INK; // (a name drawn as a met one is: the repeats too, the sixth and seventh)
		bold[k].style = 2;
		CHECK_FALSE_MESSAGE(check_PG3(ink, head, "solid").empty(), k);
		CHECK_FALSE_MESSAGE(check_PG3(bold, head, "solid").empty(), k);
	}
	std::vector<Drawn> repeat = good;
	repeat[5].color = lab::cards::ACCENT; // (the repeated O, in the accent)
	CHECK_FALSE(check_PG3(repeat, head, "solid").empty());
	std::vector<Drawn> lacking = good;
	lacking.erase(lacking.begin() + 3); // (a piece of the formula not drawn)
	CHECK_FALSE(check_PG3(lacking, head, "solid").empty());
	std::vector<Drawn> stray = good;
	stray.insert(stray.begin() + 2, Drawn{ "salt", lab::cards::UNMET, 1 }); // (a text of the head that is no name)
	CHECK_FALSE(check_PG3(stray, head, "solid").empty());
	std::vector<Drawn> after = good;
	after.insert(after.begin() + static_cast<long>(head.size()), Drawn{ "salt", lab::cards::UNMET, 1 }); // (a stray word after the last name)
	CHECK_FALSE(check_PG3(after, head, "solid").empty());
	CHECK_FALSE(check_PG3({}, head, "solid").empty());
	std::vector<Drawn> chip = good;
	chip.push_back(Drawn{ "solid", lab::cards::DIM, 1 }); // (a phase chip in a hover)
	CHECK_FALSE(check_PG3(chip, head, "solid").empty());
}

TEST_CASE("preview: shown low and at the right edge it lies whole on the screen, and it fades in and out a frame at a time (NC1) (Stage 1691)") {
	Hand hand;
	hand.ui->show_preview("calcium_carbonate", 1900.0f, 1070.0f);
	std::vector<float> shares;
	float alpha_max = 0.0f;
	for (int f = 0; f < 30; ++f) {
		hand.frame();
		float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
		const bool shown = hand.ui->preview_rect(x, y, w, h);
		if (shown) {
			CHECK(x >= 0.0f);
			CHECK(y >= 0.0f);
			CHECK(x + w <= 1920.0f);
			CHECK(y + h <= 1080.0f);
		}
		const Glance g = [&] {
			Glance q;
			q.list = hand.ui->draw();
			q.shown = shown;
			if (shown) {
				for (size_t k = q.list.commands.size(); k-- > 0;) {
					const lab::DrawCommand &c = q.list.commands[k];
					if (c.type == lab::DrawCommand::Rect && std::fabs(c.x - x) < 0.01f && std::fabs(c.y - y) < 0.01f && std::fabs(c.w - w) < 0.01f) {
						q.first = k;
						break;
					}
				}
			}
			return q;
		}();
		const float a = shown ? static_cast<float>(g.list.commands[g.first].color & 0xffu) : 0.0f;
		alpha_max = std::max(alpha_max, a);
		shares.push_back(a);
	}
	REQUIRE(alpha_max > 0.0f);
	for (float &s : shares) {
		s /= alpha_max;
	}
	CHECK(shares.front() < 1.0f); // (it did not stand at once)
	CHECK(shares.back() == doctest::Approx(1.0f));
	CHECK(lab::cards::check_NC1(shares, 1.0 / 60.0) == "");
	hand.ui->show_preview("", 0.0f, 0.0f);
	std::vector<float> out;
	for (int f = 0; f < 30; ++f) {
		hand.frame();
		float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
		const bool shown = hand.ui->preview_rect(x, y, w, h);
		const lab::DrawList list = hand.ui->draw();
		float a = 0.0f;
		for (size_t k = list.commands.size(); k-- > 0 && shown;) {
			const lab::DrawCommand &c = list.commands[k];
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.x - x) < 0.01f && std::fabs(c.y - y) < 0.01f && std::fabs(c.w - w) < 0.01f) {
				a = static_cast<float>(c.color & 0xffu) / alpha_max;
				break;
			}
		}
		out.push_back(a);
	}
	CHECK(out.front() > 0.0f);
	CHECK(out.back() == 0.0f);
	std::reverse(out.begin(), out.end()); // (NC1 reads a card fading in from nothing: the fade out, read backwards, is one)
	CHECK(lab::cards::check_NC1(out, 1.0 / 60.0) == "");
}

TEST_CASE("pages: every species the compendium can keep has a page (names, formula, facts each sourced), and a preview in the unmet look (PG3), swept over the table (Stage 1691)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	std::string why;
	lab::page::Works works;
	REQUIRE_MESSAGE(lab::page::read_works(pupil::read("data/references.json"), works, why), why);
	auto sources = chemdata::read_sources(pupil::read("data/sources.json"), chemdata::OFFICIAL, why);
	REQUIRE_MESSAGE(sources != nullptr, why);
	Hand hand;
	std::set<std::string> kept;
	int pages = 0;
	for (int k = 0; k < table.species_count(); ++k) {
		const std::string id(table.species(chem::SpeciesId{ k }).id);
		if (!lab::compendium::keepable(table, id)) {
			continue;
		}
		CAPTURE(id);
		lab::page::SubstancePage page;
		REQUIRE(lab::page::substance_page(table, {}, sources.get(), works, id, page));
		CHECK_FALSE(page.first.empty());
		CHECK_FALSE(page.formula.empty());
		CHECK(lab::page::check_PG1(page.facts, works) == "");
		const std::vector<lab::compendium::Row> rows = lab::compendium::rows(table, { id });
		REQUIRE(rows.size() == 1);
		// its preview, unmet (the screen has met nothing): the unmet look, within the screen
		hand.ui->show_preview(id, 400.0f, 300.0f);
		for (int f = 0; f < 12; ++f) {
			hand.ui->pointer(100.0f, 1000.0f, false);
			hand.ui->frame(1.0 / 60.0);
		}
		float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
		REQUIRE(hand.ui->preview_rect(x, y, w, h));
		const lab::DrawList &list = hand.ui->draw();
		size_t first = 0;
		for (size_t c = list.commands.size(); c-- > 0;) {
			if (list.commands[c].type == lab::DrawCommand::Rect && std::fabs(list.commands[c].x - x) < 0.01f && std::fabs(list.commands[c].y - y) < 0.01f && std::fabs(list.commands[c].w - w) < 0.01f) {
				first = c;
				break;
			}
		}
		const std::vector<Drawn> texts = texts_in(list, first, list.commands.size() - first);
		CHECK(pg3(texts, id) == "");
		CHECK(texts.front().text == rows[0].first);
		CHECK(check_RB1(list, first, list.commands.size() - first, Box{ x, y, w, h }) == "");
		++pages;
		kept.insert(id);
	}
	MESSAGE(pages, " species, each with a page and a preview");
	CHECK(pages >= 300);
	CHECK(hand.ui->met_substances().empty()); // (not one was met by being glanced at)
}

TEST_CASE("pages: at a person's pace, a name's card opens the page of any species the compendium can keep, met or not, and reading it meets it (Stage 1691)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	Hand hand;
	int opened = 0;
	for (int k = 0; k < table.species_count(); ++k) {
		const std::string id(table.species(chem::SpeciesId{ k }).id);
		if (!lab::compendium::keepable(table, id)) {
			continue;
		}
		CAPTURE(id);
		const std::vector<std::string> before = hand.ui->met_substances();
		REQUIRE(std::find(before.begin(), before.end(), id) == before.end());
		hand.ui->show_text(lab::typeset::markup("{name:" + id + "|it}", table), 600.0f, 300.0f, 18.0f, 400.0f);
		hand.pause(0.05);
		float nx = 0.0f, ny = 0.0f;
		REQUIRE(hand.seen("name:" + id, nx, ny));
		hand.glide(nx, ny, 0.2);
		hand.pause(0.4);
		float ox = 0.0f, oy = 0.0f;
		CHECK_FALSE(hand.seen("page:open:" + id, ox, oy)); // (Stage 1699: no "open the page" line; the name, still under the pointer, is the door)
		REQUIRE(hand.ui->name_at(hand.x, hand.y) == "name:" + id);
		hand.click();
		hand.pause(0.1);
		CHECK(hand.ui->compendium_page() == id);
		const std::vector<std::string> after = hand.ui->met_substances();
		CHECK(std::find(after.begin(), after.end(), id) != after.end());
		hand.ui->key(lab::Ui::KeyEscape, 0);
		hand.pause(0.1);
		++opened;
	}
	CHECK(opened >= 300);
}

namespace {

// a flask of water and acid, a jar of chalk, and the bench's limits as `limits` says ("" none); `goal`: a game goal the flask meets at once (the bench solves)
std::string chalk_bench(const std::string &limits, bool goal = false) {
	return std::string(R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, )") + (limits.empty() ? "" : R"("limits": {"secret": )" + limits + "}, ") + R"("items": [
		{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
			"contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
		{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "contents": {"calcium_carbonate": {"g": 5}}}])" +
		(goal ? R"(, "goals": [{"id": "wet", "name": "water", "slot": 1, "item": "flask", "terms": [{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 10}]}])" : "") + "}";
}

} // namespace

TEST_CASE("preview: a vessel the hand holds meets what it holds, except where its bench keeps its contents (not solved); and a preview of any species shows the same way on all (Stage 1691)") {
	struct Bench {
		const char *what;
		std::string limits;
		bool goal;
		bool kept; // the flask's contents kept from the compendium
	};
	const Bench benches[] = {
		{ "an open bench", "", false, false },
		{ "a secret one", "true", false, true },
		{ "a secret rule hiding other things than contents", R"({"items": [], "hides": ["ph"]})", false, false },
		{ "a secret rule covering the jar only", R"({"items": ["jar"], "hides": ["contents"]})", false, false },
		{ "a secret rule covering the flask", R"({"items": ["flask"], "hides": ["contents"]})", false, true },
		{ "a secret bench once solved", "true", true, false },
	};
	for (const Bench &bench : benches) {
		CAPTURE(bench.what);
		Hand hand;
		std::string why;
		hand.ui = lab::Ui::open(chalk_bench(bench.limits, bench.goal), why);
		REQUIRE_MESSAGE(hand.ui != nullptr, why);
		hand.pause(1.0);
		if (bench.goal) { // (the goal is the flask's water: met, so the latch is shut and the bench tells all)
			const auto &goals = hand.ui->lab().view().goals;
			REQUIRE_FALSE(goals.empty());
			REQUIRE(goals.front().met);
			REQUIRE_FALSE(hand.ui->lab().view().secret);
		} else {
			CHECK(hand.ui->lab().view().secret == !bench.limits.empty());
		}
		hand.press("item:flask");
		hand.pause(0.5);
		const std::vector<std::string> met = hand.ui->met_substances();
		const bool has_water = std::find(met.begin(), met.end(), "water") != met.end();
		CHECK(has_water == !bench.kept);
		CHECK(met.empty() == bench.kept);
		// a preview names no vessel: shown for what the flask holds (water, the acid) and for what it does not, whole, in the unmet look
		for (const std::string &species : { std::string("water"), std::string("hydrochloric_acid_aq"), std::string("copper_sulfate"), std::string("calcium_carbonate") }) {
			CAPTURE(species);
			Glance g = glance(hand, species, 500.0f, 200.0f);
			REQUIRE(g.shown);
			CHECK(g.box.w == doctest::Approx(320.0f));
			const std::vector<Drawn> texts = texts_in(g.list, g.first, g.count);
			if (std::find(met.begin(), met.end(), species) == met.end()) {
				CHECK(pg3(texts, species) == ""); // (not met: the unmet look, held in the secret flask or not)
			} else {
				CHECK(texts.front().color == lab::cards::ACCENT);
			}
			hand.ui->show_preview("", 0.0f, 0.0f);
			hand.pause(0.5);
		}
	}
}

TEST_CASE("preview: another species shuts the card before at once and starts its own from nothing, and a card shut and another asked for in its fade does the same (NC1) (Stage 1691)") {
	for (const bool through_nothing : { false, true }) {
		CAPTURE(through_nothing);
		Hand hand;
		hand.ui->show_preview("water", 500.0f, 200.0f);
		hand.pause(0.5);
		REQUIRE(hand.ui->preview_share("water") == doctest::Approx(1.0f));
		std::vector<float> a, b;
		if (through_nothing) {
			hand.ui->show_preview("", 0.0f, 0.0f);
			hand.frame();
			hand.frame();
			a.push_back(hand.ui->preview_share("water"));
		}
		hand.ui->show_preview("copper_sulfate", 500.0f, 200.0f);
		for (int f = 0; f < 20; ++f) {
			hand.frame();
			a.push_back(hand.ui->preview_share("water"));
			b.push_back(hand.ui->preview_share("copper_sulfate"));
		}
		CHECK(b.front() < 0.2f); // (a card new to the screen begins from nothing)
		CHECK(b.back() == doctest::Approx(1.0f));
		CHECK(a.back() == 0.0f);
		std::reverse(a.begin(), a.end()); // (the fade out, read backwards, is a fade in)
		CHECK(lab::cards::check_NC1(a, 1.0 / 60.0) == "");
		CHECK(lab::cards::check_NC1(b, 1.0 / 60.0) == "");
	}
}

TEST_CASE("preview: a frame is kept short only where nothing moves: a card fading on a busy bench, its steps on a thread and unwaited, is whole and gone in a few frames (Stage 1691)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_threaded(true);
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "flask"})", R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true})",
				 R"({"do": "valve", "burner": "burner", "to": 1})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), why);
	}
	ui->set_unwaited(true);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 120.0); // (the steps outlast a frame: most frames find the last still on its thread)
	}
	ui->show_preview("water", 500.0f, 200.0f);
	int in = -1;
	for (int f = 1; f <= 120 && in < 0; ++f) {
		ui->frame(1.0 / 120.0);
		in = ui->preview_share("water") >= 1.0f ? f : -1;
	}
	CHECK_MESSAGE(in > 0, "the card never came to its whole");
	CHECK(in <= 24); // (0.15 s of the screen's own clock is 18 frames of 1/120 s)
	ui->show_preview("", 0.0f, 0.0f);
	int out = -1;
	for (int f = 1; f <= 120 && out < 0; ++f) {
		ui->frame(1.0 / 120.0);
		out = ui->preview_share("water") <= 0.0f ? f : -1;
	}
	CHECK_MESSAGE(out > 0, "the card never went");
	CHECK(out <= 24);
}

namespace {

// the alpha of the card drawn at X, 320 wide (its first command, the rounded rectangle), as an alpha over FULL; -1 where none is drawn there
float card_share_at(lab::Ui &ui, float x, float full) {
	const lab::DrawList &list = ui.draw();
	for (size_t k = list.commands.size(); k-- > 0;) {
		const lab::DrawCommand &c = list.commands[k];
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.x - x) < 0.01f && std::fabs(c.w - 320.0f) < 0.01f && c.count == 0 && c.width >= 2.0f) {
			return static_cast<float>(c.color & 0xffu) / full;
		}
	}
	return -1.0f;
}

// the index of the last command of the list that is a card's rectangle at X
long card_index_at(const lab::DrawList &list, float x) {
	for (size_t k = list.commands.size(); k-- > 0;) {
		const lab::DrawCommand &c = list.commands[k];
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.x - x) < 0.01f && std::fabs(c.w - 320.0f) < 0.01f && c.count == 0 && c.width >= 2.0f) {
			return static_cast<long>(k);
		}
	}
	return -1;
}

} // namespace

TEST_CASE("preview: A, then B, then A again within A's fade: A is the card shown, drawn over B, which fades out under it (Stage 1691)") {
	Hand hand;
	hand.ui->show_preview("water", 300.0f, 200.0f);
	hand.pause(0.5);
	hand.ui->show_preview("copper_sulfate", 900.0f, 300.0f);
	hand.frame();
	hand.frame();
	hand.ui->show_preview("water", 300.0f, 200.0f); // (A asked for again, B still fading out)
	hand.frame();
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
	REQUIRE(hand.ui->preview_rect(x, y, w, h));
	CHECK(x == doctest::Approx(300.0f)); // (the card shown, not the one being shut)
	CHECK(y == doctest::Approx(200.0f));
	const lab::DrawList &list = hand.ui->draw();
	const long a = card_index_at(list, 300.0f), b = card_index_at(list, 900.0f);
	REQUIRE(a >= 0);
	REQUIRE(b >= 0);
	CHECK(a > b); // (A painted after B: over it)
	for (int f = 0; f < 20; ++f) {
		hand.frame();
	}
	CHECK(hand.ui->preview_share("copper_sulfate") == 0.0f);
	CHECK(hand.ui->preview_share("water") == doctest::Approx(1.0f));
	CHECK(hand.ui->preview_rect(x, y, w, h));
	CHECK(x == doctest::Approx(300.0f));
}

TEST_CASE("preview: the same species asked for at another place: the card at the first fades out where it was and a new one begins from nothing at the second, none jumping (NC1) (Stage 1691)") {
	Hand hand;
	hand.ui->show_preview("water", 300.0f, 200.0f);
	hand.pause(0.5);
	const float full = card_share_at(*hand.ui, 300.0f, 1.0f); // (its alpha when whole)
	REQUIRE(full > 0.0f);
	std::vector<float> old_place, new_place;
	hand.ui->show_preview("water", 1100.0f, 500.0f);
	for (int f = 0; f < 20; ++f) {
		hand.frame();
		old_place.push_back(std::max(0.0f, card_share_at(*hand.ui, 300.0f, full)));
		new_place.push_back(std::max(0.0f, card_share_at(*hand.ui, 1100.0f, full)));
		// no card between the two: the card at the first place does not move across the screen
		const lab::DrawList &list = hand.ui->draw();
		int cards = 0;
		for (const lab::DrawCommand &c : list.commands) {
			cards += c.type == lab::DrawCommand::Rect && std::fabs(c.w - 320.0f) < 0.01f && c.count == 0 && c.width >= 2.0f && (c.color & 0xffu) > 0 ? 1 : 0;
		}
		CHECK(cards <= 2);
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 320.0f) < 0.01f && c.count == 0 && c.width >= 2.0f && (c.color & 0xffu) > 0) {
				CHECK((std::fabs(c.x - 300.0f) < 0.01f || std::fabs(c.x - 1100.0f) < 0.01f));
			}
		}
	}
	CHECK(new_place.front() < 0.2f); // (begun from nothing)
	CHECK(new_place.back() == doctest::Approx(1.0f));
	CHECK(old_place.back() == 0.0f);
	std::reverse(old_place.begin(), old_place.end());
	CHECK(lab::cards::check_NC1(old_place, 1.0 / 60.0) == "");
	CHECK(lab::cards::check_NC1(new_place, 1.0 / 60.0) == "");
}

TEST_CASE("preview: two entries of one species within half a pixel of the place asked (one fading, one shown): exactly one stays shown, NC1 held (Stage 1699)") {
	Hand hand;
	hand.ui->show_preview("water", 300.0f, 200.0f);
	hand.pause(0.5);
	std::vector<float> shares{ hand.ui->preview_share("water") }; // (the species' strongest share, frame by frame from here: NC1)
	const auto step = [&] {
		hand.frame();
		shares.push_back(hand.ui->preview_share("water"));
	};
	hand.ui->show_preview("water", 1100.0f, 200.0f); // (the card at 300 shuts and fades)
	step();
	hand.ui->show_preview("water", 300.8f, 200.0f); // (the card at 1100 shuts; a new one at 300.8: 0.8 px from the fading one, a card of its own)
	step();
	hand.ui->show_preview("water", 300.4f, 200.0f); // (0.4 px from both: the shown one is the card asked for, the other shut)
	for (int f = 0; f < 30; ++f) {
		step();
		int cards = 0, whole = 0;
		for (const lab::DrawCommand &c : hand.ui->draw().commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 320.0f) < 0.01f && c.count == 0 && c.width >= 2.0f && std::fabs(c.x - 300.0f) < 2.0f && (c.color & 0xffu) > 0) {
				++cards;
				whole += (c.color & 0xffu) >= 0xf0u ? 1 : 0;
			}
		}
		CHECK(whole <= 1);
		CHECK(cards <= 2);
	}
	// the end: one card only, shown whole; the other is gone, not held at full beside it
	int cards = 0;
	for (const lab::DrawCommand &c : hand.ui->draw().commands) {
		cards += c.type == lab::DrawCommand::Rect && std::fabs(c.w - 320.0f) < 0.01f && c.count == 0 && c.width >= 2.0f && (c.color & 0xffu) > 0 ? 1 : 0;
	}
	CHECK(cards == 1);
	CHECK(shares.back() == doctest::Approx(1.0f));
	hand.ui->show_preview("", 0.0f, 0.0f); // (shut: the one shown fades out and nothing is left held)
	for (int f = 0; f < 30; ++f) {
		hand.frame();
	}
	CHECK(hand.ui->preview_share("water") == 0.0f);
	for (size_t k = 1; k < shares.size(); ++k) { // (NC1's step, from the first share: the strongest of the species never jumps)
		CHECK(std::fabs(shares[k] - shares[k - 1]) <= (1.0 / 60.0) / lab::cards::FADE_S + 0.01);
	}
}
