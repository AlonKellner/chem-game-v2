// The inverse of Ui::locate (Stage 234, GAME_SPEC §13.11 The tutorial recorder; §18 D18): the names on the screen now,
// each family's from what the screen holds, and the name of what is at a place: the smallest area holding it of the
// first tier (a control before an item, an item before the bench's squares and the cabinet), a valued name's value read
// back from the place.
#include "lab/scan.hpp"
#include "ui_impl.hpp"
#include "chem/math.hpp"

#include "lab/conditions.hpp"
#include "lab/signals.hpp"

#include <cmath>
#include <limits>

namespace lab {

namespace {

bool starts(std::string_view s, std::string_view prefix) {
	return s.substr(0, prefix.size()) == prefix;
}

// what a person can place: two decimals
std::string share_text(double u) {
	return text_of("%g", std::round(std::clamp(u, 0.0, 1.0) * 100.0) / 100.0);
}

// a bench's centimetre to a thousandth, its zeros trimmed (as a tutorial writes it: "100.426,1.4")
std::string cm_text(double cm) {
	std::string t = text_of("%.3f", cm);
	while (t.back() == '0') {
		t.pop_back();
	}
	if (t.back() == '.') {
		t.pop_back();
	}
	return t == "-0" ? "0" : t;
}

// a name's tier: a control's 0, an item's 1, a region's 2 (the bench's squares, the cabinet, the trash, the outbox)
int tier_of(std::string_view name, bool laying) {
	if (starts(name, "tubing:") && name.ends_with(":off")) {
		return -1; // (Stage 673) a chosen tubing's menu, over what it stands on: the press takes it first (tubing_press)
	}
	if (starts(name, "page:predict:pick:") || name == "page:predict:search") {
		return -1; // (Stage 1404) the calculator's search, over the page: the press takes it first (pred_press)
	}
	if (starts(name, "square:") || starts(name, "inner:") || name == "cabinet" || name == "trash" || name == "outbox" || (starts(name, "tubing-point:") && !laying)) {
		return 2;
	}
	return starts(name, "item:") || starts(name, "screen:") ? 1 : 0;
}

} // namespace

auto Ui::Impl::names_now() const -> std::vector<std::string> {
	std::vector<std::string> out;
	const auto add = [&](std::string name) { out.push_back(std::move(name)); };
	// the screen's own
	for (const char *n : { "booknote:supplies", "booknote:storage", "booknote:details", "booknote:clock", "booknote:tables" }) {
		add(n); // (Stage 679) the panels' booknotes, on the screen's edges
	}
	for (const char *n : { "cabinet", "trash", "trash:empty", "outbox", "pause", "check", "reset", "tutorial:strict", "notices", "notices:close", "situation", "debug", "lights",
			     "notebook", "circuit:create", "circuit:close", "circuit:up", "readout:probe:holder", "search:supplies", "search:storage", "speed:1", "tubing:new",
			     "choose:wire", "choose:reset", "report:check", "predict:make", "view:fit", "view:whole", "shadow:real", "shadow:ideal", "shadow:both", "safety:lungs", "safety:eyes", "safety:body", "safety:hands", "gear:goggles", "gear:lab_coat", "gear:gloves", "gear:gas_mask", "safety:room", "safety:caution" }) {
		add(n);
	}
	for (int k = 0; k < 4; ++k) {
		add(std::string("notices:") + level_name(static_cast<Notice::Level>(k)));
	}
	if (author.on && author.tutoring) {
		for (const InspectWidget &w : tutor_layout()) {
			if (!w.name.empty()) {
				add(w.name); // (Stage 237) the tutorial's texts
			}
		}
	}
	for (const char *n : { "author:record", "author:tutorial", "author:test", "test:close", "recorder:end", "recorder:stop", "recorder:discard", "recorder:next" }) {
		add(n); // (the recorder's own: named, so that a press on them is not taken for what lies under them)
	}
	for (int k = 0; k < static_cast<int>(rec.proposed.size()); ++k) {
		add("recorder:check:" + std::to_string(k));
	}
	for (int k = 0; k < DEBUG_BUTTON_COUNT; ++k) {
		add(std::string("debug:") + DEBUG_BUTTONS[k]);
	}
	for (int k = 0; k < DRAWN_KINDS; ++k) {
		add(std::string("drawer:") + DRAWN[k]);
	}
	for (const char *key : themes::KEYS) {
		add(std::string("tab:") + key); // (Stage 241) the cabinet's tabs
	}
	for (int k = 1; k <= storage_count(); ++k) {
		add("slot:" + std::to_string(k));
		add("goal:" + std::to_string(k));
	}
	// the notebook's (and its tabs': the calculator's, the reference's, the planner's; the export panel's)
	for (const char *n : TABS) {
		add(std::string("notebook:") + n);
	}
	for (const char *n : NOTE_BUTTONS) {
		add(std::string("notebook:") + n);
	}
	for (int k = 0; k < MIXTURES_PAGE; ++k) {
		add(std::string("notebook:ref:") + PAGES[k]);
	}
	for (const char *n : KINDS) {
		add(std::string("notebook:calc:") + n);
	}
	// (Stage 1462) no "submit" nor "merge": names with no place on the notebook, told at 6,6 where nothing is painted
	for (const char *n : { "export", "save", "write:label", "write:value", "write", "calc:prev", "calc:next", "calc:note", "calc:compendium", "plan:target", "plan:grams",
			     "plan:purity", "plan:add", "plan:remove", "plan:goal" }) {
		add(std::string("notebook:") + n);
	}
	for (int k = 0; k < EXPORT_FORMAT_COUNT; ++k) {
		add(std::string("notebook:format:") + EXPORT_FORMATS[k]);
	}
	if (notebook_open) {
		for (int k = 0; k < static_cast<int>(calc_fields_of().size()); ++k) {
			add("notebook:calc:field:" + std::to_string(k));
		}
		for (int k = 0; k < static_cast<int>(plan_reactions.size()); ++k) {
			for (const char *n : { "plan:prev:", "plan:next:", "plan:yield:" }) {
				add(std::string("notebook:") + n + std::to_string(k));
			}
		}
		for (const ListRow &r : list_rows()) { // (Stage 1173) the log's rows, the chart's
			add("notebook:" + r.name);
		}
	}
	// (Stage 1277, §13.27) the compendium's search, chips and rows, while its page is shown
	if (compendium_shown()) {
		add("compendium:search");
		if (ptable_door() && !doors_dropped()) {
			add("compendium:ptable");
		} // (Stage 1581) the "periodic table" button atop the list
		for (const auto &[name, r] : comp_chips()) {
			add(name);
		}
		for (const compendium::Row &r : comp().rows) {
			add("compendium:" + r.species);
			add("compendium:open:" + r.species); // (Stage 1295) its "›": its page
		}
	}
	if (drawn_shown(Drawer::Tables)) { // (Stage 1712) the tables' panel's buttons, with the words on them
		for (int k = 0; k < PAGE_COUNT; ++k) {
			if (ref_given(k)) {
				add(std::string("tables:") + page_word(k));
			}
		}
	}
	if (mixtures_shown()) { // (Stage 1730) the mixtures met, a row each
		for (const std::string &id : mixture_rows()) {
			add("mixtures:" + id);
		}
	}
	if (reactions_shown()) { // (Stage 1873) the reactions met, a row each
		Rect r;
		for (const size_t n : reactions_met()) {
			if (met_rect(n, r)) {
				add("met:" + std::to_string(n));
			}
		}
	}
	for (std::string &n : ref_names()) { // (Stage 1486, §13.35) a reference table's rows, markers, "why", while its page is shown
		add(std::move(n));
	}
	// (Stage 1411, §13.33) the table's slots, while it is shown (Stage 1487: its switch retired)
	if (ptable_shown()) {
		for (int z = 1; z <= ptable::SLOTS; ++z) {
			add("ptable:" + std::to_string(z));
		}
		for (const ptable::Block &b : ptable::BLOCKS) {
			add(std::string("ptable:") + b.name);
		}
		if (tab_live() && !doors_dropped()) {
			add("ptable:compounds"); // (Stage 1649) a host without the strip: the table's way back to the list
		}
	}
	for (std::string &n : page_names()) {
		add(std::move(n)); // (Stage 1295, §13.28) a page's parts, while it is shown
	}
	// a tutorial's report and predictions
	if (tutorial) {
		for (int k = 0; k < static_cast<int>(tutorial->report().size()); ++k) {
			add("report:" + std::to_string(k));
			for (int i = 0; i < static_cast<int>(tutorial->report()[static_cast<size_t>(k)].choices.size()); ++i) {
				add("report:" + std::to_string(k) + ":" + std::to_string(i));
			}
		}
		for (int n = 0; n < static_cast<int>(predicted_items().size()); ++n) {
			add("predict:" + std::to_string(n));
		}
	}
	// the pour's panel (Stage 738: its chips, pinned or the hovered pair's)
	if (chips_shown()) {
		for (const char *n : { "panel:pour", "panel:gentle", "panel:invert", "panel:cancel", "panel:mark", "panel:tube", "panel:attach", "panel:bridge", "panel:stand", "panel:heat", "panel:drop", "panel:amount",
				     "panel:slider@0.5" }) {
			add(n);
		}
		for (const auto &[species, r] : tip_buttons()) {
			add("panel:tip:" + species);
		}
	}
	// the parts' (the drawer's parts, the part editor and the goal editor while open)
	for (const auto &[name, r] : part_buttons()) {
		add(name);
	}
	for (const char *n : { "edit:set", "edit:cancel", "edit:name", "edit:remove", "edit:term:add", "edit:says", "edit:contains", "edit:seconds", "edit:value", "edit:item:any",
			     "edit:item:itself", "edit:form:onoff", "edit:form:change" }) {
		add(n);
	}
	for (int r = 0; r < static_cast<int>(draft.terms.size()); ++r) {
		for (const char *f : { "what", "measure", "compare", "value", "remove" }) {
			add("edit:term:" + std::to_string(r) + ":" + f);
		}
	}
	if (draft.edit == Draft::Goal && pick_row >= 0) {
		for (const std::string &q : goal_quantities(lab_table())) {
			add("edit:pick:" + q);
		}
	}
	if (draft.edit != Draft::None) {
		for (int k = 0; k < 3; ++k) {
			add(std::string("edit:writes:") + writes_name(k));
			add(std::string("edit:speed:") + SPEEDS_NAMED[k]);
		}
		for (int k = 0; k < 4; ++k) {
			add(std::string("edit:level:") + level_name(static_cast<Notice::Level>(k)));
		}
		for (const std::string &i : about_list()) {
			add("edit:item:" + i);
		}
		if (sensing_edit()) {
			for (const QuantityKind k : kinds_now()) {
				add(std::string("edit:kind:") + kind_name(k));
			}
			for (const std::string &c : choices_now()) {
				add("edit:material:" + c);
				add("edit:quantity:" + c);
			}
			for (const std::string &c : measures_now()) {
				add("edit:measure:" + c);
			}
		}
		for (const char *op : OP_KEYS) {
			add(std::string("edit:compare:") + op);
		}
		for (int f = 0; f < 2; ++f) {
			add("edit:value:" + std::to_string(f));
		}
		for (const int k : { -3, -2, -1, 1, 2, 3 }) {
			add("edit:nudge:" + std::to_string(k));
		}
		for (const char *side : SIDES) {
			for (const auto &[choice, value] : choices()) {
				add(std::string("edit:") + side + ":" + choice);
			}
			add(std::string("edit:") + side + ":value");
			for (const int k : { -2, -1, 1, 2 }) {
				add(std::string("edit:") + side + ":nudge:" + std::to_string(k));
			}
		}
	}
	// the tubings' (a laid one's middle, a chosen one's "take off")
	for (const TubingView &t : view.tubings) {
		add("tubing:" + t.id);
		add("tubing:" + t.id + ":off");
	}
	// each item's, and its controls' (a valued one's at a value: its value read back from the place)
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &it = view.items[static_cast<size_t>(i)];
		const std::string &id = it.id;
		add("item:" + id);
		for (const char *f : { "stir:", "lock:", "screw:", "pump:", "volts:", "amps:", "light:", "snuff:", "button:", "tare:", "divider:", "clip:", "blank:", "cell:", "port:", "sense:",
				     "outlet:", "probe:", "holder:", "flame:", "frame:", "lens:", "plunger:", "screen:", "hold:", "free:", "lid:", "spin:", "unload:", "wipe:", "relabel:" }) {
			add(f + id);
		}
		if (ScanControls scan; scan_rects(i, scan)) { // (Stage 546) an analytical ultracentrifuge's plot: its cursor
			add("scan:" + id + "@65");
		}
		for (const char *f : { "rpm:", "timer:", "beam:", "scan:" }) { // (Stage 468) a centrifuge's speed and timer; (Stage 546) its scan
			add(f + id + ":+");
			add(f + id + ":-");
		}
		for (const char *f : { "cell:", "nm:" }) {
			add(f + id + ":+");
			add(f + id + ":-");
		}
		if (spectro_buttons(i).empty()) {
			add((it.kind == "vessel" ? "cap:" : "valve:") + id + "@0");
			if (it.gas) { // (Stage 523)
				add("collar:" + id + "@0");
				add("collar:" + id + ":follow");
			}
		} else {
			add("nm:" + id + "@" + text_of("%g", spectro::model().first_nm)); // (a spectrophotometer's slider: its wavelength)
		}
		for (const Jack &j : jacks_of(it.kind, rect(i))) {
			add("jack:" + id + "." + j.name);
		}
	}
	if (selected >= 0 && selected < static_cast<int>(view.items.size())) {
		for (const auto &[what, r] : record_buttons()) {
			add("record:" + id(selected) + ":" + what);
		}
		for (const CameraButton &b : camera_buttons(selected)) {
			add("readout:camera:" + b.name);
		}
	}
	for (const typeset::Laid &l : shown_text.laid) {
		if (!l.run.hover.empty()) {
			add(l.run.hover); // (Stage 1240, §13.25) Ui::show_text's hover runs
		}
	}
	for (const NameSpot &s : names_shown()) {
		if (s.level == 0 && pt_at_screen(s.box.cx(), s.box.cy()) > 0) {
			continue; // (Stage 1411) an open slot's element: the slot is its name of the screen ("ptable:<z>"), its card the element's
		}
		if (std::find(out.begin(), out.end(), s.name) == out.end()) {
			add(s.name); // (Stage 1254, §13.26) the names painted, a panel's and an open card's
		}
	}
	for (const NameCard &c : name_cards) {
		if (c.name.starts_with("name:") && card_of_structure(std::string_view(c.name).substr(5)) == &c) {
			add("card:structure:" + c.name.substr(5)); // (Stage 1423) an open card's structure picture
		}
	}
	return out;
}

