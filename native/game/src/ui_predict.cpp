// The calculator on a substance's page (Stage 1404, GAME_SPEC §13.32; the user's item 51, "a chemistry calculator, which
// given two molecules tells me their reaction"; the inbox's q1384, Screen's review of the mock-up): beside Stage 1295's
// three calculators, "with ..." picks a second substance from those met (a search as the compendium's), the conditions
// as Stage 1391 gives them (temperature, time, water, each one's amount, an acid or a base added), how each goes in said
// plainly; "work it out" asks a lab::predict::Job, off the frame. Past PRED_WORKING_S with no answer, "working" fades in;
// the answer fades in where it was and the parts under it move as its height eases (SM1). The answer: each net process
// that joins the two as an equation of names (a met one a name of §13.26, whose card opens; one not met a plain grey name,
// whose card a press opens, which meets it), how far it went, its heat, what falls out or leaves; or why not, in words,
// in one of three kinds; every number with its source's marker (§13.28's). Offered where predict::calculator_allowed is.
#include "ui_impl.hpp"

#include "lab/name_cards.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace lab {

namespace {

constexpr uint32_t LIST_FILL = 0x262a30ffu, ROW_ON = 0x2c4a55ffu;
// (Screen's review) a substance not yet met: a plain grey, at least 4.5 to 1 against the box (5.5: tested), the
// formula's smaller subscript in the same grey
constexpr uint32_t UNMET = 0xa8aeb5ffu;
constexpr float FIELD_H = 28.0f, ROW_H = 26.0f;
constexpr const char *TITLE = "what it does with another substance";

uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}

bool starts(std::string_view s, std::string_view p) {
	return s.substr(0, p.size()) == p;
}

std::optional<double> parsed(const std::map<std::string, std::string> &fields, const char *f) {
	const auto it = fields.find(f);
	if (it == fields.end()) {
		return std::nullopt;
	}
	char *end = nullptr;
	const double v = std::strtod(it->second.c_str(), &end);
	return !it->second.empty() && end != nullptr && *end == '\0' && std::isfinite(v) ? std::optional<double>(v) : std::nullopt;
}

// (§13.32) the conditions' fields and Stage 1391's defaults: 25 C, 10 lab minutes, 1 kg of water, 0.1 mol of each
struct Default {
	const char *field, *text;
};
constexpr Default DEFAULTS[] = { { "celsius", "25" }, { "minutes", "10" }, { "water", "1" }, { "mol_a", "0.1" }, { "mol_b", "0.1" }, { "add_mol", "0.1" } };

} // namespace

auto Ui::Impl::pred_offered() const -> bool {
	// (§13.32, the inbox's condition e) a bench's "tools" where it says; else on in the free lab and the tutorials, off in a
	// puzzle. Kept by what decides it: the bench's text and whether a puzzle is shown
	const std::string now = std::to_string(reinterpret_cast<uintptr_t>(bench.data())) + "#" + std::to_string(bench.size()) + "#" + (puzzle_shown() ? "p" : tutorial ? "t" : "f");
	if (now != pred_offer_key) {
		pred_offer_key = now;
		pred_offer = predict::calculator_allowed(bench, puzzle_shown() ? predict::Where::puzzle : tutorial ? predict::Where::tutorial : predict::Where::free_lab);
	}
	return pred_offer;
}

auto Ui::Impl::pred_name(std::string_view species) const -> std::string {
	const chem::SpeciesTable &table = table_of(view.table);
	if (const std::vector<compendium::Row> rows = compendium::rows(table, { std::string(species) }); !rows.empty()) {
		return rows[0].first;
	}
	return std::string(species);
}

auto Ui::Impl::pred_ask() const -> predict::Ask {
	predict::Ask a;
	a.a = page_open;
	a.b = pred_with;
	a.celsius = parsed(page_fields, "celsius").value_or(25.0);
	a.seconds = 60.0 * parsed(page_fields, "minutes").value_or(10.0);
	a.water_g = 1000.0 * parsed(page_fields, "water").value_or(1.0);
	a.mol_a = parsed(page_fields, "mol_a").value_or(0.1);
	a.mol_b = parsed(page_fields, "mol_b").value_or(0.1);
	a.add = pred_add;
	a.add_mol = parsed(page_fields, "add_mol").value_or(0.1);
	return a;
}

