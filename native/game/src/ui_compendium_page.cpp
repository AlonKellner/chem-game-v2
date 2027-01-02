// A page of the compendium on the screen (Stage 1295, GAME_SPEC §13.28; docs/roadmap/COMPENDIUM.md row d, mock-ups D and
// F): in the notebook's reference tab, in the list's place, opened from a name (a press on it), a list's row's
// "›" or a met substance on an element's page; "‹ back" (or Esc) to the page before, then to the list where it was. A
// substance's page: its names, formula, labels (chips that filter the list), the formula large where row e's structure
// goes, its facts each with its source's marker (its box the cited works' short forms), the calculators (grams and moles,
// making a solution, dilution: lab/calculator.hpp, each written to the notebook), the reactions seen (Stage 1488: each row
// of the reaction log that takes or makes it, as its bench lets it be shown, lab/reaction_log.hpp) and its sources. An element's page: name, symbol, its facts, the substances met with it.
// Scrolled by the wheel and the arrows from where it is (SM1); a part faded at the view's edge, found only whole.
#include "lab/names.hpp"
#include "lab/reaction_names.hpp"
#include "ui_impl.hpp"
#include "lab/mixtures.hpp"

#include "lab/calculator.hpp"
#include "lab/name_cards.hpp"

#include "chem/error.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>

namespace lab {

namespace {

uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}

bool starts(std::string_view s, std::string_view p) {
	return s.substr(0, p.size()) == p;
}

constexpr float ROW_H = 28.0f, FIELD_H = 28.0f, PAGE_STEP = 40.0f, CITE_W = 380.0f;
constexpr float FACT_VALUE_X = 190.0f; // (a property's value starts this far from its row's left)

} // namespace

inline namespace ui_impl { // (ui_impl.hpp's)

// a value's text as runs: what follows a '^' raised (a power of ten); (Stage 1486) shared with the reference's tables
std::vector<typeset::Run> value_runs(const std::string &value, uint32_t color) {
	std::vector<typeset::Run> out;
	const size_t hat = value.find('^');
	typeset::Run base;
	base.text = value.substr(0, hat);
	base.color = color;
	out.push_back(base);
	if (hat != std::string::npos) {
		typeset::Run up;
		up.text = value.substr(hat + 1);
		up.color = color;
		up.level = 1;
		up.raised = true;
		up.glued = true;
		out.push_back(up);
	}
	return out;
}

} // namespace ui_impl

namespace {

std::string number_text(double x) {
	return text_of("%.4g", x);
}

} // namespace

namespace {

using PagePart = Ui::Impl::PagePart;
using PageKept = Ui::Impl::PageKept;

// (Stage 1691) the page's parts as one function lays them: a page's, and its preview's (the page with its body left out) alike, so that
// no second layout of the head exists. `y` runs down the page from its top; the parts' x are from X0, W wide
constexpr float CARD_TITLE_PX = 20.0f, CARD_FORMULA_PX = 18.0f; // (a name card's own: Stage 1254's title, Stage 1423's formula line)

struct Lay {
	PageKept &k;
	float x0, W;
	float y = 0.0f;
	void add(PagePart::Kind kind, std::string name, Rect r, std::string text = {}, size_t index = 0, uint32_t color = INK, float size = 13.0f) {
		k.parts.push_back(PagePart{ kind, std::move(name), r, std::move(text), index, color, size, {}, 0 });
	}
	void heading(const std::string &text) {
		y += 18.0f;
		add(PagePart::Heading, "", Rect{ x0, y, W, 22.0f }, text, 0, DIM, 13.0f);
		y += 26.0f;
	}
	void words(const std::string &text, uint32_t color, float size, size_t chars) {
		for (const std::string &l : wrapped(text, chars)) {
			add(PagePart::Words, "", Rect{ x0, y, W, size + 6.0f }, l, 0, color, size);
			y += size + 6.0f;
		}
	}
	// (Stage 1814) what it is in plain words, under its names; a card's its first sentence alone (no card grows: Stage 1699)
	void plain(const std::string &species, uint32_t color, float size, bool first_only) {
		if (const SubstanceName *n = name_of(species); n != nullptr && !n->plain.empty()) {
			y += 2.0f;
			words(first_only ? n->plain.substr(0, n->plain.find(". ") == std::string::npos ? std::string::npos : n->plain.find(". ") + 1) : n->plain, color, size, static_cast<size_t>(W / (0.56f * size)));
			y += 6.0f;
		}
	}
	// PROPERTIES: the facts as rows, each with its source's marker (a page's; a hover shows none: Stage 1699)
	void facts(const std::vector<page::Fact> &all, const char *title = "PROPERTIES", const std::string &heat = {}) {
		heading(title);
		if (!heat.empty()) { // (Stage 1873) a reaction's heat, a part of it with no source: said to be estimated, no source's marker by it
			add(PagePart::Words, "", Rect{ x0, y + 4.0f, FACT_VALUE_X, 20.0f }, "heat", 0, DIM, 13.0f);
			add(PagePart::Words, "", Rect{ x0 + FACT_VALUE_X, y + 4.0f, W - FACT_VALUE_X, 20.0f }, heat, 0, INK, 14.0f);
			y += ROW_H;
		}
		for (size_t i = 0; i < all.size(); ++i) {
			add(PagePart::FactRow, "", Rect{ x0, y, W, ROW_H }, all[i].id, i);
			add(PagePart::Marker, "page:source:" + all[i].id, Rect{ x0 + W - 66.0f, y + 4.0f, 64.0f, 20.0f }, all[i].id, i);
			y += ROW_H;
		}
		if (all.empty() && heat.empty()) {
			words("no property here has its source given yet", DIM, 13.0f, 60);
		}
	}
	// a substance's head: its names, its formula, its phase, state and labels as chips (a press, on a page: the list filtered by it; `live` false: none
	// is a button), `unmet` its names in the unmet look (the predictor's: grey and plain)
	void head(const chem::SpeciesTable &table, bool live, bool unmet, bool door, bool chips = true, bool card = false) {
		const page::SubstancePage &sub = k.sub;
		const uint32_t ink = unmet ? cards::UNMET : INK;
		const auto fit = [&](const std::string &text, float size, typeset::Face face, float room) { // (a name longer than the room is set smaller to it)
			const float width = static_cast<float>(typeset::width(text, size, face));
			return width > room ? size * room / width : size;
		};
		if (card) { // (Stage 1699, the user: "didn't I ask you to have less information in it?") a name card's sizes, its own: the title 20 px, the names and
			// the formula each a line of the card's pitch (1.5 times its size, as the card's lines are laid), the formula once
			y -= 7.0f; // (the title's room above it, 7 px less than the page's pitch gave; they go between the formula and the box, so no card grows)
			add(PagePart::Title, "", Rect{ x0, y, W, 30.0f }, sub.first, unmet ? 1 : 0, unmet ? cards::UNMET : cards::ACCENT, fit(sub.first, CARD_TITLE_PX, typeset::Face::Bold, W));
			y += 1.5f * CARD_TITLE_PX;
			if (!sub.scientific.empty()) {
				add(PagePart::Words, "", Rect{ x0, y, W, 22.0f }, sub.scientific, 0, ink, fit(sub.scientific, 15.0f, typeset::Face::Regular, W));
				y += 1.5f * 15.0f;
			}
			if (!unmet) { // (one not met yet: its names and its formula alone)
				plain(sub.species, ink, 13.0f, true);
			}
			add(PagePart::Formula, "", Rect{ x0, y, W, 27.0f }, sub.formula, 0, ink, CARD_FORMULA_PX);
			y += 1.5f * CARD_FORMULA_PX + 7.0f;
			return;
		}
		add(PagePart::Title, "", Rect{ x0, y, W, 36.0f }, sub.first, unmet ? 1 : 0, unmet ? cards::UNMET : cards::ACCENT, fit(sub.first, 26.0f, typeset::Face::Bold, W));
		y += 36.0f;
		if (!sub.scientific.empty()) {
			add(PagePart::Words, "", Rect{ x0, y, W, 22.0f }, sub.scientific, 0, ink, fit(sub.scientific, 15.0f, typeset::Face::Regular, W));
			y += 24.0f;
		}
		if (!unmet) {
			plain(sub.species, ink, 15.0f, false);
		}
		add(PagePart::Formula, "", Rect{ x0, y, W, 28.0f }, sub.formula, 0, ink, 20.0f);
		y += 34.0f;
		if (!chips) { // (Stage 1699: a hover's head is names and diagram; its phase, state and labels are the page's)
			return;
		}
		// its phase, then its labels as chips
		static const char *const PHASE[] = { "solid", "liquid", "gas", "dissolved" };
		const std::string phase = PHASE[sub.phase == 's' ? 0 : sub.phase == 'l' ? 1 : sub.phase == 'g' ? 2 : 3];
		float x = x0;
		const float pw = static_cast<float>(typeset::width(phase, 12.0f)) + 14.0f;
		add(PagePart::Chip, "", Rect{ x, y, pw, 24.0f }, phase, 0, DIM, 12.0f);
		x += pw + 6.0f;
		// (mend) "only in solution" is said where the table keeps no dry species of the formula or a hydrate of it, and of no ion; else a dissolved substance tells no state chip
		const compendium::Substance *whole = compendium::substance_of(table, sub.species);
		const bool says_state = sub.state != 'n' && (sub.state != 'a' || (whole != nullptr && compendium::kept_only_dissolved(table, *whole)));
		if (says_state) { // (Stage 1581) its state at 25 C, the compounds view's facet; (review) only where the table can tell it
			// a dissolved species' page names the substance whose state it is (hydrogen chloride at 25 C: gas; the solution is no gas)
			const std::string who = sub.phase == 'a' ? (sub.scientific.empty() ? sub.first : sub.scientific) + " " : std::string();
			const std::string at = sub.state == 'a' ? std::string("this lab keeps it only in solution") : who + "at 25 \xC2\xB0" "C: " + PHASE[sub.state == 's' ? 0 : sub.state == 'l' ? 1 : 2];
			const float size = fit(at, 12.0f, typeset::Face::Regular, W - 14.0f);
			const float sw = static_cast<float>(typeset::width(at, size)) + 14.0f;
			if (x > x0 && x + sw > x0 + W) { // (a chip that does not fit the row begins the next)
				x = x0;
				y += 28.0f;
			}
			add(PagePart::Chip, "", Rect{ x, y, sw, 24.0f }, at, 0, DIM, size);
			x += sw + 6.0f;
		}
		const bool plain = !live || (!door && compendium::kind_of(table, sub.species) == compendium::Kind::Element); // (review: an element's label opens the table, withheld in a puzzle)
		for (const std::string &l : sub.labels) {
			const float cw = static_cast<float>(typeset::width(l, 12.0f)) + 14.0f;
			if (x + cw > x0 + W) {
				x = x0;
				y += 28.0f;
			}
			add(PagePart::Chip, plain ? std::string() : "page:label:" + l, Rect{ x, y, cw, 24.0f }, l, plain ? 0 : 1, plain ? DIM : INK, 12.0f);
			x += cw + 6.0f;
		}
		y += 32.0f;
	}
	// its picture: its structure at full size where it has one (at most MOST tall), else the formula large in its place
	// (Stage 1699) `tight` (a name card's): a box only where there is a real structure, no taller than its drawing needs with its margin; none where there is none
	void picture(const std::string &species, bool unmet, float most, bool card = false, bool tight = false) {
		const structures::Picture *pic = structures::picture_of(species);
		if (pic != nullptr && card && structures::bond_px(*pic, W, std::min(most, structures::CARD_BOX_H)) < structures::MIN_CARD_BOND_PX) {
			pic = nullptr; // (as a name's card has it: a structure whose bonds would be under MIN_CARD_BOND_PX in the box is left to its page, the formula large in its place)
		}
		if (pic != nullptr && tight) {
			const float bond = structures::bond_px(*pic, W, std::min(most, structures::CARD_BOX_H));
			const float h = std::min(std::min(most, structures::CARD_BOX_H), static_cast<float>(pic->h) * bond + 2.0f * structures::BOX_MARGIN_PX + 1.0f);
			add(PagePart::Picture, "page:structure:" + species, Rect{ x0, y, W, h }, {}, 0, unmet ? cards::UNMET : INK);
			y += h + 6.0f;
			return;
		}
		if (tight) {
			return; // (no structure: its formula is written once, above)
		}
		if (pic != nullptr) {
			// (Stage 1423, §13.28; Screen's review) its structure at full size, its bonds MAX_BOND_PX where its box lets them: a big dye's here, whose card shows its formula alone
			const float h = std::min(most, std::clamp(static_cast<float>(pic->h) * structures::MAX_BOND_PX + 2.0f * structures::BOX_MARGIN_PX, structures::CARD_BOX_H, 320.0f));
			add(PagePart::Picture, "page:structure:" + species, Rect{ x0, y, W, h }, {}, 0, unmet ? cards::UNMET : INK);
			y += h + 6.0f;
		} else {
			add(PagePart::Picture, "", Rect{ x0, y, W, std::min(most, 110.0f) }, {}, 0, unmet ? cards::UNMET : INK); // (no structure: the formula large)
			y += std::min(most, 110.0f) + 6.0f;
		}
	}
};

} // namespace

