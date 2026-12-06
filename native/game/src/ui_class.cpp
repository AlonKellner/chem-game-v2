// The instructor in the game (Stage 218, GAME_SPEC §13.9, docs/TDD_218_INSTRUCTOR.md): a class's submissions read a
// little each frame (lab::analytics::Class), shown over the bench; a student's start, step or event watched as a replay.
// (Stage 222, docs/TDD_222_CLASS_MISTAKES.md) The class's mistakes by experiment; a student's instruments and deviation
// from its experiment's reference, and "use as the reference"
#include "ui_impl.hpp"

#include "lab/analytics.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

namespace {

std::string cut(const std::string &s, size_t most) {
	return s.size() <= most ? s : s.substr(0, most - 3) + "...";
}

std::string within_of(const analytics::Student &s) {
	return s.items.empty() ? std::string("—") : text_of("%.0f of %.0f", s.within, static_cast<double>(s.items.size()));
}

std::string tutorial_of(const analytics::Student &s) {
	return s.steps > 0 ? s.tutorial + text_of(" (%.0f of %.0f)", std::min(s.step, s.steps), s.steps) : s.tutorial;
}

std::string listed(const std::vector<std::string> &parts, std::string_view between) {
	std::string out;
	for (const std::string &p : parts) {
		out += (out.empty() ? "" : std::string(between)) + p;
	}
	return out;
}

} // namespace

// ---------------------------------------------------------------- the screen's face

bool Ui::take_class_asked() {
	impl_->collect();
	const bool asked = impl_->class_asked;
	impl_->class_asked = false;
	return asked;
}

void Ui::class_open(std::string title, std::function<void(Ui &)> prepare) {
	impl_->collect();
	Impl &m = *impl_;
	m.klass = std::make_unique<analytics::Class>(std::move(prepare));
	m.class_title = std::move(title);
	m.class_student = -1;
	m.class_page = 0;
	m.class_events_from = 0;
	m.class_watch.reset();
	m.class_mistakes = false;
	m.class_mistakes_read = SIZE_MAX;
	m.set_menu(false);
}

void Ui::class_add(std::string name, std::string bundle) {
	impl_->collect();
	if (impl_->klass) {
		if (name == "reference.zip") { // (Stage 222)
			impl_->klass->add_reference(std::move(name), std::move(bundle));
		} else {
			impl_->klass->add(std::move(name), std::move(bundle));
		}
	}
}

// (Stage 222) the class's mistakes, made again where more was read (or a tutorial's reference played)
void Ui::Impl::class_mistakes_made() {
	const bool pending = klass->references_pending();
	if (klass->read() == class_mistakes_read && pending == class_mistakes_pending) {
		return;
	}
	class_mistakes_read = klass->read();
	class_mistakes_pending = pending;
	class_mistakes_of = analytics::mistakes(klass->students());
	class_mistakes_k = std::clamp(class_mistakes_k, 0, std::max(0, static_cast<int>(class_mistakes_of.size()) - 1));
}

void Ui::class_close() {
	impl_->collect();
	impl_->klass.reset();
	impl_->class_watch.reset();
}

bool Ui::class_shown() const {
	return impl_->klass != nullptr;
}

size_t Ui::class_size() const {
	return impl_->klass ? impl_->klass->size() : 0;
}

size_t Ui::class_read() const {
	return impl_->klass ? impl_->klass->read() : 0;
}

std::optional<Ui::ClassWatch> Ui::take_class_watch() {
	impl_->collect();
	std::optional<ClassWatch> out;
	out.swap(impl_->class_watch);
	return out;
}

const std::string &Ui::class_journal(size_t student) const {
	static const std::string none;
	return impl_->klass && student < impl_->klass->size() ? impl_->klass->journal(student) : none;
}

// ---------------------------------------------------------------- the panel's places