auto Ui::Impl::pred_reset() -> void {
	for (const Default &d : DEFAULTS) {
		page_fields[d.field] = d.text;
	}
	pred_with.clear();
	pred_picking = false;
	pred_pick_from = 0.0f;
	pred_query.clear();
	pred_add.clear();
	if (pred_job) {
		pred_dropped.push_back(std::move(pred_job)); // (let finish beside the frame: never waited for)
	}
	pred_result.reset();
	pred_for.clear();
	pred_h_from = pred_h_to = 0.0f;
	pred_h_since = a11y_clock;
}

auto Ui::Impl::pred_phase() const -> int {
	if (pred_for.empty() || pred_for != page_open) {
		return 0;
	}
	if (pred_result) {
		return 3;
	}
	if (pred_job) {
		return a11y_clock - pred_started >= PRED_WORKING_S - 1e-9 ? 2 : 1;
	}
	return 0;
}

auto Ui::Impl::pred_shown_h() const -> float {
	const float span = std::fabs(pred_h_to - pred_h_from);
	const double dur = std::max(static_cast<double>(FOCUS_FADE_S), static_cast<double>(span / PRED_PX_S));
	const float t = static_cast<float>(std::clamp((a11y_clock - pred_h_since) / dur, 0.0, 1.0));
	return pred_h_from + (pred_h_to - pred_h_from) * t;
}

auto Ui::Impl::pred_shift() const -> float {
	if (!page_shown()) {
		return 0.0f;
	}
	const PageKept &k = page_now();
	return k.pred_offered ? pred_shown_h() - k.pred_h : 0.0f;
}

auto Ui::Impl::pred_share() const -> float {
	return static_cast<float>(std::clamp((a11y_clock - pred_done) / 0.3, 0.0, 1.0));
}

auto Ui::Impl::pred_moving() const -> bool {
	return (pred_job != nullptr) || !pred_dropped.empty() || pred_shown_h() != pred_h_to || a11y_clock - pred_done < 0.5 ||
			(cards::share(pred_pick_from, pred_picking, pred_pick_since, a11y_clock) != (pred_picking ? 1.0f : 0.0f));
}

auto Ui::Impl::pred_run() -> void {
	if (pred_with.empty() || !page_shown()) {
		return;
	}
	const predict::Ask ask = pred_ask();
	if (pred_job) {
		pred_dropped.push_back(std::move(pred_job));
	}
	pred_result.reset();
	pred_asked = ask;
	pred_for = page_open;
	pred_started = a11y_clock;
	pred_done = -1.0e9;
	// the tables the lab was opened on (the build's, or a set the screen keeps: tables_kept), which outlive any lab and any
	// knob, so a job let finish after its lab is gone reads nothing freed
	const Tables tables = lab ? lab.held->tables() : builtin_tables();
	pred_job = std::make_unique<predict::Job>(ask, tables, std::optional<compendium::Memory>(memory), sources_now(), &pred_held);
	spoken = "working it out: " + pred_name(ask.a) + " with " + pred_name(ask.b);
}

auto Ui::Impl::pred_follow() -> void {
	std::erase_if(pred_dropped, [](const std::unique_ptr<predict::Job> &j) { return j->done(); });
	if (pred_job && pred_job->done()) {
		pred_result = pred_job->result();
		pred_job.reset();
		pred_done = a11y_clock;
		// (§13.18) the answer told once to the tree's reader, as it comes
		spoken = pred_result->kind == predict::Kind::refused ? "not worked out: " + pred_result->why : "worked out: " + std::string(predict::name_of(pred_result->kind));
	}
	if (!page_shown()) {
		return;
	}
	const float laid = page_now().pred_h;
	if (laid != pred_h_to) { // what is laid changed: eased to it from where it is shown (SM1)
		pred_h_from = pred_shown_h();
		pred_h_to = laid;
		pred_h_since = a11y_clock;
	}
}

auto Ui::Impl::pred_choices() const -> std::vector<std::string> {
	std::vector<std::string> out;
	const chem::SpeciesTable &table = table_of(view.table);
	for (const compendium::Row &r : compendium::rows(table, memory.met, pred_query)) {
		if (r.species != page_open && predict::refused(table, r.species).empty()) {
			out.push_back(r.species);
			if (out.size() >= static_cast<size_t>(PRED_LIST_MOST)) {
				break;
			}
		}
	}
	return out;
}