auto Ui::Impl::sources_now() const -> const chemdata::Sources * {
	if (!sources_read && !trust_data.sources.empty()) {
		std::string why;
		sources_read = chemdata::read_sources(trust_data.sources, chemdata::OFFICIAL, why);
	}
	return sources_read.get();
}

auto Ui::Impl::works() const -> const page::Works & {
	if (!works_read) {
		auto w = std::make_shared<page::Works>();
		std::string why;
		if (!references_text.empty() && !page::read_works(references_text, *w, why)) {
			*w = page::Works{};
		}
		works_read = std::move(w);
	}
	return *works_read;
}

auto Ui::Impl::page_now() const -> const PageKept & {
	const chem::SpeciesTable &table = table_of(view.table);
	const chemdata::Sources *known = sources_now();
	const page::Works &w = works();
	const std::string key = page_open + "#" + std::to_string(memory_stamp) + "#" + std::to_string(table.serial()) + "#" + std::to_string(reinterpret_cast<uintptr_t>(known)) + "#" +
			std::to_string(w.short_form.size()) + pred_key() + seen_key() + (ptable_door() ? "#door" : "#nodoor"); // (Stage 1613: the page:slot chip and an element's label chips stand on the door)
	PageKept &k = page_kept;
	if (k.key == key) {
		return k;
	}
	k = PageKept{};
	k.key = key;
	Lay L{ k, page_view().x, page_view().w };
	const float x0 = L.x0, W = L.W;
	float &y = L.y;
	const auto add = [&](PagePart::Kind kind, std::string name, Rect r, std::string text = {}, size_t index = 0, uint32_t color = INK, float size = 13.0f) {
		L.add(kind, std::move(name), r, std::move(text), index, color, size);
	};
	const auto heading = [&](const std::string &words) { L.heading(words); };
	const auto words = [&](const std::string &text, uint32_t color, float size, size_t chars) { L.words(text, color, size, chars); };
	const auto facts = [&](const std::vector<page::Fact> &all) { L.facts(all); };
	const auto sources_list = [&](const std::vector<std::string> &more = {}) { // (`more`: what its words stand on, where no number cites it)
		heading("SOURCES");
		k.sources = page::sources_of(k.facts, w);
		for (const std::string &s : more) {
			if (std::find(k.sources.begin(), k.sources.end(), s) == k.sources.end()) {
				k.sources.push_back(s);
			}
		}
		for (size_t i = 0; i < k.sources.size(); ++i) {
			words(std::to_string(i + 1) + ". " + k.sources[i], DIM, 12.0f, 76);
		}
		if (k.sources.empty()) {
			words("none: the data's sources were not given to this screen", DIM, 12.0f, 76);
		}
		y += 12.0f;
	};
	if (starts(page_open, "element:")) {
		// (§13.28) an element's page (mock-up F, without its shells: row d2's data)
		k.element = true;
		if (!page::element_page(table, known, w, page_open.substr(8), memory.met, k.el)) {
			return k;
		}
		k.facts = k.el.facts;
		add(PagePart::Title, "", Rect{ x0, y, W, 36.0f }, k.el.element->name + "\t" + k.el.element->symbol, 0, cards::ACCENT, 26.0f);
		y += 44.0f;
		add(PagePart::Picture, "", Rect{ x0, y, 120.0f, 120.0f });
		if (ptable_door()) { // (Stage 1581) its slot on the periodic table: the table's view, eased as the reference's "elements" entry eases it (review: where the bench gives it)
			const std::string at = "on the periodic table";
			add(PagePart::Chip, "page:slot:" + k.el.element->symbol, Rect{ x0 + 132.0f, y + 4.0f, static_cast<float>(typeset::width(at, 12.0f)) + 14.0f, 24.0f }, at, 2, INK, 12.0f);
		}
		y += 128.0f;
		facts(k.facts);
		if (!k.el.simple.empty()) { // (Stage 1581) its own simple substances: iron, or oxygen's O2 and O3 together
			heading("AS A SUBSTANCE");
			for (const std::string &s : k.el.simple) {
				add(PagePart::Met, "", Rect{ x0, y, W, 36.0f }, s);
				add(PagePart::Goto, "page:goto:" + s, Rect{ x0 + W - 48.0f, y + 2.0f, 46.0f, 32.0f }, s);
				y += 40.0f;
			}
		}
		heading("COMPOUNDS AND IONS YOU HAVE MET WITH " + [&] { // (review: the section holds ions too)
			std::string up = k.el.element->name;
			std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
			return up;
		}());
		for (const std::string &s : k.el.met) {
			add(PagePart::Met, "", Rect{ x0, y, W, 36.0f }, s);
			add(PagePart::Goto, "page:goto:" + s, Rect{ x0 + W - 48.0f, y + 2.0f, 46.0f, 32.0f }, s);
			y += 40.0f;
		}
		if (k.el.met.empty()) {
			words(k.el.simple.empty() ? "none met yet" : "no compound met yet", DIM, 13.0f, 60);
		}
		sources_list();
		k.height = y;
		return k;
	}
	if (starts(page_open, "mixture:")) { // (Stage 1730, §13.28) a named mixture's page
		if (!page::mixture_page(table, known, w, page_open.substr(8), k.mix)) {
			return k;
		}
		const mixtures::Mixture &m = *k.mix.mixture;
		k.facts = k.mix.facts;
		add(PagePart::Title, "", Rect{ x0, y, W, 36.0f }, m.everyday, 0, cards::ACCENT, 26.0f);
		y += 40.0f;
		words(m.scientific, INK, 15.0f, 60);
		words("a mixture: a " + m.kind, DIM, 13.0f, 60);
		heading("WHAT IT IS");
		words(m.rule, INK, 13.0f, 80);
		heading("WHAT IS IN IT");
		for (size_t c = 0; c < m.components.size(); ++c) { // (each a name: its card, its page)
			const std::string &s = m.components[c].species;
			add(PagePart::Met, "", Rect{ x0, y, W, 36.0f }, s, c + 2); // (index 2 and up: its part in the mixture)
			add(PagePart::Goto, "page:goto:" + s, Rect{ x0 + W - 48.0f, y + 2.0f, 46.0f, 32.0f }, s);
			y += 40.0f;
		}
		if (!k.facts.empty()) {
			L.facts(k.facts, "HOW MUCH");
		}
		sources_list(k.mix.works);
		k.height = y;
		return k;
	}
	if (starts(page_open, "reaction:")) { // (Stage 1873, §13.28) a reaction's page
		const LoggedReaction *row = row_of(page_open);
		if (row == nullptr || !page::reaction_page(table, lab_reactions(), known, w, row->main, k.rx, row)) {
			k.rx = page::ReactionPage{};
			return k;
		}
		const bool hides = lab::shown_as(*row, done) == Hidden::Products; // (what its bench keeps to be found out: what it makes, and all that would tell it)
		const ReactionName *named = reaction_name_of(row->main);
		const ReactionWay ahead = named == nullptr ? ReactionWay{} : hides ? named->kind(row->backward) : named->way(row->backward), back = named == nullptr ? ReactionWay{} : hides ? named->kind(!row->backward) : named->way(!row->backward);
		k.facts = hides ? std::vector<page::Fact>{} : k.rx.facts;
		const std::string title = ahead.name.empty() ? "a reaction" : ahead.name;
		const float width = static_cast<float>(typeset::width(title, 26.0f, typeset::Face::Bold));
		add(PagePart::Title, "", Rect{ x0, y, W, 36.0f }, title, 0, cards::ACCENT, width > W ? 26.0f * W / width : 26.0f);
		y += 40.0f;
		if (!ahead.term.empty()) {
			words(ahead.term, DIM, 15.0f, 60);
		}
		// the row's own equation, as the log and the sign write it; under it, smaller and grey, the same in ions
		const auto equation = [&](const std::string &of, uint32_t ink, float size, float line_h, const char *told) {
			std::vector<typeset::Run> runs = hides ? signs::equation_runs(of, true, ink, table) : equation_runs(of, ink, table);
			if (*told != '\0') {
				typeset::Run first;
				first.text = told;
				first.color = ink;
				runs.insert(runs.begin(), first);
			}
			for (const std::vector<typeset::Run> &l : typeset::wrap(runs, size, W)) {
				k.parts.push_back(PagePart{ PagePart::Runs, "", Rect{ x0, y, W, line_h }, {}, 0, ink, size, l, 0 });
				y += line_h;
			}
		};
		equation(k.rx.as_seen.empty() ? k.rx.equation : k.rx.as_seen, INK, 18.0f, 28.0f, "");
		if (!k.rx.as_seen.empty()) {
			equation(k.rx.equation, DIM, 13.0f, 20.0f, k.rx.whole ? "in ions:  " : "its main step, in ions:  ");
		}
		if (!back.name.empty()) {
			words("the other way: " + back.name, DIM, 13.0f, 76);
		}
		heading("NOW");
		add(PagePart::Words, "page:now", Rect{ x0, y, W, 20.0f }, {}, 1, INK, 13.0f); // (its words made as it is drawn: they change each second, its place never)
		y += 22.0f;
		if (!hides) {
			heading("WHAT IT DOES");
			for (const std::string &d : k.rx.does) {
				words(d, INK, 13.0f, 76);
			}
			L.facts(k.facts, "FOR EACH MOLE AS WRITTEN", k.rx.estimate);
			// (Stage 1990) run backward, why it goes back first; the table's own text, told of it forward, under it
			const bool went_back = row->backward && named != nullptr;
			if (went_back) {
				heading("WHY IT HAPPENS");
				words(named->why_back, INK, 13.0f, 76);
			}
			if (!k.rx.why.empty()) {
				heading(went_back ? "WHY THE OTHER WAY HAPPENS" : "WHY IT HAPPENS");
				words(k.rx.why, INK, 13.0f, 76);
			}
		}
		const auto each = [&](const char *title_of, const std::vector<std::string> &of) {
			heading(title_of);
			for (const std::string &s : of) {
				add(PagePart::Met, "", Rect{ x0, y, W, 36.0f }, s, 1); // (each a name: its card, its page)
				add(PagePart::Goto, "page:goto:" + s, Rect{ x0 + W - 48.0f, y + 2.0f, 46.0f, 32.0f }, s);
				y += 40.0f;
			}
		};
		each("WHAT IT TAKES", k.rx.takes);
		if (hides) {
			heading("WHAT IT MAKES");
			words("? to find out", DIM, 13.0f, 60);
		} else {
			each("WHAT IT MAKES", k.rx.makes);
			sources_list();
		}
		k.height = y + 12.0f;
		return k;
	}
	// (§13.28) a substance's page (mock-up D)
	if (!page::substance_page(table, lab_reactions(), known, w, page_open, k.sub)) {
		return k;
	}
	k.facts = k.sub.facts;
	k.unmet = memory.met.count(page_open) == 0; // (a page read is met: only a page laid for a species no card or page has read is unmet)
	L.head(table, true, k.unmet, ptable_door());
	// (mend) the list folds a substance's states into one row, so each other state met has its page here: its facts, its reactions seen (each page keeps its own)
	if (const compendium::Substance *whole = compendium::substance_of(table, k.sub.species)) {
		std::vector<std::string> others;
		for (const std::string &o : whole->species) {
			if (o != k.sub.species && memory.met.count(o) != 0) {
				others.push_back(o);
			}
		}
		if (!others.empty()) {
			heading("OTHER STATES YOU HAVE MET");
			for (const std::string &o : others) {
				add(PagePart::Met, "", Rect{ x0, y, W, 36.0f }, o, 1); // (index 1: it says its phase, "gas")
				add(PagePart::Goto, "page:goto:" + o, Rect{ x0 + W - 48.0f, y + 2.0f, 46.0f, 32.0f }, o);
				y += 40.0f;
			}
		}
	}
	if (const std::vector<const mixtures::Mixture *> in = compendium::mixtures_with(table, memory, k.sub.species); !in.empty()) { // (Stage 1730) the mixtures met that it is in
		heading("IN MIXTURES YOU HAVE MET");
		for (const mixtures::Mixture *m : in) {
			const std::string which = "mixture:" + m->id;
			add(PagePart::Met, "", Rect{ x0, y, W, 36.0f }, which);
			add(PagePart::Goto, "page:goto:" + which, Rect{ x0 + W - 48.0f, y + 2.0f, 46.0f, 32.0f }, which);
			y += 40.0f;
		}
	}
	if (!k.sub.elements.empty()) {
		add(PagePart::MadeOf, "", Rect{ x0, y, W, 24.0f });
		y += 28.0f;
	}
	L.picture(page_open, k.unmet, 320.0f);
	facts(k.facts);
	heading("CALCULATORS");
	// grams and moles
	add(PagePart::Box, "", Rect{ x0, y, W, 96.0f }, "grams and moles");
	add(PagePart::Field, "page:calc:grams", Rect{ x0 + 12.0f, y + 30.0f, 110.0f, FIELD_H }, "g =");
	add(PagePart::Field, "page:calc:moles", Rect{ x0 + 160.0f, y + 30.0f, 130.0f, FIELD_H }, "mol");
	add(PagePart::Note, "page:calc:note:moles", Rect{ x0 + 12.0f, y + 64.0f, 230.0f, 24.0f }, "moles");
	y += 104.0f;
	// making a solution
	add(PagePart::Box, "", Rect{ x0, y, W, 120.0f }, "making a solution");
	add(PagePart::Field, "page:calc:molarity", Rect{ x0 + 12.0f, y + 30.0f, 90.0f, FIELD_H }, "mol/L \xC3\x97");
	add(PagePart::Field, "page:calc:volume", Rect{ x0 + 170.0f, y + 30.0f, 90.0f, FIELD_H }, "mL");
	add(PagePart::Note, "page:calc:note:solution", Rect{ x0 + 12.0f, y + 88.0f, 230.0f, 24.0f }, "solution");
	y += 128.0f;
	// dilution
	add(PagePart::Box, "", Rect{ x0, y, W, 120.0f }, "dilution");
	add(PagePart::Field, "page:calc:stock", Rect{ x0 + 60.0f, y + 30.0f, 80.0f, FIELD_H }, "mol/L to");
	add(PagePart::Field, "page:calc:wanted", Rect{ x0 + 210.0f, y + 30.0f, 80.0f, FIELD_H }, "mol/L,");
	add(PagePart::Field, "page:calc:made", Rect{ x0 + 92.0f, y + 62.0f, 80.0f, FIELD_H }, "mL");
	add(PagePart::Note, "page:calc:note:dilution", Rect{ x0 + 12.0f, y + 94.0f, 230.0f, 22.0f }, "dilution");
	y += 128.0f;
	// (Stage 1404, §13.32) what it does with another substance: its box, its result; what follows moves as its height eases
	pred_lay(k, x0, W, y);
	const size_t below = k.parts.size();
	// (Stage 1488, §13.28) the reactions seen: each row of the log that takes or makes it, the newest first (PG2)
	y += 18.0f;
	add(PagePart::Heading, "page:reactions", Rect{ x0, y, W, 22.0f }, "REACTIONS YOU HAVE SEEN", 0, DIM, 13.0f);
	y += 26.0f;
	k.seen = seen_with(reaction_log, page_open, done, table);
	{
		const std::string pg2 = check_PG2(reaction_log, page_open, k.seen, done, table); // (§18 PG2)
		CHEM_ASSERT(pg2.empty(), pg2.c_str());
	}
	typeset::Inks inks;
	inks.text = INK;
	inks.name = cards::ACCENT;
	inks.formula = cards::FORMULA;
	const auto first_of = [&](const std::string &id) {
		const std::vector<compendium::Row> rows = compendium::rows(table, { id });
		return rows.empty() ? id : rows[0].first;
	};
	std::map<size_t, float> now_y; // (SM1) each row's top as laid now, from the section's (what the prediction moves is its own)
	const float section = y;
	for (const size_t n : k.seen) {
		const LoggedReaction &r = reaction_log.rows[n];
		const bool hides = lab::shown_as(r, done) == Hidden::Products; // (R-LESSON-2: what it makes, "?" until its bench is solved)
		std::vector<std::string> takes, makes;
		species_in(r, table, takes, makes);
		// what it takes and makes, each a name (§13.26) but this page's own substance
		const auto names = [&](const std::vector<std::string> &ids, std::string &said) {
			std::string marked;
			for (const std::string &id : ids) {
				marked += marked.empty() ? "" : ", ";
				said += said.empty() ? "" : ", ";
				said += first_of(id);
				marked += id == page_open ? first_of(id) : "{name:" + id + "}";
			}
			return marked.empty() ? std::string("none") : marked;
		};
		std::string from_said, makes_said;
		const std::string from_marked = names(takes, from_said), makes_marked = hides ? std::string() : names(makes, makes_said);
		std::vector<typeset::Run> line = typeset::markup("from " + from_marked + "  \u00b7  makes " + (hides ? std::string("? to find out") : makes_marked), table, inks);
		std::vector<typeset::Run> equation = hides ? signs::equation_runs(r.equation, true, INK, table) : equation_runs(r.equation, INK, table);
		if (!hides) { // (Stage 1846)
			atoms::tint(equation, r.equation, table);
		}
		const std::vector<std::vector<typeset::Run>> eq_lines = typeset::wrap(equation, 15.0f, W - 24.0f), name_lines = typeset::wrap(line, 13.0f, W - 24.0f);
		const std::string note = "heat " + heat_said(r) + "  \u00b7  first seen in " + r.vessel + " at " + when(r.ticks) + (r.bench.empty() ? "" : ", " + r.bench);
		const float h = 10.0f + static_cast<float>(eq_lines.size()) * 22.0f + static_cast<float>(name_lines.size()) * 19.0f + 19.0f + 8.0f;
		const std::string left = r.equation.substr(0, r.equation.find(" -> "));
		const std::string said = (hides ? left + " -> ?" : r.equation) + "; from " + from_said + "; makes " + (hides ? std::string("? to find out") : makes_said) + "; " + note;
		// (SM1) a row new since the page was last laid fades in; the others ease from where they stood
		const bool newly = seen_page == page_open && seen_row_y.count(n) == 0;
		const int8_t layer = newly ? int8_t{ 4 } : int8_t{ 3 };
		now_y[n] = y - section;
		add(PagePart::Seen, "page:reaction:" + std::to_string(n), Rect{ x0, y, W, h }, said, n);
		k.parts.back().layer = layer;
		float at = y + 6.0f;
		for (const std::vector<typeset::Run> &l : eq_lines) {
			PagePart part{ PagePart::Runs, "", Rect{ x0 + 12.0f, at, W - 24.0f, 22.0f }, {}, n, INK, 15.0f, l, layer };
			part.seen = Rect{ x0 - part.r.x, y - part.r.y, W, h };
			k.parts.push_back(std::move(part));
			at += 22.0f;
		}
		for (const std::vector<typeset::Run> &l : name_lines) {
			PagePart part{ PagePart::Runs, "", Rect{ x0 + 12.0f, at, W - 24.0f, 19.0f }, {}, n, INK, 13.0f, l, layer };
			k.parts.push_back(std::move(part));
			at += 19.0f;
		}
		add(PagePart::Words, "", Rect{ x0 + 12.0f, at, W - 24.0f, 19.0f }, note, n, DIM, 12.0f);
		k.parts.back().layer = layer;
		y += h + 8.0f;
	}
	if (k.seen.empty()) {
		words("none seen yet: each reaction you see it in is listed here", DIM, 13.0f, 60);
	}
	const float rows_end = y - section;
	const size_t under = k.parts.size();
	sources_list();
	for (size_t i = below; i < k.parts.size(); ++i) {
		k.parts[i].layer = k.parts[i].layer != 0 ? k.parts[i].layer : i >= under ? int8_t{ 5 } : int8_t{ 2 };
	}
	// (Stage 1488, SM1) laid again with the same page open (a reaction seen, a row's products told): each row that stood
	// before, and what is under them, eases from where it was shown to where it is laid now
	if (seen_page == page_open && (now_y != seen_row_y || rows_end != seen_end)) {
		const float left = 1.0f - seen_t(); // (what an ease under way had still to go, kept)
		std::map<size_t, float> dy;
		float most = 0.0f;
		for (const auto &[n, at] : now_y) {
			if (const auto was = seen_row_y.find(n); was != seen_row_y.end()) {
				const auto going = seen_from_dy.find(n);
				dy[n] = was->second - at + (going != seen_from_dy.end() ? going->second * left : 0.0f);
				most = std::max(most, std::fabs(dy[n]));
			}
		}
		seen_below_dy = seen_end - rows_end + seen_below_dy * left;
		most = std::max(most, std::fabs(seen_below_dy));
		seen_from_dy = std::move(dy);
		seen_dur = FOCUS_FADE_S * std::clamp(most / PAGE_STEP, 1.0f, 3.0f);
		seen_since = a11y_clock;
	} else if (seen_page != page_open) {
		seen_from_dy.clear();
		seen_below_dy = 0.0f;
		seen_since = -1.0e9;
	}
	seen_page = page_open;
	seen_row_y = std::move(now_y);
	seen_end = rows_end;
	k.height = y;
	return k;
}

