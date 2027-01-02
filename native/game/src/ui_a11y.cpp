// Accessibility on the screen (Stage 262, GAME_SPEC §13.18; §18 D28; docs/TDD_262_ACCESSIBILITY.md): the element tree,
// made from the screen's own names (what Ui::locate finds), the rectangles they are found at and what is painted in
// them; each element's group the screen's region it lies in; an element under an open panel, or on a layer a press
// does not reach (the list over the lab, the closing question over everything), left out.
#include "lab/conditions.hpp"
#include "lab/label_types.hpp"
#include "lab/names.hpp"
#include "lab/about.hpp"
#include "lab/scan.hpp"
#include "lab/colour.hpp"
#include "lab/colour_names.hpp"
#include "lab/flame.hpp"
#include "chem/optics.hpp"
#include "lab/breath.hpp"
#include "ui_impl.hpp"

#include "lab/look_b.hpp"
#include "ui_kinds.hpp"

#include <algorithm>
#include <cstdio>
#include <limits>
#include <cmath>
#include <set>

namespace lab {

namespace {

bool starts(std::string_view s, std::string_view prefix) {
	return s.substr(0, prefix.size()) == prefix;
}

// the screen's layers, the top one taking every press
enum Layer : int { LabLayer = 0, ListLayer = 1, ReplayLayer = 2, QuestionLayer = 3, SideLayer = 4 };

Layer layer_of(std::string_view name) {
	if (name == "journal:keep" || name == "journal:discard" || name == "minimised:yes" || name == "minimised:no" || name == "minimised:never" || name == "spoilt:card" || name == "spoilt:again" || name == "spoilt:on") {
		return QuestionLayer;
	}
	if (starts(name, "side:")) {
		return SideLayer; // (Stage 250's two runs side by side: its transport takes every press while it is open)
	}
	if (name == "replay:play" || name == "replay:speed" || name == "replay:back" || name == "replay:track" || name == "replay:next") {
		return ReplayLayer;
	}
	if (name == "summary:more" || name == "summary:close" || name == "summary:card") {
		return LabLayer; // (Stage 1171) the card's; a section's own name is the list's
	}
	for (const char *p : { "summary:", "menu:", "experiment:", "experiments:", "trust:", "packs:", "models:", "settings:", "library:", "compare:", "replay:" }) { // (Stage 1207: models)
		if (starts(name, p)) {
			return ListLayer;
		}
	}
	return LabLayer;
}

// a name's role, by its family
a11y::Role role_of(std::string_view name) {
	using a11y::Role;
	if (name == "hand:plate") {
		return Role::Region; // (Stage 1808 A) the mouse outline: what the two buttons do
	}
	if (name == "hand:settings") {
		return Role::Button;
	}
	if (name == "slot-card:card") {
		return Role::Region; // (Stage 1773, the review) the second card: its title and layer, in words
	}
	if (starts(name, "slot-card:")) {
		return Role::Button; // a compound's row on it: pressed to open its page
	}
	if (starts(name, "goalplate:")) {
		return Role::Region; // (Stage 1850)
	}
	if (name == "puzzle:name") {
		return Role::Region; // (Stage 1859) read alone: the pointer on it grows it
	}
	if (starts(name, "goals:")) {
		return Role::Item; // (Stage 1513) a goal's chip: read, and pressed to open Storage at its slot
	}
	if (starts(name, "label:")) {
		if (name.ends_with(":edit") || name.ends_with(":remove") || name.ends_with(":counts") || name.ends_with(":progress")) {
			return Role::Button; // (Stage 1246) its ring's chips
		}
		return Role::Label; // (Stage 1245)
	}
	if (starts(name, "card:structure:") || starts(name, "page:structure:")) {
		return Role::Region; // (Stage 1423) a structure picture: looked at, not pressed
	}
	if (name == "hint:shown" || name == "given:text" || name == "walkthrough:text" || name == "summary:card" || name == "spoilt:card") {
		return Role::Region; // (Stage 1171) words to read
	}
	if (starts(name, "booknote:") || starts(name, "tab:") || (starts(name, "notebook:") && (name == "notebook:notes" || name == "notebook:calc" || name == "notebook:ref" || name == "notebook:plan" || name == "notebook:export"))) {
		return Role::Tab;
	}
	if (name.find('@') != std::string_view::npos || starts(name, "fill:") || starts(name, "speed:") || starts(name, "plunger:") || name == "replay:track" || name == "side:track") {
		return Role::Slider;
	}
	for (const char *f : { "search:", "compendium:search", "experiments:search", "packs:name", "author:name", "panel:amount", "notebook:write:", "notebook:calc:field:", "notebook:plan:target",
		     "notebook:plan:grams", "notebook:plan:purity", "library:filter", "settings:name", "edit:name", "edit:says", "edit:seconds", "edit:value", "volts:", "amps:" }) {
		if (starts(name, f)) {
			return Role::TextField;
		}
	}
	if (starts(name, "mixtures:") || starts(name, "met:")) {
		return Role::Row; // (Stage 1730) a named mixture met; (Stage 1873) a reaction met
	}
	if (name == "compendium:ptable") {
		return Role::Button; // (Stage 1581) the "periodic table" button atop the compounds' list
	}
	if (starts(name, "compendium:") && name.find(':', 11) == std::string_view::npos && name != "compendium:search") {
		return Role::Row; // (Stage 1277) a compendium's row
	}
	if (starts(name, "reference:")) { // (Stage 1486) a reference table's: "reference:<table>:<k>" a row, ":cite:<k>" its marker, ":why", and the open source box
		if (name == "reference:cite") {
			return Role::Region;
		}
		if (name.find(":swatch:") != std::string_view::npos) {
			return Role::Region; // (Stage 1546) a dye's colour at a strength: looked at, not pressed
		}
		const size_t colon = name.find(':', 10);
		const std::string_view tail = colon == std::string_view::npos ? std::string_view() : name.substr(colon + 1);
		if (!tail.empty() && std::all_of(tail.begin(), tail.end(), [](char c) { return c >= '0' && c <= '9'; })) {
			return Role::Row;
		}
		return Role::Button;
	}
	if (name == "ptable:compounds") {
		return Role::Button; // (Stage 1649) a host without the strip: the table's way back to the list
	}
	if (name == "ptable:lanthanides" || name == "ptable:actinides") {
		return Role::Region; // (Stage 1411, §13.33) group 3's place in periods 6 and 7: words to read
	}
	if (starts(name, "page:calc:") && !starts(name, "page:calc:note:")) {
		return Role::TextField; // (Stage 1295) a page's calculator's field
	}
	if (name == "page:predict:search") {
		return Role::TextField; // (Stage 1404) the calculator's search of what was met
	}
	if (name == "page:predict:result" || name == "page:predict:working") {
		return Role::Region; // (Stage 1404) its answer, in words
	}
	if (starts(name, "page:") && name != "page:back") { // (Stage 1295) the page itself ("page:<species>", "page:element:<symbol>"), its words
		const std::string_view rest = starts(name, "page:element:") || starts(name, "page:mixture:") ? name.substr(13) : starts(name, "page:reaction:") && name.size() > 14 && !(name[14] >= '0' && name[14] <= '9') ? name.substr(14) : name.substr(5); // (Stage 1873: a reaction's page, by its id; by a number, a row)
		if (rest.find(':') == std::string_view::npos) {
			return Role::Region;
		}
	}
	if (starts(name, "experiment:") || starts(name, "library:row:") || starts(name, "library:chapter:") || starts(name, "compare:row:") || starts(name, "slot:") ||
			starts(name, "notebook:reaction:") || starts(name, "notebook:metal:") || starts(name, "notebook:acid:") || (starts(name, "page:reaction:") && name.size() > 14 && name[14] >= '0' && name[14] <= '9')) { // (Stage 1173: the log's rows, the chart's; Stage 1368: the acids'; Stage 1488: a page's reactions seen)
		return Role::Row;
	}
	if (starts(name, "item:") || starts(name, "drawer:") || (starts(name, "tubing:") && name != "tubing:new" && name.find(":off") == std::string_view::npos)) {
		return Role::Item;
	}
	if (starts(name, "safety:")) { // (Stage 1220) the person's two bars: read, not pressed
		return Role::Region;
	}
	if (name == "cabinet" || name == "trash" || name == "outbox") { // (Stage 1120, Playtest q1013: the notebook and the notices are pressed: buttons)
		return Role::Region;
	}
	return Role::Button;
}

// (Stage 1486) a reference table's groups: its rows, its source markers
bool ref_group(std::string_view group) {
	for (const std::string_view table : reftab::TABLE_NAMES) {
		if (group.size() > table.size() && starts(group, table) && (group.substr(table.size()) == " rows" || group.substr(table.size()) == " sources")) {
			return true;
		}
	}
	return false;
}

// a name the tree leaves to another (where a press means what its own does): a region's scrolling, a valued name's
// other places, a journal's row by its journal (the library's row says it)
bool left_out(std::string_view name) {
	return name == "cabinet:scroll" || name == "experiments:scroll" || starts(name, "experiments:bar") || starts(name, "inner:") || starts(name, "square:") ||
			(starts(name, "replay:") && layer_of(name) == ListLayer);
}

// (Stage 278) whether a bench element is a control of the item `id`: its name's id (after its family, before an `@`, a
// `.` or a tube's `~`), or either end of a tube's
bool control_of(std::string_view name, std::string_view id) {
	const size_t colon = name.find(':');
	if (colon == std::string_view::npos || starts(name, "item:") || starts(name, "square:") || id.empty()) {
		return false;
	}
	if (starts(name, "sign:")) { // (Stage 1367) a vessel's reaction sign, "sign:<vessel>:<n>": after its own controls
		const std::string_view rest = name.substr(5);
		return rest.substr(0, rest.rfind(':')) == id;
	}
	std::string_view rest = name.substr(colon + 1);
	rest = rest.substr(0, rest.find('@'));
	while (!rest.empty()) {
		const size_t tilde = rest.find('~');
		std::string_view one = rest.substr(0, tilde);
		one = one.substr(0, one.find('.'));
		if (one == id) {
			return true;
		}
		rest = tilde == std::string_view::npos ? std::string_view() : rest.substr(tilde + 1);
	}
	return false;
}

} // namespace

auto Ui::Impl::a11y_layer() const -> int {
	if (!keep_question.empty() || mini_asking || spoil_shown() != nullptr) { // (Stage 1438: the spoilt bench's card too)
		return QuestionLayer;
	}
	if (side_by) {
		return SideLayer;
	}
	if (replaying) {
		return ReplayLayer;
	}
	return menu || shown_scene ? ListLayer : LabLayer;
}

// the screen's names: the lab's (names_now: what the recorder names) and the list's, its panels' and the library's
auto Ui::Impl::screen_names() const -> std::vector<std::string> {
	std::vector<std::string> out = names_now();
	const auto add = [&](std::string n) { out.push_back(std::move(n)); };
	if (!puzzles.empty()) {
		add("menu:puzzles"); // (Stage 1180)
		add("menu:list"); // (Stage 1865)
		add("menu:puzzles:order"); // (Stage 1435)
	}
	if (spoil_shown() != nullptr) {
		add("spoilt:card"); // (Stage 1438) its words
		add("spoilt:again"); // (Stage 1209)
		add("spoilt:on");
	}
	if (const Goal *again = sort_again_shown(); again != nullptr && !label_covered(Rect{ sort_again_rect(*again).cx(), sort_again_rect(*again).cy(), 1.0f, 1.0f })) { // (Stage 1882: not under a panel)
		add("sorted:again"); // (Stage 1825) a failed sorting goal's button
	}
	if (goal_strip_told()) { // (Stage 1513) the goal strip's chips, before the bench's labels
		if (!strip_title().empty()) {
			add("puzzle:name"); // (Stage 1859) the open puzzle's name, over them
		}
		for (const GoalChip &c : goal_chips) {
			add("goals:" + c.id);
		}
	}
	for (const GoalPlate &p : goal_plates()) {
		add("goalplate:" + p.g->id); // (Stage 1850) a goal that hangs on no vessel: its plate, told as its row is
	}
	if (hand_plate.w > 0.0f) { // (Stage 1808 A) the mouse outline, and its "settings"
		add("hand:plate");
		add("hand:settings");
	}
	if (slot_card.open && !slot_card.words.empty()) { // (Stage 1773, the review) the second card and a row for each of its compounds
		add("slot-card:card");
		for (size_t k = 0; k < slot_card.rows.size(); ++k) {
			add("slot-card:" + std::to_string(k));
		}
	}
	if (parts_card.open && !parts_card.words.empty()) { // (Stage 1812) the parts card and a row for each of its parts
		add("parts-card:card");
		for (size_t k = 0; k < parts_card.rows.size(); ++k) {
			add("parts-card:" + std::to_string(k));
		}
	}
	if (next_told()) {
		add("puzzle:next_solved"); // (Stage 1670) a solved puzzle's "next puzzle"
	}
	for (const HudLabel &l : hud_labels) { // (Stage 1245)
		add(l.name);
		if (const LabelRing *ring = open_ring(); ring != nullptr && ring->label == l.name) { // (Stage 1246)
			for (std::string &n : ring_names(l)) {
				add(std::move(n));
			}
		}
	}
	for (const char *n : { "menu:experiments", "menu:replays", "menu:packs", "menu:models", "menu:settings", "menu:author:new", "experiments:search", "journal:keep", "journal:discard", "minimised:yes", "minimised:no", "minimised:never",
		     "replay:play", "replay:speed", "replay:back", "replay:track", "replay:next", "side:play", "side:speed", "side:sync", "side:back", "side:track" }) {
		add(n);
	}
	for (std::string &n : help_names()) {
		add(std::move(n)); // (Stage 1171)
	}
	for (const int k : menu_shown) {
		const std::string &id = catalogue[static_cast<size_t>(k)].id;
		add("experiment:" + id);
		add("menu:author:" + id);
		add("trust:" + id);
	}
	if (menu && menu_packs) {
		for (const InspectWidget &w : packs_layout()) {
			if (!w.name.empty()) {
				add(w.name);
			}
		}
	}
	if (menu && menu_models) { // (Stage 1207)
		for (const InspectWidget &w : models_layout()) {
			if (!w.name.empty()) {
				add(w.name);
			}
		}
	}
	for (std::string &n : settings_names()) {
		add(std::move(n));
	}
	for (std::string &n : library_names()) {
		add(std::move(n));
	}
	for (const char *n : { "compare:back", "compare:watch:a", "compare:watch:b", "compare:side", "compare:x", "compare:y", "compare:clock", "compare:page:previous", "compare:page:next" }) {
		add(n);
	}
	for (int n = 0; n < COMPARE_ROWS; ++n) {
		add("compare:row:" + std::to_string(n));
	}
	return out;
}

// (Stage 685, GAME_SPEC §13.18) the tutorial's words as the tree's elements and the speech have them, and as its card is
// painted: the names it has now, what heads the card, the step's text (what happened, once it is over), the clock's line
auto Ui::Impl::tutor_names() const -> std::vector<std::string> {
	std::vector<std::string> out;
	if (!tutorial) {
		return out;
	}
	const TutorialView &t = tutorial->view();
	out.emplace_back("tutorial:card");
	if (t.state == TutorialView::Running) {
		if (!t.why.empty()) {
			out.emplace_back("tutorial:why");
		}
		out.emplace_back("tutorial:clock");
	}
	for (size_t k = 0; t.state != TutorialView::Failed && k < t.checks.size(); ++k) {
		out.push_back("tutorial:check:" + std::to_string(k));
	}
	return out;
}

auto Ui::Impl::tutor_heading() const -> std::string {
	const TutorialView &t = tutorial->view();
	return t.state == TutorialView::Failed   ? "This run cannot be completed"
			: t.state == TutorialView::Complete ? "Tutorial complete"
												 : "Step " + std::to_string(t.step + 1) + " of " + std::to_string(t.steps) + ": " + t.title;
}

auto Ui::Impl::tutor_text() const -> std::string {
	const TutorialView &t = tutorial->view();
	if (t.state != TutorialView::Complete) {
		return t.state == TutorialView::Failed ? t.failure : t.text;
	}
	std::string s;
	for (const std::string &r : t.results) {
		s += (s.empty() ? "" : "; ") + r;
	}
	return s;
}

auto Ui::Impl::tutor_clock() const -> std::string {
	return !strictly() ? (paused ? "Free: the clock is yours, and paused." : "Free: the clock is yours.")
			: !tutorial->waiting() ? "The clock waits for you."
			: paused               ? "The clock is paused: press play, or a speed."
								   : "The clock runs: 60x or 600x hurries it.";
}

// (Stage 685) the step said once as it comes, whoever's gesture passed the step before it: after what the focus has just said
auto Ui::Impl::say_step() -> void {
	if (!tutorial || a11y_layer() != LabLayer) {
		return; // (under the list or a replay: said once the lab is back)
	}
	const std::string heading = tutor_heading(), said = tutorial->title() + "\n" + heading;
	if (said == step_said) {
		return;
	}
	step_said = said;
	const std::string words = tutor_text();
	spoken += (spoken.empty() ? "" : ". ") + heading + (words.empty() ? "" : ". " + words);
}

// the screen's regions, in the order an element is given to one: an open panel's first (what it covers is left out)
auto Ui::Impl::a11y_regions() const -> std::vector<std::pair<std::string, Rect>> {
	std::vector<std::pair<std::string, Rect>> out;
	if (draft.edit != Draft::None) {
		out.emplace_back("editor", EDITOR);
	}
	if (const std::vector<HelpPart> help = help_layout(); !help.empty()) {
		out.emplace_back("puzzle help", help.front().at); // (Stage 1171)
		if (help.size() > 2 && help[1].name == "booknote:help") {
			out.emplace_back("puzzle help", help[1].at); // (Stage 1941) its button, apart from its card
		}
	}
	if (next_told()) {
		out.emplace_back("next puzzle button", next_rect()); // (Stage 1670) what lies under it is covered, as under the help card
	}
	if (panel) { // (Stage 738: its header and its chips, in a ring about the element, not the element)
		const ChipRing ring = chip_ring();
		out.emplace_back("panel", ring.head);
		for (const auto &[name, r] : ring.chips) {
			out.emplace_back("panel", r);
		}
	}
	if (notebook_open) {
		out.emplace_back("notebook", NOTEBOOK);
	}
	if (tab_live()) {
		out.emplace_back("reference tab", tab_rect()); // (Stage 1649) the screen's right-edge tab, over the room
	}
	if (scanning() >= 0) { // (Stage 546)
		out.emplace_back("scan", SCAN);
	}
	if (notices_open) {
		out.emplace_back("notices", NOTICES);
	}
	if (debug_shown()) {
		out.emplace_back("debug", DEBUG);
	}
	if (drawer_shown(Drawer::Menu)) {
		out.emplace_back("menu", panel_open(Drawer::Menu)); // (Stage 779, Playtest's word on 1151) the clock's menu, while open
	}
	return out;
}

// (Stage 1151) the open panel that lies over a thing of the room whose middle is at (x, y) on the screen; "" where none
// does. The bench's grid stays (the squares beside the panel are pressed), and what is in hand is over the panels
auto Ui::Impl::covered_by(std::string_view name, float x, float y) const -> std::string {
	if (!room_name(name) || name == "square:" || (carrying && drag >= 0 && name == "item:" + id(drag))) {
		return {};
	}
	for (const auto &[region, at] : a11y_regions()) {
		if (region != "panel" && at.has(x, y)) { // (the pour's chips stand about the thing they are of)
			return region;
		}
	}
	return {};
}

// (Stage 1231, D28) the bars of a pour by hand, while they are painted: what is in each, its liquids' boundaries, the
// target, and its scale (what its foot and its top read), so that a pointer's height on it can be reckoned
auto Ui::Impl::bars_told(std::vector<a11y::Element> &out) const -> void {
	const auto tell = [&](const char *name, const char *label, const std::optional<Bar> &bar, const BarSaid &said) {
		if (!bar) {
			return;
		}
		a11y::Element e;
		e.name = name;
		e.role = a11y::Role::Region;
		e.group = "pour";
		e.label = label + plain_name(bar->item);
		// (the part of it on the screen, and what its two ends read: a bar may run past the screen's foot)
		const Rect r = bar->box();
		const float top = std::clamp(r.y, 0.0f, 1080.0f), foot = std::clamp(r.y + r.h, 0.0f, 1080.0f);
		e.x = r.x;
		e.y = top;
		e.w = r.w;
		e.h = foot - top;
		e.value = text_of("%.0f mL in it", said.held);
		for (const double at : said.bounds) {
			e.value += text_of("; a boundary at %.0f mL", at);
		}
		// (Stage 1862) which liquid is which: each layer's title as its card has it, from the top; none where the bench keeps what it holds
		const ItemView &v = view.items[static_cast<size_t>(bar->item)];
		if (v.layers.size() > 1 && !view.instruments && !(view.secret && view.limits.hides(v.id, "contents"))) {
			for (size_t k = 0; k < v.layers.size(); ++k) {
				e.value += (k == 0 ? "; from the top: " : ", then ") + layer_title_of(v, static_cast<int>(k)).words();
			}
		}
		e.value += "; " + said.target + text_of("; its foot %.0f mL, its top %.0f mL", std::max(0.0, bar->ml_at(foot)) * bar->scale, bar->ml_at(top) * bar->scale);
		out.push_back(std::move(e));
	};
	tell(tap_fill >= 0 ? "bar:tap" : "bar:pour", tap_fill >= 0 ? "fill bar, " : "pour bar, ", pour_bar(), pour_said); // (Stage 1398: a tap's)
	tell("bar:into", "target bar, ", into_bar(), into_said);
	if (const std::optional<Bar> stand = tap_fill < 0 && stand_vessel >= 0 ? tap_bar() : std::nullopt) {
		// (Stage 1400, Screen's) a standing vessel's fill bar: a slider of its square, its value the line
		a11y::Element e;
		e.name = "fill:" + id(stand_vessel);
		e.role = a11y::Role::Slider;
		e.group = "bench";
		e.label = "fill from the tap, " + plain_name(stand_vessel);
		const Rect r = stand->box();
		e.x = r.x;
		e.y = r.y;
		e.w = r.w;
		e.h = r.h;
		const double in = view.items[static_cast<size_t>(stand_vessel)].held_ml() * stand->scale;
		e.value = stand_running ? text_of("%.0f mL in it; filling to %.0f mL: Enter stops it", in, stand_to * stand->scale) : text_of("%.0f mL in it; to be held: %.0f mL", in, bar_ml * stand->scale);
		out.push_back(std::move(e));
	}
}

auto Ui::Impl::a11y_group(std::string_view name, const Rect &r) const -> std::string {
	if (layer_of(name) == ListLayer) {
		if (starts(name, "experiment:") || (starts(name, "menu:author:") && name != "menu:author:new") || starts(name, "trust:")) {
			return "list rows";
		}
		if (starts(name, "library:row:") || starts(name, "library:chapter") || starts(name, "library:compare:")) {
			return "library rows";
		}
		if (starts(name, "compare:row:")) {
			return "comparison rows";
		}
		return starts(name, "packs:") ? "packs" : starts(name, "models:") ? "models" : starts(name, "settings:") ? "settings" : "list"; // (Stage 1207: models)
	}
	if (layer_of(name) != LabLayer && name != "menu:experiments") { // (Stage 779: the experiments' button in the clock's menu, the bench's layer's)
		return layer_of(name) == ReplayLayer ? "replay" : layer_of(name) == SideLayer ? "side by side" : "question";
	}
	if (starts(name, "sign:")) {
		return "bench"; // (Stage 1367, §13.24) a vessel's reaction sign: Tab comes to it after its vessel's controls
	}
	if (starts(name, "name:") || starts(name, "element:") || starts(name, "mixture:") || starts(name, "card:")) {
		return "names"; // (Stage 1254, §13.26) the names on the screen, one stop of Tab, the arrows between them
	}
	if (starts(name, "page:")) {
		return "page"; // (Stage 1295, §13.28) a page's parts: one stop of Tab, the arrows between them, scrolling it at its edge
	}
	if (role_of(name) == a11y::Role::Row && starts(name, "compendium:")) {
		return "compendium rows"; // (Stage 1277, §13.27) its rows: one stop of Tab, the arrows between them
	}
	if (starts(name, "met:")) {
		return "reactions met rows"; // (Stage 1873)
	}
	if (starts(name, "mixtures:")) {
		return "mixtures rows"; // (Stage 1730)
	}
	if (starts(name, "tables:")) {
		return "reference tab"; // (Stage 1712) the tables tab's buttons, with its handle
	}
	if (name == "booknote:help") {
		return "booknotes"; // (Stage 1382) the puzzle help card's tab, a booknote of its own
	}
	if (starts(name, "reference:") && name != "reference:cite") { // (Stage 1486) a table's rows, one stop of Tab, the arrows between them; its markers, another
		const size_t colon = name.find(':', 10);
		const std::string table(name.substr(10, colon == std::string_view::npos ? std::string_view::npos : colon - 10));
		return role_of(name) == a11y::Role::Row ? table + " rows" : name.find(":cite:") != std::string_view::npos ? table + " sources" : "reference";
	}
	if (starts(name, "ptable:")) {
		return "periodic table"; // (Stage 1411, §13.33) its slots: one stop of Tab, the arrows slot to slot
	}
	const float x = r.cx(), y = r.cy();
	for (const auto &[region, at] : a11y_regions()) {
		if (at.has(x, y)) {
			return region;
		}
	}
	if (starts(name, "goalplate:")) {
		return "goals"; // (Stage 1850)
	}
	if (starts(name, "goals:") || name == "puzzle:name") {
		return "goals"; // (Stage 1513) the goal strip, in the room's top-left corner
	}
	if (starts(name, "booknote:")) {
		return "booknotes"; // (Stage 679) on the screen's edges, the panels' tabs
	}
	if (y < CABINET.y || drawer_in(x) == Drawer::Menu) {
		return "top"; // (Stage 779: the bar's controls, in the clock's menu)
	}
	if (starts(name, "tab:") || starts(name, "search:supplies")) {
		return "cabinet tabs";
	}
	if (starts(name, "view:") || starts(name, "shadow:")) {
		return "view"; // (Stage 290) the view's buttons, in its corner: stops of their own, not the bench's grid; (Stage 300) a pair's toggle in the other
	}
	if (tutorial && TUTOR.has(x, y)) {
		return "tutorial";
	}
	const auto in_room = [&](const Rect &room) { return on_screen(room).has(x, y); }; // (Stage 290: the panels as they are)
	if (READOUT.has(x, y)) {
		return "readout";
	}
	if (in_room(CABINET)) {
		return "cabinet";
	}
	if (in_room(OUTBOX)) {
		return "storage";
	}
	Rect shown = on_view(BENCH);
	return clip_to_view(shown) && shown.has(x, y) ? "bench" : "screen"; // (Stage 290: as the view shows it)
}

// whether an element of a group is a grid's (one stop of Tab, the arrows within it)
bool Ui::Impl::a11y_grid(std::string_view group) {
	return group == "bench" || group == "cabinet" || group == "storage" || group == "list rows" || group == "library rows" || group == "comparison rows" ||
			group == "cabinet tabs" || group == "names" || group == "compendium rows" || group == "page" || group == "periodic table" || ref_group(group);
}

auto Ui::Impl::elements_now(const DrawList &drawn) const -> std::vector<a11y::Element> {
	// (Stage 1349) the vessel the hand is over while it carries something (on the bench, never what it carries)
	// (Stage 1349) what the hand is over while it carries something; (Stage 1371) or with nothing in it, whatever is chosen
	const int pointed_at = carrying && drag >= 0 ? item_at(px, py, drag, true) : hover;
	std::vector<a11y::Element> out;
	std::set<std::string> seen;
	const int layer = a11y_layer();
	const std::vector<std::pair<std::string, Rect>> regions = a11y_regions();
	// the text drawn within a rectangle (a button's label; Text's anchor its baseline's start)
	const auto drawn_in = [&](const Rect &r) {
		std::string s;
		for (size_t k = 0; k < drawn.commands.size(); ++k) {
			const DrawCommand &c = drawn.commands[k];
			if (k >= tags.from && k < tags.to) {
				continue; // (Stage 1792: the standing tags are told as their own words, never as a name of what they stand over)
			}
			if (c.type != DrawCommand::Text || !(c.x >= r.x - 1 && c.x <= r.x + r.w && c.y - 0.3f * c.h >= r.y - 1 && c.y - 0.3f * c.h <= r.y + r.h + 1)) {
				continue;
			}
			const std::string t(drawn.text.data() + c.first, static_cast<size_t>(c.count));
			if (!t.empty()) {
				s += s.empty() ? t : " " + t;
			}
			if (s.size() > 120) {
				break;
			}
		}
		return s;
	};
	// (Stage 273) an item's headline: the line the readout draws under its title ("flask (vessel, bench)"), as shown;
	// (Stage 686) past the item's own controls, which stand between ("stir", "tap"; `readings_y`), and with its label, where it has one
	// ("\"sodium hydroxide, 0.100 M\"; thermometer 20.1 C, ...")
	// (Stage 1163) a line of the label, or of the name made of what the thing holds, over as many lines as it takes: put to LABEL
	const auto labelled = [](const ItemView &v, const std::string &line, std::string &label) {
		if (label.empty() ? line.front() != '"' || (v.label.empty() && made_label(v).empty()) : label.size() >= 2 && label.back() == '"') {
			return false;
		}
		label += (label.empty() ? "" : " ") + line;
		return true;
	};
	const auto headline = [&](const ItemView &v) {
		const std::string title = v.id + " (";
		bool after = false;
		std::string label;
		const DrawCommand *button = nullptr; // the last button painted: its words follow it
		for (const DrawCommand &c : drawn.commands) {
			if (c.x < READOUT.x || c.x >= READOUT.x + READOUT.w || c.y < READOUT.y) {
				continue;
			}
			if (c.type == DrawCommand::Rect && (c.color == BUTTON || c.color == BUTTON_ON)) {
				button = &c;
			}
			if (c.type != DrawCommand::Text || (button != nullptr && c.x >= button->x && c.x <= button->x + button->w && c.y >= button->y && c.y <= button->y + button->h)) {
				continue;
			}
			const std::string t(drawn.text.data() + c.first, static_cast<size_t>(c.count));
			if (after && !t.empty() && c.y >= readings_y) {
				if (labelled(v, t, label)) {
					continue;
				}
				return label.empty() ? t : label + "; " + t;
			}
			after = after || t.rfind(title, 0) == 0;
		}
		return label;
	};
	const auto painted_on = [&](const Rect &r) {
		for (const DrawCommand &c : drawn.commands) {
			if (c.type == DrawCommand::Rect && (c.color == BUTTON_ON || c.color == look_b::HEADING) && std::abs(c.x - r.x) < 1 && std::abs(c.y - r.y) < 1 && std::abs(c.w - r.w) < 1 && std::abs(c.h - r.h) < 1) {
				return true;
			}
		}
		return false;
	};
	const std::vector<HelpPart> help = help_layout();
	const std::vector<ListRow> listed = list_rows(); // (Stage 1173)
	for (const std::string &name : screen_names()) {
		if (left_out(name) || !seen.insert(name).second) {
			continue;
		}
		const Layer of = layer_of(name);
		if (!(of == layer || (name == "menu:experiments" && layer == LabLayer))) {
			continue; // (a layer under the top one: a press there is the top one's)
		}
		float lx = 0.0f, ly = 0.0f;
		Rect a{};
		if (!locate_area(name, lx, ly, &a) || !std::isfinite(lx) || !std::isfinite(ly)) {
			continue; // (not on the screen: a screen's place of an item not set out)
		}
		if (!(a.w > 0.0f && a.h > 0.0f)) {
			a = Rect{ lx - 12, ly - 12, 24, 24 }; // (a point's: what a press there means, about it)
		}
		Rect r = a;
		if (room_name(name)) {
			r = on_screen(a); // (Stage 290: a panel's as it is)
			if (in_view(a.cx(), a.cy()) && !in_view(r.cx(), r.cy())) {
				continue; // (Stage 290) the bench's, past the view: not on the screen, as a list's row scrolled away
			}
		}
		a11y::Element e;
		e.name = name;
		e.role = role_of(name);
		e.group = a11y_group(name, r);
		const bool chip = starts(name, "label:") && ring_chip(name).has_value();
		if (chip) { // (Stage 1246) a chip of the focused label's ring
			const HudLabel &l = *hud_label(open_ring()->label);
			const std::string action = name.substr(name.rfind(':') + 1);
			e.group = "bench";
			e.label = ring_words(l, action);
			e.value = ring_value(l, action);
		} else if (starts(name, "label:")) { // (Stage 1245) in its vessel's group, its words its type's
			const HudLabel &l = *hud_label(name);
			e.group = carrying && drag >= 0 && l.item == id(drag) ? "hand" : "bench";
			e.label = a11y::words_of(l.item) + " label";
			e.value = labels::spoken(labels::TYPES[static_cast<size_t>(l.type)], l.text, l.met);
			if (l.answered) { // (Stage 1246) a solved bench's mystery: its answer
				e.value = l.judged ? "guess: \"" + l.text + "\"; it held " + l.held : std::string("guess, ") + (l.right ? "right" : "wrong") + ": \"" + l.text + "\"" + (l.right ? std::string() : "; it held " + l.held);
			}
		}
		if (!covered_by(name, r.cx(), r.cy()).empty()) {
			continue; // (under an open panel)
		}
		e.x = r.x;
		e.y = r.y;
		e.w = r.w;
		e.h = r.h;
		if (starts(name, "item:")) {
			const int i = item_index(name.substr(5));
			const ItemView &v = view.items[static_cast<size_t>(i)];
			// (Stage 688) a vessel's glassware, as its shape says it to who sees it: "buffer, volumetric flask"
			const std::string key = about::key_of(v), made = key.substr(key.find(':') + 1);
			e.label = a11y::words_of(v.id) + (made == v.id ? std::string() : ", " + a11y::words_of(made));
			e.state |= (carrying && drag == i) ? a11y::Held : 0u;
			if ((e.state & a11y::Held) != 0) {
				e.group = "hand"; // (what the hand carries goes where the focus goes: in no group, no stop of Tab's or the arrows')
			}
			// (Stage 273) what the readout's first line under its title says, where it shows this item; (Stage 679) a
			// vessel's through the one door, what may be told of it (`told_of`), with its label first
			// (Stage 1349, Playtest round 2) and what the hand is over while it carries something: told as with an empty
			// hand (the readout tells what is carried; the hand chooses where it goes)
			// (Stage 1371, Playtest) and what the hand points at while another is chosen (the readout tells the one chosen)
			if (std::vector<Told> told; (told_shown == i || i == pointed_at) && told_of(i, told)) {
				std::string label;
				for (const Told &t : told) {
					if (t.spectrum || t.text.empty()) {
						continue;
					}
					if (labelled(v, t.text, label)) {
						continue;
					}
					if (starts(t.text, "your label: ")) {
						label += (label.empty() ? "" : "; ") + t.text; // (Stage 1170) with its labels, before its readings
						continue;
					}
					e.value = label.empty() ? t.text : label + "; " + t.text;
					break;
				}
				if (e.value.empty()) {
					e.value = label;
				}
			} else {
				e.value = headline(v);
			}
			if (const auto st = tags.of.find(v.id); st != tags.of.end() && st->second.share > 0.0f && glass_of(v) != nullptr) {
				// (Stage 1792) the title and the readings that stand over the vessel (Stage 1773: the title the card stood above it with)
				if (const std::string title = vessel_title(v, true).words(); !title.empty() && e.value.find(title) == std::string::npos) {
					e.value += (e.value.empty() ? "" : "; ") + title;
				}
				if (!st->second.words.empty()) {
					e.value += (e.value.empty() ? "" : "; ") + st->second.words;
				}
			}
			if (const auto ht = tags.of.find(v.id); ht != tags.of.end() && ht->second.hot > 0.5f) {
				e.value += (e.value.empty() ? "" : "; ") + std::string(HOT_WORDS); // (Stage 1888)
			}
			if (const auto bt = bar_told.find(i); bt != bar_told.end() && !bt->second.empty()) {
				e.value += (e.value.empty() ? "" : "; ") + bt->second; // (Stage 1798) what its hover bar writes beside its layers
			}
			if (chosen(i) && v.kind != "burner" && !bare_kind(v.kind) && (v.place == "on" || v.place == "under" || v.place == "bench" || v.place == "in")) {
				// (Stage 779) its temperature, as its name's label on the bench writes it while it is chosen (`paint_item`)
				e.value += (e.value.empty() ? "" : "; ") + text_of("%.0f C", v.celsius);
			}
			if (v.kind == "burner" && v.flame_shows() && !v.flame_load.empty()) {
				// (Stage 1047, Playtest: a flame test can't be done by who reads the screen) the colour its metals give its
				// flame, named from their glow (as drawn, Stage 82) as a light is (Stage 1152)
				const std::array<double, flame::NM> g = flame::glow(v.flame_load, v.flame_c + 273.15);
				chem::optics::Spectrum s{};
				std::copy(g.begin(), g.end(), s.begin());
				const chem::optics::Xyz xyz = chem::optics::colour_emitted(s);
				if (xyz.y > 0.0) {
					e.value += (e.value.empty() ? "" : "; ") + std::string("its flame coloured ") + light_name(xyz);
				}
			}
			if (const std::string colour = colour_said(i); !colour.empty() && colour_reader.ever) {
				e.value += (e.value.empty() ? "colour: " : "; colour: ") + colour; // (its colour as drawn, once read)
				if (!v.spectrum.empty() && !lab_view.secret) { // (Stage 1170)
					e.value += "; " + peak_words(v.peak_nm, v.peak_a); // (Stage 288) and what its liquid absorbs
				}
			}
			for (const Goal &g : view.goals) { // (Stage 1825) a sorting goal's word on it, as its tick, its cross or its words say it
				if (const GoalSort &s = g.sort; lost_shown() && s.judged && std::find(s.in.begin(), s.in.end(), v.id) != s.in.end()) {
					e.value += (e.value.empty() ? "" : "; ") + std::string(s.fits(v.id) ? "right" : std::find(s.few.begin(), s.few.end(), v.id) != s.few.end() ? "wrong: too little left" : "wrong");
				} else if (std::find(s.low.begin(), s.low.end(), v.id) != s.low.end() && !s.judged) {
					e.value += (e.value.empty() ? "" : "; ") + std::string(SORT_LOW);
				}
			}
			if (v.kind == "mark") { // (Stage 1559) a mark: its letter, and what stands on it
				e.label = "mark " + v.label;
				e.value = "nothing stands on it";
				const bool sorts = std::any_of(view.goals.begin(), view.goals.end(), [&](const Goal &g) { return g.sort.place == v.id; }); // (Stage 1837) a sorting goal's, by the middle
				for (const ItemView &x : view.items) {
					if (x.kind != "mark" && x.place == "bench" && !x.in_hand && x.col >= 0 && (sorts ? middle_in(x.col, x.row, x.w, x.h, v.col, v.row, v.w, v.h) : v.w > 1 || v.h > 1 ? x.col >= v.col && x.row >= v.row && x.col + x.w <= v.col + v.w && x.row + x.h <= v.row + v.h : stands_on_square(x.col, x.row, x.w, x.h, v.col, v.row)) /* (Stage 1799) a rectangle holds it whole */) {
						e.value = "on it: " + a11y::words_of(x.id);
					}
				}
			}
		} else if (const HudLabel *lost_label = starts(name, "label:") ? hud_label(name) : nullptr; lost_label != nullptr && lost_label->lost) {
			// (Stage 1644, inbox q1793) a lost goal's label: its state and the lab's own reason, heard WITH the goal and
			// not as a node of its own (Element has no description: its value carries both, in reading order)
			e.label = lost_label->text;
			e.value = "lost" + (lost_label->lost_says.empty() ? std::string() : ". " + lost_label->lost_says);
		} else if (Rect plate_at; const Goal *plate_goal = starts(name, "goalplate:") ? goal_plate_of(name, plate_at) : nullptr) {
			e.label = plate_goal->label.empty() ? plate_goal->name : plate_goal->label; // (Stage 1850)
			e.value = goal_state(*plate_goal);
		} else if (Rect chip_at; const Goal *strip_goal = starts(name, "goals:") ? goal_chip_of(name, chip_at) : nullptr) {
			e.label = strip_goal->label.empty() || strip_goal->label == strip_goal->name ? strip_goal->name : strip_goal->name + ": " + strip_goal->label; // (Stage 1722: the row's own words too) (Stage 1513) a goal's chip: its whole name, its state (as its target, not its eased fill)
			e.value = goal_state(*strip_goal);
			if (const std::string words = goal_row_words(*strip_goal), own = goal_words(*strip_goal); words.size() > own.size()) { // (Stage 1854) "met; so far 67 mL"
				e.value += "; so far" + words.substr(own.size() + 1);
			}
			if (const int part = goal_part(*strip_goal); part >= 0) { // (Stage 1814) and the part furthest from met, as its under line says it
				const GoalTerm &t = strip_goal->terms[static_cast<std::size_t>(part)];
				e.value += "; furthest from met: " + part_name(t) + part_words(*strip_goal, t);
			}
			// (Stage 1644, inbox q1793) a lost goal's reason belongs TO THE CHIP and not to a node of its own, so that it
			// is heard where the goal is heard, as it is drawn where the goal is drawn (Element has no description of its
			// own: its value carries both, in the order they are read)
			if (strip_goal->lost && !strip_goal->lost_says.empty() && !goal_lost_line().empty()) {
				e.value += ". " + strip_goal->lost_says;
			}
		} else if (name == "hand:plate") {
			e.label = "the mouse: left button, right button";
		} else if (name == "hand:settings") {
			e.label = "settings";
		} else if (name == "slot-card:card") {
			e.label = "the layer's card";
			e.value = slot_card.words;
		} else if (name == "parts-card:card") {
			e.label = "every part of the vessel's contents";
			e.value = parts_card.words;
		} else if (starts(name, "parts-card:")) {
			const size_t k = static_cast<size_t>(std::atoi(std::string(name.substr(11)).c_str()));
			e.label = k < parts_card.row_words.size() ? parts_card.row_words[k] : std::string(name);
			e.value = "opens its page";
		} else if (starts(name, "slot-card:")) {
			const size_t k = static_cast<size_t>(std::atoi(std::string(name.substr(10)).c_str()));
			e.label = k < slot_card.row_words.size() ? slot_card.row_words[k] : std::string(name);
			e.value = "opens its page";
		} else if (name == "puzzle:name") {
			e.label = strip_title();
			e.value = "of the section " + strip_section();
		} else if (name == "puzzle:next_solved") {
			e.label = next_label(); // (Stage 1670) what the press does, in words
			const int after = puzzle_beside(shown_k, 1);
			e.value = after < 0 ? "opens the puzzles' list: this is the last puzzle" : "opens " + catalogue[static_cast<size_t>(after)].title;
		} else if (name == "notebook:close") {
			e.label = "close"; // (Stage 1173) its "×" said in words
		} else if (starts(name, "notebook:tab:")) {
			e.label = std::string(name.substr(13)); // (Stage 1368) a tab by its whole word, as its short one is drawn ("log": reactions)
		} else if (e.role != a11y::Role::Region && !starts(name, "label:")) {
			e.label = drawn_in(r);
			if (e.label.empty() && (starts(name, "drawer:") || name == "tubing:new")) {
				e.label = drawn_in(Rect{ r.x, r.y + r.h, r.w, 20.0f }); // (Stage 1338, Playtest) a cabinet's part: named under its box, as painted
			}
		}
		if (starts(name, "relabel:") && relabel_of == name.substr(8)) { // (Stage 1170) being typed: a field
			e.role = a11y::Role::TextField;
			e.label = "your label";
			e.value = relabel_text;
		}
		if (starts(name, "clip:") || starts(name, "jack:")) {
			// (Stage 1120, Playtest q1013: a lead in the hand or laid was only drawn, and the jacks had no name) a clip by its
			// electrode, a jack by its instrument and its name as the instrument reads it ("a" its mA), each valued by the
			// lead on it, or a lead begun there and in the hand
			const std::string end = name.substr(5);
			const auto said = [](const std::string &at) { // a lead's end in words: "meter.a" the meter's mA jack, "zinc" the zinc's clip
				const size_t d = at.rfind('.');
				const std::string j = d == std::string::npos ? std::string() : at.substr(d + 1);
				return d == std::string::npos ? "the " + at + "'s clip" : at.substr(0, d) + "'s " + (j == "a" ? std::string("mA") : j) + " jack";
			};
			e.label = said(end);
			std::string led;
			for (const auto &[one, two] : view.leads) {
				const std::string other = one == end ? two : two == end ? one : std::string();
				led += other.empty() ? std::string() : (led.empty() ? "led to " : ", ") + said(other);
			}
			e.value = lead_from == end ? "a lead begun here, in the hand: click an electrode's clip or a jack to lay it" : led;
			if (!lead_from.empty() && lead_from != end) {
				e.value += (e.value.empty() ? "" : "; ") + std::string("a lead in the hand from ") + said(lead_from) + ": click to lay it here";
			}
		}
		if (starts(name, "record:")) {
			// (Stage 1120, Playtest h3: a readout's row drawn over "+ T" was told as its words) a record button by its own word
			const size_t colon = name.rfind(':');
			e.label = record_name(name.substr(colon + 1));
		}
		if (starts(name, "port:") || starts(name, "sense:")) {
			// (Stage 1120, Playtest q1013: a monitor's two ends had no name) its signal's port, dragged to what shows it, and its
			// sensor, dragged to what it senses
			e.label = starts(name, "port:") ? name.substr(5) + "'s signal port: drag it to what shows its signal" : name.substr(6) + "'s sensor: drag it to what it senses";
		}
		if (starts(name, "report:") && tutorial) {
			// (Stage 1120, Playtest q991: a report can't be filled in without seeing it) a field told by its question and
			// unit, its value what is typed and what its check says; a choice by its question too; the check button by
			// what the report asks
			const std::vector<TutorialReport> &items = tutorial->report();
			const std::string rest = name.substr(7);
			if (rest == "check") {
				e.value = "Your report: type or choose each result, then check it";
			} else if (const size_t k = static_cast<size_t>(std::atoi(rest.c_str())); k < items.size()) {
				const TutorialReport &q = items[k];
				if (const size_t colon = rest.find(':'); colon != std::string::npos) {
					e.label = q.label + ": " + e.label;
				} else {
					e.label = q.label + (q.unit.empty() ? std::string() : ", in " + q.unit);
					e.role = q.choices.empty() ? a11y::Role::TextField : e.role;
					e.value = k < answers.size() && q.choices.empty() ? answers[k] : std::string();
					for (size_t i = 0; i < q.choices.size(); ++i) {
						e.value += picked(k, i) ? (e.value.empty() ? "chosen: " : ", ") + q.choices[i].label : std::string(); // (its chips)
					}
				}
				if (const std::string says = report_says(k); !says.empty() && rest.find(':') == std::string::npos) {
					e.value += (e.value.empty() ? "" : "; ") + says;
				}
			}
		}
		if (const Goal *g = name == "spoilt:card" ? spoil_shown() : nullptr; g != nullptr) { // (Stage 1438) as painted (paint_spoilt)
			e.label = "The bench is spoilt";
			e.value = g->name + ". Hint: " + g->hint;
		}
		if (e.label.empty()) {
			e.label = a11y::words_of(name);
		}
		if (Rect track; e.role == a11y::Role::Slider && !starts(name, "speed:")) {
			double share = 0.0, stop = 0.0;
			e.value = slider_at(name, track, share, stop) ? slider_said(name, share) : std::string(); // (Stage 273) its setting
		}
		if (starts(name, "button:")) { // (Stage 613) a safety burner's button: what holds its valve; its gas unburnt, a warning
			if (const int i = item_index(name.substr(7)); i >= 0) {
				const ItemView &v = view.items[static_cast<size_t>(i)];
				e.value = v.button_held && v.blown_out ? "unlit: its gas goes unburnt into the room; light it, or press to let go"
					: v.button_held && v.safety_holds ? "its thermocouple holds its valve too: press to let go"
					: v.button_held                  ? "its gas flows to its flame; press to let go"
					: v.safety_holds                 ? "its thermocouple holds its valve"
													 : "its gas's valve shut: press to hold";
			}
		}
		if (cards::Content content; (starts(name, "name:") || starts(name, "element:") || starts(name, "mixture:")) && cards::content_of(name, table_of(view.table), content)) {
			e.label = content.label; // (Stage 1254, §13.26) a name, told with its card's facts; pinned, on
			e.value = content.said;
			for (const NameCard &c : name_cards) {
				e.state |= c.open && c.pinned && c.name == name ? a11y::On : 0u;
			}
		}
		if (starts(name, "card:structure:") || starts(name, "page:structure:")) { // (Stage 1423) a structure picture, by its substance's name
			cards::Content content;
			const std::string species = name.substr(name.find(':', 5) + 1);
			const bool known = cards::content_of("name:" + species, table_of(view.table), content);
			e.label = "structure of " + (known ? content.scientific : a11y::words_of(species));
			const std::string::size_type made = content.said.find("; made of");
			e.value = known ? content.said.substr(0, made) : std::string(); // (its names and formula, as its card says them)
		}
		if (cards::Content content; starts(name, "sign:") && card_content(name, content)) {
			e.label = content.label; // (Stage 1367, §13.24) a sign: its equation as written (hidden products not named), its heat
			e.value = content.said;
			for (const NameCard &c : name_cards) {
				e.state |= c.open && c.pinned && c.name == name ? a11y::On : 0u;
			}
		}
		if (starts(name, "page:source:")) { // (Stage 1295) a fact's source marker: its sources in words, whether its box is open or not
			e.label = "source";
			e.value = page_cite_text(name.substr(12));
			e.state |= page_cite_open && "page:source:" + page_cite == name ? a11y::On : 0u;
		}
		if (name == "page:now") { // (Stage 1873) how fast a reaction's page's runs
			e.label = "now";
			e.value = reaction_now(page_open);
		}
		if (starts(page_open, "reaction:") && name == page_name()) { // (Stage 1873) the page itself: its name, its equation
			for (const PagePart &p : page_now().parts) {
				e.label = p.kind == PagePart::Title ? p.text : e.label;
			}
			const LoggedReaction *row = row_of(page_open);
			const page::ReactionPage &rx = page_now().rx;
			const std::string said = rx.as_seen.empty() ? rx.equation : rx.as_seen;
			e.value = row != nullptr && lab::shown_as(*row, done) == Hidden::Products ? said.substr(0, said.find(" -> ")) + " -> ?" : said;
		} else if (starts(name, "page:reaction:")) { // (Stage 1488, §13.28) a reaction seen with the page's substance, in words
			e.label = "reaction seen";
			for (const PagePart &p : page_now().parts) {
				if (p.name == name) {
					e.value = p.text;
				}
			}
		}
		if (starts(name, "page:calc:") && !starts(name, "page:calc:note:")) {
			const auto f = page_fields.find(name.substr(10));
			e.value = f == page_fields.end() ? std::string() : f->second;
		}
		if (starts(name, "page:predict:")) { // (Stage 1404, §13.32) the calculator's parts, in words
			const std::string part = name.substr(13);
			if (part == "with") {
				e.label = "with";
				e.value = pred_with.empty() ? std::string("none chosen: press to search what you have met") : pred_name(pred_with);
				e.state |= pred_picking ? a11y::On : 0u;
			} else if (part == "search") {
				e.label = "search what you have met";
				e.value = pred_query;
			} else if (starts(part, "pick:")) {
				e.label = pred_name(part.substr(5));
			} else if (part == "run") {
				e.label = "work it out";
				e.value = pred_with.empty() ? std::string("choose the second substance first") : pred_name(page_open) + " with " + pred_name(pred_with);
			} else if (starts(part, "add:")) {
				const std::string what = part.substr(4);
				e.label = "added: " + (what == "none" ? std::string("nothing") : what == "acid" ? std::string("hydrochloric acid") : std::string("sodium hydroxide"));
				e.state |= (what == "none" ? pred_add.empty() : pred_add == what) ? a11y::On : 0u;
			} else if (starts(part, "unmet:")) {
				e.label = pred_name(part.substr(6));
				e.value = "not yet met: press to open its page";
			} else if (part == "note") {
				e.label = "write it in the notebook";
			} else if (part == "working") {
				e.label = "working it out";
				e.value = "the lab runs a hidden test tube";
			} else if (part == "result") {
				e.label = "the calculator's answer";
				e.value = page_now().pred_said;
			}
		}
		if (starts(name, "page:goto:") || starts(name, "compendium:open:")) { // (Stage 1295) a page opened by it: whose, in words
			const std::string page_of_it = name.substr(starts(name, "compendium:open:") ? 16 : 10);
			cards::Content content;
			const bool known = cards::content_of(page_of_it.starts_with("element:") || page_of_it.starts_with("mixture:") ? page_of_it : "name:" + page_of_it, table_of(view.table), content);
			e.label = "open the page of " + (known ? content.label : page_of_it);
			if (starts(name, "page:goto:") && page_shown() && !starts(page_open, "element:") && !starts(page_open, "mixture:")) { // (mend) an other state of this page's substance: which state
				if (const chem::SpeciesId id = table_of(view.table).find(page_of_it); table_of(view.table).has(id)) {
					const chem::Phase ph = table_of(view.table).species(id).phase;
					e.label += std::string(", ") + (ph == chem::Phase::Solid ? "solid" : ph == chem::Phase::Liquid ? "liquid" : ph == chem::Phase::Gas ? "gas" : "dissolved");
				}
			}
		}
		if (name == "ptable:compounds") {
			e.label = "compounds"; // (Stage 1649) the table's button back to the list
		} else if (starts(name, "ptable:")) { // (Stage 1411, §13.33) a slot: its element where it is open; a hidden one, nothing of it (PT1)
			pt_said(name, e.label, e.value);
		}
		if (starts(name, "mixtures:")) { // (Stage 1730) a named mixture's row, in words
			mixtures_said(name, e.label, e.value);
		}
		if (starts(name, "met:")) { // (Stage 1873) a reaction met: its name, its equation as it may be told
			if (const size_t n = static_cast<size_t>(std::atoi(name.c_str() + 4)); n < reaction_log.rows.size()) {
				e.label = log_row_name(reaction_log.rows[n]);
				e.value = log_row_words(reaction_log.rows[n]);
			}
		}
		if (starts(name, "reference:")) { // (Stage 1486) a reference table's row, marker or "why": in words
			ref_said(name, e.label, e.value, e.state);
		}
		if (role_of(name) == a11y::Role::Row && starts(name, "compendium:")) { // (Stage 1277) a row: its name, told as words
			for (const compendium::Row &row : comp().rows) {
				if (name == "compendium:" + row.species) {
					e.label = row.first;
					e.value = compendium::said(row);
				}
			}
		}
		if (starts(name, "safety:")) { // (Stage 1220, GAME_SPEC 13.24) the bar in words: whose it is and how much is left
			const bool whose_room = name == "safety:room", caution = name == "safety:caution";
			int k = 3;
			for (int g = 0; g < 4; ++g) {
				k = name == std::string("safety:") + GEAR[g].part ? g : k;
			}
			const double left = whose_room ? view.room_air : caution ? view.caution : part_left(k); // (Stage 1570: the person's four)
			e.label = whose_room ? "the room's air" : caution ? "your caution" : GEAR[k].said;
			char at[96];
			std::snprintf(at, sizeof at, "%.0f %% of itself%s", 100.0 * left,
					left <= 0.0                                ? ", gone"
							: caution ? ""
							: left < lab::breath::law().danger_share ? ", in danger"
							: left < lab::breath::law().warn_share   ? ", warned"
																	 : "");
			e.value = at;
		}
		if (starts(name, "gear:")) { // (Stage 1570) a piece of gear: what it is, and whether it is worn
			const int k = gear_of(name.substr(5));
			if (k >= 0) {
				static constexpr const char *WORDS[4] = { "goggles", "lab coat", "gloves", "gas mask" };
				e.label = WORDS[k];
				e.value = !gear_offered(k) ? "not on this bench" : gear_worn(k) ? "worn" : gear_pointed(k) ? "not worn, a goal asks it" : "not worn"; // (Stage 1713: the ring)
			}
		}
		if (starts(name, "speed:")) {
			char at[32];
			std::snprintf(at, sizeof at, "%gx", speed_now()); // (the clock's speed: the slider's value)
			e.value = at;
		}
		e.state |= painted_on(r) ? a11y::On : 0u;
		e.state |= kb_shown && kb_focus == name ? a11y::Focused : 0u;
		if (starts(name, "booknote:")) { // (Stage 1349, Playtest round 2) its panel pinned open or not, told: a pin is a press's own
			for (const bool left : { true, false }) {
				for (const Drawer d : booknotes(left)) {
					if (name.substr(9) == booknote_name(d)) {
						e.value = side_of(d).pinned == d ? "pinned open: a press unpins it" : drawer_shown(d) ? "open, not pinned" : "shut, not pinned";
					}
				}
			}
		}
		e.actions = { "press" };
		if (starts(name, "label:") && name.ends_with(":answer")) {
			e.actions.clear(); // (Stage 1246: shown, not pressed)
		}
		if (name == "menu:puzzles:order") { // (Stage 1435) the sequence, in words
			e.value = puzzles_in_order ? "on: a puzzle opens once the one before it is solved" : "off: every puzzle open";
			e.state |= puzzles_in_order ? a11y::On : 0u;
		}
		if (of == ListLayer && starts(name, "experiment:")) { // (Stage 1435) a puzzle's row: solved, open or locked, and why
			for (int k = 0; k < static_cast<int>(catalogue.size()); ++k) {
				const Experiment &x = catalogue[static_cast<size_t>(k)];
				if (name.substr(11) == x.id) {
					e.state |= k == shown_k ? a11y::On : 0u; // (Stage 1865: the bench that is open, told so and not by its colour)
				}
				if (x.puzzle && name.substr(11) == x.id) {
					const std::string lock = puzzle_lock(k);
					e.value = done.count(x.id) != 0 ? "solved" : lock.empty() ? "open" : lock;
				}
			}
		}
		if (of == ListLayer && starts(name, "summary:")) {
			if (const SectionView *s = section_of(name.substr(8))) {
				e.value = s->title; // (Stage 1171) whose summary
			}
		}
		for (const HelpPart &p : help) { // (Stage 1171) a help part's own words
			if (p.name == name) {
				e.label = p.label;
				e.value = p.value;
				if (!p.button) {
					e.actions.clear();
				}
			}
		}
		for (const ListRow &row : listed) { // (Stage 1173, §13.29) a row of the reaction log or the metal chart: its words
			if (name.size() == 9 + row.name.size() && name.compare(9, std::string::npos, row.name) == 0) {
				e.label = row.metal != nullptr ? row.metal->name : row.acid != nullptr ? row.acid->name : "reaction seen";
				e.value = row.said;
				e.actions.clear();
			}
		}
		if (starts(name, "item:")) {
			e.actions.push_back("menu");
		}
		out.push_back(std::move(e));
	}
	// (Stage 685) the tutorial's words, while one runs, whether its card is painted or not: the card, its value the step's
	// text alone, then why, what the clock does and each check; every one's rectangle the card's
	if (layer == LabLayer && tutorial) {
		const TutorialView &t = tutorial->view();
		for (std::string &name : tutor_names()) {
			a11y::Element e;
			e.role = a11y::Role::Region;
			e.group = "tutorial";
			e.x = TUTOR.x;
			e.y = TUTOR.y;
			e.w = TUTOR.w;
			e.h = TUTOR.h;
			if (name == "tutorial:card") {
				e.label = tutor_heading();
				e.value = tutor_text();
			} else if (name == "tutorial:why") {
				e.label = "why";
				e.value = t.why;
			} else if (name == "tutorial:clock") {
				e.label = "about the clock"; // (Stage 688: it is no clock)
				e.value = tutor_clock();
			} else {
				const TutorialCheck &c = t.checks[static_cast<size_t>(std::atoi(name.c_str() + std::string_view("tutorial:check:").size()))];
				e.role = a11y::Role::Row;
				e.label = c.text;
				e.value = c.done ? "done" : c.now.empty() ? "to do" : "to do, now " + c.now;
				e.state |= c.done ? a11y::On : 0u;
			}
			e.state |= kb_shown && kb_focus == name ? a11y::Focused : 0u;
			e.name = std::move(name);
			out.push_back(std::move(e));
		}
	}
	// (Stage 779, D28) each item's card the pointer shows (its readings by the item, on the screen): one region by its item,
	// its value every row it reads, in order, as who reads the screen needs them
	if (layer == LabLayer) {
		for (const auto &[i, r] : hud_cards) {
			if (i < 0 || i >= static_cast<int>(view.items.size())) {
				continue;
			}
			std::string rows;
			for (const DrawCommand &c : drawn.commands) {
				if (c.type != DrawCommand::Text || !r.has(c.x + 1.0f, c.y - 0.3f * c.h)) {
					continue;
				}
				const std::string t(drawn.text.data() + c.first, static_cast<size_t>(c.count));
				rows += t.empty() ? std::string() : (rows.empty() ? "" : "; ") + t;
			}
			a11y::Element e;
			e.name = "card:" + view.items[static_cast<size_t>(i)].id;
			e.role = a11y::Role::Region;
			e.group = "cards";
			e.x = r.x;
			e.y = r.y;
			e.w = r.w;
			e.h = r.h;
			e.label = a11y::words_of(view.items[static_cast<size_t>(i)].id) + "'s card";
			e.value = std::move(rows);
			out.push_back(std::move(e));
		}
	}
	// (Stage 1028, D28) what the details read, every row of it painted (the right button opens them: who reads the screen
	// needs what they say, not their first line alone): one region, its value the rows in order
	if (layer == LabLayer) {
		std::string rows;
		bool plain_said = false;
		for (const DrawCommand &c : drawn.commands) {
			if (c.type != DrawCommand::Text || !READOUT.has(c.x + 1.0f, c.y)) {
				continue;
			}
			if (c.w >= 1.0f) { // (Stage 1254) a lesson painted in runs: its words, as its lines were painted before
				for (const std::string &l : plain_said ? std::vector<std::string>() : tutor_plain) {
					rows += (rows.empty() ? "" : "; ") + l;
				}
				plain_said = true;
				continue;
			}
			const std::string t(drawn.text.data() + c.first, static_cast<size_t>(c.count));
			if (!t.empty()) {
				rows += (rows.empty() ? "" : "; ") + t;
			}
		}
		if (!rows.empty()) {
			a11y::Element e;
			e.name = "readout:rows";
			e.role = a11y::Role::Region;
			e.group = "readout";
			e.x = READOUT.x;
			e.y = READOUT.y;
			e.w = READOUT.w;
			e.h = READOUT.h;
			e.label = "what the details read";
			e.value = std::move(rows);
			out.push_back(std::move(e));
		}
	}
	if (layer == LabLayer) {
		bars_told(out); // (Stage 1231)
	}
	// the bench's squares, one grid (its cells "square:c,r")
	if (layer == LabLayer && view.cols > 0) {
		a11y::Element g;
		g.name = "square:";
		g.role = a11y::Role::Grid;
		g.label = "the bench";
		g.group = "bench";
		g.cols = view.cols;
		g.rows = view.rows;
		Rect shown{ sx(BENCH.x), sy(BENCH.y), 0.0f, 0.0f };
		shown.w = sx(BENCH.x + square() * static_cast<float>(view.cols)) - shown.x;
		shown.h = sy(BENCH.y + square() * static_cast<float>(view.rows)) - shown.y;
		clip_to_view(shown); // (Stage 290) the part the view shows; its cells past it brought into view by the keys
		g.x = shown.x;
		g.y = shown.y;
		g.w = shown.w;
		g.h = shown.h;
		g.actions = { "press" };
		g.state = kb_shown && starts(kb_focus, "square:") ? a11y::Focused : a11y::None;
		g.value = starts(kb_focus, "square:") ? kb_focus.substr(7) : std::string(); // (the cursor's square)
		out.push_back(std::move(g));
	}
	// in reading order: by group, as each first appears from the top left, then within it from the top left
	// (Stage 290) the bench's group by where its elements lie in the layout (the grid's at BENCH), as at 1x: the order of
	// the groups is the same at every view
	std::map<std::string, std::pair<float, float>> first;
	for (const a11y::Element &e : out) {
		float x = e.x, y = e.y;
		if (e.role == a11y::Role::Grid && e.group == "bench") {
			x = BENCH.x;
			y = BENCH.y;
		} else if (e.group == "bench") {
			to_layout(x, y);
		}
		auto [it, made] = first.emplace(e.group, std::pair{ y, x });
		if (!made && std::pair{ y, x } < it->second) {
			it->second = { y, x };
		}
	}
	if (const auto names = first.find("names"), card = first.find("tutorial"); names != first.end() && card != first.end()) {
		names->second = { card->second.first, card->second.second + 0.5f }; // (Stage 1254) a lesson's names next after its card: the panel the keys opened for it stays open
	}
	// (Stage 1245) the labels stand apart from the order's making, each then put after its vessel's element
	std::vector<a11y::Element> worn;
	std::erase_if(out, [&](a11y::Element &e) {
		if (!e.name.starts_with("label:")) {
			return false;
		}
		worn.push_back(std::move(e));
		return true;
	});
	std::stable_sort(out.begin(), out.end(), [&](const a11y::Element &a, const a11y::Element &b) {
		if (a.group != b.group) {
			return std::pair{ first[a.group], a.group } < std::pair{ first[b.group], b.group };
		}
		return std::pair{ std::round(a.y / 8), a.x } < std::pair{ std::round(b.y / 8), b.x };
	});
	std::map<std::string, size_t> after; // (Stage 1245) a vessel's labels placed so far
	std::vector<a11y::Element> ringed; // (Stage 1246) the ring's chips, after their label
	std::erase_if(worn, [&](a11y::Element &e) {
		if (hud_label(e.name) != nullptr) {
			return false;
		}
		ringed.push_back(std::move(e));
		return true;
	});
	for (a11y::Element &l : worn) {
		const HudLabel &h = *hud_label(l.name);
		const std::string item = "item:" + h.item;
		auto at = std::find_if(out.begin(), out.end(), [&](const a11y::Element &e) { return e.name == item; });
		const size_t k = at == out.end() ? out.size() : static_cast<size_t>(at - out.begin()) + 1 + after[h.item]++;
		out.insert(out.begin() + static_cast<std::ptrdiff_t>(k), std::move(l));
	}
	if (const LabelRing *ring = open_ring()) {
		auto at = std::find_if(out.begin(), out.end(), [&](const a11y::Element &e) { return e.name == ring->label; });
		at = at == out.end() ? out.end() : at + 1;
		out.insert(at, std::make_move_iterator(ringed.begin()), std::make_move_iterator(ringed.end()));
	}
	return out;
}

// ---- the keyboard (§13.18): its focus an element's name, moved by Tab between the stops (a control, or a grid's group as
// one) and by the arrows within a group (the bench square by square); Enter, a space and the menu key press there as a
// click does, through the pointer (so recorded as its press, and the tutorial recorder names it so)

// (Stage 779: effusion's keys, the bench seen closer: a syringe's plunger over its body's middle and its square's, so the
// press was the plunger's, which the tutorial refused) the point of a thing's body nearest a square's middle that the screen
// names it at; none, the point as it was
auto Ui::Impl::nearest_own(int item, const Rect &square, const Rect &body, float &x, float &y) const -> void {
	const std::string named = "item:" + id(item);
	float best = std::numeric_limits<float>::infinity();
	for (int j = 0; j <= 8; ++j) {
		for (int k = 0; k <= 8; ++k) {
			const float qx = body.x + body.w * static_cast<float>(j) / 8.0f, qy = body.y + body.h * static_cast<float>(k) / 8.0f;
			const float d = (qx - square.cx()) * (qx - square.cx()) + (qy - square.cy()) * (qy - square.cy());
			if (d < best && name_at(qx, qy, "") == named) {
				best = d;
				x = qx;
				y = qy;
			}
		}
	}
}

auto Ui::Impl::kb_square_point(const std::string &square, float &x, float &y, int &item) const -> bool {
	Rect r;
	item = -1;
	if (!starts(square, "square:") || !kb_rect(square, r)) {
		return false;
	}
	x = r.cx();
	y = r.cy();
	item = item_shown_at(x, y); // (Stage 290: the square's rectangle the screen's)
	if ((laying || drag >= 0) && kb_point_on && square == kb_focus) { // (Stage 508: or where the hand puts a pipette's tip)
		x = sx(kb_point_x); // (Stage 288) the fine point the arrows moved
		y = sy(kb_point_y);
		return true;
	}
	if (hand_full()) {
		if (square == kb_took) {
			x = kb_took_x; // (where it was taken from: put back, as it was)
			y = kb_took_y;
		}
		return true; // (what is in hand goes down on the square itself)
	}
	if (item >= 0) {
		// where a press takes the item itself, as the screen names it there: its own point (a handle near the square's
		// middle is a stop of its own), its body at the square's height, the square's middle (a square of its footprint
		// may lie on none of its body)
		const std::string named = "item:" + id(item);
		float ix = 0.0f, iy = 0.0f;
		const bool own = locate_area(named, ix, iy, nullptr);
		if (own) {
			to_screen(ix, iy);
		}
		const Rect b = on_screen(rect(item));
		const std::pair<float, float> at[] = { { ix, iy }, { b.cx(), std::clamp(r.cy(), b.y, b.y + b.h) }, { r.cx(), r.cy() } };
		for (size_t k = own ? 0 : 1; k < std::size(at); ++k) {
			if (name_at(at[k].first, at[k].second, "") == named) {
				x = at[k].first;
				y = at[k].second;
				return true;
			}
		}
		nearest_own(item, r, b, x, y);
		return true;
	}
	const int c = std::atoi(square.c_str() + 7), row = std::atoi(square.c_str() + square.find(',') + 1);
	for (int i = static_cast<int>(view.items.size()) - 1; i >= 0; --i) { // (the frontmost)
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.place == "bench" && v.col >= 0 && c >= v.col && c < v.col + v.w && row >= v.row && row < v.row + v.h) {
			const Rect b = on_screen(rect(i));
			x = b.cx();
			y = std::clamp(r.cy(), b.y, b.y + b.h); // (at the square's height, on its body)
			item = item_shown_at(x, y) == i ? i : -1;
			if (item < 0) {
				x = r.cx();
				y = r.cy();
			} else if (name_at(x, y, "") != "item:" + id(item)) {
				nearest_own(item, r, b, x, y);
			}
			return true;
		}
	}
	return true;
}