// (Stage 1649, RB1, SM1) the search hangs under its "with" button; where the most it can take (8 rows and its note) would leave the page's
// view as it OPENS, it stands over the button instead (pred_over: decided once, kept while it is open, so that a page scrolled under it
// moves it as it moves the button, never at once from one side to the other), and it is held within the view. The room it takes is the
// most, not its rows', so it does not jump as the typing narrows it
auto Ui::Impl::pred_most_h() -> float {
	return 6.0f + FIELD_H + 4.0f + static_cast<float>(PRED_LIST_MOST) * PRED_ROW + 4.0f + 22.0f; // (the box's margin over the field; under its last row, and its note)
}

auto Ui::Impl::pred_overflows() const -> bool {
	for (const PagePart &p : page_now().parts) {
		if (p.name == "page:predict:with") {
			const Rect w = page_rect(p), v = page_view();
			return w.y + w.h + 4.0f - 6.0f + pred_most_h() > v.y + v.h;
		}
	}
	return false;
}

// (Stage 1649, SM1) over its button the list's FOOT stands on the button, so that a list of one or two rows is by it, not eight rows' height
// away: the rows it takes are eased (FOCUS_FADE_S) as the typing changes how many it holds, and its top moves by a step a frame
auto Ui::Impl::pred_rows() const -> float {
	const float t = static_cast<float>(std::clamp((a11y_clock - pred_rows_since) / static_cast<double>(FOCUS_FADE_S), 0.0, 1.0));
	return pred_rows_from + (pred_rows_to - pred_rows_from) * t;
}

auto Ui::Impl::pred_rows_aim(bool at_once) -> void {
	const float n = static_cast<float>(std::max<size_t>(1, pred_choices().size()));
	if (at_once) {
		pred_rows_from = pred_rows_to = n;
		pred_rows_since = a11y_clock;
	} else if (n != pred_rows_to) {
		pred_rows_from = pred_rows();
		pred_rows_to = n;
		pred_rows_since = a11y_clock;
	}
}

// the choices it shows: over its button, only as many as its eased box holds (they come as rows are added; none is painted outside the box)
auto Ui::Impl::pred_shown() const -> std::vector<std::string> {
	std::vector<std::string> out = pred_choices();
	if (pred_over) {
		const size_t room = static_cast<size_t>(std::max(1.0f, std::floor(pred_rows() + 0.001f)));
		if (out.size() > room) {
			out.resize(room);
		}
	}
	return out;
}

auto Ui::Impl::pred_search_rect() const -> Rect {
	for (const PagePart &p : page_now().parts) {
		if (p.name == "page:predict:with") {
			const Rect w = page_rect(p), v = page_view();
			float top = w.y + w.h + 4.0f - 6.0f; // the list box's top: under the button
			float room = pred_most_h(); // and the room it keeps in the view
			if (pred_over) { // over it: the box's foot on the button
				const float rows = pred_rows();
				top = w.y - 4.0f - (6.0f + FIELD_H + 4.0f + 22.0f + rows * PRED_ROW);
				room = 6.0f + FIELD_H + 4.0f + 22.0f + rows * PRED_ROW; // (the eased rows ALONE: the foot stays on the button as the rows come and go)
			}
			top = std::max(v.y, std::min(top, v.y + v.h - room)); // (held in the view, the top the one that stays)
			return Rect{ w.x, top + 6.0f, PRED_LIST_W, FIELD_H };
		}
	}
	return Rect{};
}

auto Ui::Impl::pred_choice_rect(size_t k) const -> Rect {
	const Rect s = pred_search_rect();
	return Rect{ s.x, s.y + s.h + 4.0f + static_cast<float>(k) * PRED_ROW, PRED_LIST_W, PRED_ROW };
}

auto Ui::Impl::pred_list_rect() const -> Rect {
	const Rect s = pred_search_rect();
	const float n = pred_over ? pred_rows() : static_cast<float>(std::max<size_t>(1, pred_choices().size()));
	return Rect{ s.x - 6.0f, s.y - 6.0f, PRED_LIST_W + 12.0f, s.h + 10.0f + n * PRED_ROW + 22.0f };
}

auto Ui::Impl::pred_press(float x, float y) -> bool {
	if (!pred_picking) {
		return false;
	}
	const std::vector<std::string> choices = pred_shown();
	for (size_t k = 0; k < choices.size(); ++k) {
		if (pred_choice_rect(k).has(x, y)) {
			pred_with = choices[k];
			pred_picking = false;
			pred_pick_from = cards::share(pred_pick_from, true, pred_pick_since, a11y_clock);
			pred_pick_since = a11y_clock;
			spoken = "with " + pred_name(pred_with);
			return true;
		}
	}
	if (pred_list_rect().has(x, y)) {
		return true; // (the search's own: it stays)
	}
	for (const PagePart &p : page_now().parts) {
		if (p.name == "page:predict:with" && page_rect(p).has(x, y)) {
			return false; // ("with" again: its own press shuts it)
		}
	}
	pred_picking = false; // (a press elsewhere: it shuts, faded)
	pred_pick_from = cards::share(pred_pick_from, true, pred_pick_since, a11y_clock);
	pred_pick_since = a11y_clock;
	return false;
}