auto Ui::Impl::pred_key() const -> std::string {
	// what the prediction's layout stands on: the second, the added, the fields it says, its phase and its answer
	std::string key = "#" + pred_with + "#" + pred_add + "#" + std::to_string(pred_phase()) + "#" + std::to_string(pred_done) + "#" +
			(pred_phase() == 3 && pred_done - pred_started >= PRED_WORKING_S && a11y_clock - pred_done < FOCUS_FADE_S ? "w" : "") + (pred_offered() ? "o" : "");
	for (const char *f : { "celsius", "minutes", "water", "mol_a", "mol_b", "add_mol" }) {
		const auto it = page_fields.find(f);
		key += "#" + (it != page_fields.end() ? it->second : std::string());
	}
	return key;
}

auto Ui::Impl::seen_key() const -> std::string {
	// (Stage 1488) the log's rows (added, never taken away), what each keeps hidden, and the experiments done
	std::string key = "#r" + std::to_string(reaction_log.rows.size()) + ":";
	for (const LoggedReaction &r : reaction_log.rows) {
		key += static_cast<char>('0' + static_cast<int>(r.hidden));
	}
	return key + "#d" + std::to_string(done.size());
}

auto Ui::Impl::seen_t() const -> float {
	return seen_dur > 0.0f ? static_cast<float>(std::clamp((a11y_clock - seen_since) / static_cast<double>(seen_dur), 0.0, 1.0)) : 1.0f;
}