// (Stage 290, GAME_SPEC §13.1) a name of the bench the view does not show: the view moved, at its scale, so that it is
// in the middle of the view's part of the screen (held within the room), as a page scrolls to what the keys move to
auto Ui::Impl::reveal(const std::string &name) -> void {
	float x = 0.0f, y = 0.0f;
	Rect area{};
	if (!room_name(name) || !locate_area(name, x, y, &area) || !std::isfinite(x) || !std::isfinite(y) || !in_view(x, y)) {
		return;
	}
	float sx0 = x, sy0 = y;
	to_screen(sx0, sy0);
	// (Stage 779: galvanic_cell's keys, the bench seen closer: the meter's square, its middle half a pixel inside the screen's
	// edge, its jack past it) shown means all of it where all of it can be: its area's corners in the view too
	float ax0 = area.x, ay0 = area.y, ax1 = area.x + area.w, ay1 = area.y + area.h;
	to_screen(ax0, ay0);
	to_screen(ax1, ay1);
	const bool fits = name.rfind("square:", 0) == 0 && ax1 - ax0 <= VIEWED.w && ay1 - ay0 <= VIEWED.h; // (a square of the bench: what stands on it is the keys' next stop)
	const bool whole = !(area.w > 0.0f && area.h > 0.0f) || !fits || (ax0 >= VIEWED.x && ay0 >= VIEWED.y && ax1 <= VIEWED.x + VIEWED.w && ay1 <= VIEWED.y + VIEWED.h);
	if (in_view(sx0, sy0) && whole && !under_panel(sx0, sy0)) {
		return; // (Stage 679: nor under a booknote or an open panel, where a press of the keys would be the panel's)
	}
	set_view(view_within(view_centred_on(VIEW_ROOM, x, y, vw.scale), VIEW_ROOM));
}