auto Ui::Impl::pred_type(Ui::Key key, uint32_t codepoint) -> bool {
	if (!pred_picking) {
		return false;
	}
	if (key == Ui::KeyText && codepoint >= 32 && codepoint < 127) {
		if (pred_query.size() < 40) {
			pred_query += static_cast<char>(codepoint);
		}
	} else if (key == Ui::KeyBackspace) {
		if (!pred_query.empty()) {
			pred_query.pop_back();
		}
	} else if (key == Ui::KeyEnter) { // the first it offers
		if (const std::vector<std::string> c = pred_choices(); !c.empty()) {
			pred_with = c.front();
			spoken = "with " + pred_name(pred_with);
		}
		pred_picking = false;
		pred_pick_from = cards::share(pred_pick_from, true, pred_pick_since, a11y_clock);
		pred_pick_since = a11y_clock;
	} else if (key == Ui::KeyEscape) {
		pred_picking = false;
		pred_pick_from = cards::share(pred_pick_from, true, pred_pick_since, a11y_clock);
		pred_pick_since = a11y_clock;
	} else {
		return false; // (Tab and the arrows: the keyboard's own)
	}
	return true;
}

auto Ui::Impl::pred_unmet_press(const std::string &species, const Rect &at) -> void {
	// (Stage 1404; the inbox: "a product not yet met is named; say how it is drawn before its card is opened") its grey
	// name pressed: its card opens, pinned, beside it, and so it is met (§13.27: a card opened is read); from the next
	// frame it is drawn as a name of §13.26 where it stood, and its card follows that word
	const std::string name = "name:" + species;
	const auto box = pred_unmet_boxes.find(species);
	// (Stage 1649) the box as painted, and the page's part, are of the host's design: a spot is of the screen
	const NameSpot word{ name, ref_to_screen(box != pred_unmet_boxes.end() ? box->second : at), 0 };
	name_spots.push_back(word); // (this frame's: the card's word, until the name is painted there)
	open_card(word);
	for (NameCard &c : name_cards) {
		c.pinned = c.pinned || (c.open && c.name == name && c.level == 0);
	}
	spoken = "met: " + pred_name(species);
}

auto Ui::Impl::pred_write() -> void {
	if (!pred_result || pred_result->kind == predict::Kind::refused) {
		return;
	}
	const predict::Note n = predict::note_of(table_of(view.table), *pred_result, pred_asked);
	// (§13.28) written, and told once to the tree's reader: the notebook's notes are not in sight on its reference tab
	if (act({ { "do", "note" }, { "label", n.label }, { "value", n.value }, { "unit", n.unit } })) {
		spoken = "written to the notebook: " + n.label + ", " + text_of("%.4g", n.value) + " " + n.unit;
	}
}

auto Ui::Impl::pred_part_press(const PagePart &p) -> bool {
	if (p.name == "page:predict:with") {
		pred_picking = !pred_picking;
		pred_pick_from = cards::share(pred_pick_from, !pred_picking, pred_pick_since, a11y_clock);
		pred_pick_since = a11y_clock;
		if (pred_picking) { // (as it OPENS: its side, its rows; shut, it fades as it stood: the side and the query are kept through the fade)
			pred_query.clear();
			pred_over = pred_overflows();
			pred_rows_aim(true);
		}
		page_focus.clear();
		return true;
	}
	if (p.name == "page:predict:run") {
		pred_run();
		return true;
	}
	if (p.name == "page:predict:note") {
		pred_write();
		return true;
	}
	if (starts(p.name, "page:predict:add:")) {
		const std::string what = p.name.substr(17);
		pred_add = what == "none" ? std::string() : what;
		return true;
	}
	if (starts(p.name, "page:predict:unmet:")) {
		pred_unmet_press(p.name.substr(19), page_rect(p));
		return true;
	}
	return false;
}