auto Ui::Impl::seen_dy(const PagePart &p) const -> float {
	if (p.layer != 3 && p.layer != 5) {
		return 0.0f;
	}
	const float left = 1.0f - seen_t();
	if (left <= 0.0f) {
		return 0.0f;
	}
	if (p.layer == 5) {
		return seen_below_dy * left;
	}
	const auto dy = seen_from_dy.find(p.index);
	return dy != seen_from_dy.end() ? dy->second * left : 0.0f;
}

auto Ui::Impl::page_scroll() const -> float {
	const float most = page_most();
	const float dur = FOCUS_FADE_S * std::clamp(std::fabs(page_to - page_from) / PAGE_STEP, 1.0f, 3.0f);
	const float t = static_cast<float>(std::clamp((a11y_clock - page_since) / dur, 0.0, 1.0));
	return std::clamp(page_from + (page_to - page_from) * t, 0.0f, most);
}

auto Ui::Impl::page_scroll_by(float by) -> void {
	const float now = page_scroll();
	page_from = now;
	page_to = std::clamp(std::clamp(page_to, 0.0f, page_most()) + by, 0.0f, page_most());
	page_since = a11y_clock;
}

auto Ui::Impl::page_part_shown(const Rect &r) const -> float {
	// (Stage 1649) a part taller than the view (a calculator's answer in a short tab) can never be wholly in it: it fades by how far it
	// passes the view beyond what its own height must (a part the view holds, as it did: the same)
	const float slack = std::max(0.0f, r.h - page_view().h);
	const float out = std::max({ 0.0f, page_view().y - r.y - slack, r.y + r.h - (page_view().y + page_view().h) - slack });
	if (slack > 0.0f && (r.y >= page_view().y + page_view().h || r.y + r.h <= page_view().y)) {
		return 0.0f; // (none of it in view)
	}
	return std::clamp(1.0f - out / COMP_FADE_PX, 0.0f, 1.0f);
}

auto Ui::Impl::page_locate(std::string_view what, Rect &r) const -> bool {
	if (!page_shown()) {
		return false;
	}
	if (what == "page:back") {
		r = page_back();
		return true;
	}
	if (what == page_name()) {
		r = page_view(); // (the page itself)
		return true;
	}
	if (starts(what, "page:cite:")) {
		r = page_cite_rect();
		return page_cite_open && "page:cite:" + page_cite == what && page_cite_share() >= 1.0f;
	}
	if (pred_picking && starts(what, "page:predict:")) { // (Stage 1404) the search, over the page
		if (what == "page:predict:search") {
			r = pred_search_rect();
			return true;
		}
		const std::vector<std::string> choices = pred_choices();
		for (size_t k = 0; k < choices.size(); ++k) {
			if (what == "page:predict:pick:" + choices[k]) {
				r = pred_choice_rect(k);
				return true;
			}
		}
	}
	for (const PagePart &p : page_now().parts) {
		if (!p.name.empty() && p.name == what) {
			r = page_rect(p);
			if (p.name == "page:predict:result") { // (Stage 1404) the answer, a region: where it shows, faded in
				const float top = std::max(r.y, page_view().y), foot = std::min({ r.y + r.h, page_view().y + page_view().h, pred_area_bottom() });
				r = Rect{ r.x, top, r.w, foot - top };
				return pred_share() >= 1.0f && r.h >= 20.0f;
			}
			if (p.layer == 1 && !pred_whole(r)) {
				return false; // (Stage 1404) a part of the answer, found only once it is shown whole
			}
			if (p.layer == 4 && seen_t() < 1.0f) {
				return false; // (Stage 1488) a reaction newly seen, found once it is faded in
			}
			return r.y >= page_view().y - 0.5f && r.y + r.h <= page_view().y + page_view().h + 0.5f; // (all of it in the view)
		}
	}
	return false;
}

auto Ui::Impl::pred_area_bottom() const -> float {
	for (const PagePart &p : page_now().parts) {
		if (p.kind == PagePart::Box && p.text == "what it does with another substance") {
			const Rect b = page_rect(p);
			return b.y + b.h + pred_shift() - 10.0f;
		}
	}
	return page_view().y + page_view().h;
}

auto Ui::Impl::pred_whole(const Rect &r) const -> bool {
	return pred_share() >= 1.0f && r.y + r.h <= pred_area_bottom() + 0.5f;
}

auto Ui::Impl::page_names() const -> std::vector<std::string> {
	std::vector<std::string> out;
	if (!page_shown()) {
		return out;
	}
	out.push_back("page:back");
	out.push_back(page_name());
	for (const PagePart &p : page_now().parts) {
		if (!p.name.empty()) {
			out.push_back(p.name);
		}
		if (p.name == "page:predict:with" && pred_picking) { // (Stage 1404) its search, after it in the tree's order
			out.push_back("page:predict:search");
			for (const std::string &c : pred_choices()) {
				out.push_back("page:predict:pick:" + c);
			}
		}
	}
	if (page_cite_open && page_cite_share() >= 1.0f) {
		out.push_back("page:cite:" + page_cite);
	}
	return out;
}

auto Ui::Impl::open_page(const std::string &which) -> void {
	const chem::SpeciesTable &table = table_of(view.table);
	const bool element = starts(which, "element:"), mixture = starts(which, "mixture:"), reaction = starts(which, "reaction:");
	if (reaction) { // (Stage 1873: one seen alone has a page, and none a secret bench keeps)
		if (row_of(which) == nullptr) {
			return;
		}
	} else if (mixture ? memory.met_mixtures.count(which.substr(8)) == 0 || mixtures::find(which.substr(8)) == nullptr : element ? element_of(which.substr(8)) == nullptr : !table.has(table.find(which))) {
		return; // (Stage 1730, CV3: a mixture not met has no page to open)
	}
	if (mixture) {
		// (met already: by handling alone, Stage 1704)
	} else if (reaction) {
		// (nothing is met by it: its substances are names to open)
	} else if (element) {
		if (memory.look(which.substr(8))) { // (q1211: an element's page opened is a look)
			++memory_stamp;
		}
	} else {
		meet(which); // (a page read is a card read: §13.27)
	}
	if (page_leaving) {
		page_shut();
	}
	if (page_shown() && page_open == which) {
		return; // (Stage 1699: a press on the page's own substance, as its answer's equation names it, leaves the page and its calculator as they are)
	}
	seen_page.clear(); // (Stage 1488) a page opened shows its reactions where they lie: only what comes while it is open eases
	if (page_shown() && page_open != which) {
		page_trail.push_back(TrailStop{ page_open, pred_keep() }); // (from a page: back comes to it, its calculator as it was)
	} else if (!page_shown()) {
		trail_clear(); // (from the list or a card elsewhere: back is to the list)
	}
	page_open = which;
	if (notebook_open && notebook_tab == 2 && !tables_hosting) { // (the notebook's own reference tab, a row pressed in it: the notebook turns to the page, as before Stage 1712)
		reference_page = 1;
	} else if (!nb_body() && !(tab_live() && reference_page == 1)) { // (Stage 1649: where a host shows the body, the page shows there; Stage 1712: else the tables' tab opens at it)
		open_tables(1);
	} else if (tables_hosting) {
		right_event(right_panel::Event::PageOpened); // (a page opened from outside the panel, a card's word: the panel stays, pinned)
	}
	comp_focus = false;
	leave_fields(); // (Stage 1712: a name on the panel's page is a press on it too)
	page_focus.clear();
	page_cite.clear();
	page_cite_open = false;
	page_fields.clear();
	pred_reset(); // (Stage 1404) its calculator's defaults, nothing asked
	page_from = page_to = 0.0f; // (a new page from its top)
	page_since = a11y_clock;
}