auto Ui::Impl::kb_rect(const std::string &name, Rect &r) const -> bool {
	float x = 0.0f, y = 0.0f;
	Rect a{};
	if (!locate_area(name, x, y, &a) || !std::isfinite(x) || !std::isfinite(y)) {
		return false;
	}
	if (!(a.w > 0.0f && a.h > 0.0f)) {
		a = Rect{ x - 12, y - 12, 24, 24 };
	}
	r = room_name(name) ? on_screen(a) : a; // (Stage 290: a panel's as it is)
	return true;
}

auto Ui::Impl::slider_at(const std::string &name, Rect &track, double &share, double &stop) const -> bool {
	stop = 0.05;
	if (starts(name, "panel:slider@")) {
		float x = 0.0f, y = 0.0f;
		if (!locate_area(name, x, y, nullptr)) {
			return false; // (no pour panel, or nothing in it to pour)
		}
		track = pour_slider();
		share = pour_fraction;
		if (from >= 0 && from < static_cast<int>(view.items.size()) && view.items[static_cast<size_t>(from)].liquid_ml > 0.0) {
			stop = std::clamp(1.0 / view.items[static_cast<size_t>(from)].liquid_ml, 0.001, 0.05); // (Stage 288) a millilitre a press
		}
		return true;
	}
	if (starts(name, "plunger:")) { // (Stage 278) a syringe's plunger: its volume, a graduation a stop
		const int i = item_index(name.substr(8, name.find('@') == std::string::npos ? std::string::npos : name.find('@') - 8));
		if (i < 0 || !plunger_handle(i, view.items[static_cast<size_t>(i)].plunger_ml, track)) {
			return false;
		}
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const double most = std::max(v.nominal_ml, 1.0);
		share = v.plunger_ml / most;
		stop = plunger_graduation(i) / most;
		return true;
	}
	const size_t colon = name.find(':'), at = name.find('@');
	if (at == std::string::npos || colon == std::string::npos) {
		return false;
	}
	const std::string family = name.substr(0, colon + 1);
	if (family == "scan:") { // (Stage 546) an analytical ultracentrifuge's plot: its cursor, a tenth of a millimetre a stop
		const int of = item_index(name.substr(colon + 1, at - colon - 1));
		ScanControls c;
		if (!scan_rects(of, c)) {
			return false;
		}
		const scan::Model &s = scan::model();
		track = c.plot;
		share = (view.items[static_cast<size_t>(of)].scan.mm - s.inner_mm) / (s.outer_mm - s.inner_mm);
		stop = 0.1 / (s.outer_mm - s.inner_mm);
		return true;
	}
	if (family != "valve:" && family != "cap:" && family != "nm:" && family != "collar:") {
		return false;
	}
	const int i = item_index(name.substr(colon + 1, at - colon - 1));
	if (i < 0 || !(family == "collar:" ? collar_rect(i, track) : valve_rect(i, track))) {
		return false;
	}
	const ItemView &v = view.items[static_cast<size_t>(i)];
	if (family == "collar:") { // (Stage 523)
		share = v.air;
		return true;
	}
	if (v.kind == "burner") {
		share = v.valve;
	} else if (slider_kind(v.kind) != nullptr) {
		share = nm_share(v.nm);
		stop = 1.0 / (spectro::model().last_nm - spectro::model().first_nm); // (Stage 288: a nanometre, as a click sets it)
	} else {
		share = v.cap;
		stop = 0.01; // (Stage 288) a tap a hundredth: a burette's, opened to a drip
	}
	return true;
}