// `from`: where a drag began ("" a press): a probe's is put at a place within an item (item:<id>@u,v); a plunger's at a
// volume (plunger:<id>@<mL>); an item carried is put on what stands on the bench, not on itself or what is stored
// (Stage 1191) where the details the right button opened, not yet gone to, hold nothing: what lies under them, as a
// press there shuts them and goes on to it (Ui::Impl::press), and as `locate` finds it there (under_panel)
std::vector<std::string> Ui::take_commands() {
	impl_->collect();
	const std::set<std::string> seen = impl_->commands_seen.value_or(std::set<std::string>());
	impl_->commands_seen.emplace();
	return { seen.begin(), seen.end() };
}

auto Ui::Impl::name_at(float x, float y, std::string_view begun) const -> std::string {
	std::string named = name_through(x, y, begun, false);
	if (named.empty() && under_details_by_right(Drawer::Details) && drawer_shown(Drawer::Details) && panel_open(Drawer::Details).has(x, y)) {
		named = name_through(x, y, begun, true);
	}
	return named;
}

auto Ui::Impl::name_through(float x, float y, std::string_view begun, bool through_right) const -> std::string {
	// (Stage 679) a booknote's own; over an open panel, its space's (nothing of the room under it)
	for (const Drawer d : { Drawer::Supplies, Drawer::Storage, Drawer::Details, Drawer::Menu, Drawer::Tables }) {
		if (booknote_rect(d).has(x, y)) {
			return std::string("booknote:") + booknote_name(d);
		}
	}
	if (std::string card; begun.empty() && name_card_at(x, y, card)) {
		return card; // (Stage 1254, §13.26) a name's card, over everything: a name in it, or the card
	}
	// (Stage 1954) the second cards' rows and the parts card's, over a vessel they lie on (the card opens below its title, over its own
	// vessel): a press there is the card's (parts_card_press, slot_card_press), so the place is named for it, as `locate` has it
	if (begun.empty() && !covered_by_panels(x, y)) {
		const auto in_card = [&](const char *family, bool open, const Rect &at, size_t rows, const auto &row) -> std::string {
			if (!open || !at.has(x, y)) {
				return {};
			}
			for (size_t k = 0; k < rows; ++k) {
				if (row(k).has(x, y)) {
					return std::string(family) + std::to_string(k);
				}
			}
			return std::string(family) + "card";
		};
		if (std::string n = in_card("parts-card:", parts_card.open, parts_card.at, parts_card.rows.size(), [&](size_t k) { return parts_card.rows[k].second; }); !n.empty()) {
			return n;
		}
		if (std::string n = in_card("slot-card:", slot_card.open, slot_card.at, slot_card.rows.size(), [&](size_t k) { return slot_card.rows[k].second; }); !n.empty()) {
			return n;
		}
	}
	to_panel(x, y, through_right);
	const bool point = starts(begun, "probe:");
	if (starts(begun, "plunger:")) {
		const std::string id(begun.substr(8, begun.find('@') == std::string_view::npos ? std::string_view::npos : begun.find('@') - 8));
		const int i = item_index(id);
		if (i < 0) {
			return {};
		}
		const ItemView &it = view.items[static_cast<size_t>(i)];
		const int most = static_cast<int>(std::ceil(std::max({ it.nominal_ml, it.plunger_ml, 1.0 }) * 1.2));
		int best_ml = -1;
		double best_d = std::numeric_limits<double>::infinity();
		for (int ml = 0; ml <= most; ++ml) {
			Rect h;
			if (!plunger_handle(i, ml, h)) {
				continue;
			}
			float hx = h.cx(), hy = h.cy();
			to_screen(hx, hy);
			const double d = chem::portable::hypot(static_cast<double>(hx - x), static_cast<double>(hy - y));
			if (d < best_d) {
				best_d = d;
				best_ml = ml;
			}
		}
		return best_ml < 0 ? std::string() : "plunger:" + id + "@" + std::to_string(best_ml);
	}
	const std::string carried = starts(begun, "item:") ? std::string(begun.substr(5)) : std::string();
	// where it is in the room (the view's inverse), for a room's names
	float rx = x, ry = y;
	to_layout(rx, ry); // (Stage 290: a panel's point as it is)
	if (drag >= 0 && carried == id(drag)) {
		// (Stage 508) an empty pipette in hand, its tip in a vessel's liquid: the height it draws at, as `locate` puts the
		// hand there (but where the hand is at the vessel's own place: that name puts it there too)
		const Rect held = rect(drag);
		const float tip_x = rx - grab_x + held.w / 2, tip_y = ry - grab_y + held.h;
		const int in = tip_in(drag, tip_x, tip_y);
		const std::optional<double> mm = tip_mm(drag, in, tip_y);
		float ox = 0.0f, oy = 0.0f;
		if (mm && !(locate_area("item:" + id(in), ox, oy, nullptr) && chem::portable::hypot(static_cast<double>(ox - x), static_cast<double>(oy - y)) <= 3.0)) {
			return "depth:" + id(in) + ":" + text_of("%.0f", *mm);
		}
	}
	// (Stage 1573) a standing vessel's fill bar, as `locate` has it (Stage 1412's `fill:<id>@<mark>`): the mark under the hand,
	// by the vessel's print, to the mL its marks read; the bar's keys' stop is `fill:<id>` alone
	if (tap_fill < 0 && stand_vessel >= 0) {
		if (const std::optional<Bar> bar = tap_bar(); bar && bar->scale > 0.0 && x >= bar->left && x <= bar->left + BAR_FULL && y >= bar->top() && y <= bar->foot) { // (its ends are its marks 0 and brim)
			// (Stage 1678, S2c) the layers' column read by its own scale: the mark the layer's height there stands at
			const double ml = x >= bar->left + BAR_W + 0.5f * BAR_SIDE_GAP ? layers_ml_at(*bar, y) : x <= bar->left + BAR_W ? bar->ml_at(y) : -1.0;
			if (ml < 0.0) {
				return "fill:" + id(stand_vessel); // (the gap between the columns: the bar's own)
			}
			const double marks = std::clamp(ml, 0.0, bar->capacity) * bar->scale;
			return "fill:" + id(stand_vessel) + "@" + std::to_string(std::lround(marks));
		}
	}
	std::vector<std::string> names = names_now();
	// the bench's square under it (or the open circuit's), and a tubing's point while one is laid
	if (rx >= BENCH.x && ry >= BENCH.y) {
		const int col = static_cast<int>(std::floor((rx - BENCH.x) / square())), row = static_cast<int>(std::floor((ry - BENCH.y) / square()));
		if (col < view.cols && row < view.rows) {
			names.push_back("square:" + std::to_string(col) + "," + std::to_string(row));
		}
	}
	if (!opened.empty()) {
		const Rect g = circuit_grid();
		names.push_back("inner:" + std::to_string(static_cast<int>(std::floor((x - g.x) / 40))) + "," + std::to_string(static_cast<int>(std::floor((y - g.y) / 40))));
	}
	if (laying) {
		names.push_back("tubing-point:" + cm_text(bench_cm_x(rx)) + "," + cm_text(bench_cm_z(ry))); // (Stage 290: the bench's point)
	}
	std::string best;
	int best_tier = 3;
	double best_area = std::numeric_limits<double>::infinity();
	for (const std::string &name : names) {
		float lx = 0.0f, ly = 0.0f;
		Rect a{};
		if (!begun.empty() && name == begun) {
			continue; // (a drag's end is never where it began: a probe's head comes along under the pointer)
		}
		if (!carried.empty() && starts(name, "item:")) {
			const int i = item_index(name.substr(5));
			const std::string &place = i < 0 ? carried : view.items[static_cast<size_t>(i)].place;
			if (name.substr(5) == carried || i < 0 || place == "cabinet" || place == "supplies" || place == "trash" || place == "outbox" || place == "retired") {
				continue; // (stored: not where a carried thing is put)
			}
		}
		if (!locate_area(name, lx, ly, &a)) {
			continue;
		}
		if (!(a.w > 0.0f && a.h > 0.0f)) {
			a = Rect{ lx - 6, ly - 6, 12, 12 }; // (a point alone: a press about it)
		}
		if (room_name(name)) {
			a = on_screen(a);
		}
		a = Rect{ a.x - 1, a.y - 1, a.w + 2, a.h + 2 }; // (a slider's end is its track's edge)
		const int tier = tier_of(name, laying);
		const double area = static_cast<double>(a.w) * a.h;
		if (a.has(x, y) && (tier < best_tier || (tier == best_tier && area < best_area))) {
			best = name;
			best_tier = tier;
			best_area = area;
		}
	}
	// (Stage 1386) a water tap's pillar, drawn below its footprint behind what stands in its sink: the tap's name where a
	// press takes the tap there (item_at), the square's otherwise
	if (carried.empty() && (best.empty() || starts(best, "square:"))) {
		if (const int t = item_at(rx, ry, -1, true); t >= 0 && view.items[static_cast<size_t>(t)].kind == "water_tap") {
			best = "item:" + id(t);
		}
	}
	// a valued name's value, read back from the place
	const size_t at = best.find('@');
	const std::string family = best.substr(0, best.find(':') + 1), id = at == std::string::npos ? std::string() : best.substr(family.size(), at - family.size());
	Rect r;
	if (best == "speed:1") {
		return "speed:" + text_of("%g", speed_at(x));
	}
	if (best == "panel:slider@0.5") {
		const Rect s = pour_slider();
		return "panel:slider@" + share_text((x - s.x) / s.w);
	}
	if (family == "collar:" && at != std::string::npos && collar_rect(item_index(id), r)) {
		return family + id + "@" + share_text(static_cast<double>(x - r.x) / r.w);
	}
	if ((family == "valve:" || family == "cap:" || family == "nm:") && at != std::string::npos && valve_rect(item_index(id), r)) {
		const double u = static_cast<double>(x - r.x) / r.w;
		if (family == "nm:") {
			const double nm = spectro::model().first_nm + std::clamp(u, 0.0, 1.0) * (spectro::model().last_nm - spectro::model().first_nm);
			return "nm:" + id + "@" + text_of("%.0f", nm);
		}
		return family + id + "@" + share_text(u);
	}
	if (ScanControls scan; family == "scan:" && at != std::string::npos && scan_rects(item_index(id), scan)) { // (Stage 546)
		const scan::Model &s = scan::model();
		return "scan:" + id + "@" + text_of("%.1f", s.inner_mm + (s.outer_mm - s.inner_mm) * std::clamp(static_cast<double>((x - scan.plot.x) / scan.plot.w), 0.0, 1.0));
	}
	if (point && family == "item:") {
		// a place within the item, in its own frame (as a probe is put there): the nearest of a grid, a hundredth
		const int i = item_index(best.substr(5));
		double bu = 0.5, bv = 0.5, bd = std::numeric_limits<double>::infinity();
		for (int pass = 0; pass < 2; ++pass) {
			const double step = pass == 0 ? 0.05 : 0.01, u0 = pass == 0 ? 0.0 : bu - 0.05, v0 = pass == 0 ? 0.0 : bv - 0.05;
			const int n = pass == 0 ? 20 : 10;
			for (int a = 0; a <= n; ++a) {
				for (int b = 0; b <= n; ++b) {
					const double u = std::clamp(u0 + a * step, 0.0, 1.0), v = std::clamp(v0 + b * step, 0.0, 1.0);
					float lx = 0.0f, ly = 0.0f;
					place_on(i, u, v, lx, ly);
					to_screen(lx, ly);
					const double d = chem::portable::hypot(static_cast<double>(lx - x), static_cast<double>(ly - y));
					if (d < bd) {
						bd = d;
						bu = u;
						bv = v;
					}
				}
			}
		}
		return best + "@" + share_text(bu) + "," + share_text(bv);
	}
	return best;
}

} // namespace lab