auto Ui::Impl::class_button(std::string_view what) -> Rect {
	const Rect c = class_card();
	if (what == "close" || what == "back") {
		return Rect{ c.x + c.w - 240, c.y + 14, 220, 40 };
	}
	if (what == "watch") {
		return Rect{ c.x + c.w - 600, c.y + 14, 340, 40 };
	}
	if (what == "mistakes") {
		return Rect{ c.x + c.w - 540, c.y + 14, 280, 40 };
	}
	if (what == "reference") {
		return Rect{ c.x + c.w - 940, c.y + 14, 320, 40 };
	}
	if (what == "previous" || what == "earlier") {
		return Rect{ what == "previous" ? c.x + 20 : c.x + 1000, c.y + c.h - 54, 180, 40 };
	}
	return Rect{ what == "next" ? c.x + 210 : c.x + 1190, c.y + c.h - 54, 180, 40 }; // next, later
}

auto Ui::Impl::class_row(int j) -> Rect {
	const Rect c = class_card();
	return Rect{ c.x + 16, c.y + 130 + CLASS_ROW * static_cast<float>(j), c.w - 32, CLASS_ROW - 4 };
}

auto Ui::Impl::class_step_row(int k) -> Rect {
	const Rect c = class_card();
	return Rect{ c.x + 20, c.y + CLASS_LOWER + 34 + 30 * static_cast<float>(k), 940, 26 };
}

auto Ui::Impl::class_event_row(int k) -> Rect {
	const Rect c = class_card();
	return Rect{ c.x + 1000, c.y + CLASS_LOWER + 34 + 30 * static_cast<float>(k), 580, 26 };
}

// ---------------------------------------------------------------- presses

void Ui::Impl::watch_student(int i, int64_t frame) {
	const analytics::Student &s = klass->student(static_cast<size_t>(i));
	if (!s.watchable) {
		return;
	}
	Ui::ClassWatch w;
	w.student = static_cast<size_t>(i);
	w.frame = frame;
	w.verified = s.verified;
	w.title = s.file + (s.verified ? (s.title.empty() ? std::string() : ": " + s.title) : ": not verified (" + cut(s.why, 80) + ")");
	class_watch = std::move(w);
}

// While the class is shown its panel takes every press, and records none (a replay of this screen has no class)
auto Ui::Impl::class_press(float x, float y, bool pressed) -> bool {
	if (!klass) {
		const bool release = class_release && !pressed; // (the press that closed it: its release is the panel's too)
		class_release = false;
		if (release) {
			down = false;
			px = x;
			py = y;
		}
		return release;
	}
	const bool press = pressed && !down;
	down = pressed;
	px = x;
	py = y;
	if (!press) {
		return true;
	}
	const int n = static_cast<int>(klass->size());
	if (class_mistakes) { // (Stage 222)
		const int experiments = static_cast<int>(class_mistakes_of.size());
		if (class_button("back").has(x, y)) {
			class_mistakes = false;
		} else if (class_mistakes_k > 0 && class_button("previous").has(x, y)) {
			--class_mistakes_k;
		} else if (class_mistakes_k + 1 < experiments && class_button("next").has(x, y)) {
			++class_mistakes_k;
		}
		return true;
	}
	if (class_student < 0) {
		if (class_button("close").has(x, y)) {
			klass.reset();
			class_release = true;
			return true;
		}
		if (class_button("mistakes").has(x, y)) {
			class_mistakes = true;
			class_mistakes_k = 0;
			class_mistakes_read = SIZE_MAX;
			return true;
		}
		if (class_page > 0 && class_button("previous").has(x, y)) {
			--class_page;
		} else if ((class_page + 1) * CLASS_ROWS < n && class_button("next").has(x, y)) {
			++class_page;
		}
		const std::vector<size_t> order = class_order(); // (Stage 229: as the panel lists them)
		for (int j = 0; j < CLASS_ROWS; ++j) {
			const int at = class_page * CLASS_ROWS + j;
			const int i = at < n ? static_cast<int>(order[static_cast<size_t>(at)]) : -1;
			if (i >= 0 && klass->is_read(static_cast<size_t>(i)) && class_row(j).has(x, y)) {
				class_student = i;
				class_events_from = 0;
			}
		}
		return true;
	}
	const analytics::Student &s = klass->student(static_cast<size_t>(class_student));
	if (class_button("back").has(x, y)) {
		class_student = -1;
		return true;
	}
	if (class_button("watch").has(x, y)) {
		watch_student(class_student, 0);
		return true;
	}
	if (!s.verified) {
		return true;
	}
	if (class_button("reference").has(x, y)) { // (Stage 222)
		klass->set_reference(static_cast<size_t>(class_student));
		return true;
	}
	for (int k = 0; k < std::min(static_cast<int>(s.timeline.size()), CLASS_LIST); ++k) {
		if (class_step_row(k).has(x, y)) {
			watch_student(class_student, s.timeline[static_cast<size_t>(k)].frame);
			return true;
		}
	}
	const int events = static_cast<int>(s.events.size());
	if (class_events_from > 0 && class_button("earlier").has(x, y)) {
		class_events_from = std::max(0, class_events_from - CLASS_LIST);
		return true;
	}
	if (class_events_from + CLASS_LIST < events && class_button("later").has(x, y)) {
		class_events_from += CLASS_LIST;
		return true;
	}
	for (int k = 0; k < CLASS_LIST && class_events_from + k < events; ++k) {
		if (class_event_row(k).has(x, y)) {
			watch_student(class_student, s.events[static_cast<size_t>(class_events_from + k)].frame);
			return true;
		}
	}
	return true;
}

