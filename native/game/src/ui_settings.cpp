// The settings (Stage 238, GAME_SPEC §13.13, docs/TDD_238_SETTINGS.md; the roadmap's T-COM-2): the player's
// preferences (chem-settings/1), kept by the host, and the rules of a lab that is the player's, in one panel of the
// experiments' list
#include "ui_impl.hpp"

#include "lab/knobs.hpp"
#include "lab/schema.hpp"
#include "lab/search.hpp"

#include <iterator>

namespace lab {

namespace {

// the rules the panel sets, each a cycle of values: its key, its label, its values as the limits write them and as
// the panel shows them
struct RuleRow {
	const char *key, *label;
	std::vector<std::string> values, shown;
};

const std::vector<RuleRow> &rule_rows() {
	static const std::vector<RuleRow> rows = {
		{ "debug", "the debug panel", { "true", "false" }, { "shown", "hidden" } },
		{ "readings", "readings", { "truth", "instruments" }, { "the truth", "by instruments" } },
		{ "sensing", "monitors and goals read", { "truth", "instruments" }, { "the truth", "by instruments" } },
		{ "card_values", "the cards' live values", { "true", "false" }, { "shown", "hidden" } },
		{ "report_truth", "the report's truth", { "after_check", "never" }, { "after its check", "never" } },
		{ "speed_most", "the clock at most", { "", "1000", "100", "10", "1" }, { "no limit", "1000x", "100x", "10x", "1x" } },
	};
	return rows;
}

// a rule's value as the lab holds it
std::string rule_value(const LabView &v, const std::string &key) {
	const Limits &l = v.limits;
	if (key == "debug") {
		return l.debug ? "true" : "false";
	}
	if (key == "readings") {
		return v.instruments ? "instruments" : "truth";
	}
	if (key == "sensing") {
		return l.sensing ? "instruments" : "truth";
	}
	if (key == "card_values") {
		return l.card_values ? "true" : "false";
	}
	if (key == "report_truth") {
		return l.report_truth ? "after_check" : "never";
	}
	if (key == "speed_most") {
		return l.speed_most >= 1e6 ? std::string() : text_of("%.0f", l.speed_most);
	}
	return {};
}

const char *journals_shown(const std::string &w) {
	return w == "always" ? "always kept" : w == "never" ? "never kept" : "asked";
}

} // namespace

auto Ui::Impl::settings_json() const -> json {
	json out{ { "format", "chem-settings/1" }, { "threaded", pref_threaded }, { "governor", pref_governor }, { "journals", pref_journals } };
	if (pref_speak) {
		out["speak"] = true; // (Stage 262)
	}
	if (pref_volume != 0.5) {
		out["volume"] = pref_volume; // (Stage 715)
	}
	if (pref_mute) {
		out["mute"] = true;
	}
	if (pref_gas_aid) {
		out["gas_aid"] = true; // (Stage 706)
	}
	if (pref_smells != "shown") {
		out["smells"] = pref_smells; // (Stage 1992)
	}
	if (pref_sleep_min != 5.0) {
		out["sleep_min"] = pref_sleep_min; // (Stage 1079)
	}
	if (pref_minimised != "ask") {
		out["minimised"] = pref_minimised; // (Stage 1124)
	}
	if (!player.empty()) {
		out["player"] = player;
	}
	json off = json::array();
	for (int k = 0; k < EXPORT_FORMAT_COUNT; ++k) {
		if (!export_on[static_cast<size_t>(k)]) {
			off.push_back(EXPORT_FORMATS[k]);
		}
	}
	out["export_formats_off"] = off;
	if (!replay_folders.empty()) {
		out["replay_folders"] = replay_folders; // (Stage 243)
	}
	return out;
}

// the rules this lab may have set from the panel (§13.13): any but a published challenge's, held while it is played; a
// published level with no tutorial is an open bench, nothing of it a challenge to hold
auto Ui::Impl::open_bench() const -> bool {
	return shown_k >= 0 && shown_k < static_cast<int>(catalogue.size()) && catalogue[static_cast<size_t>(shown_k)].tutorial.empty();
}

auto Ui::Impl::rules_open() const -> bool {
	return level_view().standing != LevelStanding::Published || open_bench();
}

auto Ui::Impl::set_rule(const std::string &key) -> void {
	const LevelView level = level_view();
	if (!rules_open()) {
		message = "held while this level is played as published: \"edit a copy\" to change it";
		return;
	}
	const LabView &v = lab->view();
	json l = limits_json(v.limits);
	l.erase("supplies"); // (not a rule the panel sets: the lab keeps its own)
	for (const RuleRow &row : rule_rows()) {
		if (row.key != key) {
			continue;
		}
		const std::string now = rule_value(v, key);
		size_t i = 0;
		while (i < row.values.size() && row.values[i] != now) {
			++i;
		}
		const std::string next = row.values[(i + 1) % row.values.size()];
		if (key == "speed_most") {
			if (next.empty()) {
				l.erase(key);
			} else {
				l[key] = std::stod(next);
			}
		} else if (next == "true") {
			l.erase(key); // (a default is left out)
		} else if (key == "readings" || key == "sensing") {
			if (next == "truth") {
				l.erase(key);
			} else {
				l[key] = next;
			}
		} else if (key == "report_truth" && next == "after_check") {
			l.erase(key);
		} else {
			l[key] = next == "false" ? json(false) : json(next);
		}
	}
	if (!act({ { "do", "rules" }, { "limits", l } })) {
		return;
	}
	rules_taken(level);
}

// (Stage 269, GAME_SPEC §13.19) a knob of the bench's, from the panel: as a rule, open where the rules are, the command
// the lab's (journalled), the screen's bench and level as a rule leaves them
auto Ui::Impl::set_knob(const std::string &id) -> void {
	if (scope_shown() >= 0 && !knobs::is_model(id)) { // (Stage 360) the scope's area's; (Stage 362) the model's, the bench's
		set_area_knob(id);
		return;
	}
	const LevelView level = level_view();
	if (!rules_open() && !showing_ideal()) {
		message = "held while this level is played as published: \"edit a copy\" to change it";
		return;
	}
	if (lab->ideal() != nullptr) { // (Stage 300, §13.20) a pair's: the lab drawn's knob, its alone (the ideal lab's no rule)
		const bool on = seen().view().knobs.count(id) == 0;
		if (act({ { "do", "knob" }, { "id", id }, { "on", !on }, { "lab", showing_ideal() ? "ideal" : "real" } }) && !showing_ideal()) {
			rules_taken(level);
		}
		return;
	}
	const bool on = lab->view().knobs.count(id) == 0;
	if (!act({ { "do", "knob" }, { "id", id }, { "on", !on } })) {
		return;
	}
	rules_taken(level);
}

// (Stage 386, GAME_SPEC §7 "Instant and inert reactions") the reactions the list shows: those whose law is set, then
// the rated, then the fast equilibria, each in the tables' order; those the typed search matches (by the words of its id)
auto Ui::Impl::laws_listed() const -> std::vector<LabView::LawView> {
	const LabView &v = seen().view();
	std::vector<LabView::LawView> out;
	for (int pass = 0; pass < 3; ++pass) {
		for (const LabView::LawView &r : *v.reaction_laws) {
			if ((v.laws.count(r.id) != 0 ? 0 : r.rated ? 1 : 2) != pass) {
				continue;
			}
			std::string name = r.id;
			std::replace(name.begin(), name.end(), '_', ' ');
			if (laws_typed.empty() || search::matches(laws_typed, search::words(name))) {
				out.push_back(r);
			}
		}
	}
	return out;
}

auto Ui::Impl::laws_per_page() const -> size_t {
	const Rect r = menu_rect();
	const float rows = (r.y + r.h - 16 - (knobs_top() + 40)) / 34;
	return 2 * static_cast<size_t>(std::max(1.0f, rows));
}

// (Stage 386) a reaction's law, from the list: the next of rated (where it has a rate), instant and inert; the one its
// table (and K1) gives it set as "table". Held as a knob is
auto Ui::Impl::set_law(const std::string &id) -> void {
	const LevelView level = level_view();
	if (!rules_open() && !showing_ideal()) {
		message = "held while this level is played as published: \"edit a copy\" to change it";
		return;
	}
	const std::vector<LabView::LawView> &all = *seen().view().reaction_laws;
	const auto at = std::find_if(all.begin(), all.end(), [&](const LabView::LawView &r) { return r.id == id; });
	if (at == all.end()) {
		return;
	}
	const std::string next = at->law == "rated" ? "instant" : at->law == "instant" ? "inert" : at->rated ? "rated" : "instant";
	json c{ { "do", "law" }, { "reaction", id }, { "law", next == at->table ? std::string("table") : next } };
	if (lab->ideal() != nullptr) { // (Stage 300, §13.20) a pair's: the lab drawn's alone
		c["lab"] = showing_ideal() ? "ideal" : "real";
	}
	if (act(c) && !showing_ideal()) {
		rules_taken(level);
	}
}

// (Stage 271, GAME_SPEC §13.19) a preset of the bench's, from the panel: its knobs off, or on again where every one is
// off; held as a knob is
auto Ui::Impl::set_preset(const std::string &id) -> void {
	const knobs::Preset *p = knobs::find_preset(id);
	if (p == nullptr) {
		return;
	}
	if (scope_shown() >= 0) { // (Stage 360) the scope's area's
		set_area_preset(id);
		return;
	}
	const LevelView level = level_view();
	if (!rules_open() && !showing_ideal()) { // (Stage 300: the ideal lab's knobs no rule)
		message = "held while this level is played as published: \"edit a copy\" to change it";
		return;
	}
	bool all_off = true;
	for (const std::string &k : p->off) {
		all_off = all_off && seen().view().knobs.count(k) != 0;
	}
	json c{ { "do", "preset" }, { "id", id }, { "on", all_off } };
	if (lab->ideal() != nullptr) {
		c["lab"] = showing_ideal() ? "ideal" : "real"; // (Stage 300) a pair's: the lab drawn's
	}
	if (!act(c) || showing_ideal()) {
		return;
	}
	rules_taken(level);
}

// the screen's bench takes the rules and the knobs: a reset keeps them, and the level these files are is another
auto Ui::Impl::rules_taken(const LevelView &level) -> void {
	json b = json::parse(bench, nullptr, false);
	if (b.is_object()) {
		const json held = limits_json(lab->view().limits);
		if (held.empty()) {
			b.erase("limits");
		} else {
			b["limits"] = held;
		}
		b["readings"] = lab->view().instruments ? "instruments" : "truth";
		if (lab->view().knobs.empty()) { // (Stage 269)
			b.erase("knobs");
		} else {
			b["knobs"] = lab->view().knobs;
		}
		if (lab->view().areas.empty()) { // (Stage 360) its areas, as the lab has them
			b.erase("areas");
		} else {
			json areas = json::array();
			for (const LabView::AreaView &a : lab->view().areas) {
				json one{ { "at", { a.col, a.row } }, { "size", { a.w, a.h } } };
				if (!a.knobs.empty()) {
					one["knobs"] = a.knobs;
				}
				areas.push_back(std::move(one));
			}
			b["areas"] = areas;
		}
		if (lab->view().laws.empty()) { // (Stage 386) its reactions' laws, as the lab has them
			b.erase("laws");
		} else {
			b["laws"] = lab->view().laws;
		}
		bench = b.dump();
	}
	if (level.standing != LevelStanding::Free) {
		// (§13.12) a level whose rules were set is an edited copy of it (a copy's: of what it was copied from)
		const bool copied = level.standing != LevelStanding::Yours && level.standing != LevelStanding::Published && !level.from_id.empty();
		const json source = copied ? json{ { "id", level.from_id }, { "sha256", level.from_sha256 } } : json{ { "id", level.id }, { "sha256", level.sha256 } };
		level_record = json{ { "id", level.id }, { "title", level.title }, { "sha256", level_files() }, { "from", source } };
		level_record_files = level_files();
	}
	if (speed > lab->view().limits.speed_most) {
		speed = lab->view().limits.speed_most;
	}
	shown_k = shown_now();
	refresh();
}

auto Ui::Impl::settings_press(float x, float y) -> bool {
	if (!menu_settings) {
		return false;
	}
	settings_naming = settings_rect("settings:name").has(x, y);
	if (settings_naming) {
		settings_typed = player;
		return true;
	}
	const auto pressed = [&](const char *name) { return settings_rect(name).has(x, y); };
	if (pressed("settings:threaded")) {
		pref_threaded = !pref_threaded;
		settings_changed = true;
	} else if (pressed("settings:governor")) {
		pref_governor = !pref_governor;
		settings_changed = true;
	} else if (pressed("settings:speak")) {
		pref_speak = !pref_speak; // (Stage 262, §13.18: the game reads aloud what the keyboard's focus comes to)
		settings_changed = true;
	} else if (pressed("settings:volume_down") || pressed("settings:volume_up")) {
		// (Stage 715, §13.22) the sound's volume a tenth down or up, its mute let go
		const double step = pressed("settings:volume_up") ? 0.1 : -0.1;
		pref_volume = std::clamp(std::floor((pref_volume + step) * 10.0 + 0.5) / 10.0, 0.0, 1.0);
		pref_mute = false;
		settings_changed = true;
	} else if (pressed("settings:mute")) {
		pref_mute = !pref_mute;
		settings_changed = true;
	} else if (pressed("settings:sleep_down") || pressed("settings:sleep_up")) {
		// (Stage 1079, §13.23) the minutes to sleep with no input, to the next stop down or up (0: never)
		static constexpr double STOPS[] = { 0, 1, 2, 5, 10, 15, 30, 60 };
		const bool up = pressed("settings:sleep_up");
		double next = up ? STOPS[std::size(STOPS) - 1] : 0.0;
		for (const double stop : STOPS) {
			if (up && stop > pref_sleep_min && stop < next) {
				next = stop;
			}
			if (!up && stop < pref_sleep_min && stop > next) {
				next = stop;
			}
		}
		pref_sleep_min = up && pref_sleep_min >= STOPS[std::size(STOPS) - 1] ? pref_sleep_min : next;
		settings_changed = true;
	} else if (pressed("settings:minimised")) {
		// (Stage 1124, §13.23) the game when its window is minimised: asked, paused, running on
		pref_minimised = pref_minimised == "ask" ? "pause" : pref_minimised == "pause" ? "run" : "ask";
		settings_changed = true;
	} else if (pressed("settings:sleep")) {
		set_menu(false); // (Stage 1079) asleep now, the panel shut
		fall_asleep();
		woke_down = true; // (its own press, until let go, does not wake it)
	} else if (pressed("settings:gas_aid")) {
		pref_gas_aid = !pref_gas_aid; // (Stage 706, §12.5: an aid, each gas a mouth sends tinted)
		settings_changed = true;
	} else if (pressed("settings:smells")) {
		pref_smells = pref_smells == "shown" ? "still" : pref_smells == "still" ? "off" : "shown"; // (Stage 1992, §12.5)
		settings_changed = true;
	} else if (pressed("settings:journals")) {
		pref_journals = pref_journals == "ask" ? "always" : pref_journals == "always" ? "never" : "ask";
		settings_changed = true;
	} else if (pressed("settings:edit_copy")) {
		if (shown_k >= 0 && !rules_open()) {
			const Experiment e = catalogue[static_cast<size_t>(shown_k)];
			std::string why;
			const json file = json::parse(e.bench, nullptr, false);
			if (!file.is_discarded() && author_open(file, std::string(), why, e.tutorial)) {
				author.from = author_from(e);
			} else {
				message = why;
			}
		}
	} else {
		for (int k = 0; k < EXPORT_FORMAT_COUNT; ++k) {
			if (pressed((std::string("settings:format:") + EXPORT_FORMATS[k]).c_str())) {
				export_on[static_cast<size_t>(k)] = !export_on[static_cast<size_t>(k)];
				settings_changed = true;
				return true;
			}
		}
		for (const RuleRow &row : rule_rows()) {
			if (pressed((std::string("settings:rule:") + row.key).c_str())) {
				set_rule(row.key);
				return true;
			}
		}
		for (const knobs::Def &d : knobs::catalogue()) { // (Stage 269)
			if (knob_shown(d) && pressed(("settings:knob:" + d.id).c_str())) {
				set_knob(d.id);
				return true;
			}
		}
		if (pressed("settings:scope")) { // (Stage 360) the knobs' scope: the bench's, then each area's in turn
			const int n = static_cast<int>(areas_now().size());
			knob_scope = n == 0 ? -1 : scope_shown() + 1 >= n ? -1 : scope_shown() + 1;
			return true;
		}
		if (pressed("settings:scope:new")) {
			start_brush();
			return true;
		}
		if (pressed("settings:scope:remove")) {
			remove_area();
			return true;
		}
		// (Stage 386) the reactions' laws: from the kinetics' tab, its search, its page, a row pressed
		laws_typing = knob_group == LAWS_TAB && pressed("settings:laws:search");
		if (laws_typing) {
			return true;
		}
		if (knob_group == "kinetics" && pressed("settings:laws")) {
			knob_group = LAWS_TAB;
			laws_page = 0;
			return true;
		}
		if (knob_group == LAWS_TAB && pressed("settings:laws:page")) {
			const size_t pages = std::max<size_t>(1, (laws_listed().size() + laws_per_page() - 1) / laws_per_page());
			laws_page = static_cast<int>((static_cast<size_t>(laws_page) + 1) % pages);
			return true;
		}
		if (knob_group == LAWS_TAB) {
			for (const LabView::LawView &r : laws_listed()) {
				if (pressed(("settings:law:" + r.id).c_str())) {
					set_law(r.id);
					return true;
				}
			}
		}
		for (const char *g : knobs::GROUP_IDS) { // (Stage 270)
			if (pressed((std::string("settings:knobs:") + g).c_str())) {
				knob_group = g;
				return true;
			}
		}
		if (pressed((std::string("settings:knobs:") + knobs::PRESETS_TAB).c_str())) { // (Stage 271)
			knob_group = knobs::PRESETS_TAB;
			return true;
		}
		for (const knobs::Preset &p : knobs::presets()) {
			if (knob_group == knobs::PRESETS_TAB && pressed(("settings:preset:" + p.id).c_str())) {
				set_preset(p.id);
				return true;
			}
			if (knob_group == knobs::PRESETS_TAB && pressed(("settings:ideal:" + p.id).c_str())) { // (Stage 300)
				set_ideal(p.id);
				return true;
			}
		}
		if (!menu_rect().has(x, y)) {
			set_menu(false);
		}
	}
	return true;
}

auto Ui::Impl::type_settings(Ui::Key key, uint32_t codepoint) -> bool {
	if (!menu_settings) {
		return false;
	}
	if (laws_typing) { // (Stage 386) the reactions' search
		if (key == Ui::KeyText && codepoint >= 32 && codepoint < 127) {
			if (laws_typed.size() < 40) {
				laws_typed += static_cast<char>(codepoint);
				laws_page = 0;
			}
		} else if (key == Ui::KeyBackspace) {
			if (!laws_typed.empty()) {
				laws_typed.pop_back();
				laws_page = 0;
			}
		} else if (key == Ui::KeyEnter || key == Ui::KeyEscape) {
			laws_typing = false;
		}
		return true;
	}
	if (!settings_naming) {
		if (key == Ui::KeyEscape) {
			set_menu(false);
		}
		return true;
	}
	if (key == Ui::KeyText && codepoint >= 32 && codepoint < 127) {
		if (settings_typed.size() < 40) {
			settings_typed += static_cast<char>(codepoint);
		}
	} else if (key == Ui::KeyBackspace) {
		if (!settings_typed.empty()) {
			settings_typed.pop_back();
		}
	} else if (key == Ui::KeyEnter) {
		player = settings_typed;
		settings_naming = false;
		settings_changed = true;
	} else if (key == Ui::KeyEscape) {
		settings_naming = false;
	}
	return true;
}

// where each of the panel's controls is ("menu:settings", "settings:*"; an empty rect: none such)
// (Stage 262) every name settings_rect knows (the element tree's: those it finds a rectangle for are on the screen)
auto Ui::Impl::settings_names() const -> std::vector<std::string> {
	std::vector<std::string> out{ "settings:name", "settings:threaded", "settings:governor", "settings:journals", "settings:speak", "settings:volume_down", "settings:volume_up", "settings:mute", "settings:gas_aid", "settings:smells", "settings:sleep_down", "settings:sleep_up", "settings:sleep", "settings:minimised", "settings:edit_copy" };
	for (int k = 0; k < EXPORT_FORMAT_COUNT; ++k) {
		out.push_back(std::string("settings:format:") + EXPORT_FORMATS[k]);
	}
	for (const RuleRow &r : rule_rows()) {
		out.push_back(std::string("settings:rule:") + r.key);
	}
	out.push_back("settings:scope"); // (Stage 360)
	out.push_back("settings:scope:new");
	if (scope_shown() >= 0) {
		out.push_back("settings:scope:remove");
	}
	for (const char *g : knobs::GROUP_IDS) {
		out.push_back(std::string("settings:knobs:") + g);
	}
	out.push_back(std::string("settings:knobs:") + knobs::PRESETS_TAB);
	for (const knobs::Def &d : knobs::catalogue()) {
		if (knob_shown(d)) {
			out.push_back("settings:knob:" + d.id);
		}
	}
	for (const knobs::Preset &p : knobs::presets()) {
		if (knob_group == knobs::PRESETS_TAB) {
			out.push_back("settings:preset:" + p.id);
			out.push_back("settings:ideal:" + p.id); // (Stage 300)
		}
	}
	if (knob_group == "kinetics") { // (Stage 386)
		out.push_back("settings:laws");
	}
	if (knob_group == LAWS_TAB) {
		out.push_back("settings:laws:search");
		out.push_back("settings:laws:page");
		const std::vector<LabView::LawView> listed = laws_listed();
		const size_t per = laws_per_page(), start = static_cast<size_t>(laws_page) * per;
		for (size_t i = start; i < listed.size() && i < start + per; ++i) {
			out.push_back("settings:law:" + listed[i].id);
		}
	}
	return out;
}

namespace {
constexpr float SETTINGS_ROW = 42; // (Stage 538: heat's thirteen knobs, seven rows of them, inside the panel)
} // namespace

auto Ui::Impl::knobs_top() const -> float {
	return menu_rect().y + MENU_TOP - 20 + SETTINGS_ROW * (7.6f + static_cast<float>(rule_rows().size()) + 1.1f);
}

auto Ui::Impl::settings_rect(const std::string &name) const -> Rect {
	const Rect r = menu_rect();
	const float x = r.x + 470, w = 300, h = 34;
	const auto row = [&](float n) { return r.y + MENU_TOP - 20 + SETTINGS_ROW * n; };
	if (name == "settings:name") {
		return Rect{ x, row(0), w + 160, h };
	}
	if (name == "settings:threaded") {
		return Rect{ x, row(1), w, h };
	}
	if (name == "settings:governor") {
		return Rect{ x, row(2), w, h };
	}
	if (name == "settings:journals") {
		return Rect{ x, row(3), w, h };
	}
	if (name == "settings:speak") {
		return Rect{ x + w + 20, row(1), 170, h }; // (Stage 262)
	}
	if (name == "settings:volume_down") { // (Stage 715) the sound's: its volume between - and +, its mute under them
		return Rect{ x + w + 20, row(2), 34, h };
	}
	if (name == "settings:volume_up") {
		return Rect{ x + w + 156, row(2), 34, h };
	}
	if (name == "settings:mute") {
		return Rect{ x + w + 20, row(3), 170, h };
	}
	if (name == "settings:sleep_down") { // (Stage 1079) the minutes to sleep, between - and +; "sleep now" under the formats
		return Rect{ x, row(4), 34, h };
	}
	if (name == "settings:sleep_up") {
		return Rect{ x + 156, row(4), 34, h };
	}
	if (name == "settings:sleep") {
		return Rect{ x, row(5.8f), 200, h };
	}
	if (name == "settings:minimised") { // (Stage 1124) beside "sleep now"
		return Rect{ x + 210, row(5.8f), 260, h };
	}
	if (name == "settings:gas_aid") {
		return Rect{ x + w + 20, row(4), 170, h }; // (Stage 706; Stage 715's sound in its row 2)
	}
	if (name == "settings:smells") {
		return smells != nullptr ? Rect{ x + w + 20, row(5.8f), 170, h } : Rect{}; // (Stage 1992: none where the copy has no table)
	}
	for (int k = 0; k < EXPORT_FORMAT_COUNT; ++k) {
		if (name == std::string("settings:format:") + EXPORT_FORMATS[k]) {
			return Rect{ x + 67 * static_cast<float>(k), row(4.9f), 61, h };
		}
	}
	if (name == "settings:edit_copy") {
		return rules_open() ? Rect{} : Rect{ x + w + 20, row(6.5f), 150, h };
	}
	for (size_t i = 0; i < rule_rows().size(); ++i) {
		if (name == std::string("settings:rule:") + rule_rows()[i].key) {
			return Rect{ x, row(7.6f + static_cast<float>(i)), w, h };
		}
	}
	// (Stage 269) the knobs under the rules: (Stage 270) a tab a group, then the group's in two columns, a label, then its
	// button, closer than the rows over them
	const float knobs_at = knobs_top();
	for (size_t g = 0; g <= knobs::KNOB_GROUPS; ++g) { // (Stage 271: and the presets' after them)
		if (name == std::string("settings:knobs:") + (g < knobs::KNOB_GROUPS ? knobs::GROUP_IDS[g] : knobs::PRESETS_TAB)) {
			return Rect{ r.x + 392 + 86 * static_cast<float>(g), knobs_at - 46, 82, 30 }; // (Stage 362: six; Stage 405: seven)
		}
	}
	// (Stage 360) the knobs' scope, left of the tabs: the bench's or an area's, a new area, the area taken away
	if (name == "settings:scope") {
		return Rect{ r.x + 96, knobs_at - 46, 124, 30 };
	}
	if (name == "settings:scope:new") {
		return Rect{ r.x + 224, knobs_at - 46, 86, 30 };
	}
	if (name == "settings:scope:remove") {
		return scope_shown() >= 0 ? Rect{ r.x + 314, knobs_at - 46, 72, 30 } : Rect{};
	}
	if (knob_group == LAWS_TAB) { // (Stage 386) the reactions' laws: a search and a page, then two columns of rows
		if (name == "settings:laws:search") {
			return Rect{ r.x + 24, knobs_at, 300, 30 };
		}
		if (name == "settings:laws:page") {
			return Rect{ r.x + 340, knobs_at, 150, 30 };
		}
		if (name.rfind("settings:law:", 0) == 0) {
			const std::vector<LabView::LawView> listed = laws_listed();
			const size_t per = laws_per_page(), rows = per / 2, start = static_cast<size_t>(laws_page) * per;
			for (size_t i = start; i < listed.size() && i < start + per; ++i) {
				if (name == "settings:law:" + listed[i].id) {
					const size_t j = i - start;
					return Rect{ r.x + 24 + 490 * static_cast<float>(j / rows) + 330, knobs_at + 40 + 34 * static_cast<float>(j % rows), 120, 30 };
				}
			}
		}
		return Rect{};
	}
	if (knob_group == knobs::PRESETS_TAB) { // (Stage 271) the presets, as the knobs are
		const std::vector<knobs::Preset> &all = knobs::presets();
		const size_t per = (all.size() + 1) / 2;
		for (size_t i = 0; i < all.size(); ++i) {
			// (Stage 300) its "set", then its "ideal": the pair made with it
			const Rect set{ r.x + 300 + 500 * static_cast<float>(i / per), knobs_at + 36 * static_cast<float>(i % per), 110, 30 };
			if (name == "settings:preset:" + all[i].id) {
				return set;
			}
			if (name == "settings:ideal:" + all[i].id) {
				return Rect{ set.x + 116, set.y, 110, 30 };
			}
		}
	}
	std::vector<const knobs::Def *> shown;
	for (const knobs::Def &d : knobs::catalogue()) {
		if (knob_shown(d)) {
			shown.push_back(&d);
		}
	}
	const size_t per = (shown.size() + 1) / 2;
	if (name == "settings:laws") { // (Stage 386) under the kinetics' first column
		return knob_group == "kinetics" ? Rect{ r.x + 300, knobs_at + 32 * static_cast<float>(per), 170, 28 } : Rect{};
	}
	for (size_t i = 0; i < shown.size(); ++i) {
		if (name == "settings:knob:" + shown[i]->id) {
			return Rect{ r.x + 300 + 500 * static_cast<float>(i / per), knobs_at + 32 * static_cast<float>(i % per), 170, 28 }; // (Stage 514: six rows of heat's inside the panel)
		}
	}
	return Rect{};
}

auto Ui::Impl::paint_settings() -> void {
	const Rect r = menu_rect();
	text(r.x + 20, r.y + 74, "Settings: yours, kept between runs", INK, 18); // (Stage 1865: under the tabs)
	const auto label = [&](const char *name, const std::string &words) {
		const Rect c = settings_rect(name);
		text(r.x + 24, c.y + 24, words, INK, 16);
	};
	// the player's
	const Rect n = settings_rect("settings:name");
	label("settings:name", "your name, in your replays");
	rect_fill(n, BACKGROUND);
	outline(n, settings_naming ? GUIDE : GRID, settings_naming ? 3 : 1);
	text(n.x + 10, n.y + 24, settings_naming ? settings_typed + "_  (Enter keeps it)" : player.empty() ? std::string("anonymous: click to type a name") : player, settings_naming || !player.empty() ? INK : DIM, 16);
	label("settings:threaded", "the lab's steps on a thread of their own");
	button(settings_rect("settings:threaded"), pref_threaded ? "on" : "off", pref_threaded, 15);
	label("settings:governor", "the rays held to the frame's time");
	button(settings_rect("settings:governor"), pref_governor ? "on" : "off", pref_governor, 15);
	button(settings_rect("settings:speak"), pref_speak ? "read aloud: on" : "read aloud: off", pref_speak, 15);
	// (Stage 715, §13.22) the sound
	button(settings_rect("settings:volume_down"), "-", false, 15);
	button(settings_rect("settings:volume_up"), "+", false, 15);
	{
		const Rect v = settings_rect("settings:volume_down");
		text(v.x + 44, v.y + 24, "sound " + text_of("%.0f", pref_volume * 100.0) + " %", pref_mute ? DIM : INK, 15);
	}
	button(settings_rect("settings:mute"), pref_mute ? "muted (M)" : "mute (M)", pref_mute, 15);
	// (Stage 1079, §13.23) asleep, the player away
	label("settings:sleep_down", "asleep when left alone (Z: now)");
	button(settings_rect("settings:sleep_down"), "-", false, 15);
	button(settings_rect("settings:sleep_up"), "+", false, 15);
	{
		const Rect v = settings_rect("settings:sleep_down");
		text(v.x + 44, v.y + 24, pref_sleep_min > 0.0 ? "after " + text_of("%.0f", pref_sleep_min) + " min" : std::string("never"), INK, 15);
	}
	button(settings_rect("settings:sleep"), "sleep now (Z)", false, 15);
	button(settings_rect("settings:minimised"), pref_minimised == "pause" ? "when minimised: paused" : pref_minimised == "run" ? "when minimised: runs on" : "when minimised: asked", pref_minimised != "ask", 15); // (Stage 1124)
	button(settings_rect("settings:gas_aid"), pref_gas_aid ? "gases tinted: on" : "gases tinted: off", pref_gas_aid, 15);
	if (smells != nullptr) {
		button(settings_rect("settings:smells"), pref_smells == "off" ? "smells: off" : pref_smells == "still" ? "smells: still" : "smells: shown", pref_smells != "off", 15); // (Stage 1992)
	}
	label("settings:journals", "a session's journal, as the game closes");
	button(settings_rect("settings:journals"), journals_shown(pref_journals), pref_journals != "ask", 15);
	label("settings:format:docx", "the notebook's export writes"); // (Stage 1865: beside its buttons; it lay on the line over them)
	for (int k = 0; k < EXPORT_FORMAT_COUNT; ++k) {
		const std::string name = std::string("settings:format:") + EXPORT_FORMATS[k];
		button(settings_rect(name), EXPORT_FORMATS[k], export_on[static_cast<size_t>(k)], 15);
	}
	// the rules (§13.13): this lab's
	const LevelView level = level_view();
	const bool open = rules_open();
	const float heading = settings_rect("settings:rule:debug").y - 46;
	text(r.x + 20, heading + 24, "this lab's rules", INK, 18);
	const std::string says = level.standing == LevelStanding::Free ? "the free lab: set here, a reset keeps them"
				 : open	 ? "set here, a reset keeps them: then an edited copy of " + level.title
					 : "held while " + level.title + " is played as published";
	text(r.x + 200, heading + 24, says, DIM, 15);
	if (!open) {
		button(settings_rect("settings:edit_copy"), "edit a copy", false, 14);
	}
	const LabView &v = lab->view();
	const LabView &kv = seen().view(); // (Stage 300: a pair's knobs, the lab drawn's)
	for (const RuleRow &row : rule_rows()) {
		const std::string name = std::string("settings:rule:") + row.key;
		label(name.c_str(), row.label);
		const std::string now = rule_value(v, row.key);
		size_t i = 0;
		while (i < row.values.size() && row.values[i] != now) {
			++i;
		}
		const std::string shown = i < row.shown.size() ? row.shown[i] : now + "x";
		button(settings_rect(name), open ? shown : shown + " (held)", open && i > 0, 15);
	}
	// (Stage 269, GAME_SPEC §13.19) the bench's knobs: each phenomenon on, or off as its ideal limit
	{
		const Rect tab = settings_rect(std::string("settings:knobs:") + knobs::GROUP_IDS[0]);
		// (Stage 360) the knobs of: the bench, or one of its areas (its own over the bench's), a new area, none
		const int scope = scope_shown();
		text(r.x + 20, tab.y + 22, "knobs of", INK, 17);
		const std::string bench_is = showing_ideal() ? "the ideal bench" : "the bench"; // (Stage 300: a pair's, the lab drawn's)
		button(settings_rect("settings:scope"), scope < 0 ? bench_is : "area " + std::to_string(scope + 1) + " of " + std::to_string(areas_now().size()), scope >= 0, 15);
		button(settings_rect("settings:scope:new"), "+ an area", brushing, 15);
		if (scope >= 0) {
			button(settings_rect("settings:scope:remove"), "remove", false, 15);
		}
		for (const char *g : knobs::GROUP_IDS) {
			size_t off = 0; // (how many of the group's are off, on its tab)
			for (const knobs::Def &d : knobs::catalogue()) {
				off += knobs::group_of(d) == g && kv.knobs.count(d.id) != 0 ? 1 : 0;
			}
			off += g == std::string("kinetics") ? kv.laws.size() : 0; // (Stage 386: its reactions' laws set)
			button(settings_rect(std::string("settings:knobs:") + g), off > 0 ? std::string(g) + " (" + std::to_string(off) + ")" : std::string(g),
				g == knob_group || (knob_group == LAWS_TAB && g == std::string("kinetics")), 14);
		}
		button(settings_rect(std::string("settings:knobs:") + knobs::PRESETS_TAB), knobs::PRESETS_TAB, knob_group == knobs::PRESETS_TAB, 14);
		for (const knobs::Preset &p : knobs::presets()) { // (Stage 271) a preset: all its knobs off, or not
			const Rect c = settings_rect("settings:preset:" + p.id);
			if (c.w <= 0.0f) {
				continue;
			}
			bool all_off = true;
			for (const std::string &k : p.off) {
				bool off = kv.knobs.count(k) != 0 || (scope >= 0 && knobs::is_model(k)); // (Stage 362: an area's leaves the model's to the bench)
				if (scope >= 0 && !knobs::is_model(k)) { // (Stage 360) an area's: its own, or as the bench
					const std::map<std::string, bool> &own = areas_now()[static_cast<size_t>(scope)].knobs;
					const auto set = own.find(k);
					off = set != own.end() ? !set->second : off;
				}
				all_off = all_off && off;
			}
			text(c.x - 200, c.y + 21, p.label, INK, 15);
			const bool here = open || showing_ideal(); // (Stage 300: the ideal lab's knobs no rule)
			button(c, std::string(all_off ? "set: all off" : "set") + (here ? "" : " (held)"), here && all_off, 15);
			const json made = json::parse(lab->shadow_made().empty() ? std::string("null") : lab->shadow_made());
			const bool paired = made.is_object() && made.value("preset", "") == p.id && !made.contains("knobs");
			button(settings_rect("settings:ideal:" + p.id), paired ? "ideal: on" : "ideal", paired, 15);
		}
		for (const knobs::Def &d : knobs::catalogue()) {
			if (!knob_shown(d)) {
				continue;
			}
			const Rect c = settings_rect("settings:knob:" + d.id);
			const bool bench_off = kv.knobs.count(d.id) != 0;
			text(c.x - 276, c.y + 21, d.label, INK, 15);
			const bool here = open || showing_ideal();
			if (scope >= 0) { // (Stage 360) an area's: its own, or as the bench
				const std::map<std::string, bool> &own = areas_now()[static_cast<size_t>(scope)].knobs;
				const auto set = own.find(d.id);
				const bool off = set != own.end() ? !set->second : bench_off;
				button(c, std::string(off ? "off: ideal" : "on") + (set != own.end() ? "" : " (bench)") + (here ? "" : " (held)"), here && off, 15);
				continue;
			}
			button(c, std::string(bench_off ? "off: ideal" : "on") + (here ? "" : " (held)"), here && bench_off, 15);
		}
		const bool here = open || showing_ideal();
		if (knob_group == "kinetics") { // (Stage 386) the reactions' laws, a list of their own
			const Rect c = settings_rect("settings:laws");
			text(c.x - 276, c.y + 21, "each reaction's law", INK, 15);
			button(c, kv.laws.empty() ? std::string("as its table") : std::to_string(kv.laws.size()) + " set", !kv.laws.empty(), 15);
		}
		if (knob_group == LAWS_TAB) {
			const Rect s = settings_rect("settings:laws:search");
			rect_fill(s, BACKGROUND);
			outline(s, laws_typing ? GUIDE : GRID, laws_typing ? 3 : 1);
			text(s.x + 10, s.y + 21, laws_typing ? laws_typed + "_" : laws_typed.empty() ? std::string("search the reactions") : laws_typed, laws_typing || !laws_typed.empty() ? INK : DIM, 15);
			const std::vector<LabView::LawView> listed = laws_listed();
			const size_t per = laws_per_page(), pages = std::max<size_t>(1, (listed.size() + per - 1) / per);
			button(settings_rect("settings:laws:page"), "page " + std::to_string(laws_page + 1) + " of " + std::to_string(pages), false, 15);
			text(r.x + 510, s.y + 21, "rated: at its rate; instant: at its equilibrium each step; inert: never", DIM, 14);
			if (listed.empty()) {
				text(r.x + 24, s.y + 66, "no reaction matches", DIM, 15);
			}
			for (size_t i = static_cast<size_t>(laws_page) * per; i < listed.size() && i < static_cast<size_t>(laws_page + 1) * per; ++i) {
				const LabView::LawView &one = listed[i];
				const Rect c = settings_rect("settings:law:" + one.id);
				std::string name = one.id;
				std::replace(name.begin(), name.end(), '_', ' ');
				text(c.x - 326, c.y + 21, name.size() > 40 ? typeset::start_of(name, 39) + "." : name, INK, 14);
				const bool set = kv.laws.count(one.id) != 0;
				button(c, one.law + (here ? "" : " (held)"), here && set, 14);
			}
		}
	}
}

std::string Ui::settings() const {
	impl_->collect();
	return impl_->settings_json().dump();
}

void Ui::set_standing_tags(bool on) {
	impl_->tags.standing = on;
	if (!on) {
		impl_->tags.of.clear(); // (switched off: gone at once)
	}
}

bool Ui::set_settings(std::string_view settings_json, std::string &why) {
	impl_->collect();
	if (!schema::check(settings_json, "chem-settings/1", why)) {
		why = "not the settings: " + why;
		return false;
	}
	const json s = json::parse(settings_json);
	Impl &m = *impl_;
	m.player = s.value("player", "");
	m.pref_threaded = s.value("threaded", true);
	m.pref_governor = s.value("governor", true);
	m.pref_journals = s.value("journals", "ask");
	m.pref_speak = s.value("speak", false); // (Stage 262)
	m.pref_volume = std::clamp(s.value("volume", 0.5), 0.0, 1.0); // (Stage 715)
	m.pref_mute = s.value("mute", false);
	m.pref_gas_aid = s.value("gas_aid", false); // (Stage 706)
	m.pref_smells = s.value("smells", "shown"); // (Stage 1992)
	m.pref_sleep_min = std::clamp(s.value("sleep_min", 5.0), 0.0, 600.0); // (Stage 1079)
	m.pref_minimised = s.value("minimised", "ask"); // (Stage 1124)
	m.replay_folders = s.value("replay_folders", std::vector<std::string>{}); // (Stage 243)
	const std::vector<std::string> off = s.value("export_formats_off", std::vector<std::string>{});
	for (int k = 0; k < Impl::EXPORT_FORMAT_COUNT; ++k) {
		m.export_on[static_cast<size_t>(k)] = std::find(off.begin(), off.end(), Impl::EXPORT_FORMATS[k]) == off.end();
	}
	return true;
}

bool Ui::take_settings_changed() {
	impl_->collect();
	const bool was = impl_->settings_changed;
	impl_->settings_changed = false;
	return was;
}

std::string Ui::player() const {
	return impl_->player;
}

} // namespace lab
