// The replay library (Stage 243, GAME_SPEC §13.14, §18 D23; docs/TDD_243_REPLAY_LIBRARY.md; the roadmap's T-COM-3): the
// experiments list's replays, the player's own and the folders of others': a level played in a journal a row (who
// played it, the level and what it is to this game, its length, how it ended, its rules), sorted, filtered, opened
// where its level begins or at a chapter.
#include "ui_impl.hpp"

#include "lab/search.hpp"

#include <algorithm>

namespace lab {

namespace {

// the columns: their key, heading, x from the row's left and width
struct Column {
	const char *key, *heading;
	float x, w;
};

const std::vector<Column> &columns() {
	static const std::vector<Column> c = {
		{ "when", "when", 0, 150 },
		{ "player", "player", 150, 150 },
		{ "level", "level", 300, 330 },
		{ "length", "length", 630, 80 },
		{ "outcome", "outcome", 710, 160 },
	};
	return c;
}

// complete first, then how far it went, failed, none
int outcome_rank(const ReplayLevel &l) {
	if (l.state == "complete") {
		return 3000;
	}
	if (l.state == "running") {
		return 2000 + (l.steps > 0 ? (1000 * l.step) / l.steps : 0) / 2;
	}
	return l.state == "failed" ? 1000 : 0;
}

std::string folder_name(const std::string &path) {
	std::string p = path;
	while (!p.empty() && (p.back() == '/' || p.back() == '\\')) {
		p.pop_back();
	}
	const size_t slash = p.find_last_of("/\\");
	return slash == std::string::npos ? p : p.substr(slash + 1);
}

} // namespace

auto Ui::Impl::library_rows() const -> std::vector<LibraryRow> {
	std::vector<LibraryRow> rows;
	// the host's journals, then (Stage 245) each pack's replays, its source the pack ("pack: <name>"), its label the file's
	std::vector<std::pair<std::string, std::string>> listed = journals_listed;
	for (const auto &[pack, p] : packs_read) {
		for (const std::string &path : p.replays) {
			const size_t slash = path.rfind('/');
			std::string file = path.substr(slash == std::string::npos ? 0 : slash + 1);
			listed.emplace_back(pack_journal_name(pack, path), file.substr(0, file.rfind(".jsonl")));
		}
	}
	for (const auto &[name, label] : listed) {
		LibraryRow base;
		base.name = name;
		base.when = label;
		const auto folder = sources.find(name);
		const bool of_pack = name.rfind("pack:", 0) == 0 && name.find('/') != std::string::npos;
		base.source = folder != sources.end() ? folder->second : of_pack ? "pack: " + name.substr(5, name.find('/') - 5) : std::string();
		const std::map<std::string, ReplaySummary> &read = of_pack ? pack_summaries : summaries;
		const auto s = read.find(name);
		if (s == read.end()) {
			rows.push_back(base); // (not read: its label alone)
			continue;
		}
		const ReplaySummary &summary = s->second;
		base.player = summary.player.empty() ? std::string("anonymous") : summary.player;
		if (summary.levels.empty()) {
			LibraryRow r = base;
			r.title = "the free lab";
			r.seconds = summary.seconds;
			r.length = length_text(summary.seconds);
			r.end_frame = summary.frames;
			rows.push_back(r);
			continue;
		}
		for (size_t k = 0; k < summary.levels.size(); ++k) {
			const ReplayLevel &l = summary.levels[k];
			LibraryRow r = base;
			r.level = static_cast<int>(k);
			r.title = l.level.title;
			r.standing = judge_level(l.level).said();
			r.seconds = l.end_seconds - l.seconds;
			r.length = length_text(r.seconds);
			r.outcome = l.outcome().empty() ? std::string("no tutorial") : l.outcome();
			r.rank = outcome_rank(l);
			r.rules = l.rules;
			r.frame = k == 0 ? -1 : l.frame; // (the first from the journal's start)
			r.end_frame = l.end_frame;
			rows.push_back(r);
		}
	}
	// the filter: every word of it a word of the row's (search.hpp: a prefix, a part, a slip or two)
	if (!library_filter.empty()) {
		std::erase_if(rows, [&](const LibraryRow &r) {
			return !search::matches(library_filter, search::words(r.when + " " + r.player + " " + r.title + " " + r.standing + " " + r.outcome + " " + r.rules + " " + r.source));
		});
	}
	const auto key = [&](const LibraryRow &r) -> std::pair<double, std::string> {
		if (library_sort == "player") {
			return { 0.0, r.player };
		}
		if (library_sort == "level") {
			return { 0.0, r.title + " " + r.standing };
		}
		if (library_sort == "length") {
			return { r.seconds, {} };
		}
		if (library_sort == "outcome") {
			return { static_cast<double>(r.rank), {} };
		}
		return { 0.0, r.when + " " + r.name };
	};
	std::stable_sort(rows.begin(), rows.end(), [&](const LibraryRow &a, const LibraryRow &b) {
		const auto ka = key(a), kb = key(b);
		return library_down ? kb < ka : ka < kb;
	});
	return rows;
}

// the chapters of the row shown: its level's (from where it begins to where it is left)
auto Ui::Impl::library_chapters() const -> std::vector<ReplayChapter> {
	std::vector<ReplayChapter> out;
	const auto s = summaries.find(library_chapters_of);
	if (s == summaries.end()) {
		return out;
	}
	const ReplaySummary &summary = s->second;
	int64_t first = 0, last = summary.frames;
	if (library_chapters_level >= 0 && library_chapters_level < static_cast<int>(summary.levels.size())) {
		first = summary.levels[static_cast<size_t>(library_chapters_level)].frame;
		last = summary.levels[static_cast<size_t>(library_chapters_level)].end_frame;
	}
	for (const ReplayChapter &c : summary.chapters) {
		if (c.frame >= first && (c.frame < last || (c.frame == last && last == summary.frames))) {
			out.push_back(c);
		}
	}
	return out;
}

// where each of the library's controls is ("library:*"; an empty rect: none such)
// (Stage 262) every name library_rect knows (the element tree's: those it finds a rectangle for are on the screen)
auto Ui::Impl::library_names() const -> std::vector<std::string> {
	std::vector<std::string> out{ "library:filter", "library:folder", "library:back", "library:page:previous", "library:page:next" };
	for (const Column &c : columns()) {
		out.push_back(std::string("library:sort:") + c.key);
	}
	for (int n = 0; n < LIBRARY_ROWS; ++n) {
		for (const char *p : { "library:row:", "library:chapter:", "library:chapters:", "library:compare:" }) {
			out.push_back(p + std::to_string(n));
		}
	}
	for (int n = 0; n < static_cast<int>(replay_folders.size()); ++n) {
		out.push_back("library:folder:" + std::to_string(n));
	}
	return out;
}

auto Ui::Impl::library_rect(const std::string &name) const -> Rect {
	if (comparing) {
		return Rect{}; // (Stage 249: the comparison in its place)
	}
	const Rect r = menu_rect();
	if (name == "library:filter") {
		return library_chapters_of.empty() ? Rect{ r.x + 20, r.y + 50, 380, 32 } : Rect{};
	}
	if (name == "library:folder") {
		return library_chapters_of.empty() ? Rect{ r.x + 420, r.y + 50, 250, 32 } : Rect{};
	}
	if (name == "library:back") {
		return library_chapters_of.empty() ? Rect{} : Rect{ r.x + r.w - 280, r.y + 50, 260, 32 };
	}
	if (name == "library:page:previous") {
		return library_page > 0 ? Rect{ r.x + 20, r.y + MENU_TOP + LIBRARY_ROW * LIBRARY_ROWS + 6, 180, 30 } : Rect{};
	}
	if (name == "library:page:next") {
		const size_t count = library_chapters_of.empty() ? library_rows().size() : library_chapters().size();
		return static_cast<size_t>((library_page + 1) * LIBRARY_ROWS) < count ? Rect{ r.x + 220, r.y + MENU_TOP + LIBRARY_ROW * LIBRARY_ROWS + 6, 180, 30 } : Rect{};
	}
	if (library_chapters_of.empty()) {
		for (const Column &c : columns()) {
			if (name == std::string("library:sort:") + c.key) {
				return Rect{ r.x + 16 + c.x, r.y + 88, c.w - 8, 26 };
			}
		}
	}
	const auto numbered = [&](const char *prefix, int &n) {
		const std::string p(prefix);
		if (name.rfind(p, 0) != 0) {
			return false;
		}
		n = std::atoi(name.c_str() + p.size());
		return true;
	};
	int n = 0;
	if (numbered("library:row:", n) || numbered("library:chapter:", n)) {
		const bool chapter = name.rfind("library:chapter:", 0) == 0;
		if (chapter == library_chapters_of.empty() || n < 0 || n >= LIBRARY_ROWS) {
			return Rect{};
		}
		const size_t count = chapter ? library_chapters().size() : library_rows().size();
		return static_cast<size_t>(library_page * LIBRARY_ROWS + n) < count ? library_row(n) : Rect{};
	}
	if (numbered("library:chapters:", n)) {
		const Rect row = library_rect("library:row:" + std::to_string(n));
		return row.w > 0 ? Rect{ row.x + row.w - 110, row.y + 8, 100, 30 } : Rect{};
	}
	if (numbered("library:compare:", n)) { // (Stage 249)
		const Rect row = library_rect("library:row:" + std::to_string(n));
		return row.w > 0 ? Rect{ row.x + row.w - 220, row.y + 8, 100, 30 } : Rect{};
	}
	if (numbered("library:folder:", n)) {
		if (!library_chapters_of.empty() || n < 0 || n >= static_cast<int>(replay_folders.size())) {
			return Rect{};
		}
		return Rect{ r.x + 420 + 200 * static_cast<float>(n), r.y + r.h - 44, 190, 30 };
	}
	return Rect{};
}

auto Ui::Impl::library_press(float x, float y) -> bool {
	if (comparing) {
		return compare_press(x, y); // (Stage 249)
	}
	const auto pressed = [&](const std::string &name) { return library_rect(name).has(x, y); };
	library_typing = pressed("library:filter");
	if (library_typing) {
		return true;
	}
	if (pressed("library:folder")) {
		replay_folder_asked = true;
		return true;
	}
	if (pressed("library:back")) {
		library_chapters_of.clear();
		library_page = 0;
		return true;
	}
	if (pressed("library:page:previous")) {
		--library_page;
		return true;
	}
	if (pressed("library:page:next")) {
		++library_page;
		return true;
	}
	for (const Column &c : columns()) {
		if (pressed(std::string("library:sort:") + c.key)) {
			library_down = library_sort == c.key ? !library_down : (std::string(c.key) == "when" || std::string(c.key) == "outcome");
			library_sort = c.key;
			library_page = 0;
			return true;
		}
	}
	for (int n = 0; n < static_cast<int>(replay_folders.size()); ++n) {
		if (pressed("library:folder:" + std::to_string(n))) {
			replay_folders.erase(replay_folders.begin() + n);
			settings_changed = true; // (the host lists again without it)
			return true;
		}
	}
	for (int n = 0; n < LIBRARY_ROWS; ++n) {
		const size_t at = static_cast<size_t>(library_page * LIBRARY_ROWS + n);
		if (library_chapters_of.empty()) {
			if (pressed("library:compare:" + std::to_string(n))) {
				// (Stage 249) the first row chosen, then the second: the host reads both journals
				const LibraryRow row = library_rows()[at];
				const ComparePick pick{ row.name, row.player + " - " + row.title, row.level };
				if (compare_first && compare_first->name == pick.name && compare_first->level == pick.level) {
					compare_first.reset();
				} else if (compare_first) {
					compare_picks[0] = *compare_first;
					compare_picks[1] = pick;
					compare_first.reset();
					compare_asked = nlohmann::json::array({ nlohmann::json::array({ compare_picks[0].name, compare_picks[0].level }), nlohmann::json::array({ pick.name, pick.level }) }).dump();
					side_by.reset();
					compare_runs[0].reset();
					compare_runs[1].reset();
					compare_failed.clear();
					comparing = true;
				} else {
					compare_first = pick;
				}
				return true;
			}
			if (pressed("library:chapters:" + std::to_string(n))) {
				const std::vector<LibraryRow> rows = library_rows();
				library_chapters_of = rows[at].name;
				library_chapters_level = rows[at].level;
				library_page = 0;
				return true;
			}
			if (pressed("library:row:" + std::to_string(n))) {
				const LibraryRow row = library_rows()[at];
				replay_asked = row.name;
				replay_asked_frame = row.frame;
				set_menu(false);
				return true;
			}
		} else if (pressed("library:chapter:" + std::to_string(n))) {
			const ReplayChapter c = library_chapters()[at];
			replay_asked = library_chapters_of;
			replay_asked_frame = c.frame > 0 ? c.frame : -1;
			set_menu(false);
			return true;
		}
	}
	if (!menu_rect().has(x, y)) {
		set_menu(false);
	}
	return true;
}

auto Ui::Impl::type_library(Ui::Key key, uint32_t codepoint) -> bool {
	if (!menu_replays || !library_typing) {
		return false;
	}
	if (key == Ui::KeyText && codepoint >= 32 && codepoint < 127) {
		if (library_filter.size() < 60) {
			library_filter += static_cast<char>(codepoint);
		}
	} else if (key == Ui::KeyBackspace) {
		if (!library_filter.empty()) {
			library_filter.pop_back();
		}
	} else if (key == Ui::KeyEnter || key == Ui::KeyEscape) {
		library_typing = false;
	}
	library_page = 0;
	return true;
}

auto Ui::Impl::paint_library() -> void {
	if (comparing) {
		paint_compare(); // (Stage 249)
		return;
	}
	const Rect r = menu_rect();
	text(r.x + 20, r.y + 34, "Replays", INK, 20);
	if (!library_chapters_of.empty()) {
		std::string of = library_chapters_of;
		for (const LibraryRow &row : library_rows()) {
			if (row.name == library_chapters_of && row.level == library_chapters_level) {
				of = row.player + " - " + row.title + " (" + row.when + ")";
			}
		}
		text(r.x + 140, r.y + 34, "chapters of " + of, DIM, 16);
		button(library_rect("library:back"), "back to the replays", false, 15);
		const std::vector<ReplayChapter> chapters = library_chapters();
		for (int n = 0; n < LIBRARY_ROWS; ++n) {
			const size_t at = static_cast<size_t>(library_page * LIBRARY_ROWS + n);
			if (at >= chapters.size()) {
				break;
			}
			const Rect row = library_row(n);
			rect_fill(row, BUTTON);
			const ReplayChapter &c = chapters[at];
			text(row.x + 12, row.y + 30, length_text(c.seconds), DIM, 16);
			text(row.x + 110, row.y + 30, c.level ? "the level begins: " + c.words : c.words, c.level ? GUIDE : INK, 17);
		}
		if (chapters.empty()) {
			text(r.x + 24, r.y + MENU_TOP + 34, "nothing done in it", DIM, 18);
		}
	} else {
		text(r.x + 140, r.y + 34, "yours, and the folders of others' you add: a level played a row", DIM, 15);
		const Rect f = library_rect("library:filter");
		rect_fill(f, BACKGROUND);
		outline(f, library_typing ? GUIDE : GRID, library_typing ? 3 : 1);
		text(f.x + 10, f.y + 22, library_filter.empty() && !library_typing ? std::string("filter: a player, a level, an outcome") : library_filter + (library_typing ? "_" : ""), library_filter.empty() && !library_typing ? DIM : INK, 15);
		button(library_rect("library:folder"), "add a folder of replays", false, 15);
		for (const Column &c : columns()) {
			const bool by = library_sort == c.key;
			text(r.x + 16 + c.x + 4, r.y + 108, std::string(c.heading) + (by ? (library_down ? " v" : " ^") : ""), by ? INK : DIM, 15);
		}
		const std::vector<LibraryRow> rows = library_rows();
		for (int n = 0; n < LIBRARY_ROWS; ++n) {
			const size_t at = static_cast<size_t>(library_page * LIBRARY_ROWS + n);
			if (at >= rows.size()) {
				break;
			}
			const LibraryRow &w = rows[at];
			const Rect row = library_row(n);
			rect_fill(row, BUTTON);
			const float x = row.x + 4;
			text(x + columns()[0].x, row.y + 22, w.when, INK, 15);
			text(x + columns()[1].x, row.y + 22, w.player, INK, 15);
			text(x + columns()[2].x, row.y + 22, w.title, INK, 16);
			text(x + columns()[3].x, row.y + 22, w.length, INK, 15);
			text(x + columns()[4].x, row.y + 22, w.outcome, w.rank >= 3000 ? GUIDE : INK, 15);
			std::string under = w.standing;
			for (const std::string &part : { w.rules.empty() ? std::string() : "rules: " + w.rules, w.source.empty() ? std::string() : "from " + w.source }) {
				if (!part.empty()) {
					under += (under.empty() ? "" : " - ") + part;
				}
			}
			text(x + columns()[1].x, row.y + 40, under, DIM, 13);
			if (summaries.count(w.name) != 0) {
				button(library_rect("library:chapters:" + std::to_string(n)), "chapters", false, 13);
				const bool first = compare_first && compare_first->name == w.name && compare_first->level == w.level;
				button(library_rect("library:compare:" + std::to_string(n)), first ? "compared: A" : compare_first ? "with this" : "compare", first, 13); // (Stage 249)
			}
		}
		if (rows.empty()) {
			text(r.x + 24, r.y + MENU_TOP + 34, journals_listed.empty() ? "no session kept yet" : "none matches the filter", DIM, 18);
		}
		if (!replay_folders.empty()) {
			text(r.x + 24, r.y + r.h - 22, "folders (press to take one away):", DIM, 14);
		}
		for (int n = 0; n < static_cast<int>(replay_folders.size()); ++n) {
			button(library_rect("library:folder:" + std::to_string(n)), folder_name(replay_folders[static_cast<size_t>(n)]) + "  x", false, 13);
		}
	}
	if (library_rect("library:page:previous").w > 0) {
		button(library_rect("library:page:previous"), "earlier page", false, 14);
	}
	if (library_rect("library:page:next").w > 0) {
		button(library_rect("library:page:next"), "next page", false, 14);
	}
}

bool Ui::read_journal(std::string_view name, std::string_view text, std::string &why) {
	impl_->collect();
	ReplaySummary s;
	if (!summarize_journal(text, s, why)) {
		impl_->summaries.erase(std::string(name));
		return false;
	}
	// (Stage 245) one of the player's own of a level not the game's: its text kept, for "make a pack"'s "with my replays"
	if (impl_->kept_for_packs(name, s)) {
		impl_->journal_texts[std::string(name)] = std::string(text);
	} else {
		impl_->journal_texts.erase(std::string(name));
	}
	impl_->summaries[std::string(name)] = std::move(s);
	return true;
}

int64_t Ui::replay_asked_frame() const {
	return impl_->replay_asked_frame;
}

bool Ui::take_replay_folder_asked() {
	impl_->collect();
	const bool was = impl_->replay_folder_asked;
	impl_->replay_folder_asked = false;
	return was;
}

void Ui::add_replay_folder(std::string_view path) {
	impl_->collect();
	const std::string p(path);
	if (!p.empty() && std::find(impl_->replay_folders.begin(), impl_->replay_folders.end(), p) == impl_->replay_folders.end()) {
		impl_->replay_folders.push_back(p);
		impl_->settings_changed = true;
	}
}

std::vector<std::string> Ui::replay_folders() const {
	return impl_->replay_folders;
}

} // namespace lab