// what `Ui::locate` finds of the panel: "class:close", "class:row:<i>" (student i as added; Stage 229), "class:previous", "class:next", "class:back",
// "class:watch", "class:step:<k>", "class:event:<k>" (k counted from the first shown), "class:earlier", "class:later";
// (Stage 222) "class:mistakes", and on its page "class:back", "class:previous", "class:next"; "class:reference"
auto Ui::Impl::class_locate(std::string_view what, Rect &out) const -> bool {
	if (!klass || what.substr(0, 6) != "class:") {
		return false;
	}
	const std::string_view rest = what.substr(6);
	const int n = static_cast<int>(klass->size());
	const auto number = [](std::string_view t) { return std::atoi(std::string(t).c_str()); };
	if (class_mistakes) {
		const int experiments = static_cast<int>(class_mistakes_of.size());
		out = class_button(rest);
		return rest == "back" || (rest == "previous" && class_mistakes_k > 0) || (rest == "next" && class_mistakes_k + 1 < experiments);
	}
	if (class_student < 0) {
		if (rest == "close" || rest == "mistakes") {
			out = class_button(rest);
			return true;
		}
		if (rest == "previous" || rest == "next") {
			const bool shown = rest == "previous" ? class_page > 0 : (class_page + 1) * CLASS_ROWS < n;
			out = class_button(rest);
			return shown;
		}
		if (rest.substr(0, 4) == "row:") { // (student i as added, where the panel lists it: Stage 229, a group's together)
			const int i = number(rest.substr(4));
			if (i < 0 || i >= n) {
				return false;
			}
			const std::vector<size_t> order = class_order();
			const int j = static_cast<int>(std::find(order.begin(), order.end(), static_cast<size_t>(i)) - order.begin()) - class_page * CLASS_ROWS;
			out = class_row(j);
			return j >= 0 && j < CLASS_ROWS && klass->is_read(static_cast<size_t>(i));
		}
		return false;
	}
	const analytics::Student &s = klass->student(static_cast<size_t>(class_student));
	if (rest == "back" || rest == "watch") {
		out = class_button(rest);
		return rest == "back" || s.watchable;
	}
	if (!s.verified) {
		return false;
	}
	if (rest == "reference") {
		out = class_button(rest);
		return !klass->is_reference(static_cast<size_t>(class_student));
	}
	if (rest.substr(0, 5) == "step:") {
		const int k = number(rest.substr(5));
		out = class_step_row(k);
		return k >= 0 && k < std::min(static_cast<int>(s.timeline.size()), CLASS_LIST);
	}
	if (rest.substr(0, 6) == "event:") {
		const int k = number(rest.substr(6));
		out = class_event_row(k);
		return k >= 0 && k < CLASS_LIST && class_events_from + k < static_cast<int>(s.events.size());
	}
	if (rest == "earlier" || rest == "later") {
		out = class_button(rest);
		return rest == "earlier" ? class_events_from > 0 : class_events_from + CLASS_LIST < static_cast<int>(s.events.size());
	}
	return false;
}