auto Ui::Impl::slider_said(const std::string &name, double share) const -> std::string {
	if (starts(name, "panel:slider@")) {
		// (Stage 288) as the panel writes it: in mL (by instruments, what the vessel's marks say)
		if (from < 0 || from >= static_cast<int>(view.items.size())) {
			return text_of("%.0f%% of its liquid", 100.0 * share);
		}
		const ItemView &v = view.items[static_cast<size_t>(from)];
		const double whole = view.instruments ? v.read_ml.value_or(0.0) : v.liquid_ml;
		return whole > 0.0 ? text_of(view.instruments ? "about %.0f mL of about %.0f mL" : "%.1f mL of %.1f mL", whole * share, whole) : text_of("%.0f%% of its liquid", 100.0 * share);
	}
	if (starts(name, "plunger:")) {
		const int i = item_index(name.substr(8, name.find('@') == std::string::npos ? std::string::npos : name.find('@') - 8));
		return i < 0 ? std::string() : text_of("%.0f mL", share * std::max(view.items[static_cast<size_t>(i)].nominal_ml, 1.0));
	}
	const size_t colon = name.find(':'), at = name.find('@');
	const int i = at == std::string::npos ? -1 : item_index(name.substr(colon + 1, at - colon - 1));
	if (i < 0) {
		return std::string();
	}
	const ItemView &v = view.items[static_cast<size_t>(i)];
	if (starts(name, "scan:")) {
		const scan::Model &s = scan::model();
		return text_of("%.1f mm from the axis", s.inner_mm + share * (s.outer_mm - s.inner_mm)) + (v.absorbance ? text_of(", absorbance %.3f", *v.absorbance) : std::string());
	}
	if (slider_kind(v.kind) != nullptr) {
		return text_of("%.0f nm", nm_at(share));
	}
	if (v.kind == "burner" && v.spirit) { // (Stage 587) its wick
		const flame::Spirit *s = flame::spirit_of(v.fuel);
		return s != nullptr ? text_of("wick %.1f mm", s->wick_least_mm + share * (s->wick_most_mm - s->wick_least_mm)) : std::string();
	}
	return v.kind == "burner" && !v.lamp.empty() ? text_of("power %.0f%%", 100.0 * share) : text_of("%.0f%% open", 100.0 * share);
}