// ---- its layout on the page
auto Ui::Impl::pred_lay(PageKept &k, float x0, float W, float &y) const -> void {
	k.pred_offered = pred_offered();
	if (!k.pred_offered) {
		return;
	}
	const chem::SpeciesTable &table = table_of(view.table);
	const float top = y, x = x0 + 12.0f, w = W - 24.0f;
	const auto add = [&](PagePart::Kind kind, std::string name, Rect r, std::string text = {}, uint32_t color = INK, float size = 13.0f, int8_t layer = 0) -> PagePart & {
		PagePart p{ kind, std::move(name), r, std::move(text), 0, color, size, {}, layer };
		k.parts.push_back(std::move(p));
		return k.parts.back();
	};
	const size_t box = k.parts.size();
	add(PagePart::Box, "", Rect{ x0, y, W, 0.0f }, TITLE);
	const auto words = [&](const std::string &text, uint32_t color, float size, float &at, int8_t layer, size_t chars = 64) {
		for (const std::string &l : wrapped(text, chars)) {
			add(PagePart::Words, "", Rect{ x, at, w, size + 6.0f }, l, color, size, layer);
			at += size + 6.0f;
		}
	};
	if (const std::string no = predict::refused(table, page_open); !no.empty()) {
		float at = y + 30.0f;
		words("not asked of this one: " + no, DIM, 12.0f, at, 0);
		k.parts[box].r.h = at + 10.0f - top;
		y = at + 18.0f;
		k.pred_h = 0.0f;
		return;
	}
	const std::string first = pred_name(page_open), second = pred_with.empty() ? std::string("the second") : pred_name(pred_with);
	add(PagePart::Button, "page:predict:with", Rect{ x, y + 30.0f, w, FIELD_H }, pred_with.empty() ? std::string("with \xE2\x80\xA6 a substance you have met") : "with " + second);
	add(PagePart::Field, "page:calc:celsius", Rect{ x, y + 66.0f, 56.0f, FIELD_H }, "\xC2\xB0" "C");
	add(PagePart::Field, "page:calc:minutes", Rect{ x + 98.0f, y + 66.0f, 56.0f, FIELD_H }, "min");
	add(PagePart::Field, "page:calc:water", Rect{ x + 196.0f, y + 66.0f, 56.0f, FIELD_H }, "kg of water");
	add(PagePart::Field, "page:calc:mol_a", Rect{ x, y + 100.0f, 70.0f, FIELD_H }, "mol of " + first);
	add(PagePart::Field, "page:calc:mol_b", Rect{ x, y + 134.0f, 70.0f, FIELD_H }, "mol of " + second);
	add(PagePart::Words, "", Rect{ x, y + 168.0f, 60.0f, 20.0f }, "added", DIM, 13.0f);
	add(PagePart::Toggle, "page:predict:add:none", Rect{ x + 56.0f, y + 168.0f, 70.0f, ROW_H }, "nothing").index = pred_add.empty() ? 1 : 0;
	add(PagePart::Toggle, "page:predict:add:acid", Rect{ x + 132.0f, y + 168.0f, 52.0f, ROW_H }, "acid").index = pred_add == "acid" ? 1 : 0;
	add(PagePart::Toggle, "page:predict:add:base", Rect{ x + 190.0f, y + 168.0f, 52.0f, ROW_H }, "base").index = pred_add == "base" ? 1 : 0;
	add(PagePart::Field, "page:calc:add_mol", Rect{ x + 256.0f, y + 168.0f, 56.0f, FIELD_H }, "mol");
	// (the user's 1391 finding: how each goes in changes what it does) said plainly, as the tube sets it out
	float at = y + 204.0f;
	{
		const predict::Ask ask = pred_ask();
		const std::string how = pred_with.empty() ? first + " in " + text_of("%.3g", ask.water_g / 1000.0) + " kg of water; the second added to it"
		                                          : predict::how_added(table, ask, [&](std::string_view s) { return pred_name(s); });
		const std::vector<std::string> lines = wrapped("how it goes in: " + how, 66);
		for (size_t i = 0; i < 2; ++i) {
			add(PagePart::Words, "", Rect{ x, at, w, 18.0f }, i < lines.size() ? lines[i] : std::string(), DIM, 12.0f);
			at += 18.0f;
		}
	}
	at += 4.0f;
	// the action, under what it acts on: the tree's reading order is Screen's Tab order (with, its search, each condition,
	// the added, then work it out)
	add(PagePart::Button, "page:predict:run", Rect{ x0 + W - 128.0f, at, 116.0f, FIELD_H }, "work it out");
	at += FIELD_H + 10.0f;
	// the result's area: what is laid in it is its height (the parts under it eased to it: pred_shift)
	const float area = at;
	const int phase = pred_phase();
	const bool working_out = phase == 3 && pred_done - pred_started >= PRED_WORKING_S && a11y_clock - pred_done < FOCUS_FADE_S;
	if (phase == 2 || working_out) {
		add(PagePart::Working, "page:predict:working", Rect{ x, at, w, 26.0f }, "working it out: the lab runs a hidden test tube \xE2\x80\xA6", INK, 13.0f, 1);
		if (phase == 2) {
			at += 32.0f;
		}
	}
	k.pred_facts.clear();
	k.pred_said.clear();
	if (phase == 3) {
		const predict::Result &r = *pred_result;
		const predict::Ask &ask = pred_asked;
		k.pred_facts = predict::facts_of(r, ask, lab ? lab.held->model_tables() : builtin_tables(), sources_now());
		const auto fact = [&](const std::string &id) -> const page::Fact * {
			for (const page::Fact &f : k.pred_facts) {
				if (f.id == id) {
					return &f;
				}
			}
			return nullptr;
		};
		std::string &said = k.pred_said;
		bool any_grey = false;
		// a line of pieces (a term: its coefficient, its name and formula; words), wrapped at the area's width
		struct Piece {
			std::vector<typeset::Run> runs;
			std::string name; // "page:predict:unmet:<species>" where it is a grey name
		};
		const auto lay_pieces = [&](const std::vector<Piece> &pieces, float left, float size) {
			float px = left;
			for (const Piece &p : pieces) {
				const float pw = static_cast<float>(typeset::width_of(p.runs, size));
				if (px > left && px + pw > x + w) {
					px = left;
					at += size + 10.0f;
				}
				PagePart &part = add(PagePart::Runs, p.name, Rect{ px, at, pw, size + 8.0f }, {}, INK, size, 1);
				part.runs = p.runs;
				px += pw;
			}
			at += size + 10.0f;
		};
		const auto plain = [](const std::string &text, uint32_t color, typeset::Face face = typeset::Face::Regular) {
			typeset::Run r;
			r.text = text;
			r.color = color;
			r.face = face;
			return r;
		};
		std::set<std::string> named; // (each grey name pressed by its first place)
		const auto substance = [&](Piece &piece, const std::string &species, const std::string &formula) {
			const chem::SpeciesId id = species.empty() ? chem::SpeciesId{ -1 } : table.find(species);
			const bool is_met = memory.met.count(species) > 0;
			if (id.index < 0) {
				for (typeset::Run f : typeset::formula_runs(formula, INK, 0)) {
					piece.runs.push_back(f);
				}
				said += formula;
				return;
			}
			typeset::Run n = plain(pred_name(species), is_met ? cards::ACCENT : UNMET, is_met ? typeset::Face::Bold : typeset::Face::Regular);
			n.hover = is_met ? "name:" + species : std::string();
			piece.runs.push_back(n);
			for (typeset::Run f : typeset::formula_runs(chem::written(table.species(id).formula), is_met ? cards::FORMULA : UNMET, 1)) {
				f.glued = true;
				piece.runs.push_back(f);
			}
			said += pred_name(species) + (is_met ? "" : " (not yet met: press to open its card)");
			if (!is_met) {
				any_grey = true;
				if (named.insert(species).second) {
					piece.name = "page:predict:unmet:" + species;
				}
			}
		};
		const auto equation = [&](const std::string &eq) {
			std::vector<Piece> pieces;
			bool right = false;
			const std::vector<predict::Term> terms = predict::terms_of(table, eq, ask, &memory);
			for (size_t i = 0; i < terms.size(); ++i) {
				const predict::Term &t = terms[i];
				if (i > 0) {
					const bool arrow = t.product && !right;
					pieces.push_back(Piece{ { plain(arrow ? "  ->  " : "  +  ", INK) }, {} }); // (no drawn arrow on this base: "->")
					said += arrow ? " -> " : " + ";
				}
				right = t.product;
				Piece p;
				if (!t.coefficient.empty()) {
					p.runs.push_back(plain(t.coefficient + " ", INK));
					said += t.coefficient + " ";
				}
				substance(p, t.species, t.formula);
				pieces.push_back(std::move(p));
			}
			lay_pieces(pieces, x, 15.0f);
			said += ". ";
		};
		const auto row = [&](const std::string &label, const std::vector<Piece> &value, const page::Fact *f) {
			add(PagePart::Words, "", Rect{ x, at, 90.0f, 20.0f }, label, DIM, 13.0f, 1);
			const float was = at;
			if (f != nullptr) {
				add(PagePart::Marker, "page:source:" + f->id, Rect{ x + w - 66.0f, at, 64.0f, 20.0f }, f->id, DIM, 12.0f, 1);
			}
			std::vector<Piece> v = value;
			const float right = x + w - 70.0f;
			float px = x + 96.0f;
			for (const Piece &p : v) {
				const float pw = static_cast<float>(typeset::width_of(p.runs, 13.0f));
				if (px > x + 96.0f && px + pw > right) {
					px = x + 96.0f;
					at += 20.0f;
				}
				PagePart &part = add(PagePart::Runs, p.name, Rect{ px, at, pw, 21.0f }, {}, INK, 13.0f, 1);
				part.runs = p.runs;
				px += pw;
			}
			at = std::max(at, was) + 24.0f;
			said += label + ": ";
		};
		const auto words_piece = [&](const std::string &text) {
			std::vector<Piece> out;
			for (const std::string &word : wrapped(text, 1000)) {
				size_t from = 0;
				while (from < word.size()) {
					const size_t sp = word.find(' ', from);
					const std::string one = word.substr(from, sp == std::string::npos ? std::string::npos : sp - from + 1);
					out.push_back(Piece{ { plain(one, INK) }, {} });
					from = sp == std::string::npos ? word.size() : sp + 1;
				}
			}
			said += text + ". ";
			return out;
		};
		const auto title = [&](const std::string &text) {
			add(PagePart::Words, "", Rect{ x, at, w, 22.0f }, text, INK, 15.0f, 1).index = 1; // (bold)
			at += 26.0f;
			said += text + ". ";
		};
		switch (r.kind) {
		case predict::Kind::reacts: {
			title("They react");
			const std::vector<const predict::Process *> ps = predict::shown(r);
			for (size_t n = 0; n < ps.size(); ++n) {
				const predict::Process &p = *ps[n];
				equation(p.equation);
				if (p.ionic != p.equation) {
					words("in ions: " + p.ionic, DIM, 12.0f, at, 1);
					said += "in ions: " + p.ionic + ". ";
				}
				at += 4.0f;
				if (const page::Fact *f = fact("predict:share:" + std::to_string(n))) {
					row("how far", words_piece(f->value), f);
				}
				if (const page::Fact *f = fact("predict:heat:" + std::to_string(n))) {
					row("heat", words_piece(f->value + (*p.heat_kj_mol < 0.0 ? ": it gives out heat" : ": it takes in heat")), f);
				} else {
					row("heat", words_piece("not known"), nullptr);
				}
				std::vector<Piece> forms;
				for (const predict::Formed &fo : p.formed) {
					if (fo.does.empty()) {
						continue;
					}
					if (!forms.empty()) {
						forms.push_back(Piece{ { plain(";  ", INK) }, {} });
						said += "; ";
					}
					Piece s;
					substance(s, fo.species, fo.formula);
					forms.push_back(std::move(s));
					for (Piece &q : words_piece(" " + fo.does)) {
						forms.push_back(std::move(q));
					}
				}
				if (!forms.empty()) {
					row("forms", forms, nullptr);
				}
				at += 6.0f;
			}
			if (!r.colour_end.empty()) {
				row("the liquid", words_piece((r.colour_start.empty() ? std::string("clear") : r.colour_start) + " by daylight before, " + r.colour_end + " after"), nullptr);
			}
			break;
		}
		case predict::Kind::unknown: {
			title("Nothing the lab knows joins them");
			const page::Fact *f = fact("predict:reach");
			row("reach", words_piece("none of its " + std::to_string(r.reactions_searched) + " reactions takes of both"), f);
			words("None of the lab's reactions (data/reactions.json, and each salt's dissolving in data/species.json) takes of both, or of what each makes in water. "
			      "That is the reach of this lab's engine, not a claim about nature.",
					INK, 13.0f, at, 1);
			said += "That is the reach of this lab's engine, not a claim about nature. ";
			break;
		}
		case predict::Kind::slow: {
			title("It would go, but slowly");
			equation(r.reaction_equation);
			if (const page::Fact *f = fact("predict:cold")) {
				row("an hour, 25 \xC2\xB0" "C", words_piece(f->value + " of its scarcer reactant"), f);
			}
			if (const page::Fact *f = fact("predict:hot")) {
				row("an hour, 80 \xC2\xB0" "C", words_piece(f->value + " of its scarcer reactant"), f);
			}
			words("In the " + text_of("%.3g", ask.seconds / 60.0) + " minutes asked, too little to see: it goes by its own rate law.", INK, 13.0f, at, 1);
			said += "In the minutes asked, too little to see. ";
			break;
		}
		case predict::Kind::back: {
			title("It would go back");
			equation(r.reaction_equation);
			if (const page::Fact *f = fact("predict:k")) {
				row("K", words_piece(f->value + " at " + text_of("%.3g", ask.celsius) + " \xC2\xB0" "C"), f);
			}
			if (const page::Fact *f = fact("predict:q")) {
				row("Q", words_piece(f->value + " in the tube"), f);
			}
			words("It goes forward only while Q is under K; here Q is over it, so it goes back: nothing you would see.", INK, 13.0f, at, 1);
			said += "It goes forward only while Q is under K; here Q is over it, so it goes back. ";
			break;
		}
		case predict::Kind::refused:
			words("not worked out: " + r.why, DIM, 13.0f, at, 1);
			said += "not worked out: " + r.why;
			break;
		}
		if (any_grey) {
			words("grey: not yet met; press one to open its card, and then it is met", DIM, 12.0f, at, 1);
		}
		if (r.kind != predict::Kind::refused) {
			at += 4.0f;
			add(PagePart::Button, "page:predict:note", Rect{ x, at, 200.0f, ROW_H }, "write it in the notebook", INK, 12.0f, 1);
			at += ROW_H + 6.0f;
		}
	}
	if (phase == 3) { // the answer in words, for the tree (§13.18)
		add(PagePart::Words, "page:predict:result", Rect{ x, area, w, at - area }, {}, INK, 13.0f, 1);
	}
	k.pred_h = at - area;
	k.parts[box].r.h = at + 10.0f - top;
	y = at + 18.0f;
}