auto Ui::Impl::row_of(std::string_view page) const -> const LoggedReaction * {
	if (!page.starts_with("reaction:")) {
		return nullptr;
	}
	const std::string id = reaction_of(page);
	const auto told = [&](const LoggedReaction &r) { return !id.empty() && r.main == id && lab::shown_as(r, done) != Hidden::All; };
	if (const size_t at = page.find('@'); at != std::string_view::npos) {
		const size_t n = static_cast<size_t>(std::atoi(std::string(page.substr(at + 1)).c_str()));
		return n < reaction_log.rows.size() && told(reaction_log.rows[n]) ? &reaction_log.rows[n] : nullptr;
	}
	const auto newest = std::find_if(reaction_log.rows.rbegin(), reaction_log.rows.rend(), told);
	return newest == reaction_log.rows.rend() ? nullptr : &*newest;
}

auto Ui::Impl::reaction_title(std::string_view page) const -> std::string {
	const LoggedReaction *row = row_of(page);
	return row == nullptr ? std::string() : log_row_name(*row);
}

auto Ui::Impl::open_row(size_t n) -> void {
	if (n < reaction_log.rows.size()) {
		open_page("reaction:" + reaction_log.rows[n].main + "@" + std::to_string(n));
	}
}

auto Ui::Impl::reaction_now(const std::string &page) const -> std::string {
	const LoggedReaction *row = row_of(page);
	if (row == nullptr) {
		return "it runs nowhere on the bench";
	}
	const ReactionSign *most = nullptr;
	const ItemView *in = nullptr;
	int others = 0;
	const chem::SpeciesTable &table = table_of(view.table);
	double g = 0.0;
	for (const ItemView &v : view.items) {
		if (v.place == "cabinet" || v.place == "trash" || v.place == "outbox") {
			continue;
		}
		for (const ReactionSign &s : v.reactions) {
			if (s.main != row->main || s.backward != row->backward || !s.running) {
				continue;
			}
			++others;
			if (const double used = signs::used_g_s(s, table); most == nullptr || used > g) {
				most = &s;
				in = &v;
				g = used;
			}
		}
	}
	if (most == nullptr || view.secret) {
		return "it runs nowhere on the bench";
	}
	const double w = most->watts.value_or(0.0);
	const double mmol = most->rate_mol_s * 1e3;
	return "in " + (in->label.empty() ? a11y::words_of(in->id) : in->label) + ": " + signs::rate_said(g) + " used up, " + text_of(mmol >= 0.01 ? "%.2g mmol/s" : "%.1e mmol/s", mmol) +
			(most->watts ? (w >= 0.0 ? ", gives " : ", takes ") + text_of("%.2g W", std::fabs(w)) : std::string()) + (others > 1 ? "; and " + std::to_string(others - 1) + " more" : std::string());
}

auto Ui::Impl::page_shut() -> void {
	page_leaving = false;
	page_focus.clear();
	page_cite_open = false;
	page_cite.clear();
	page_fields.clear();
	pred_reset();
	trail_clear(); // (Stage 1699: every clear goes through it: a Job on the trail is ended off the UI thread)
	page_open.clear(); // (the list, its scroll as it was left)
}

auto Ui::Impl::mixtures_forgotten() -> void {
	const auto unmet = [&](const std::string &which) { return starts(which, "mixture:") && memory.met_mixtures.count(which.substr(8)) == 0; };
	if (!unmet(page_open) && std::none_of(page_trail.begin(), page_trail.end(), [&](const TrailStop &t) { return unmet(t.page); })) {
		return;
	}
	const bool to_list = mixture_page_open();
	page_shut();
	reference_page = to_list ? MIXTURES_PAGE : reference_page;
}

auto Ui::Impl::to_mixtures() -> void {
	page_leaving = from_mixture(); // (a compounds' page kept behind the panel's others stays, as behind the reactions)
	page_focus.clear();
	reference_page = MIXTURES_PAGE; // (a mixture's list is its own page of the panel, and of the notebook opened on it)
}

auto Ui::Impl::page_back_to() -> void {
	if (page_trail.empty()) {
		if (from_mixture()) {
			to_mixtures();
		} else if (starts(page_open, "reaction:")) { // (Stage 1873: to the reactions, wherever it was opened from)
			reactions_back = !ref_given(2);
			page_leaving = true; // (it fades out as the list comes, and is then shut: to_mixtures')
			page_focus.clear();
			reference_page = 2;
		} else {
			page_shut();
		}
		return;
	}
	page_focus.clear();
	page_cite_open = false;
	page_cite.clear();
	page_fields.clear();
	pred_reset();
	page_open = page_trail.back().page;
	pred_restore(std::move(page_trail.back().pred));
	page_trail.pop_back();
	page_from = page_to = 0.0f;
	page_since = a11y_clock;
}

auto Ui::Impl::page_cite_text(const std::string &fact) const -> std::string {
	const PageKept &k = page_now();
	for (const std::vector<page::Fact> *all : { &k.facts, &k.pred_facts }) {
		for (const page::Fact &f : *all) {
			if (f.id != fact) {
				continue;
			}
			std::string out = f.how.empty() ? std::string() : f.how + ". ";
			std::vector<const chemdata::SourceEntry *> told;
			std::vector<std::string> none;
			for (const page::Source &s : f.sources) {
				if (s.entry != nullptr && std::find(told.begin(), told.end(), s.entry) == told.end()) {
					told.push_back(s.entry);
					out += (told.size() > 1 ? " | " : "") + page::cited(*s.entry, works());
				}
				if (s.entry == nullptr) {
					none.push_back(s.path);
				}
			}
			if (!none.empty()) { // (Stage 1404) the engine's numbers are shown whatever their sources: what has none, named
				out += std::string(told.empty() ? "" : " | ") + "with no entry of its own in data/sources.json: data/" + none.front();
				for (size_t i = 1; i < none.size() && i < 3; ++i) {
					out += ", data/" + none[i];
				}
				out += none.size() > 3 ? text_of(" and %.0f more", static_cast<double>(none.size() - 3)) : std::string();
			}
			return out;
		}
	}
	return {};
}

auto Ui::Impl::page_cite_marker(Rect &m) const -> bool {
	for (const PagePart &p : page_now().parts) {
		if (p.kind == PagePart::Marker && p.text == page_cite) {
			m = page_rect(p);
			return true;
		}
	}
	return false;
}

// (Stage 1649, SM1) in the notebook the open source's box is where it was: it goes with its marker, off the view with it. In a tab it is held
// within the view (RB1), so that it would stay at the view's edge after its marker had left: it shows as much as its marker is in the view
// (the part's own fade by how far it passes), and is found and pressed no more than that
auto Ui::Impl::page_cite_share() const -> float {
	Rect m;
	if (in_notebook_host()) {
		return 1.0f;
	}
	if (!page_cite_marker(m)) {
		return 0.0f; // (no marker on the page: its box has nothing to be beside, and is not drawn at the design's corner)
	}
	return page_part_shown(m);
}

auto Ui::Impl::page_cite_rect() const -> Rect {
	Rect m;
	if (page_cite_marker(m)) {
		const size_t lines = wrapped(page_cite_text(page_cite), 54).size();
		const float h = 20.0f + 18.0f * static_cast<float>(lines);
		float top = m.y + m.h + 4.0f + h > page_view().y + page_view().h ? m.y - 4.0f - h : m.y + m.h + 4.0f; // (above where it would pass the view)
		if (!in_notebook_host()) {
			top = std::max(page_view().y, std::min(top, page_view().y + page_view().h - h)); // (RB1: in a tab held within it, the top the one that stays)
		}
		return Rect{ m.x + m.w - CITE_W, top, CITE_W, h };
	}
	return Rect{};
}

auto Ui::Impl::page_compute() -> void {
	const PageKept &k = page_now();
	const double M = k.element ? 0.0 : k.sub.g_per_mol;
	const auto number = [&](const char *f) -> std::optional<double> {
		const std::string &t = page_fields[f];
		char *end = nullptr;
		const double v = std::strtod(t.c_str(), &end);
		return !t.empty() && end != nullptr && *end == '\0' && std::isfinite(v) ? std::optional<double>(v) : std::nullopt;
	};
	if (M <= 0.0) {
		return;
	}
	if (page_focus == "grams") {
		const std::optional<double> g = number("grams");
		page_fields["moles"] = g ? number_text(calc::moles(*g, M)) : std::string();
	} else if (page_focus == "moles") {
		const std::optional<double> n = number("moles");
		page_fields["grams"] = n ? number_text(calc::grams(*n, M)) : std::string();
	}
}

