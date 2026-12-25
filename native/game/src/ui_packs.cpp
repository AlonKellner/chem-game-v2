// Level packs on the screen (Stage 245, GAME_SPEC §13.15; docs/TDD_245_PACKS.md §3.2): the list's "packs" panel, in
// its place as the settings' is: "import a pack" (asked of the host), the packs read, and "make a pack" of the player's
// own levels (each ticked, with their replays or not, named): made, listed at once and given to the host to write
// under user://packs/. Laid out once (packs_layout), from which it is painted, pressed and located.
#include "ui_impl.hpp"

#include "lab/pack.hpp"

#include <algorithm>

namespace lab {

namespace {

using json = nlohmann::json;
using Widget = Ui::Impl::InspectWidget;

constexpr size_t PACK_ROWS = 12; // the player's levels listed at once

} // namespace

auto Ui::Impl::packs_layout() const -> std::vector<InspectWidget> {
	std::vector<Widget> out;
	const Rect m = menu_rect();
	const float x = m.x + 24, w = m.w - 48;
	const auto label = [&](float y, const std::string &s, uint32_t color = DIM, float size = 15) { out.push_back(Widget{ "", Rect{ x, y, w, 0 }, Widget::Text, s, "", false, color, size }); };
	const auto pressable = [&](const std::string &name, Rect r, const std::string &shown, bool on = false) { out.push_back(Widget{ name, r, Widget::Button, shown, "", on }); };
	float y = m.y + 92;
	label(y, "Packs: levels handed on as one zip file, read from user://packs/", INK, 18);
	y += 20;
	pressable("packs:import", Rect{ x, y, 220, 34 }, "import a pack");
	y += 62;
	if (packed.empty()) {
		label(y, "No packs yet: import one, or make one of your own levels below.");
		y += 24;
	}
	for (const auto &[name, levels] : packed) {
		const auto read = packs_read.find(name);
		const size_t replays = read == packs_read.end() ? 0 : read->second.replays.size();
		label(y, name + ": " + std::to_string(levels.size()) + (levels.size() == 1 ? " level" : " levels") +
				(replays == 0 ? std::string() : ", " + std::to_string(replays) + (replays == 1 ? " replay" : " replays")), INK);
		y += 24;
	}
	y += 24;
	label(y, "Make a pack of your own levels", INK, 18);
	y += 14;
	if (yours.empty()) {
		label(y + 16, "You have none yet: \"author a new bench\", or \"edit a copy\" of a level, and keep it.");
		return out;
	}
	for (size_t k = 0; k < yours.size() && k < PACK_ROWS; ++k) {
		const Experiment &e = yours[k];
		const bool on = pack_ticked.count(e.id) != 0;
		pressable("packs:level:" + e.id, Rect{ x, y, w * 0.6f, 30 }, (on ? "[x] " : "[  ] ") + e.title, on);
		y += 34;
	}
	y += 8;
	pressable("packs:replays", Rect{ x, y, 260, 30 }, pack_replays ? "[x] with my replays" : "[  ] with my replays", pack_replays);
	y += 44;
	out.push_back(Widget{ "packs:name", Rect{ x, y, 360, 34 }, Widget::Field, pack_typed.empty() && !pack_naming ? "its name (letters, digits, _ and -)" : pack_typed, pack_typed });
	pressable("packs:make", Rect{ x + 372, y, 180, 34 }, "make the pack");
	return out;
}

auto Ui::Impl::packs_rect(std::string_view what, Rect &r) const -> bool {
	if (what == "menu:packs") {
		r = packs_button();
		return menu;
	}
	if (!menu || !menu_packs || what.substr(0, 6) != "packs:") {
		return false;
	}
	for (const Widget &w : packs_layout()) {
		if (!w.name.empty() && w.name == what) {
			r = w.r;
			return true;
		}
	}
	return false;
}

auto Ui::Impl::packs_press(float x, float y) -> bool {
	if (packs_button().has(x, y)) {
		menu_packs = !menu_packs;
		menu_settings = false;
		menu_replays = false;
		menu_models = false; // (Stage 1207)
		pack_naming = false;
		return true;
	}
	if (!menu_packs) {
		return false;
	}
	pack_naming = false;
	for (const Widget &w : packs_layout()) {
		if (w.name.empty() || !w.r.has(x, y)) {
			continue;
		}
		if (w.name == "packs:import") {
			import_asked = true; // (the host shows its file dialog: take_import_asked)
			message = "import a pack: choose its zip";
		} else if (w.name == "packs:replays") {
			pack_replays = !pack_replays;
		} else if (w.name == "packs:name") {
			pack_naming = true;
		} else if (w.name == "packs:make") {
			pack_make();
		} else if (w.name.rfind("packs:level:", 0) == 0) {
			const std::string id = w.name.substr(12);
			if (pack_ticked.erase(id) == 0) {
				pack_ticked.insert(id);
			}
		}
		return true;
	}
	return true; // (the panel's own: a press elsewhere in the list is nothing)
}

auto Ui::Impl::type_packs(Ui::Key key, uint32_t codepoint) -> bool {
	if (!menu || !menu_packs) {
		return false;
	}
	if (!pack_naming) {
		if (key == Ui::KeyEscape) {
			menu_packs = false;
		}
		return true;
	}
	if (key == Ui::KeyText && codepoint < 128 && pack_typed.size() < 40) {
		const char c = static_cast<char>(codepoint);
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-') {
			pack_typed += c;
		}
	} else if (key == Ui::KeyBackspace && !pack_typed.empty()) {
		pack_typed.pop_back();
	} else if (key == Ui::KeyEscape) {
		pack_naming = false;
	} else if (key == Ui::KeyEnter) {
		pack_naming = false;
		pack_make();
	}
	return true;
}