auto Ui::Impl::paint_focus() -> void {
	Rect r;
	if (!kb_shown || kb_focus.empty() || !kb_rect(kb_focus, r)) {
		return;
	}
	list.commands.push_back(DrawCommand{ DrawCommand::Outline, GUIDE, 3.5f, 0, 0, r.x - 3, r.y - 3, r.w + 6, r.h + 6 }); // (the screen's: over the room)
}

auto Ui::Impl::kb_press(Ui &ui, bool menu_press) -> void {
	Rect r;
	if (!kb_rect(kb_focus, r)) {
		return;
	}
	const int buttons = menu_press ? Ui::ModRight : 0;
	float x = r.cx(), y = r.cy();
	if (float ex = 0.0f, ey = 0.0f; role_of(kb_focus) != a11y::Role::Slider && locate_area(kb_focus, ex, ey, nullptr)) {
		if (room_name(kb_focus)) { // (Stage 288) the element's own point, where it names one in its area (the cabinet's,
			to_screen(ex, ey);     // clear of the supplies its middle is under), as a hand clicks; Stage 290: a panel's as it is
		}
		if (r.has(ex, ey)) {
			x = ex;
			y = ey;
		}
	}
	int item = -1;
	kb_square_point(kb_focus, x, y, item); // (a square: what stands on it)
	const bool empty = !hand_full();
	kb_pressing = true;
	ui.pointer(x, y, true, buttons);
	ui.pointer(x, y, false, buttons);
	kb_pressing = false;
	if (empty && hand_full() && starts(kb_focus, "square:")) {
		kb_took = kb_focus;
		kb_took_x = x;
		kb_took_y = y;
	} else if (!hand_full()) {
		kb_took.clear();
	}
	kb_point_on = kb_point_on && laying; // (Stage 508: a pipette's tip, let go)
}