auto Ui::Impl::page_press(float x, float y) -> bool {
	if (!page_shown()) {
		return false;
	}
	page_focus.clear();
	if (pred_press(x, y)) {
		return true; // (Stage 1404) its search, over the page
	}
	if (page_back().has(x, y)) {
		page_back_to();
		return true;
	}
	if (page_cite_open && page_cite_share() >= 1.0f && page_cite_rect().has(x, y)) { // (wholly shown, as it is found: a half-faded box takes no press)
		return true; // (its box read: it stays)
	}
	const double now = a11y_clock;
	const auto shut_cite = [&] {
		if (page_cite_open) {
			page_cite_from = cards::share(page_cite_from, true, page_cite_since, now);
			page_cite_since = now;
			page_cite_open = false;
		}
	};
	const PageKept &k = page_now();
	for (const PagePart &p : k.parts) {
		Rect r;
		if (p.name.empty() || !page_locate(p.name, r) || !r.has(x, y)) {
			continue;
		}
		if (p.kind == PagePart::Marker) {
			const bool same = page_cite_open && page_cite == p.text;
			shut_cite();
			if (!same) { // (another's: this one's opened, faded in from nothing)
				page_cite = p.text;
				page_cite_open = true;
				page_cite_from = 0.0f;
				page_cite_since = now;
			}
			return true;
		}
		shut_cite();
		if (pred_part_press(p)) {
			return true; // (Stage 1404) the prediction's
		}
		if (p.kind == PagePart::Field) {
			page_focus = p.name.substr(10);
			page_fresh = true;
			return true;
		}
		if (p.kind == PagePart::Chip && starts(p.name, "page:slot:")) { // (Stage 1581) an element's page to its slot: the table; (Stage 1613) matched on its own: a shut door does nothing, never a label's press
			if (!ptable_door()) {
				return true;
			}
			const bool gently = comp_views_shown(); // (review: from a page over the list, the table at once, as the strip's "elements" does)
			page_shut();
			comp_choose(true, gently);
			return true;
		}
		if (p.kind == PagePart::Chip) { // (§13.28) a label's chip: the list, filtered by it
			// (review) the list holds no elements, and ions only with their chip: an element's label goes to the periodic table, an ion's turns the ions on
			const compendium::Kind kind = compendium::kind_of(table_of(view.table), k.sub.species);
			const bool gently = comp_views_shown();
			page_shut();
			if (kind == compendium::Kind::Element && ptable_door()) {
				comp_choose(true, gently);
				return true;
			}
			comp_label = p.text;
			comp_filter = 0;
			comp_query.clear();
			comp_ions = comp_ions || kind == compendium::Kind::Ion;
			comp_choose(false, gently);
			comp_changed();
			return true;
		}
		if (p.kind == PagePart::Goto) {
			open_page(p.text);
			return true;
		}
		if (p.kind == PagePart::Seen) { // (Stage 1873) a reaction seen: its page
			if (p.index < reaction_log.rows.size()) {
				open_row(p.index);
			}
			return true;
		}
		if (p.kind == PagePart::Note) { // written in the notebook, as the notebook's calculator writes
			const std::string formula = k.sub.formula.substr(0, 22);
			const auto number = [&](const char *f) -> std::optional<double> {
				const std::string &t = page_fields[f];
				char *end = nullptr;
				const double v = std::strtod(t.c_str(), &end);
				return !t.empty() && end != nullptr && *end == '\0' && std::isfinite(v) ? std::optional<double>(v) : std::nullopt;
			};
			// (§13.28) written, and told once to the tree's reader: the notebook's notes are not in sight on its reference tab
			const auto note = [&](const std::string &label, double value, const char *unit) {
				if (act({ { "do", "note" }, { "label", label }, { "value", value }, { "unit", unit } })) {
					spoken = "written to the notebook: " + label + ", " + number_text(value) + " " + unit;
				}
			};
			if (p.text == "moles") {
				if (const std::optional<double> n = number("moles")) {
					note("n " + formula, *n, "mol");
				}
			} else if (p.text == "solution") {
				if (const std::optional<double> c = number("molarity"), v = number("volume"); c && v) {
					note("m " + formula, calc::solution_grams(*c, *v, k.sub.g_per_mol), "g");
				}
			} else if (const std::optional<double> c1 = number("stock"), c2 = number("wanted"), v2 = number("made"); c1 && c2 && v2 && *c1 > 0.0) {
				note("V1 stock", calc::dilution_ml(*c1, *c2, *v2), "mL");
			}
			return true;
		}
		return true;
	}
	shut_cite();
	return page_view().has(x, y);
}

auto Ui::Impl::type_page(Ui::Key key, uint32_t codepoint) -> bool {
	if (!page_shown()) {
		return false;
	}
	if (pred_type(key, codepoint)) {
		return true; // (Stage 1404) its search typed into
	}
	if (page_focus.empty()) {
		if (key != Ui::KeyEscape) {
			return false;
		}
		if (page_cite_open) { // (Esc: the source's box shut first, then back)
			page_cite_from = cards::share(page_cite_from, true, page_cite_since, a11y_clock);
			page_cite_since = a11y_clock;
			page_cite_open = false;
		} else {
			page_back_to();
		}
		return true;
	}
	std::string &f = page_fields[page_focus];
	const bool digit = (codepoint >= '0' && codepoint <= '9') || codepoint == '.' || codepoint == '-' || codepoint == 'e';
	const bool replacing = page_fresh;
	page_fresh = false;
	if (key == Ui::KeyText && digit) {
		if (replacing) {
			f.clear();
		}
		if (f.size() < 14) {
			f += static_cast<char>(codepoint);
		}
		page_compute();
	} else if (key == Ui::KeyBackspace) {
		if (!f.empty()) {
			f.pop_back();
		}
		page_compute();
	} else if (key == Ui::KeyEnter || key == Ui::KeyEscape) {
		page_focus.clear();
	}
	return true;
}