// ---------------------------------------------------------------- painting

// (Stage 229) the panel's order: the students of a group together, the groups by their ids, those of no group (or not
// read yet) after, each in the order added
auto Ui::Impl::class_order() const -> std::vector<size_t> {
	std::vector<size_t> order(klass ? klass->size() : 0);
	for (size_t i = 0; i < order.size(); ++i) {
		order[i] = i;
	}
	const auto group_of = [&](size_t i) -> const std::string & {
		static const std::string none;
		return klass->is_read(i) ? klass->student(i).group : none;
	};
	std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
		const std::string &ga = group_of(a), &gb = group_of(b);
		return ga.empty() != gb.empty() ? !ga.empty() : ga < gb;
	});
	return order;
}

// (Stage 229) whose a row is: the group's and the student's ids where the bench named them, else the file
static std::string whose(const analytics::Student &s) {
	if (s.student.empty() && s.group.empty()) {
		return s.file;
	}
	return (s.group.empty() ? std::string() : s.group + ": ") + (s.student.empty() ? s.file : s.student);
}

auto Ui::Impl::paint_class() -> void {
	if (!klass) {
		return;
	}
	const Rect c = class_card();
	rect_fill(Rect{ 0, 0, 1920, 1080 }, rgba(0, 0, 0, 120));
	rect_fill(c, PANEL_FILL);
	outline(c, GRID, 1);
	const size_t n = klass->size(), read = klass->read();
	if (class_mistakes) {
		paint_mistakes();
		return;
	}
	if (class_student >= 0) {
		paint_student();
		return;
	}
	text(c.x + 20, c.y + 40, cut("The class: " + class_title, 60), INK, 24);
	int verified = 0;
	for (size_t i = 0; i < n; ++i) {
		verified += klass->is_read(i) && klass->student(i).verified ? 1 : 0;
	}
	text(c.x + 20, c.y + 72,
			read < n ? text_of("reading the submissions by replay: %.0f of %.0f", static_cast<double>(read), static_cast<double>(n))
					 : text_of("%.0f submissions, %.0f verified by replay; a row chosen shows the student", static_cast<double>(n), verified),
			DIM, 16);
	button(class_button("close"), "close", false, 18);
	button(class_button("mistakes"), "the class's mistakes", false, 18);
	static const char *const HEADS[] = { "group: student", "experiment", "verified", "within", "tutorial", "screen", "active", "first reading", "refused", "warnings" };
	static const float AT[] = { 0, 270, 610, 870, 970, 1150, 1240, 1330, 1450, 1510 };
	for (int h = 0; h < 10; ++h) {
		text(c.x + 24 + AT[h], c.y + 116, HEADS[h], DIM, 15);
	}
	if (n == 0) {
		text(c.x + 24, c.y + 170, "no submission in the folder (a .zip the notebook's \"submit\" made)", DIM, 18);
	}
	const std::vector<size_t> order = class_order(); // (Stage 229: a group's together)
	for (int j = 0; j < CLASS_ROWS; ++j) {
		const size_t at = static_cast<size_t>(class_page * CLASS_ROWS + j);
		if (at >= n) {
			break;
		}
		const size_t i = order[at];
		const Rect row = class_row(j);
		rect_fill(row, BUTTON);
		const analytics::Student &s = klass->student(i);
		const float y = row.y + 26;
		text(row.x + 8 + AT[0], y, cut(klass->is_read(i) ? whose(s) : s.file, 26), INK, 16);
		if (!klass->is_read(i)) {
			text(row.x + 8 + AT[1], y, "reading...", DIM, 16);
			continue;
		}
		if (!s.verified) {
			text(row.x + 8 + AT[1], y, cut("not verified: " + s.why, 110), BAD, 16);
			continue;
		}
		const std::string cells[] = { cut(s.title.empty() ? s.experiment : s.title, 32), s.same_build ? "yes" : "yes (another build)", within_of(s), cut(tutorial_of(s), 18),
			analytics::clock(s.screen_s), analytics::clock(s.active_s), s.first_reading_s ? analytics::clock(*s.first_reading_s) : std::string("—"), text_of("%.0f", s.refused),
			text_of("%.0f", s.warnings + s.dangers) };
		for (int h = 1; h < 10; ++h) {
			text(row.x + 8 + AT[h], y, cells[h - 1], h == 2 ? GOOD : INK, 16);
		}
	}
	if (class_page > 0) {
		button(class_button("previous"), "previous", false, 16);
	}
	if (static_cast<size_t>((class_page + 1) * CLASS_ROWS) < n) {
		button(class_button("next"), "next", false, 16);
	}
}