auto Ui::Impl::kb_tip(Ui &ui, int step) -> bool {
	float x = 0.0f, y = 0.0f;
	int over = -1;
	if (drag < 0 || !kb_square_point(kb_focus, x, y, over) || over < 0 || over == drag) {
		return false;
	}
	// its tip now: at the liquid's surface first, then a millimetre a press
	const ItemView &p = view.items[static_cast<size_t>(drag)], &t = view.items[static_cast<size_t>(over)];
	const glass::Vessel *made = glass::drawing(p.glassware, p.nominal_ml), *g = glass_of(t);
	if (made == nullptr || g == nullptr || p.condensed_ml > made->empty_ml || !(t.liquid_ml > 0.0)) {
		return false;
	}
	const double level = std::floor((g->level(t.condensed_ml) - g->floor) * 10.0);
	kb_tip_mm = kb_point_on ? std::clamp(kb_tip_mm + step, 0.0, level) : level;
	if (!locate("depth:" + t.id + ":" + text_of("%.0f", kb_tip_mm), kb_point_x, kb_point_y)) {
		return false;
	}
	kb_point_on = true;
	kb_pressing = true;
	ui.pointer(sx(kb_point_x), sy(kb_point_y), false, 0);
	kb_pressing = false;
	spoken = text_of("tip %.0f mm over the floor", kb_tip_mm) + (kb_tip_mm >= level ? ", at the surface" : "");
	return true;
}

auto Ui::Impl::kb_move_to(Ui &ui, const std::vector<a11y::Element> &tree, const std::string &name) -> void {
	if (kb_plunging && name != kb_focus) {
		kb_pressing = true;
		ui.pointer(kb_plunge_x, kb_plunge_y, false); // (Stage 278) the plunger's handle let go where the keys held it: free
		kb_pressing = false;
		kb_plunging = false;
	}
	if (const LabelRing *ring = open_ring(); ring != nullptr && !starts(name, ring->label)) {
		close_ring(); // (Stage 1246) the focus gone on
	}
	kb_focus = name;
	kb_shown = true;
	kb_point_on = false; // (Stage 288: a fine point's, moved again from the square's middle)
	reveal(name); // (Stage 290) the focus always on the screen: a name of the bench past the view brought into it
	ref_keep_in_sight(name); // (Stage 1486) a table's row in the list, and the next one coming
	{
		// (Stage 679) and a panel's: the panel opened, as the pointer over its booknote opens it (a booknote's own too); any
		// other name, the panels the keys opened shut (a pinned one stays)
		Drawer d = Drawer::None;
		for (const Drawer b : { Drawer::Supplies, Drawer::Storage, Drawer::Details, Drawer::Menu }) {
			d = name == std::string("booknote:") + booknote_name(b) ? b : d;
		}
		if (float fx = 0.0f, fy = 0.0f; d == Drawer::None && locate_area(name, fx, fy, nullptr)) {
			d = drawer_in(fx);
		}
		if (name == "booknote:tables") {
			d = right_notes.hover == Drawer::Tables ? Drawer::Tables : Drawer::None; // (Stage 1712) the handle's own focus opens nothing: Enter pins the panel; the ring runs on
		}
		left_notes.hover = d != Drawer::None && on_left(d) ? d : Drawer::None;
		right_notes.hover = d != Drawer::None && !on_left(d) ? d : Drawer::None;
		panels_slide(1e300); // (Stage 1326) the keys are no brush, nor a hand that slides it: where they leave it, at once
	}
	{
		// (Stage 1382) the puzzle's help card as a booknote's panel: the focus on its tab, or on a name in it, opens it; on any
		// other name it folds (pinned, it stays)
		const std::vector<HelpPart> open = help_layout_as(true);
		const bool in_help = std::any_of(open.begin(), open.end(), [&](const HelpPart &p) { return !p.name.empty() && p.name == name; });
		help_fold.set_hover(in_help, a11y_clock);
	}
	const bool square = starts(name, "square:");
	if (square) {
		reveal(name); // (Stage 679) the square itself, its middle under a booknote at the screen's edge
	}
	if (Rect r; square && kb_rect(name, r)) {
		if (const int it = item_shown_at(r.cx(), r.cy()); it >= 0) {
			reveal("item:" + id(it)); // (Stage 288) and what a square stands for, its middle past the view (behind a panel)
		}
	}
	float tx = 0.0f, ty = 0.0f;
	if (int it = -1; square && kb_square_point(name, tx, ty, it) && it >= 0 && (!in_view(tx, ty) || under_panel(tx, ty))) {
		// (Stage 779: effusion's keys, the bench seen closer: a syringe's square clear of the storage's booknote, the body its
		// press takes it by under it, so Enter opened the panel) the point a press takes the thing by brought clear too
		to_layout(tx, ty);
		set_view(view_within(view_centred_on(VIEW_ROOM, tx, ty, vw.scale), VIEW_ROOM));
	}
	const a11y::Element *e = nullptr;
	for (const a11y::Element &x : tree) {
		if (x.name == (square ? std::string("square:") : name)) {
			e = &x;
		}
	}
	if (e != nullptr && a11y_grid(e->group) && !starts(name, "label:") && (e->group != "bench" || square)) {
		kb_in_group[e->group] = name; // (Stage 288: the bench's square, not a control of its item's: Tab comes back to the grid)
	}
	Rect r;
	if (kb_rect(name, r)) {
		kb_pressing = true;
		ui.pointer(r.cx(), r.cy(), false, 0); // (the pointer there: what it carries follows, the readout shows what is under it)
		kb_pressing = false;
		kb_still_px = note_px; // (Stage 1712) the keys put it there: its rest on a handle opens no panel (the focus opens what it should)
		kb_still_py = note_py;
		if (const int ki = keys_item(); ki >= 0) { // (Stage 1764: a key put the pointer there: the thing's card needs no rest, and stays as the pointer moves on it)
			hud_hover = ki;
			outline_over = ki;
			hud_pending = HUD_NONE;
		}
	}
	// what is said: an element's label, role, value and state; a square's place, and what stands on it
	if (square) {
		std::string said = "square " + name.substr(7);
		for (size_t k = 0; k < said.size(); ++k) {
			said[k] = said[k] == ',' ? ' ' : said[k];
		}
		float ux = 0.0f, uy = 0.0f;
		int on = -1;
		const std::string under = kb_square_point(name, ux, uy, on) ? (on >= 0 ? "item:" + id(on) : name_at(ux, uy, "")) : std::string();
		for (const a11y::Element &x : tree) {
			if (!under.empty() && x.name == under && starts(under, "item:")) {
				said += ", " + x.label + (x.value.empty() ? std::string() : ", " + x.value); // (Stage 273: its readings and colour, as an item's own words)
			}
		}
		spoken = said;
	} else if (e != nullptr && name == "tutorial:card") {
		spoken = e->label + ". " + e->value; // (Stage 685) the whole card, read again: the step, why, each check
		for (const a11y::Element &x : tree) {
			if (x.group == "tutorial" && x.actions.empty() && x.name != name) {
				spoken += (spoken.back() == '.' ? " " : ". ") + (x.role == a11y::Role::Row ? x.label + ": " + x.value : x.value);
			}
		}
	} else if (e != nullptr) {
		spoken = a11y::spoken(*e);
	}
	const a11y::Element *now = focused_element(tree);
	parts_watched.clear(); // (said with the move: a part said again only once it changes and holds)
	for (const auto &[key, text] : value_parts(now != nullptr ? now->value : std::string())) {
		parts_watched[key] = Watched{ text, text, a11y_clock, a11y_clock };
	}
	said_at = a11y_clock;
}

