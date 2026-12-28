// the author mode (Stage 220, GAME_SPEC §13.11; docs/TDD_220_AUTHOR_MODE.md): a bench authored by arranging it
#include "ui_impl.hpp"

namespace lab {

namespace {

// a name a bench is kept by: letters, digits, '_' and '-', one to forty of them
bool keepable(const std::string &name) {
	if (name.empty() || name.size() > 40) {
		return false;
	}
	return std::all_of(name.begin(), name.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'; });
}

} // namespace

// the palette, made once for the tables it was made on (the screen's lab's)
auto Ui::Impl::palette_entries() const -> const std::vector<json> & {
	static std::mutex guard;
	static const chem::SpeciesTable *made_for = nullptr;
	static std::vector<json> entries;
	const std::lock_guard<std::mutex> lock(guard);
	const chem::SpeciesTable *table = lab->tables().species;
	if (made_for != table) {
		entries = palette(*table);
		made_for = table;
	}
	return entries;
}

// the file opened on the screen, its limits not applied and the palette's entries its supplies; what was chosen, chosen
// again by its name
// (Stage 230) as played: the file as a player opens it, its rules (limits) applied, and no palette (Stage 231: no seed of
// a student's)
auto Ui::Impl::author_reopen(const json &file, std::string &why) -> bool {
	json playing = file;
	playing.erase("limits");
	std::vector<std::string> added;
	const std::string bench_json = author.as_student ? file.dump() : with_palette(playing, palette_entries(), added).dump();
	std::unique_ptr<Lab> made = Lab::open(bench_json, why, lab->tables());
	if (!made) {
		return false;
	}
	const std::string chosen = selected >= 0 && selected < supply_base && selected < static_cast<int>(view.items.size()) ? view.items[static_cast<size_t>(selected)].id : std::string();
	begin(std::move(made), "author");
	author.added = std::move(added);
	author.folded = lab->stamp();
	paused = true;
	if (!chosen.empty() && item_index(chosen) >= 0) {
		choose_only(item_index(chosen));
	}
	return true;
}

auto Ui::Impl::author_open(const json &file, const std::string &name, std::string &why, const std::string &tutorial_text) -> bool {
	json f = file.is_object() ? file : json::object();
	if (!f.contains("items")) {
		f["items"] = json::array();
	}
	std::unique_ptr<Tutorial> was = std::move(tutorial);
	if (!author_reopen(f, why)) {
		tutorial = std::move(was);
		return false;
	}
	held_back_shown.clear(); // (Stage 1698: a bench to author is another bench: the last one's notice stands for nothing here)
	held_back_next.clear();
	held_back_for_s = 0.0;
	held_back_alpha = 0.0f;
	tutorial_json.clear();
	clear_report();
	shown_scene.reset();
	shown_k = -1;
	set_menu(false);
	bench = f.dump();
	std::vector<std::string> added = std::move(author.added); // (author_reopen's)
	author = Author{};
	author.added = std::move(added);
	author.on = true;
	author.file = std::move(f);
	author.name = name;
	author.tutorial = tutorial_text.empty() ? json() : json::parse(tutorial_text, nullptr, false); // (Stage 234)
	if (author.tutorial.is_discarded()) {
		author.tutorial = json();
	}
	author.folded = lab->stamp();
	paused = true;
	return true;
}

// after a gesture, nothing in hand: the lab written back as items is the file, opened again; refused (time passed, or
// a file that does not open), the lab before the gesture back and why said
auto Ui::Impl::author_settle() -> void {
	if (!author.on) {
		return;
	}
	paused = true; // (the clock is held while authoring)
	if (author.as_student) {
		author.folded = lab->stamp(); // (Stage 230) a student's view: what is done in it is not the file's
		return;
	}
	if (lab->stamp() == author.folded || drag >= 0 || carrying || down || marquee || pouring || making >= 0) {
		return;
	}
	std::string why;
	const std::string text = lab->bench(why, Lab::BenchForm::items);
	json next;
	if (!text.empty()) {
		next = without_palette(json::parse(text), author.added, author.file.contains("limits") ? author.file.at("limits") : json());
	}
	if (!text.empty() && next == author.file) {
		author.folded = lab->stamp();
		return;
	}
	if (text.empty() || !author_reopen(next, why)) {
		const std::string refused = text.empty() && why.find("time has passed") != std::string::npos ? "arranging passes no time: that is for play" : why;
		std::string no;
		author_reopen(author.file, no);
		message = refused;
		return;
	}
	author.file = std::move(next);
	author.changed = true;
	author.leaving = false;
}

// an item of the file dropped on the cabinet (one of the bench's supplies: its square taken from it), the outbox or the
// trash (out of the file); a copy not yet in the file (just taken out) goes as in play
auto Ui::Impl::author_drop(int index, float x, float y) -> bool {
	if (!author.on || author.as_student || index < 0 || index >= supply_base) {
		return false;
	}
	const bool to_cabinet = CABINET.has(x, y), away = OUTBOX.has(x, y) || TRASH.has(x, y);
	if (!to_cabinet && !away) {
		return false;
	}
	const std::string name = view.items[static_cast<size_t>(index)].id;
	json next = author.file;
	bool found = false;
	for (auto it = next.at("items").begin(); it != next.at("items").end(); ++it) {
		if (it->value("id", "") == name && it->contains("at")) {
			found = true;
			if (away) {
				next.at("items").erase(it);
			} else {
				it->erase("at");
			}
			break;
		}
	}
	if (!found) {
		return false;
	}
	std::string why;
	if (!author_reopen(next, why)) {
		std::string no;
		author_reopen(author.file, no);
		message = why;
		return true;
	}
	author.file = std::move(next);
	author.changed = true;
	author.leaving = false;
	choose_only(-1);
	return true;
}

auto Ui::Impl::author_keep(const std::string &name, std::string &why) -> bool {
	if (!keepable(name)) {
		why = "a bench is kept by a name of letters, digits, _ and -, at most 40 of them";
		return false;
	}
	if (std::any_of(builtin.begin(), builtin.end(), [&](const Experiment &e) { return e.id == name; })) {
		why = "\"" + name + "\" is one of the game's experiments: another name";
		return false;
	}
	const bool tutored = author.tutorial.is_object(); // (Stage 234) its recorded tutorial, kept beside it
	json entry = { { "id", name }, { "title", name }, { "summary", tutored ? "yours: a bench you authored, with its recorded tutorial" : "yours: a bench you authored, played freely" },
		{ "bench", name + "/bench.json" } };
	if (tutored) {
		entry["tutorial"] = name + "/tutorial.json";
	}
	if (author.from.is_object()) {
		entry["from"] = author.from; // (Stage 236, §13.12) the level it was made from
	}
	// (Stage 1225, GAME_SPEC §4.1 "A model"; MODELS.md §6) the bench as kept names the model it was made with, where it
	// is not the official (a bench with none is the official's, any version: no level's identity moves)
	json kept_bench = author.file;
	if (const chemdata::ModelName model = model_of(lab->tables()); model.id != chemdata::OFFICIAL_ID) {
		kept_bench["model"] = { { "id", model.id }, { "version", model.version }, { "hash", model.hash } };
	}
	// in the list now, as the catalogue read again would give it
	json one = { { "format", "chem-experiments/1" }, { "experiments", json::array({ entry }) } };
	one["experiments"][0]["bench"] = kept_bench;
	if (tutored) {
		one["experiments"][0]["tutorial"] = author.tutorial;
	}
	std::vector<Experiment> made;
	if (!parse_catalogue(one, true, {}, made, why)) {
		return false;
	}
	json &kept = authored["experiments"];
	bool replaced = false;
	for (json &e : kept) {
		if (e.value("id", "") == name) {
			e = entry;
			replaced = true;
		}
	}
	if (!replaced) {
		kept.push_back(entry);
	}
	bool listed = false;
	for (Experiment &e : yours) {
		if (e.id == name) {
			e = made.front();
			listed = true;
		}
	}
	if (!listed) {
		yours.push_back(made.front());
	}
	join_catalogue();
	authored_files = { exports::File{ "experiments.json", authored.dump(1, '\t') + "\n" }, exports::File{ name + "/bench.json", kept_bench.dump(1, '\t') + "\n" } };
	if (tutored) {
		json t = author.tutorial;
		t["bench"] = "bench.json"; // (beside it)
		authored_files.push_back(exports::File{ name + "/tutorial.json", t.dump(1, '\t') + "\n" });
	}
	author.name = name;
	author.changed = false;
	author.naming = false;
	author.leaving = false;
	return true;
}

// left: the bench as authored, opened to play (its limits applied), and the list open
auto Ui::Impl::author_leave() -> void {
	std::string why;
	const std::string file = author.file.dump();
	std::unique_ptr<Lab> played = Lab::open(file, why, lab->tables());
	author = Author{};
	if (played) {
		begin(std::move(played), "choose");
		bench = file;
	} else {
		message = why;
	}
	shown_k = shown_now();
	if (!catalogue.empty()) {
		set_menu(true);
	}
}

auto Ui::Impl::author_press(float x, float y) -> bool {
	if (!author.on) {
		return false;
	}
	if (tutor_press(x, y)) {
		return true; // (Stage 237) the tutorial's texts
	}
	if (inspect_press(x, y)) {
		return true; // (Stage 227) the inspector's
	}
	if (tutor_button_rect().has(x, y)) {
		author.tutoring = !author.tutoring; // (Stage 237) the tutorial's texts in the readout, and back
		author.inspect = Author::Inspect{};
		testing.shown = false;
		return true;
	}
	if (test_button_rect().has(x, y)) {
		test_start(); // (Stage 237) verified as chem_tool verify does, on a thread of its own
		return true;
	}
	if (testing.shown && !author.tutoring && test_close_rect().has(x, y)) {
		testing.shown = false;
		return true;
	}
	if (author_name_rect().has(x, y)) {
		author.naming = true;
		author.typed = author.name;
		return true;
	}
	if (author_keep_rect().has(x, y)) {
		if (!author.naming) {
			author.naming = true;
			author.typed = author.name;
			return true;
		}
		std::string why;
		if (!author_keep(author.typed, why)) {
			message = why;
		}
		return true;
	}
	if (record_button().has(x, y) && !rec.playback.valid()) {
		record_start(); // (Stage 234) a tutorial recorded: the file played
		return true;
	}
	if (author_student_rect().has(x, y)) {
		author.as_student = !author.as_student; // (Stage 230) the file as a student sees it, and back
		author.inspect = Author::Inspect{};
		std::string why;
		if (!author_reopen(author.file, why)) {
			author.as_student = false;
			std::string no;
			author_reopen(author.file, no);
			message = why;
		}
		return true;
	}
	if (author_leave_rect().has(x, y)) {
		if (author.changed && !author.leaving) {
			author.leaving = true; // (what was not kept: pressed again, left)
			message = "not kept: \"leave\" again leaves it, \"keep\" keeps it";
			return true;
		}
		author_leave();
		return true;
	}
	return speed_rect().has(x, y) || check_rect().has(x, y) || reset_rect().has(x, y); // (the clock is held)
}

auto Ui::Impl::type_author(Ui::Key key, uint32_t codepoint) -> bool {
	if (!author.on || !author.naming) {
		return false;
	}
	if (key == Ui::KeyText && codepoint < 127 && keepable(std::string(1, static_cast<char>(codepoint)))) {
		author.typed += author.typed.size() < 40 ? std::string(1, static_cast<char>(codepoint)) : std::string();
	} else if (key == Ui::KeyBackspace) {
		author.typed = author.typed.empty() ? author.typed : author.typed.substr(0, author.typed.size() - 1);
	} else if (key == Ui::KeyEscape) {
		author.naming = false;
	} else if (key == Ui::KeyEnter) {
		std::string why;
		if (!author_keep(author.typed, why)) {
			message = why;
		}
	}
	return true;
}

auto Ui::Impl::paint_author() -> void {
	const Rect n = author_name_rect();
	rect_fill(n, BACKGROUND);
	outline(n, author.naming ? GUIDE : GRID, author.naming ? 3 : 1);
	const std::string shown = author.naming ? "name: " + author.typed + "_  (Enter keeps it, Escape: not now)"
						: "authoring " + (author.name.empty() ? (author.from.is_object() ? "a copy of " + author_source_title() : std::string("a new bench")) : author.name) + (author.changed ? "  (not kept)" : "");
	text(n.x + 10, n.y + 24, shown, author.naming || author.changed ? INK : DIM, 16);
	button(author_keep_rect(), author.naming ? "keep as this name" : "keep", author.naming);
	button(author_leave_rect(), author.leaving ? "leave?" : "leave", author.leaving);
	button(author_student_rect(), author.as_student ? "as played: on" : "as played", author.as_student);
	button(record_button(), rec.playback.valid() ? "checking ..." : author.tutorial.is_object() ? "record again" : "record a tutorial", author.tutorial.is_object()); // (Stage 234)
	button(tutor_button_rect(), author.tutoring ? "tutorial: on" : "tutorial", author.tutoring); // (Stage 237)
	button(test_button_rect(), testing.run.valid() && !testing.done ? "testing" : "test", testing.shown && !author.tutoring);
	text(n.x, n.y + n.h + 14,
		author.as_student		      ? "as a player opens it: its rules applied; nothing done here is the file's"
		: author.from.is_object() && author.name.empty() ? "a published level is not changed: kept under your own name, this copy is another challenge"
								  : "no time passes while authoring: the cabinet holds every thing, dropped on the bench it is the bench's",
		DIM, 14);
}

} // namespace lab