auto Ui::Impl::paint_student() -> void {
	const Rect c = class_card();
	const analytics::Student &s = klass->student(static_cast<size_t>(class_student));
	text(c.x + 20, c.y + 40, cut(whose(s) + (s.title.empty() ? std::string() : ": " + s.title), 58), INK, 24);
	button(class_button("back"), "back to the class", false, 18);
	if (s.watchable) {
		button(class_button("watch"), s.verified ? "watch from the start" : "watch up to where it differs", false, 18);
	}
	if (s.verified) { // (Stage 222)
		const bool marked = klass->is_reference(static_cast<size_t>(class_student));
		button(class_button("reference"), marked ? "the reference (marked)" : "use as the reference", marked, 18);
	}
	if (!s.verified) {
		float y = c.y + 100;
		text(c.x + 20, y, "Not verified by replay: nothing of it is counted", BAD, 20);
		for (const std::string &l : wrapped(s.why, 130)) {
			y += 28;
			text(c.x + 20, y, l, BAD, 16);
		}
		if (s.watchable) {
			text(c.x + 20, y + 40,
					s.differs_frame >= 0 ? "its replay plays until its lab stops agreeing with its record" : "its replay agrees with its record to its end: a file in it is not what the replay makes",
					DIM, 16);
		}
		return;
	}
	text(c.x + 20, c.y + 76,
			"screen " + analytics::clock(s.screen_s) + ", active " + analytics::clock(s.active_s) + "; " + text_of("%.0f commands (%.0f refused), ", s.commands, s.refused) +
					text_of("%.0f notebook entries, %.0f rollbacks", s.notebook, s.rollbacks) + (s.invariants_held ? "" : "; an invariant failed") +
					(s.same_build ? "" : "; made by another build"),
			DIM, 16);
	// the report's items
	static const char *const HEADS[] = { "item", "prediction", "answer", "truth", "distance", "within", "checked" };
	static const float AT[] = { 0, 560, 720, 940, 1110, 1290, 1390 };
	for (int h = 0; h < 7; ++h) {
		text(c.x + 24 + AT[h], c.y + 116, HEADS[h], DIM, 15);
	}
	if (s.items.empty()) {
		text(c.x + 24, c.y + 146, "no report", DIM, 16);
	}
	for (size_t k = 0; k < s.items.size() && k < 4; ++k) {
		const analytics::Item &it = s.items[k];
		const float y = c.y + 146 + 28 * static_cast<float>(k);
		const std::string cells[] = { cut(it.label, 56), it.prediction ? text_of("%.4g", *it.prediction) : std::string(), cut(it.answer.empty() ? "—" : it.answer + (it.unit.empty() ? "" : " " + it.unit), 22),
			it.truth ? text_of("%.5g", *it.truth) : cut(it.holds, 16), it.distance ? text_of("%+.3g", *it.distance) + (it.share ? text_of(" (%+.1f%%)", 100.0 * *it.share) : std::string()) : std::string(),
			it.within ? "yes" : "no", it.checked ? (it.checked_within ? "yes, within" : "yes, not within") : "no" };
		for (int h = 0; h < 7; ++h) {
			text(c.x + 24 + AT[h], y, cells[h], h == 5 ? (it.within ? GOOD : BAD) : INK, 16);
		}
	}
	if (s.items.size() > 4) {
		text(c.x + 24, c.y + 146 + 28 * 4, text_of("and %.0f more (class.csv, items.csv)", static_cast<double>(s.items.size() - 4)), DIM, 15);
	}
	// (Stage 222) the instruments it read with, and its procedure against its experiment's reference
	std::string instruments;
	for (const auto &[kind, count] : s.readings_by_instrument) {
		instruments += (instruments.empty() ? "" : ", ") + kind + text_of(" %.0f", count);
	}
	text(c.x + 20, c.y + 288,
			cut("Instruments: " + (instruments.empty() ? std::string("none read into the notebook") : instruments) +
							(s.loggers > 0 ? text_of("; %.0f loggers", s.loggers) : std::string()) + (s.plot.empty() ? std::string("; no plot") : "; plotted " + s.plot + (s.fitted ? ", fitted" : "")),
					150),
			INK, 16);
	const std::optional<analytics::Student::Deviation> d = klass->deviation(static_cast<size_t>(class_student));
	if (d) {
		text(c.x + 20, c.y + 316,
				cut("Against " + d->reference + text_of(": %.0f steps, %.0f apart", static_cast<double>(s.procedure.size()), d->distance) + text_of(" (%.0f%%)", 100.0 * d->share) +
								(d->missed.empty() ? std::string() : "; missed: " + listed(d->missed, ", ")) + (d->added.empty() ? std::string() : "; added: " + listed(d->added, ", ")),
						150),
				d->distance == 0 ? GOOD : INK, 16);
	} else {
		text(c.x + 20, c.y + 316, klass->references_pending() ? "Its experiment's tutorial is being played, for the reference..." : "No reference for its experiment (no tutorial; none marked)", DIM, 16);
	}
	// the tutorial's steps on the screen's clock, each chosen to watch from where it was entered
	text(c.x + 20, c.y + CLASS_LOWER + 20, s.timeline.empty() ? "no tutorial" : "The tutorial's steps (one chosen: watched from it)", INK, 18);
	for (int k = 0; k < std::min(static_cast<int>(s.timeline.size()), CLASS_LIST); ++k) {
		const analytics::Step &st = s.timeline[static_cast<size_t>(k)];
		const Rect row = class_step_row(k);
		rect_fill(row, GRID);
		const double end = st.left_s < 0.0 ? s.screen_s : st.left_s;
		if (s.screen_s > 0.0) {
			const float begun = static_cast<float>(st.entered_s / s.screen_s), lasted = static_cast<float>(std::max(0.004, (end - st.entered_s) / s.screen_s));
			rect_fill(Rect{ row.x + row.w * begun, row.y, std::max(4.0f, row.w * lasted), row.h }, st.failed ? BAD : rgba(90, 130, 170));
		}
		text(row.x + 6, row.y + 19, cut(text_of("%.0f. ", st.index + 1) + st.title, 60) + " (" + analytics::clock(st.entered_s) + "-" + analytics::clock(end) + ")", INK, 15);
	}
	// the events by time, each chosen to watch from it
	text(c.x + 1000, c.y + CLASS_LOWER + 20, s.events.empty() ? "no events" : "Events (one chosen: watched from it)", INK, 18);
	const int events = static_cast<int>(s.events.size());
	for (int k = 0; k < CLASS_LIST && class_events_from + k < events; ++k) {
		const analytics::Event &e = s.events[static_cast<size_t>(class_events_from + k)];
		const Rect row = class_event_row(k);
		rect_fill(row, BUTTON);
		text(row.x + 6, row.y + 19, analytics::clock(e.s) + "  " + cut(e.kind + ": " + e.text, 60), e.kind == "danger" || e.kind == "failed" ? BAD : e.kind == "warning" ? WARN : INK, 15);
	}
	if (class_events_from > 0) {
		button(class_button("earlier"), "earlier", false, 16);
	}
	if (class_events_from + CLASS_LIST < events) {
		button(class_button("later"), "later", false, 16);
	}
}