auto Ui::Impl::value_parts(const std::string &value) -> std::vector<std::pair<std::string, std::string>> {
	std::vector<std::pair<std::string, std::string>> out;
	int unnamed = 0;
	for (size_t from = 0; from < value.size();) {
		const size_t to = std::min(value.find("; ", from), value.size());
		const std::string part = value.substr(from, to - from);
		const size_t colon = part.find(':');
		const bool named = colon != std::string::npos && part.find_first_of("0123456789") > colon;
		out.emplace_back(named ? part.substr(0, colon) : "#" + std::to_string(unnamed++), part);
		from = to + 2;
	}
	return out;
}

auto Ui::Impl::focused_element(const std::vector<a11y::Element> &tree) const -> const a11y::Element * {
	std::string name = kb_focus;
	if (starts(name, "square:")) {
		float ux = 0.0f, uy = 0.0f;
		int on = -1;
		name = kb_square_point(name, ux, uy, on) ? (on >= 0 ? "item:" + id(on) : name_at(ux, uy, "")) : std::string();
	}
	for (const a11y::Element &x : tree) {
		if (!name.empty() && x.name == name) {
			return &x;
		}
	}
	return nullptr;
}

auto Ui::Impl::say_settled(double seconds) -> void {
	a11y_clock += seconds > 0.0 ? seconds : 0.0;
	if (!kb_shown || kb_focus.empty()) {
		return;
	}
	const std::vector<a11y::Element> tree = elements_now(list); // (the frame last drawn: what the screen shows)
	const a11y::Element *e = focused_element(tree);
	const std::vector<std::pair<std::string, std::string>> parts = value_parts(e != nullptr ? e->value : std::string());
	for (const auto &[key, text] : parts) {
		Watched &w = parts_watched[key];
		if (w.text != text) {
			w.text = text;
			w.since = a11y_clock;
		}
	}
	if (a11y_clock - said_at < SAID_EVERY_S) {
		return;
	}
	// (Stage 922) each part changed and held since, or moving since it was last told MOVING_EVERY_S ago, told alone: the
	// rest as they were said
	std::string told;
	for (const auto &[key, text] : parts) {
		Watched &w = parts_watched[key];
		if (w.text != w.said && (a11y_clock - w.since >= SETTLED_S || a11y_clock - w.told_at >= MOVING_EVERY_S)) {
			told += (told.empty() ? "" : "; ") + text;
			w.said = text;
			w.told_at = a11y_clock;
		}
	}
	if (!told.empty()) {
		spoken = e->label + ", " + told;
		said_at = a11y_clock;
	}
}

auto Ui::Impl::a11y_key(Ui &ui, Ui::Key key, uint32_t codepoint) -> bool {
	const bool arrow = key == Ui::KeyUp || key == Ui::KeyDown || key == Ui::KeyLeft || key == Ui::KeyRight;
	const bool tab = key == Ui::KeyTab || key == Ui::KeyBackTab;
	const bool act = (key == Ui::KeyEnter || (key == Ui::KeyText && codepoint == ' ')) && kb_shown && !kb_focus.empty();
	if (!relabel_of.empty() && (key == Ui::KeyEnter || key == Ui::KeyText || key == Ui::KeyEscape)) {
		return false; // (Stage 1170) typed into the label's field
	}
	if (key == Ui::KeyEscape && kb_shown && !kb_square.empty() && !starts(kb_focus, "square:") && !line_in_hand && !carrying && !panel) {
		// (Stage 278) a square's control: Escape back to its square (a line or a thing in hand, a panel: theirs first)
		float ux = 0.0f, uy = 0.0f;
		int item = -1;
		kb_square_point(kb_square, ux, uy, item);
		if (item >= 0 && control_of(kb_focus, id(item))) {
			kb_move_to(ui, elements_now(drawn_now(ui)), kb_square);
			return true;
		}
	}
	if (key == Ui::KeyText && (codepoint == '.' || codepoint == ',') && kb_shown && starts(kb_focus, "square:") && kb_tip(ui, codepoint == '.' ? 1 : -1)) {
		return true; // (Stage 508) an empty pipette held over a liquid: its tip a millimetre up, or down
	}
	if (!arrow && !tab && !act && key != Ui::KeyMenu) {
		return false;
	}
	if (act || key == Ui::KeyMenu) {
		if (kb_focus.empty() || (act && role_of(kb_focus) == a11y::Role::TextField)) {
			return false; // (a field focused takes Enter and a space as typed)
		}
		kb_press(ui, key == Ui::KeyMenu);
		return true;
	}
	const std::vector<a11y::Element> tree = elements_now(drawn_now(ui));
	if (tree.empty()) {
		return true;
	}
	const auto index_of = [&](const std::string &n) {
		const std::string looked = starts(n, "square:") ? std::string("square:") : n;
		for (int i = 0; i < static_cast<int>(tree.size()); ++i) {
			if (tree[static_cast<size_t>(i)].name == looked) {
				return i;
			}
		}
		return -1;
	};
	const int at = index_of(kb_focus);
	// the stops: a control, or a grid's group as one (at its first element)
	std::vector<int> stops;
	std::set<std::string> grids;
	for (int i = 0; i < static_cast<int>(tree.size()); ++i) {
		const a11y::Element &e = tree[static_cast<size_t>(i)];
		if ((e.state & a11y::Held) != 0 || (e.actions.empty() && e.name != "tutorial:card")) {
			continue; // (Stage 685: the tutorial's words are one stop, its card, which says them all)
		}
		if (starts(e.name, "label:") || !a11y_grid(e.group) || grids.insert(e.group).second) { // (Stage 1246: a label, its own)
			stops.push_back(i);
		}
	}
	const auto stop_of = [&](int i) {
		for (int k = 0; i >= 0 && k < static_cast<int>(stops.size()); ++k) {
			const a11y::Element &s0 = tree[static_cast<size_t>(stops[static_cast<size_t>(k)])];
			const a11y::Element &e = tree[static_cast<size_t>(i)];
			if (stops[static_cast<size_t>(k)] == i || (a11y_grid(e.group) && s0.group == e.group && !starts(s0.name, "label:") && !starts(e.name, "label:"))) {
				return k;
			}
		}
		return -1;
	};
	const auto square_covered = [&](const std::string &name) { // (Stage 1151) under an open panel: a press there is the panel's
		Rect r;
		return starts(name, "square:") && kb_rect(name, r) && !covered_by(name, r.cx(), r.cy()).empty();
	};
	const auto enter_stop = [&](int k) {
		const a11y::Element &e = tree[static_cast<size_t>(stops[static_cast<size_t>(k)])];
		std::string target = e.name;
		if (a11y_grid(e.group) && !starts(e.name, "label:")) { // (Stage 1246: a label is its own stop)
			const auto kept = kb_in_group.find(e.group);
			const int kept_at = kept == kb_in_group.end() ? -1 : index_of(kept->second);
			if (kept_at >= 0 && tree[static_cast<size_t>(kept_at)].group == e.group && !square_covered(kept->second)) { // (still there: not taken up, nor moved)
				target = kept->second;
			} else if (e.group == "bench") {
				target = "square:0,0";
				for (const ItemView &v : view.items) {
					const std::string its = "square:" + std::to_string(v.col) + "," + std::to_string(v.row);
					if (v.place == "bench" && v.col >= 0 && !square_covered(its)) {
						target = its; // (the first item set out)
						break;
					}
				}
			}
		}
		kb_move_to(ui, tree, target);
		if (role_of(target) == a11y::Role::TextField && !hand_full() && (!guided() || asks_click(target))) {
			// (a field come to by Tab is focused as a click focuses it; Stage 288: not while a hand holds what that click
			// would put down, nor, under a tutorial, one its step does not ask for: passed over, not refused)
			kb_press(ui, false);
		}
	};
	const int n = static_cast<int>(stops.size());
	const int here = stop_of(at);
	// (Stage 278, GAME_SPEC §13.18: the grid pattern) a square's controls: its item's own on the bench, in reading order
	const auto controls_of = [&](const std::string &square) {
		std::vector<int> out;
		float ux = 0.0f, uy = 0.0f;
		int item = -1;
		Rect r;
		if (!kb_square_point(square, ux, uy, item) || !kb_rect(square, r)) {
			return out;
		}
		for (int i = 0; item >= 0 && i < static_cast<int>(tree.size()); ++i) {
			const a11y::Element &c = tree[static_cast<size_t>(i)];
			if (c.group == "bench" && (c.state & a11y::Held) == 0 && control_of(c.name, id(item))) {
				out.push_back(i);
			}
		}
		// (Stage 288) and the other items drawn over the square (a lid on a crucible, a clamp's tube, a strip in a beaker):
		// each a stop of its own, its controls after it
		for (int i = 0; i < static_cast<int>(tree.size()); ++i) {
			const a11y::Element &c = tree[static_cast<size_t>(i)];
			if (c.group == "bench" && (c.state & a11y::Held) == 0 && starts(c.name, "item:") && (item < 0 || c.name != "item:" + id(item)) && c.x < r.x + r.w && r.x < c.x + c.w &&
					c.y < r.y + r.h && r.y < c.y + c.h) {
				out.push_back(i);
				const std::string over = c.name.substr(5);
				for (int j = 0; j < static_cast<int>(tree.size()); ++j) {
					const a11y::Element &k = tree[static_cast<size_t>(j)];
					if (k.group == "bench" && (k.state & a11y::Held) == 0 && !starts(k.name, "item:") && control_of(k.name, over) &&
							std::find(out.begin(), out.end(), j) == out.end()) {
						out.push_back(j);
					}
				}
			}
		}
		// (Stage 673) and a laid tubing drawn over the square, once it is chosen its button after it
		for (int i = 0; i < static_cast<int>(tree.size()); ++i) {
			const a11y::Element &c = tree[static_cast<size_t>(i)];
			if (c.group == "bench" && c.role == a11y::Role::Item && starts(c.name, "tubing:") && c.x < r.x + r.w && r.x < c.x + c.w && c.y < r.y + r.h && r.y < c.y + c.h) {
				out.push_back(i);
				for (int j = 0; j < static_cast<int>(tree.size()); ++j) {
					if (tree[static_cast<size_t>(j)].name == c.name + ":off") {
						out.push_back(j);
					}
				}
			}
		}
		return out;
	};
	const std::vector<int> in_square = starts(kb_focus, "square:") ? controls_of(kb_focus) : controls_of(kb_square);
	const auto place_in = [&](int i) {
		const auto found = std::find(in_square.begin(), in_square.end(), i);
		return found == in_square.end() ? -1 : static_cast<int>(found - in_square.begin());
	};
	const int in_place = starts(kb_focus, "square:") ? -1 : place_in(at);
	if (tab && starts(kb_focus, "square:") && key == Ui::KeyTab && !in_square.empty()) {
		const std::string square = kb_focus;
		kb_move_to(ui, tree, tree[static_cast<size_t>(in_square.front())].name);
		kb_square = square; // (Escape and Shift+Tab come back to it)
		return true;
	}
	if (tab && in_place >= 0) {
		const int next = in_place + (key == Ui::KeyTab ? 1 : -1);
		if (next >= 0 && next < static_cast<int>(in_square.size())) {
			kb_move_to(ui, tree, tree[static_cast<size_t>(in_square[static_cast<size_t>(next)])].name);
		} else if (next < 0) {
			kb_move_to(ui, tree, kb_square);
		} else {
			enter_stop((here + 1) % n); // (past its last: on past the bench)
		}
		return true;
	}
	if (tab) {
		const int step = key == Ui::KeyTab ? 1 : -1;
		enter_stop(here < 0 ? (step > 0 ? 0 : n - 1) : (here + step + n) % n);
		return true;
	}
	if (at < 0) {
		enter_stop(0);
		return true;
	}
	const a11y::Element &e = tree[static_cast<size_t>(at)];
	const int dx = key == Ui::KeyLeft ? -1 : key == Ui::KeyRight ? 1 : 0, dy = key == Ui::KeyUp ? -1 : key == Ui::KeyDown ? 1 : 0;
	// (Stage 278: back to its square, a square on; Stage 288: any of the bench's stops but a slider's, its square, or the
	// square under it where it is not among its square's)
	const bool from_control = e.group == "bench" && e.role != a11y::Role::Grid && e.role != a11y::Role::Slider && (e.state & a11y::Held) == 0;
	std::string back = kb_square;
	if (from_control && in_place < 0) {
		float cx = e.x + 0.5f * e.w, cy = e.y + 0.5f * e.h; // (the screen's: the room's layout where the view is zoomed)
		if (zoomed() && room_at(cx, cy)) {
			cx = layout_x(vw, VIEW_ROOM, cx);
			cy = layout_y(vw, VIEW_ROOM, cy);
		}
		const int c = static_cast<int>((cx - BENCH.x) / square()), r = static_cast<int>((cy - BENCH.y) / square());
		back = "square:" + std::to_string(std::clamp(c, 0, std::max(view.cols - 1, 0))) + "," + std::to_string(std::clamp(r, 0, std::max(view.rows - 1, 0)));
	}
	if (laying && e.role == a11y::Role::Grid && e.group == "bench") {
		// (Stage 288) glass tubing being laid: a fine point, a quarter of a square a press, from the square's middle
		if (!kb_point_on) {
			const int c0 = std::atoi(kb_focus.c_str() + 7), r0 = std::atoi(kb_focus.c_str() + kb_focus.find(',') + 1);
			kb_point_x = square_rect(c0, r0).cx();
			// (Stage 265) up by the grid line the floor stands on: the points the arrows reach are the bench's own
			// centimetres, its half squares and their quarters
			kb_point_y = square_rect(c0, r0).cy() - LINE_PX;
		}
		// (Stage 265, the user's choice) in a vessel's hollow, where a click lays its point at the height it is, an eighth:
		// an end's height in the liquid reached within a fifth of a centimetre
		const float step = square() / (vessel_holding(bench_cm_x(kb_point_x), bench_cm_z(kb_point_y)) >= 0 ? 8.0f : 4.0f);
		kb_point_x = std::clamp(kb_point_x + static_cast<float>(dx) * step, BENCH.x + 1.0f, BENCH.x + BENCH.w - 1.0f);
		kb_point_y = std::clamp(kb_point_y + static_cast<float>(dy) * step, BENCH.y + 1.0f, BENCH.y + BENCH.h - 1.0f);
		const int c = static_cast<int>((kb_point_x - BENCH.x) / square()), r = static_cast<int>((kb_point_y - BENCH.y) / square());
		kb_move_to(ui, tree, "square:" + std::to_string(c) + "," + std::to_string(r));
		kb_point_on = true;
		kb_pressing = true;
		ui.pointer(sx(kb_point_x), sy(kb_point_y), false, 0); // (the tubing's next stretch drawn to it)
		kb_pressing = false;
		const std::string under = name_at(sx(kb_point_x), sy(kb_point_y), "");
		spoken = text_of("%.1f cm across, %.1f cm up", bench_cm_x(kb_point_x), bench_cm_z(kb_point_y)) +
				(starts(under, "item:") ? ", in " + a11y::words_of(under.substr(5)) : std::string());
		return true;
	}
	if (e.role == a11y::Role::Grid || from_control) {
		// the bench: a square on
		const std::string &square = from_control ? back : kb_focus;
		int c = 0, r = 0;
		const size_t comma = square.find(',');
		if (comma != std::string::npos) {
			c = std::atoi(square.c_str() + 7);
			r = std::atoi(square.c_str() + comma + 1);
		}
		const a11y::Element *grid = &e;
		for (const a11y::Element &g : tree) {
			grid = g.role == a11y::Role::Grid && g.group == "bench" ? &g : grid;
		}
		// (Stage 1151) the squares under an open panel are passed over; with none past it that way, the focus stays
		const auto named = [](int col, int row) { return "square:" + std::to_string(col) + "," + std::to_string(row); };
		const auto on_grid = [&](int col, int row) { return col >= 0 && row >= 0 && col < grid->cols && row < grid->rows; };
		int nc = c + dx, nr = r + dy;
		while ((dx != 0 || dy != 0) && on_grid(nc, nr) && square_covered(named(nc, nr))) {
			nc += dx;
			nr += dy;
		}
		if (on_grid(nc, nr)) {
			c = nc;
			r = nr;
		}
		c = std::clamp(c, 0, std::max(0, grid->cols - 1));
		r = std::clamp(r, 0, std::max(0, grid->rows - 1));
		kb_move_to(ui, tree, named(c, r));
		return true;
	}
	if (starts(e.name, "plunger:")) {
		plunger_step(ui, e.name, dx > 0 || dy < 0 ? 1 : -1);
		return true;
	}
	if (Rect track; e.role == a11y::Role::Slider && !starts(e.name, "speed:")) {
		// (Stage 273) a slider a stop on: Right and Up up, Left and Down down; the press a click at that value makes
		double share = 0.0, stop = 0.0;
		if (slider_at(e.name, track, share, stop)) {
			const double next = std::clamp(share + (dx > 0 || dy < 0 ? stop : -stop), 0.0, 1.0);
			// (Stage 572) the pour's track ends on its last pixel, all of it (one past it is off the track)
			const float along = track.x + track.w * static_cast<float>(next);
			const float x = starts(e.name, "panel:slider@") ? std::min(along, track.x + track.w - 0.5f) : along, y = track.cy();
			kb_pressing = true;
			ui.pointer(x, y, false);
			ui.pointer(x, y, true);
			ui.pointer(x, y, false);
			kb_pressing = false;
			spoken = slider_said(e.name, next);
		}
		return true;
	}
	if (e.role == a11y::Role::Slider && starts(e.name, "speed:")) {
		// a stop of the slider slower or faster, pressed as a pointer would press it there (Stage 1421: the slider's
		// stops, each power of ten, 60x and 600x; the keys [ and ] step 1, 2, 5 a decade)
		const double next = speed_slider_stop(speed_now(), dx < 0 || dy > 0 ? -1 : 1);
		const float x = speed_x(next), y = SPEED_TRACK.cy();
		kb_pressing = true;
		ui.pointer(x, y, false);
		ui.pointer(x, y, true);
		ui.pointer(x, y, false);
		kb_pressing = false;
		char said[48];
		std::snprintf(said, sizeof said, "speed, %gx", speed_now()); // (what the clock is now: said as the slider moves)
		spoken = said;
		return true;
	}
	if (a11y_grid(e.group)) {
		// within a grid's group: the nearest in the arrow's direction (Stage 679: the nearest within 45 degrees of it first,
		// the nearest of the rest only where none is: an item's probe just above it and beside it took Up from it, and Left
		// from the probe came back, so the cabinet's arrows went round the two)
		int best = -1;
		float best_d = 0.0f;
		bool best_in = false;
		for (int i = 0; i < static_cast<int>(tree.size()); ++i) {
			const a11y::Element &o = tree[static_cast<size_t>(i)];
			if (i == at || o.group != e.group || (o.state & a11y::Held) != 0) {
				continue;
			}
			if (o.x <= e.x && o.y <= e.y && o.x + o.w >= e.x + e.w && o.y + o.h >= e.y + e.h) {
				continue; // (Stage 288) what holds it (the cabinet's region round its parts) is no neighbour of it
			}
			const float ox = o.x + o.w / 2 - (e.x + e.w / 2), oy = o.y + o.h / 2 - (e.y + e.h / 2);
			const float along = static_cast<float>(dx) * ox + static_cast<float>(dy) * oy, across = std::abs(static_cast<float>(dx) * oy) + std::abs(static_cast<float>(dy) * ox);
			if (along <= 2.0f) {
				continue;
			}
			const float d = along + 2.0f * across;
			const bool in = along >= across;
			if (best < 0 || (in && !best_in) || (in == best_in && d < best_d)) {
				best = i;
				best_d = d;
				best_in = in;
			}
		}
		if (best >= 0) {
			kb_move_to(ui, tree, tree[static_cast<size_t>(best)].name);
		} else if (e.group == "cabinet" && dy != 0 && cabinet_most_from() > 0) {
			// (Stage 288) past the cabinet's last row in sight (or its first): it scrolls a row, as the wheel does
			const int was = cabinet_from;
			cabinet_scroll(dy);
			spoken = cabinet_from == was ? std::string(dy > 0 ? "the cabinet's end" : "the cabinet's start") : std::string(dy > 0 ? "scrolled down" : "scrolled up");
		} else if (e.group == "page" && dy != 0) {
			// (Stage 1295) past a page's last part in sight (or its first): it scrolls, as the wheel does
			const float was = page_to;
			page_scroll_by(static_cast<float>(dy) * 40.0f);
			spoken = page_to == was ? std::string(dy > 0 ? "the page's end" : "the page's start") : std::string(dy > 0 ? "scrolled down" : "scrolled up");
		} else if (ref_group(e.group) && e.group.ends_with(" rows") && dy != 0) {
			// (Stage 1486) past a table's last row in sight (or its first): it scrolls a row, as the wheel does
			const float was = ref_scroll_to, row = ref_table(reference_page) == nullptr ? REF_ROW : ref_row_h(*ref_table(reference_page));
			ref_scroll_by(static_cast<float>(dy) * row);
			spoken = ref_scroll_to == was ? std::string(dy > 0 ? "the list's end" : "the list's start") : std::string(dy > 0 ? "scrolled down" : "scrolled up");
		} else if (e.group == "compendium rows" && dy != 0) {
			// (Stage 1277) past the compendium's last row in sight (or its first): it scrolls a row, as the wheel does
			const float was = comp_to;
			comp_scroll_by(static_cast<float>(dy) * COMP_ROW);
			spoken = comp_to == was ? std::string(dy > 0 ? "the list's end" : "the list's start") : std::string(dy > 0 ? "scrolled down" : "scrolled up");
		}
		return true;
	}
	// a control: the arrows as Tab and Shift+Tab
	enter_stop((here + (dx + dy > 0 ? 1 : -1) + n) % n);
	return true;
}