// the ticked levels made into a pack: listed at once (refused: said, nothing written), then given to the host
auto Ui::Impl::pack_make() -> void {
	if (!pack_name_ok(pack_typed)) {
		message = "a pack's name: letters, digits, _ and -, at most forty";
		return;
	}
	std::vector<PackLevel> levels;
	std::set<std::string> taken; // (the journals put in already)
	for (const Experiment &e : yours) {
		if (pack_ticked.count(e.id) == 0) {
			continue;
		}
		PackLevel l;
		l.entry = e.entry;
		l.bench = e.bench_file;
		l.tutorial = e.tutorial;
		if (pack_replays) {
			l.replays = replays_of(e, taken); // (each of the player's journals of this level, by its identity)
		}
		levels.push_back(std::move(l));
	}
	if (levels.empty()) {
		message = "tick a level or more to make a pack";
		return;
	}
	std::string bytes, why;
	if (!make_pack(levels, bytes, why)) {
		message = why;
		return;
	}
	const bool replacing = packed.count(pack_typed) != 0;
	if (!pack_list(pack_typed, bytes, why)) {
		message = why;
		return;
	}
	packs_made.push_back(exports::File{ pack_typed + ".zip", bytes });
	size_t replays = 0;
	for (const PackLevel &l : levels) {
		replays += l.replays.size();
	}
	message = "pack " + pack_typed + ": " + std::to_string(levels.size()) + (levels.size() == 1 ? " level" : " levels") +
			(replays == 0 ? std::string() : ", " + std::to_string(replays) + (replays == 1 ? " replay" : " replays")) + (replacing ? ", in place of the one of its name" : "") +
			", written to user://packs/";
	pack_ticked.clear();
}

// (245.4) a journal whose text "with my replays" may want: the player's own (no folder of others', no pack's) with a
// level in it that is not one of the game's, by identity
auto Ui::Impl::kept_for_packs(std::string_view name, const ReplaySummary &s) const -> bool {
	if (sources.count(std::string(name)) != 0 || name.rfind("pack:", 0) == 0) {
		return false;
	}
	return std::any_of(s.levels.begin(), s.levels.end(), [&](const ReplayLevel &l) {
		return !l.level.sha256.empty() && std::none_of(builtin.begin(), builtin.end(), [&](const Experiment &x) { return x.sha256 == l.level.sha256; });
	});
}

// (245.4) the player's journals of a level, by its identity, newest first; each journal once in a pack (`taken`: the
// first ticked level it played has it)
auto Ui::Impl::replays_of(const Experiment &e, std::set<std::string> &taken) const -> std::vector<std::string> {
	std::vector<std::string> out;
	for (const auto &[name, label] : journals_listed) {
		const auto text = journal_texts.find(name);
		const auto s = summaries.find(name);
		if (text == journal_texts.end() || s == summaries.end() || taken.count(name) != 0) {
			continue;
		}
		if (std::any_of(s->second.levels.begin(), s->second.levels.end(), [&](const ReplayLevel &l) { return l.level.sha256 == e.sha256; })) {
			out.push_back(text->second);
			taken.insert(name);
		}
	}
	return out;
}

auto Ui::Impl::paint_packs() -> void {
	for (const Widget &w : packs_layout()) {
		switch (w.kind) {
		case Widget::Text:
			text(w.r.x, w.r.y, w.label, w.color, w.size);
			break;
		case Widget::Button:
			button(w.r, w.label, w.on, 15);
			break;
		case Widget::Field:
			rect_fill(w.r, pack_naming ? rgba(30, 30, 30) : rgba(24, 24, 24));
			outline(w.r, pack_naming ? GUIDE : GRID, pack_naming ? 2.0f : 1.0f);
			text(w.r.x + 8, w.r.y + w.r.h / 2 + 6, pack_naming ? pack_typed + "_" : w.label, pack_naming || !pack_typed.empty() ? INK : DIM, 16);
			break;
		}
	}
}

} // namespace lab