auto Ui::Impl::paint_page_part(const PageKept &k, const PagePart &p, const Rect &r, float a) -> void {
	const double now = a11y_clock;
	const chem::SpeciesTable &table = table_of(view.table);
	const auto number = [&](const char *f) -> std::optional<double> {
		const auto it = page_fields.find(f);
		if (it == page_fields.end()) {
			return std::nullopt;
		}
		char *end = nullptr;
		const double v = std::strtod(it->second.c_str(), &end);
		return !it->second.empty() && end != nullptr && *end == '\0' && std::isfinite(v) ? std::optional<double>(v) : std::nullopt;
	};
	const auto runs_at = [&](const std::vector<typeset::Run> &runs, float x, float base, float size, float share) {
		for (const typeset::Placed &q : typeset::lay(runs, x, base, size)) {
			const typeset::Run &run = runs[q.run];
			if (!run.text.empty()) {
				text_in(q.x, q.y, run.text, faded(run.color, share), q.size, run.face);
			}
			if (!run.hover.empty() && share >= 1.0f) {
				name_spots.push_back(NameSpot{ run.hover, hover_box(run, q), 0 });
			}
		}
	};

	switch (p.kind) {
	case PagePart::Title: {
		const size_t tab = p.text.find('\t');
		const std::string name = p.text.substr(0, tab);
		text_in(r.x, r.y + 28.0f, name, faded(p.color, a), p.size, p.index == 1 ? typeset::Face::Regular : typeset::Face::Bold); // (index 1: a name not yet met, plain)
		if (tab != std::string::npos) {
			const float w = static_cast<float>(typeset::width(name, p.size, typeset::Face::Bold));
			text_in(r.x + w + 14.0f, r.y + 28.0f, p.text.substr(tab + 1), faded(INK, a), p.size, typeset::Face::Bold);
		}
		break;
	}
	case PagePart::Formula: { // (a formula wider than its room is set smaller to it)
		const std::vector<typeset::Run> f = typeset::formula_runs(p.text, p.color, 0);
		const float fw = static_cast<float>(typeset::width_of(f, p.size)); // (Stage 1699: at its part's size: the page's 20 px, a name card's 18)
		runs_at(f, r.x, r.y + 1.1f * p.size, fw > r.w ? p.size * r.w / fw : p.size, a);
		break;
	}
	case PagePart::Chip:
		if (p.name.empty()) {
			outline(r, faded(GRID, a), 1);
		} else {
			rect_fill(r, faded(p.text == comp_label ? BUTTON_ON : BUTTON, a));
		}
		text_in(r.x + 7.0f, r.y + 17.0f, p.text, faded(p.color, a), p.size, typeset::Face::Regular);
		break;
	case PagePart::MadeOf: { // its elements, each a name (its card, nested in a card; its own page from there)
		std::vector<typeset::Run> runs;
		typeset::Run made;
		made.text = "made of";
		made.color = DIM;
		runs.push_back(made);
		for (const std::string &symbol : k.sub.elements) {
			if (runs.size() > 1) { // (Stage 1480, as the card's, Stage 1423) a comma after the name before, glued to it
				typeset::Run comma;
				comma.text = ",";
				comma.color = DIM;
				comma.glued = true;
				runs.push_back(comma);
			}
			const ElementFacts *e = element_of(symbol);
			typeset::Run n;
			n.text = e != nullptr ? e->name : symbol;
			n.face = typeset::Face::Bold;
			n.color = cards::ACCENT;
			n.gap_em = 0.3f;
			n.hover = e != nullptr ? "element:" + symbol : std::string();
			runs.push_back(n);
		}
		runs_at(runs, r.x, r.y + 17.0f, 14.0f, a);
		break;
	}
	case PagePart::Picture:
		inset_box(r, a, PICTURE_FILL, PICTURE_EDGE);
		if (k.element) { // its tile, as the element's card has it
			const ElementFacts &e = *k.el.element;
			text_in(r.x + 10.0f, r.y + 22.0f, std::to_string(e.z), faded(cards::DIM, a), 14.0f, typeset::Face::Regular);
			const float sw = static_cast<float>(typeset::width(e.symbol, 44.0f, typeset::Face::Bold));
			text_in(r.cx() - sw / 2.0f, r.cy() + 16.0f, e.symbol, faded(cards::ACCENT, a), 44.0f, typeset::Face::Bold);
			const float mw = static_cast<float>(typeset::width(e.mass, 13.0f));
			text_in(r.cx() - mw / 2.0f, r.y + r.h - 10.0f, e.mass, faded(cards::DIM, a), 13.0f, typeset::Face::Regular);
		} else if (const structures::Picture *pic = structures::picture_of(k.sub.species); pic != nullptr && !p.name.empty()) {
			paint_structure(*pic, r, a); // (Stage 1423) its structure
		} else { // (no structure: the formula, large, in its place)
			const std::vector<typeset::Run> f = typeset::formula_runs(k.sub.formula, p.color, 0);
			const float fw = static_cast<float>(typeset::width_of(f, 34.0f));
			const float size = fw > r.w - 16.0f ? 34.0f * (r.w - 16.0f) / fw : 34.0f; // (a formula wider than its box is set smaller to it)
			runs_at(f, r.cx() - fw * size / 34.0f / 2.0f, r.cy() + 12.0f, size, a);
		}
		break;
	case PagePart::Heading:
		text_in(r.x, r.y + 16.0f, p.text, faded(DIM, a), 13.0f, typeset::Face::Bold);
		line(r.x, r.y + r.h, r.x + r.w, r.y + r.h, faded(GRID, a), 1);
		break;
	case PagePart::FactRow: {
		const page::Fact &f = k.facts[p.index];
		text_in(r.x, r.y + 19.0f, f.label, faded(DIM, a), 13.0f, typeset::Face::Regular);
		runs_at(value_runs(f.value, INK), r.x + FACT_VALUE_X, r.y + 19.0f, 14.0f, a);
		line(r.x, r.y + r.h, r.x + r.w, r.y + r.h, faded(GRID, a), 1);
		break;
	}
	case PagePart::Marker: { // its source: a circled i and the word
		const bool on = page_cite_open && page_cite == p.text;
		const float cx = r.x + 8.0f, cy = r.y + r.h / 2.0f;
		outline(Rect{ cx - 6.0f, cy - 6.0f, 12.0f, 12.0f }, faded(on ? cards::ACCENT : DIM, a), 1);
		text_in(cx - 2.0f, cy + 4.0f, "i", faded(on ? cards::ACCENT : DIM, a), 11.0f, typeset::Face::Regular);
		text_in(r.x + 20.0f, r.y + 15.0f, "source", faded(on ? cards::ACCENT : DIM, a), 12.0f, typeset::Face::Regular);
		break;
	}
	case PagePart::Box: {
		// (Stage 1649, RB1) the part of it in the view: a box taller than the view is painted as far as the view, its title where it stands
		const float in_top = std::max(r.y, page_view().y), in_foot = std::min(r.y + r.h, page_view().y + page_view().h);
		const Rect g = r.h > page_view().h && in_foot > in_top ? Rect{ r.x, in_top, r.w, in_foot - in_top } : r;
		inset_box(g, a); // (Stage 1652: the one look of an inset box)
		const float title = r.h > page_view().h ? a * page_part_shown(Rect{ r.x, r.y, r.w, 24.0f }) : a; // (a taller box's title leaves as a line does)
		text_in(r.x + 12.0f, r.y + 20.0f, p.text, faded(INK, title), 14.0f, typeset::Face::Bold);
		const double M = k.sub.g_per_mol;
		if (p.text == "making a solution") {
			const std::optional<double> c = number("molarity"), v = number("volume");
			if (c && v) {
				text_in(r.x + 300.0f, r.y + 50.0f, "\xE2\x86\x92 " + number_text(calc::solution_grams(*c, *v, M)) + " g", faded(INK, a), 14.0f, typeset::Face::Bold);
				// past what the water holds, where the model knows it (its solubility at 25 C, per kg of water)
				if (k.sub.solubility > 0.0 && *c > k.sub.solubility) {
					text_in(r.x + 12.0f, r.y + 78.0f, "only about " + text_of("%.2g", k.sub.solubility) + " mol per kg of water dissolves: this will not all go in", faded(WARN, a), 12.0f,
							typeset::Face::Regular);
				}
			} else {
				text_in(r.x + 12.0f, r.y + 78.0f, "type the concentration and the volume", faded(DIM, a), 12.0f, typeset::Face::Regular);
			}
		} else if (p.text == "dilution") {
			text_in(r.x + 12.0f, r.y + 50.0f, "stock", faded(DIM, a), 13.0f, typeset::Face::Regular);
			text_in(r.x + 12.0f, r.y + 82.0f, "made up to", faded(DIM, a), 13.0f, typeset::Face::Regular);
			const std::optional<double> c1 = number("stock"), c2 = number("wanted"), v2 = number("made");
			if (c1 && c2 && v2 && *c1 > 0.0) {
				text_in(r.x + 210.0f, r.y + 82.0f, "\xE2\x86\x92 " + number_text(calc::dilution_ml(*c1, *c2, *v2)) + " mL of the stock", faded(INK, a), 13.0f, typeset::Face::Bold);
			}
		}
		break;
	}
	case PagePart::Field: {
		rect_fill(r, faded(rgba(24, 24, 24), a));
		const std::string f = p.name.substr(10);
		const bool typing = page_focus == f;
		outline(r, faded(typing ? GUIDE : GRID, a), typing ? 2.0f : 1.0f);
		const auto it = page_fields.find(f);
		text_in(r.x + 8.0f, r.y + 19.0f, (it != page_fields.end() ? it->second : std::string()) + (typing ? "_" : ""), faded(INK, a), 14.0f, typeset::Face::Regular);
		text_in(r.x + r.w + 6.0f, r.y + 19.0f, p.text, faded(DIM, a), 13.0f, typeset::Face::Regular);
		break;
	}
	case PagePart::Note: {
		const bool any = p.text == "moles" ? number("moles").has_value() : p.text == "solution" ? number("molarity") && number("volume") : number("stock") && number("wanted") && number("made");
		rect_fill(r, faded(BUTTON, a));
		text_in(r.x + 8.0f, r.y + r.h / 2.0f + 4.0f, any ? "write it in the notebook" : "nothing to write yet", faded(any ? INK : DIM, a), 12.0f, typeset::Face::Regular);
		break;
	}
	case PagePart::Words:
		if (const std::string said = p.name == "page:now" ? reaction_now(page_open) : p.text; !said.empty()) { // (Stage 1873: how fast, as it is now)
			const float width = static_cast<float>(typeset::width(said, p.size, p.index == 1 ? typeset::Face::Bold : typeset::Face::Regular));
			text_in(r.x, r.y + p.size, said, faded(p.color, a), !p.name.empty() && width > r.w ? p.size * r.w / width : p.size, p.index == 1 ? typeset::Face::Bold : typeset::Face::Regular);
		}
		break;
	case PagePart::Runs: { // (Stage 1404) a piece of the answer: a term (its name a name of §13.26, or grey), words
		atoms::Glow row_glow; // (Stage 1846) a seen reaction's equation: coloured while the pointer is on its row, as the body's host shows it
		if (p.seen.w > 0.0f) {
			const Rect row{ r.x + p.seen.x, r.y + p.seen.y, p.seen.w, p.seen.h };
			const Rect shown = ref_cur != nullptr ? ref_cur->to_host(row) : row;
			row_glow = glow_of("page:reaction:" + std::to_string(p.index), a >= 1.0f && shown.has(name_px, name_py) && !card_covers(name_px, name_py));
			row_glow.white = paint_page_one; // (Stage 1873: the tables' panel is look B's white card)
		}
		for (const typeset::Placed &q : typeset::lay(p.runs, r.x, r.y + p.size + 2.0f, p.size)) {
			const typeset::Run &run = p.runs[q.run];
			if (run.mark == typeset::Mark::Arrow) { // (Stage 1488) an equation's arrow, a drawn mark (§13.29)
				const typeset::ArrowShape m = typeset::arrow_of(q);
				line(m.x0, m.y, m.hx, m.y, faded(run.color, a), m.stroke);
				polygon({ m.x1, m.y, m.hx, m.y - m.hh, m.hx, m.y + m.hh }, faded(run.color, a));
			} else if (!run.text.empty()) {
				typeset::Run shown = run;
				shown.color = faded(run.color, a);
				paint_run(shown, q, run.tints.empty() ? atoms::Glow{} : row_glow);
			}
			if (!run.hover.empty() && a >= 1.0f) {
				name_spots.push_back(NameSpot{ run.hover, hover_box(run, q), 0 });
			}
		}
		break;
	}
	case PagePart::Toggle: { // (Stage 1404; Screen) chosen: the accent's outline, as a chosen chip; the filled green is an action's
		const bool on = p.index == 1;
		if (on) {
			inset_box(r, a);
		} else {
			rect_fill(r, faded(BUTTON, a));
		}
		if (on) {
			rounded_outline(r, faded(cards::ACCENT, a), INSET_RADIUS, 2);
		}
		const float tw = static_cast<float>(typeset::width(p.text, 12.0f));
		text_in(r.cx() - tw / 2.0f, r.y + 17.0f, p.text, faded(on ? cards::ACCENT : INK, a), 12.0f, typeset::Face::Regular);
		break;
	}
	case PagePart::Button: { // (Stage 1404) "with ...": a field's look, its choice in the accent; "work it out": the action, filled
		const bool with = p.name == "page:predict:with", run = p.name == "page:predict:run";
		rect_fill(r, faded(with ? rgba(24, 24, 24) : run ? (pred_with.empty() ? BUTTON : BUTTON_ON) : BUTTON, a));
		if (with) {
			outline(r, faded(pred_picking ? GUIDE : pred_with.empty() ? GRID : cards::ACCENT, a), pred_picking ? 2.0f : 1.0f);
		}
		const uint32_t ink = with ? (pred_with.empty() ? DIM : cards::ACCENT) : run && pred_with.empty() ? DIM : INK;
		text_in(r.x + 10.0f, r.y + r.h / 2.0f + 5.0f, p.text, faded(ink, a), with ? 14.0f : 13.0f, run || with ? typeset::Face::Bold : typeset::Face::Regular);
		break;
	}
	case PagePart::Working: { // (Stage 1404) faded in past PRED_WORKING_S; out over a fade as the answer comes
		const float in = static_cast<float>(std::clamp((now - pred_started - PRED_WORKING_S) / FOCUS_FADE_S, 0.0, 1.0));
		const float out = pred_phase() == 3 ? static_cast<float>(std::clamp(1.0 - (now - pred_done) / FOCUS_FADE_S, 0.0, 1.0)) : 1.0f;
		const float s = a * std::min(in, out);
		const float cx = r.x + 10.0f, cy = r.y + 12.0f, turn = static_cast<float>(std::fmod(now * 4.0, 6.283185307179586));
		circle(cx, cy, 8.0f, faded(GRID, s));
		for (int i = 0; i < 6; ++i) { // a quarter turning: the work goes on
			const float t0 = turn + static_cast<float>(i) * 0.26f;
			const auto at = [&](float t, bool y) { return (y ? cy : cx) + 8.0f * static_cast<float>(y ? chem::portable::sin(t) : chem::portable::cos(t)); };
			line(at(t0, false), at(t0, true), at(t0 + 0.26f, false), at(t0 + 0.26f, true), faded(cards::ACCENT, s), 2);
		}
		text_in(r.x + 26.0f, r.y + 17.0f, p.text, faded(INK, s), 13.0f, typeset::Face::Regular);
		break;
	}
	case PagePart::Seen: // (Stage 1488) a reaction seen with it: its box, its runs over it
		inset_box(r, a);
		break;
	case PagePart::Met: { // a substance met with the element: its name (its card), its formula; "›" its page
		inset_box(r, a);
		if (starts(p.text, "mixture:")) { // (Stage 1730) a named mixture the page's substance is in: its name (its card), its scientific name
			if (const mixtures::Mixture *m = mixtures::find(p.text.substr(8)); m != nullptr) {
				typeset::Run name;
				name.text = m->everyday;
				name.face = typeset::Face::Bold;
				name.color = cards::ACCENT;
				name.hover = p.text;
				runs_at({ name }, r.x + 12.0f, r.y + 23.0f, 15.0f, a);
				text_in(r.x + 22.0f + static_cast<float>(typeset::width(m->everyday, 15.0f, typeset::Face::Bold)), r.y + 23.0f, m->scientific, faded(DIM, a), 13.0f, typeset::Face::Regular);
			}
			break;
		}
		std::string first = p.text;
		if (const std::vector<compendium::Row> rows = compendium::rows(table, { p.text }); !rows.empty()) {
			first = rows[0].first;
		}
		typeset::Run name;
		name.text = first;
		name.face = typeset::Face::Bold;
		name.color = cards::ACCENT;
		name.hover = "name:" + p.text;
		std::vector<typeset::Run> runs{ name };
		for (typeset::Run f : typeset::formula_runs(table.species(table.find(p.text)).formula, cards::FORMULA, 1)) {
			f.glued = true;
			runs.push_back(f);
		}
		runs_at(runs, r.x + 12.0f, r.y + 23.0f, 15.0f, a);
		if (p.index >= 2 && k.mix.mixture != nullptr && p.index - 2 < k.mix.mixture->components.size()) { // (Stage 1730) a mixture's component: its part, before the "›"
			const std::string &part = k.mix.mixture->components[p.index - 2].part;
			text_in(r.x + r.w - 58.0f - static_cast<float>(typeset::width(part, 13.0f)), r.y + 23.0f, part, faded(DIM, a), 13.0f, typeset::Face::Regular);
		}
		if (p.index == 1) { // (an other state of the page's substance: its phase, before the "›")
			const chem::Phase ph = table.species(table.find(p.text)).phase;
			const std::string word = ph == chem::Phase::Solid ? "solid" : ph == chem::Phase::Liquid ? "liquid" : ph == chem::Phase::Gas ? "gas" : "dissolved";
			text_in(r.x + r.w - 58.0f - static_cast<float>(typeset::width(word, 13.0f)), r.y + 23.0f, word, faded(DIM, a), 13.0f, typeset::Face::Regular);
		}
		break;
	}
	case PagePart::Goto:
		text_in(r.cx() - 4.0f, r.y + 22.0f, "\xE2\x80\xBA", faded(cards::ACCENT, a), 18.0f, typeset::Face::Bold);
		break;
	}
}