// (Stage 222) the class's mistakes: an experiment a page
auto Ui::Impl::paint_mistakes() -> void {
	const Rect c = class_card();
	class_mistakes_made();
	button(class_button("back"), "back to the class", false, 18);
	if (class_mistakes_of.empty()) {
		text(c.x + 20, c.y + 40, "The class's mistakes", INK, 24);
		text(c.x + 20, c.y + 100, klass->read() < klass->size() ? "reading the submissions by replay..." : "no submission verified: nothing to count", DIM, 18);
		return;
	}
	const analytics::ExperimentMistakes &e = class_mistakes_of[static_cast<size_t>(class_mistakes_k)];
	text(c.x + 20, c.y + 40, cut("The class's mistakes: " + (e.title.empty() ? e.experiment : e.title), 56), INK, 24);
	const std::string reference = klass->reference_name(e.experiment);
	text(c.x + 20, c.y + 72,
			text_of("%.0f students verified", e.students) + (klass->read() < klass->size() ? " so far" : "") + text_of("; %.0f rollbacks", e.rollbacks) +
					(e.invariant_stops > 0 ? text_of("; %.0f labs stopped by a failed invariant", e.invariant_stops) : std::string()) + "; the reference: " +
					(!reference.empty() ? reference : klass->references_pending() ? std::string("its tutorial, being played...") : std::string("none")),
			DIM, 16);
	// three lists side by side: refusals, dangers and warnings, wrong answers (each most first)
	const auto column = [&](float x, const char *heading, const std::vector<analytics::Mistake> &ms) {
		text(x, c.y + 116, heading, INK, 18);
		if (ms.empty()) {
			text(x, c.y + 146, "none", DIM, 15);
		}
		for (size_t k = 0; k < ms.size() && k < 7; ++k) {
			const analytics::Mistake &m = ms[k];
			const float y = c.y + 146 + 28 * static_cast<float>(k);
			text(x, y, text_of("%.0f x, %.0f students", m.count, m.students), DIM, 14);
			text(x + 150, y, cut(m.words.empty() ? m.what : m.words, m.power_of_ten ? 28 : 48) + (m.power_of_ten ? " (a power of ten off)" : ""), m.power_of_ten ? BAD : INK, 15);
		}
		if (ms.size() > 7) {
			text(x, c.y + 146 + 28 * 7, text_of("and %.0f more (mistakes.csv)", static_cast<double>(ms.size() - 7)), DIM, 14);
		}
	};
	column(c.x + 20, "Refused", e.refusals);
	column(c.x + 540, "Dangers and warnings", e.notices);
	column(c.x + 1060, "Wrong answers", e.answers);
	// the tutorial's steps: entered, failed, the time in each
	text(c.x + 20, c.y + CLASS_LOWER + 20, e.steps.empty() ? "no tutorial" : "The tutorial's steps", INK, 18);
	if (!e.steps.empty()) {
		static const char *const HEADS[] = { "step", "entered", "failed", "mean time", "longest" };
		static const float AT[] = { 0, 900, 1040, 1180, 1340 };
		for (int h = 0; h < 5; ++h) {
			text(c.x + 24 + AT[h], c.y + CLASS_LOWER + 46, HEADS[h], DIM, 15);
		}
	}
	for (int k = 0; k < std::min(static_cast<int>(e.steps.size()), CLASS_LIST - 1); ++k) {
		const analytics::StepFigures &f = e.steps[static_cast<size_t>(k)];
		const float y = c.y + CLASS_LOWER + 74 + 28 * static_cast<float>(k);
		static const float AT[] = { 0, 900, 1040, 1180, 1340 };
		text(c.x + 24 + AT[0], y, cut(text_of("%.0f. ", f.index + 1) + f.title, 90), INK, 15);
		text(c.x + 24 + AT[1], y, text_of("%.0f", f.entered), INK, 15);
		text(c.x + 24 + AT[2], y, text_of("%.0f", f.failed), f.failed > 0 ? BAD : INK, 15);
		text(c.x + 24 + AT[3], y, analytics::clock(f.mean_s), INK, 15);
		text(c.x + 24 + AT[4], y, analytics::clock(f.longest_s), INK, 15);
	}
	if (class_mistakes_k > 0) {
		button(class_button("previous"), "previous", false, 16);
	}
	if (class_mistakes_k + 1 < static_cast<int>(class_mistakes_of.size())) {
		button(class_button("next"), "next", false, 16);
	}
}

} // namespace lab