void Ui::focus(std::string_view name) {
	impl_->collect();
	const std::vector<a11y::Element> tree = impl_->elements_now(impl_->drawn_now(*this));
	impl_->kb_move_to(*this, tree, std::string(name));
	if (role_of(name) == a11y::Role::TextField) {
		impl_->kb_press(*this, false); // (a field focused so is focused as a click focuses it, as Tab does)
	}
}

bool Ui::speak() const {
	return impl_->pref_speak;
}

bool Ui::press(std::string_view name, bool menu) {
	impl_->collect();
	Rect r;
	if (!impl_->kb_rect(std::string(name), r)) {
		// (Stage 779) a control of the clock's menu, shut: pressed by name, the menu opened for it, as Tab's focus on it opens it
		Impl::Side &side = impl_->right_notes;
		const Impl::Drawer was = side.hover;
		side.hover = Impl::Drawer::Menu;
		if (was == Impl::Drawer::Menu || !impl_->kb_rect(std::string(name), r)) {
			side.hover = was;
			return false;
		}
	}
	focus(name);
	if (role_of(name) != a11y::Role::TextField || menu) {
		impl_->kb_press(*this, menu); // (a field: focusing it pressed it)
	}
	return true;
}

std::string Ui::focused() const {
	return impl_->kb_focus;
}

std::string Ui::focus_means() const {
	if (impl_->laying && impl_->kb_point_on) { // (the fine point glass tubing is laid at, cm: "tubing-point:x,z")
		return text_of("tubing-point:%.2f,", impl_->bench_cm_x(impl_->kb_point_x)) + text_of("%.2f", impl_->bench_cm_z(impl_->kb_point_y));
	}
	float x = 0.0f, y = 0.0f;
	int item = -1;
	const bool square = impl_->kb_square_point(impl_->kb_focus, x, y, item);
	if (square && impl_->drag >= 0 && impl_->kb_point_on && item >= 0) { // (Stage 508: the height a pipette's tip is held at, "depth:<vessel>:<mm>")
		return "depth:" + impl_->id(item) + ":" + text_of("%.0f", impl_->kb_tip_mm);
	}
	if (!square) {
		return impl_->kb_focus;
	}
	return item >= 0 ? "item:" + impl_->id(item) : std::string();
}

void Ui::hold_predictions(bool held) {
	impl_->pred_held.store(held, std::memory_order_release);
}

std::string Ui::take_spoken() {
	std::string out;
	out.swap(impl_->spoken);
	return out;
}

std::string Ui::covered(std::string_view name) const {
	float x = 0.0f, y = 0.0f;
	if (impl_->a11y_layer() == LabLayer && impl_->room_name(name) && place_of(name, x, y)) {
		// (Stage 1230) a booknote's panel, pinned open over it: Ui::locate finds nothing there, and the tree still has the thing
		impl_->to_screen(x, y);
		if (const Impl::Drawer d = impl_->panel_over(x, y, false); d != Impl::Drawer::None) {
			return d == Impl::Drawer::Circuit ? "circuit" : std::string(Impl::booknote_name(d)) + " panel";
		}
		if (impl_->help_at(x, y)) {
			return "puzzle help"; // (Stage 1171's card, as a11y_regions names it)
		}
		if (impl_->next_at(x, y)) {
			return "next puzzle button"; // (Stage 1670)
		}
	}
	return impl_->a11y_layer() == LabLayer && locate(name, x, y) ? impl_->covered_by(name, x, y) : std::string();
}

std::vector<a11y::Element> Ui::elements() {
	std::vector<a11y::Element> out = impl_->elements_now(impl_->drawn_now(*this));
	// (Stage 679) a panel's elements where it is open on the screen; a shut one's are not on it. The tutorial's words
	// stay, its card, its checks, why and its clock (Dev, 2026-12-21): the tutorial's status, said as it changes, as a live region is; shut, at
	// the details' booknote, nothing to press (Ui::locate finds none of them; the focus on one opens the panel)
	std::erase_if(out, [&](a11y::Element &e) {
		if (impl_->from_panel(e.x, e.y)) return false;
		if ((e.state & a11y::Held) != 0) { // (what is in hand, taken out of a panel shut since: where it is found now)
			if (float hx = 0.0f, hy = 0.0f; locate(e.name, hx, hy)) {
				e.x = hx - e.w / 2.0f, e.y = hy - e.h / 2.0f;
			}
			return false;
		}
		if (!e.name.starts_with("tutorial:") || e.name == "tutorial:strict") return true;
		const Rect r = Impl::booknote_rect(Impl::Drawer::Details);
		e.x = r.x, e.y = r.y, e.w = r.w, e.h = r.h;
		e.actions.clear();
		return false;
	});
	if (impl_->pair_sides) { // (Stage 301) side by side: the half last pointed at, on the window
		for (a11y::Element &e : out) {
			Impl::half_to_window(impl_->ideal_shown ? 1 : 0, e.x, e.y);
			e.w *= Impl::SIDE_SCALE;
			e.h *= Impl::SIDE_SCALE;
		}
	}
	return out;
}

// (Stage 301) what the screen shows of its lab: side by side, the half last pointed at
auto Ui::Impl::drawn_now(Ui &ui) -> const DrawList & {
	if (!pair_sides) {
		ui.draw();
		return list; // (Stage 679: as painted, the panels in their own spaces: the elements' rectangles are)
	}
	const int k = ideal_shown ? 1 : 0;
	const Painting held(*this);
	return draw_face(k, face_ui[static_cast<size_t>(k)] ? face_ui[static_cast<size_t>(k)]->impl_->flat : flat);
}

// (Stage 278, GAME_SPEC §13.18) a syringe's plunger a graduation on (`dir` 1 out, -1 in): its handle held by the
// pointer, as a hand holds it, and moved to the volume's place; the hand there until the focus leaves (its pointer let
// go: the plunger free). Pointer events alone, so a replay plays it as it was
auto Ui::Impl::plunger_step(Ui &ui, const std::string &name, int dir) -> void {
	const int i = item_index(name.substr(8, name.find('@') == std::string::npos ? std::string::npos : name.find('@') - 8));
	if (i < 0) {
		return;
	}
	const ItemView &v = view.items[static_cast<size_t>(i)];
	const double grad = plunger_graduation(i), most = std::max(v.nominal_ml, 1.0);
	const bool held = plunging == i && down && kb_plunging;
	const double was = held ? kb_plunge_ml : std::round(v.plunger_ml / grad) * grad;
	const double next = std::clamp(was + dir * grad, 0.0, most);
	const std::string handle = "plunger:" + v.id;
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	if (!ui.locate_screen(handle, x0, y0) || !ui.locate_screen(handle + "@" + text_of("%g", next), x1, y1)) {
		return; // (the screen's points, at the view: what a hand presses)
	}
	kb_pressing = true;
	if (!held) {
		ui.pointer(x0, y0, false);
		ui.pointer(x0, y0, true); // (its handle taken where it is)
	}
	ui.pointer(held ? kb_plunge_x : x0, y1, true); // (where the handle stands at the volume)
	kb_pressing = false;
	kb_plunging = plunging == i;
	kb_plunge_ml = next;
	kb_plunge_x = held ? kb_plunge_x : x0;
	kb_plunge_y = y1;
	spoken = text_of("%.0f mL", next);
}

auto Ui::Impl::plunger_graduation(int index) const -> double {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const glass::Vessel *g = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
	return g != nullptr && g->graduation_ml > 0.0 ? g->graduation_ml : 1.0;
}

} // namespace lab