auto Ui::Impl::paint_page() -> void {
	const PageKept &k = page_now();
	const double now = a11y_clock;
	button(page_back(), "\xE2\x80\xB9 back", false, 14);
	const std::string where = text_of("%.0f", static_cast<double>(comp().met)); // (review) the list's own count, of substances, in its words
	std::string came_from; // (Stage 1730) where "back" goes, by name: the page this one was come to from, else the list behind it (the button lit over it)
	if (!page_trail.empty()) {
		const std::string &last = page_trail.back().page;
		cards::Content content;
		const std::string named = reaction_title(last); // (Stage 1873)
		came_from = !named.empty() ? named : cards::content_of(last.find(':') != std::string::npos ? last : "name:" + last, table_of(view.table), content) ? content.label : last;
	}
	text_in(page_back().x + page_back().w + 14.0f, page_back().y + 19.0f, "Compendium" + std::string(!came_from.empty() ? ": " + came_from : starts(page_open, "reaction:") ? ": reactions you have met (" + std::to_string(reactions_met().size()) + ")" : k.mix.mixture != nullptr ? ": mixtures you have met (" + std::to_string(compendium::mixtures_met(memory).size()) + ")" : comp_table ? ": elements" : ": compounds you have met (" + where + ")"), DIM, 13.0f, typeset::Face::Regular);
	const float foot = pred_area_bottom();
	for (const PagePart &p : k.parts) {
		Rect r = page_rect(p);
		if (p.kind == PagePart::Box && p.text == "what it does with another substance") {
			r.h += pred_shift(); // (Stage 1404) its answer's height as shown (SM1)
		}
		float a = page_part_shown(r);
		if (p.layer == 4) { // (Stage 1488, SM1) a reaction newly seen, faded in as the rows under it make room
			a *= seen_t();
		}
		if (p.layer == 1) { // (Stage 1404) the answer faded in, and shown above its area's foot as that eases down
			a *= p.kind == PagePart::Working ? 1.0f : pred_share();
			a *= std::clamp(1.0f - (r.y + r.h - foot) / COMP_FADE_PX, 0.0f, 1.0f);
		}
		if (a <= 0.0f) {
			continue;
		}
		paint_page_part(k, p, r, a);
	}
	pred_paint(k); // (Stage 1404) its search, over the page
	// the open source's box, over the page, faded as a card is (SM1)
	const float share = cards::share(page_cite_from, page_cite_open, page_cite_since, now) * page_cite_share();
	if (share > 0.0f && !page_cite.empty()) {
		const Rect c = page_cite_rect();
		floating_card(c, share);
		float y = c.y + 22.0f;
		for (const std::string &l : wrapped(page_cite_text(page_cite), 54)) {
			text_in(c.x + 10.0f, y, l, faded(INK, share), 12.0f, typeset::Face::Regular);
			y += 18.0f;
		}
	}
	if (k.parts.empty()) {
		text(page_view().x, page_view().y + 24, "no page for this", DIM, 14);
	}
}

// ---- (Stage 1691, GAME_SPEC §13.28 A page's preview) the page's head, in a card

// (Stage 1699, the user 2026-12-24: "it should just say names and have the diagram. The table of properties belongs just in the compendium page itself")
// the head a hover shows: the page's names and formula and its picture, by the page's own functions, none of its chips or its facts
auto Ui::Impl::head_of(const std::string &species, bool card) const -> const PageKept & {
	const chem::SpeciesTable &table = table_of(view.table);
	const chemdata::Sources *known = sources_now();
	const page::Works &w = works();
	const std::string key = species + "#" + std::to_string(memory_stamp) + "#" + std::to_string(table.serial()) + "#" + std::to_string(reinterpret_cast<uintptr_t>(known)) + "#" +
			std::to_string(w.short_form.size());
	HeadKept &h = head_cache[card ? species + "#card" : species];
	PageKept &k = h.kept;
	if (h.key == key) {
		return k;
	}
	h.key = key;
	k = PageKept{};
	k.key = key;
	if (!page::substance_page(table, lab_reactions(), known, w, species, k.sub)) {
		return k;
	}
	k.unmet = memory.met.count(species) == 0;
	Lay L{ k, 0.0f, card ? NAME_CARD_W - 2.0f * CARD_PAD : PREVIEW_W - 2.0f * PREVIEW_PAD }; // (the page's own functions, its body left out; a name card's sizes where `card`)
	L.head(table, false, k.unmet, ptable_door(), false, card);
	L.picture(species, k.unmet, card ? structures::CARD_BOX_H : PREVIEW_PICTURE_H, true, true); // (a box only for a real structure, the formula once: the card's and the preview's, Stage 1699)
	k.height = L.y;
	return k;
}

auto Ui::Impl::preview_now(const Preview &p) const -> const PageKept & {
	return head_of(p.species);
}

auto Ui::Impl::preview_card(const Preview &p) const -> Rect {
	const float h = preview_now(p).height + 2.0f * PREVIEW_PAD;
	return Rect{ std::clamp(p.at.x, 0.0f, 1920.0f - PREVIEW_W), std::clamp(p.at.y, 0.0f, std::max(0.0f, 1080.0f - h)), PREVIEW_W, h };
}

auto Ui::Impl::preview_share(const Preview &p) const -> float {
	return cards::share(p.from, p.on, p.since, a11y_clock);
}

// a card not yet at the end of its fade: shown and under 1, or fading out and above 0 (the screen keeps frames while it is, as for a name's card)
auto Ui::Impl::preview_moving() const -> bool {
	return std::any_of(previews.begin(), previews.end(), [&](const Preview &p) { return p.on ? preview_share(p) < 1.0f : preview_share(p) > 0.0f; });
}

auto Ui::Impl::paint_preview() -> void {
	std::erase_if(previews, [&](const Preview &p) { return !p.on && preview_share(p) <= 0.0f; });
	for (const Preview &p : previews) {
		const float a = preview_share(p);
		const PageKept &k = preview_now(p);
		if (a <= 0.0f || k.parts.empty()) {
			continue;
		}
		const Rect c = preview_card(p);
		floating_card(c, a); // (Stage 1652: the one card look)
		for (const PagePart &part : k.parts) {
			paint_page_part(k, part, Rect{ c.x + PREVIEW_PAD + part.r.x, c.y + PREVIEW_PAD + part.r.y, part.r.w, part.r.h }, a);
		}
	}
}

void Ui::show_preview(std::string_view species, float x, float y) {
	Impl &m = *impl_;
	const double now = m.a11y_clock;
	const bool asked = std::isfinite(x) && std::isfinite(y) && !species.empty();
	// the place asked for is matched to ONE entry: of those of the species within half a pixel, the one shown (else the nearest), so two
	// entries a few tenths apart (one fading, one shown) never both stay shown (Stage 1699)
	const Impl::Preview *chosen = nullptr;
	if (asked) {
		for (const Impl::Preview &p : m.previews) {
			if (p.species != species || std::fabs(p.at.x - x) >= 0.5f || std::fabs(p.at.y - y) >= 0.5f) {
				continue;
			}
			const float off = std::fabs(p.at.x - x) + std::fabs(p.at.y - y), best = chosen == nullptr ? 0.0f : std::fabs(chosen->at.x - x) + std::fabs(chosen->at.y - y);
			if (chosen == nullptr || (p.on && !chosen->on) || (p.on == chosen->on && off < best)) {
				chosen = &p;
			}
		}
	}
	const auto here = [&](const Impl::Preview &p) { return &p == chosen; };
	for (Impl::Preview &p : m.previews) {
		if (p.on && !here(p)) { // (the card shown is shut: it fades out as its own entry, from the share it has, where it was)
			p.from = m.preview_share(p);
			p.since = now;
			p.on = false;
		}
	}
	if (!asked) {
		return;
	}
	// a card is the species at a place (a name hovered at two words is two cards): asked for again within its fade it turns back from its share,
	// and is the newest, painted over the cards shutting
	const auto it = std::find_if(m.previews.begin(), m.previews.end(), here);
	if (it != m.previews.end()) {
		if (!it->on) {
			it->from = m.preview_share(*it);
			it->since = now;
			it->on = true;
		}
		std::rotate(it, it + 1, m.previews.end());
		return;
	}
	Impl::Preview p;
	p.species = std::string(species);
	p.at = Rect{ x, y, 0.0f, 0.0f };
	p.since = now; // (a card new to the screen begins from nothing)
	m.previews.push_back(std::move(p));
}

bool Ui::preview_rect(float &x, float &y, float &w, float &h) const {
	const Impl &m = *impl_;
	for (const bool shown : { true, false }) { // (the card shown, else the newest of those shutting)
		for (auto it = m.previews.rbegin(); it != m.previews.rend(); ++it) {
			if (it->on == shown && m.preview_share(*it) > 0.0f && !m.preview_now(*it).parts.empty()) {
				const Rect c = m.preview_card(*it);
				x = c.x, y = c.y, w = c.w, h = c.h;
				return true;
			}
		}
	}
	return false;
}

float Ui::preview_share(std::string_view species) const {
	const Impl &m = *impl_;
	float best = 0.0f; // (the species' cards at several places: the strongest)
	for (const Impl::Preview &p : m.previews) {
		if (p.species == species) {
			best = std::max(best, m.preview_share(p));
		}
	}
	return best;
}

std::string Ui::compendium_page() const {
	impl_->collect();
	return impl_->page_shown() ? impl_->page_open : std::string();
}

} // namespace lab