// ---- painted (after the page's own parts: its search over them)
auto Ui::Impl::pred_paint(const PageKept &k) -> void {
	const double now = a11y_clock;
	const float share = cards::share(pred_pick_from, pred_picking, pred_pick_since, now);
	if (pred_picking) {
		pred_rows_aim(false); // (the typing may have changed how many it holds)
	}
	if (share <= 0.0f || !k.pred_offered) {
		return;
	}
	const Rect box = pred_list_rect();
	rect_fill(box, faded(LIST_FILL, share));
	outline(box, faded(cards::ACCENT, share), 1);
	const Rect s = pred_search_rect();
	rect_fill(s, faded(rgba(24, 24, 24), share));
	outline(s, faded(GUIDE, share), 2);
	text_in(s.x + 8.0f, s.y + 19.0f, pred_query.empty() && !pred_picking ? std::string() : pred_query + "_", faded(INK, share), 14.0f, typeset::Face::Regular);
	if (pred_query.empty()) {
		text_in(s.x + 16.0f, s.y + 19.0f, "search what you have met", faded(DIM, share), 13.0f, typeset::Face::Regular);
	}
	const std::vector<std::string> choices = pred_shown();
	const chem::SpeciesTable &table = table_of(view.table);
	for (size_t i = 0; i < choices.size(); ++i) {
		const Rect r = pred_choice_rect(i);
		if (r.has(ref_ux(name_px), ref_uy(name_py))) { // (Stage 1649: the pointer is of the screen, the row of the host's design)
			rect_fill(r, faded(ROW_ON, share));
		}
		typeset::Run n;
		n.text = pred_name(choices[i]);
		n.face = typeset::Face::Bold;
		n.color = faded(cards::ACCENT, share);
		std::vector<typeset::Run> runs{ n };
		for (typeset::Run f : typeset::formula_runs(chem::written(table.species(table.find(choices[i])).formula), faded(cards::FORMULA, share), 1)) {
			f.glued = true;
			runs.push_back(f);
		}
		for (const typeset::Placed &q : typeset::lay(runs, r.x + 8.0f, r.y + 20.0f, 14.0f)) {
			if (!runs[q.run].text.empty()) {
				text_in(q.x, q.y, runs[q.run].text, runs[q.run].color, q.size, runs[q.run].face);
			}
		}
	}
	text_in(box.x + 10.0f, box.y + box.h - 8.0f, choices.empty() ? "none met matches: an ion, a gas or water is not offered" : "only substances met; an ion, a gas or water is not offered",
			faded(DIM, share), 11.0f, typeset::Face::Regular);
}

} // namespace lab
