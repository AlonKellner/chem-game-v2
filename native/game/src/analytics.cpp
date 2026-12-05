// What the instructor sees (Stage 211, GAME_SPEC §13.9, docs/TDD_211_ANALYTICS.md; D11): a submission verified and
// replayed, read along the way; a class's as one page and two CSVs
#include "lab/analytics.hpp"

#include "lab/lab.hpp"
#include "lab/export.hpp"
#include "lab/submission.hpp"
#include "lab/ui.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab::analytics {

using nlohmann::json;

namespace {

const char *state_name(TutorialView::State s) {
	return s == TutorialView::Complete ? "complete" : s == TutorialView::Failed ? "failed" : "running";
}

// what the journal says outright: commands by the items they name, refusals, rollbacks, a failed invariant
void read_journal(std::string_view journal, Student &s) {
	size_t from = 0;
	while (from < journal.size()) {
		size_t eol = journal.find('\n', from);
		if (eol == std::string_view::npos) {
			eol = journal.size();
		}
		const std::string_view line = journal.substr(from, eol - from);
		from = eol + 1;
		if (line.find("\"r\":\"cmd\"") == std::string_view::npos && line.find("\"r\":\"open\"") == std::string_view::npos && line.find("\"r\":\"fail\"") == std::string_view::npos) {
			continue;
		}
		const json r = json::parse(line, nullptr, false);
		if (!r.is_object()) {
			continue;
		}
		const std::string kind = r.value("r", "");
		if (kind == "fail") {
			s.invariants_held = false;
		} else if (kind == "open") {
			s.rollbacks += r.value("why", "") == "rollback" ? 1 : 0;
		} else if (kind == "cmd") {
			++s.commands;
			if (!r.value("ok", true)) {
				++s.refused;
			}
			if (r.contains("do") && r.at("do").is_object()) {
				for (const auto &[key, value] : r.at("do").items()) {
					if (key != "do" && value.is_string()) {
						++s.commands_by_item[value.get<std::string>()];
					}
				}
			}
		}
	}
}

std::string printed(const char *format, double v) {
	char buffer[64];
	std::snprintf(buffer, sizeof buffer, format, v);
	return buffer;
}

std::string h(std::string_view text) {
	std::string out;
	for (const char c : text) {
		out += c == '&' ? "&amp;" : c == '<' ? "&lt;" : c == '>' ? "&gt;" : c == '"' ? "&quot;" : std::string(1, c);
	}
	return out;
}

// the lab's clock: under a minute, to a hundredth of a second (a lab may run for less than one)
std::string lab_clock(double seconds) {
	return seconds < 60.0 ? printed("%.2f s", seconds) : clock(seconds);
}

std::string optional_number(const std::optional<double> &v) {
	return v ? exports::number(*v) : std::string();
}

std::string csv_line(const std::vector<std::string> &fields) {
	std::string out;
	for (size_t i = 0; i < fields.size(); ++i) {
		out += (i == 0 ? "" : ",") + exports::csv_field(fields[i]);
	}
	return out + "\r\n";
}

} // namespace

std::string clock(double seconds) {
	const long long t = static_cast<long long>(std::floor(std::max(0.0, seconds)));
	char buffer[32];
	if (t >= 3600) {
		std::snprintf(buffer, sizeof buffer, "%lld:%02lld:%02lld", t / 3600, (t / 60) % 60, t % 60);
	} else {
		std::snprintf(buffer, sizeof buffer, "%lld:%02lld", t / 60, t % 60);
	}
	return buffer;
}

struct Reading::Impl {
	std::string bundle;
	ScreenReplay::Prepare prepare;
	Student s;
	SubmissionCheck check;
	bool opened = false, finished = false;
	// what the replaying screen showed, read after each record it plays
	double last_s = 0.0, last_input_s = -1e300;
	int64_t inputs = 0, checks = 0;
	size_t notebook_seen = 0;
	int64_t notice_step = -1, notice_ticks = -1;
	size_t notices_seen = 0;
	int step_now = -1;
	TutorialView::State state_now = TutorialView::Running;

	void each(ScreenReplay &r, int64_t frame);
	void at_end(ScreenReplay &r);
	void refused(const std::string &why) {
		Student out;
		out.file = s.file;
		out.why = why;
		out.watchable = !check.journal().empty();
		if (ScreenReplay *r = check.replay(); r != nullptr && !r->difference().empty()) {
			out.differs_frame = r->frame();
		}
		s = std::move(out);
	}
};

// `frame`: the frames played before the record just replayed (what made what is seen): a replay sought there shows the
// moment before it, and its next frame the moment itself (D13)
void Reading::Impl::each(ScreenReplay &r, int64_t frame) {
	Ui &ui = r.ui();
	const double now = r.seconds();
	const int64_t ticks = ui.lab().ticks();
	if (r.inputs() != inputs) {
		inputs = r.inputs();
		last_input_s = now;
	}
	if (now > last_s) {
		if (now - last_input_s <= ACTIVE_WITHIN_S) {
			s.active_s += now - last_s;
		}
		last_s = now;
	}
	// the tutorial's steps, as they are entered and left
	if (const Tutorial *t = ui.tutorial()) {
		const TutorialView &v = t->view();
		if (v.step != step_now) {
			if (!s.timeline.empty() && s.timeline.back().left_s < 0.0) {
				s.timeline.back().left_s = now;
				s.timeline.back().left_ticks = ticks;
			}
			step_now = v.step;
			if (v.step < v.steps) {
				s.timeline.push_back({ v.step, v.title, now, -1.0, ticks, -1, false, frame });
			}
		}
		if (v.state != state_now) {
			state_now = v.state;
			if (v.state == TutorialView::Failed) {
				if (!s.timeline.empty()) {
					s.timeline.back().failed = true;
				}
				s.events.push_back({ now, ticks, "failed", v.failure, frame });
			} else if (v.state == TutorialView::Complete) {
				s.events.push_back({ now, ticks, "complete", "the tutorial complete", frame });
			}
		}
	}
	if (ui.report_checks_made() != checks) {
		checks = ui.report_checks_made();
		s.checks = static_cast<int>(checks);
		s.events.push_back({ now, ticks, "check", "the report checked", frame });
	}
	// the notebook's first entry; the lab's warnings and dangers, each once
	const LabView &view = ui.lab_view();
	if (view.notebook.size() > notebook_seen) {
		if (!s.first_reading_s) {
			s.first_reading_s = now;
			s.events.push_back({ now, ticks, "reading", "the notebook's first entry: " + view.notebook.back().label, frame });
		}
		notebook_seen = view.notebook.size();
	}
	if (view.notices.size() != notices_seen) {
		for (const Notice &n : view.notices) {
			if (n.step < notice_step || (n.step == notice_step && n.ticks <= notice_ticks)) {
				continue;
			}
			if (n.level >= Notice::Warning) {
				s.events.push_back({ now, n.ticks, n.level == Notice::Danger ? "danger" : "warning", (n.item.empty() ? std::string() : n.item + ": ") + n.says, frame });
				++(n.level == Notice::Danger ? s.dangers : s.warnings);
			}
		}
		if (!view.notices.empty()) {
			notice_step = view.notices.back().step;
			notice_ticks = view.notices.back().ticks;
		}
		notices_seen = view.notices.size();
	}
}

// at the mark: the outcome
void Reading::Impl::at_end(ScreenReplay &r) {
	Ui &ui = r.ui();
	s.screen_s = r.seconds();
	s.lab_s = static_cast<double>(ui.lab().ticks()) / 6.0e7;
	if (!s.timeline.empty() && s.timeline.back().left_s < 0.0 && state_now != TutorialView::Running) {
		s.timeline.back().left_s = s.screen_s;
		s.timeline.back().left_ticks = ui.lab().ticks();
	}
	if (const Tutorial *t = ui.tutorial()) {
		const TutorialView &v = t->view();
		s.tutorial = state_name(v.state);
		s.step = v.step;
		s.steps = v.steps;
		s.failure = v.failure;
	}
	for (const Ui::Judged &j : ui.report_judged()) {
		Item it;
		it.label = j.student.label;
		it.unit = j.student.unit;
		it.prediction = j.student.prediction;
		it.tolerance = j.tolerance;
		it.relative = j.relative;
		it.within = j.within;
		it.checked = j.student.checked;
		it.checked_within = j.student.within;
		it.why = j.why;
		if (!j.student.choices.empty()) {
			for (size_t i = 0; i < j.student.choices.size(); ++i) {
				if (i < j.student.picked.size() && j.student.picked[i]) {
					it.answer += (it.answer.empty() ? "" : "; ") + j.student.choices[i];
				}
				if (i < j.held.size() && j.held[i]) {
					it.holds += (it.holds.empty() ? "" : "; ") + j.student.choices[i];
				}
			}
		} else {
			it.answer = j.student.answer;
			it.truth = j.truth;
			if (j.truth && j.answer) {
				it.distance = *j.answer - *j.truth;
				if (*j.truth != 0.0) {
					it.share = *it.distance / std::fabs(*j.truth);
				}
			}
		}
		s.within += it.within ? 1 : 0;
		s.items.push_back(std::move(it));
	}
	const LabView &view = ui.lab_view();
	s.notebook = static_cast<int>(view.notebook.size());
	for (const NoteEntry &e : view.notebook) {
		(e.quantity.item.empty() ? s.written : s.by_instruments) += 1;
	}
}

Reading::Reading(std::string bundle, std::string file, ScreenReplay::Prepare prepare) : impl_(std::make_unique<Impl>()) {
	impl_->bundle = std::move(bundle);
	impl_->prepare = std::move(prepare);
	impl_->s.file = std::move(file);
}
Reading::~Reading() = default;
Reading::Reading(Reading &&) noexcept = default;
Reading &Reading::operator=(Reading &&) noexcept = default;

bool Reading::work(std::chrono::steady_clock::time_point deadline) {
	Impl &m = *impl_;
	if (m.finished) {
		return false;
	}
	if (!m.opened) {
		m.opened = true;
		std::string why;
		const bool ok = m.check.open(m.bundle, m.prepare, why);
		m.bundle = std::string(); // (its entries are the check's now)
		if (!ok) {
			m.refused(why);
			m.finished = true;
			return false;
		}
	}
	while (std::chrono::steady_clock::now() < deadline) {
		const int64_t before = m.check.replay()->frame();
		if (!m.check.step()) {
			SubmissionChecked checked;
			std::string why;
			m.finished = true;
			if (!m.check.finish(checked, why)) {
				m.refused(why);
				return false;
			}
			m.at_end(*m.check.replay());
			Student &s = m.s;
			s.verified = true;
			s.watchable = true;
			s.experiment = checked.experiment;
			s.title = checked.title;
			s.build = checked.build;
			s.same_build = s.build == build_name();
			for (const auto &[name, data] : checked.files) {
				if (name == "journal.jsonl") {
					read_journal(data, s);
				}
			}
			std::stable_sort(s.events.begin(), s.events.end(), [](const Event &a, const Event &b) { return a.s < b.s; });
			return false;
		}
		m.each(*m.check.replay(), before);
	}
	return true;
}

bool Reading::done() const {
	return impl_->finished;
}

const Student &Reading::student() const {
	return impl_->s;
}

const std::string &Reading::journal() const {
	return impl_->check.journal();
}

Student analyse(std::string_view bundle, std::string file, const ScreenReplay::Prepare &prepare) {
	Reading r{ std::string(bundle), std::move(file), prepare };
	while (r.work(std::chrono::steady_clock::time_point::max())) {
	}
	return r.student();
}

Class::Class(ScreenReplay::Prepare prepare) : prepare_(std::move(prepare)) {}

void Class::add(std::string name, std::string bundle) {
	readings_.emplace_back(std::move(bundle), std::move(name), prepare_);
}

bool Class::work(double seconds) {
	const auto deadline = seconds >= 1e9 ? std::chrono::steady_clock::time_point::max()
										 : std::chrono::steady_clock::now() + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(seconds));
	while (next_ < readings_.size()) {
		if (readings_[next_].work(deadline)) {
			return true; // (the deadline: on next frame)
		}
		if (!readings_[next_].done()) {
			return true;
		}
		++next_;
		if (std::chrono::steady_clock::now() >= deadline) {
			return next_ < readings_.size();
		}
	}
	return false;
}

size_t Class::read() const {
	size_t n = 0;
	for (const Reading &r : readings_) {
		n += r.done() ? 1 : 0;
	}
	return n;
}

std::vector<Student> Class::students() const {
	std::vector<Student> out;
	for (const Reading &r : readings_) {
		if (r.done()) {
			out.push_back(r.student());
		}
	}
	return out;
}

// ---- the class
std::string class_csv(const std::vector<Student> &students) {
	std::string out(exports::BOM);
	out += csv_line({ "file", "experiment", "title", "verified", "why", "same build", "items", "within", "tutorial", "step", "steps", "invariants held", "screen s", "active s", "lab s",
			"first reading s", "notebook", "by instruments", "written", "commands", "refused", "rollbacks", "warnings", "dangers", "checks" });
	for (const Student &s : students) {
		if (!s.verified) { // nothing else read: blanks, not a default's numbers
			std::vector<std::string> row(25);
			row[0] = s.file;
			row[3] = "no";
			row[4] = s.why;
			out += csv_line(row);
			continue;
		}
		out += csv_line({ s.file, s.experiment, s.title, s.verified ? "yes" : "no", s.why, s.same_build ? "yes" : "no", std::to_string(s.items.size()), std::to_string(s.within), s.tutorial,
				std::to_string(s.step), std::to_string(s.steps), s.invariants_held ? "yes" : "no", exports::number(s.screen_s), exports::number(s.active_s), exports::number(s.lab_s),
				optional_number(s.first_reading_s), std::to_string(s.notebook), std::to_string(s.by_instruments), std::to_string(s.written), std::to_string(s.commands),
				std::to_string(s.refused), std::to_string(s.rollbacks), std::to_string(s.warnings), std::to_string(s.dangers), std::to_string(s.checks) });
	}
	return out;
}

std::string items_csv(const std::vector<Student> &students) {
	std::string out(exports::BOM);
	out += csv_line({ "file", "experiment", "item", "unit", "answer", "prediction", "truth", "distance", "share", "tolerance", "relative", "within", "checked", "checked within", "holds", "why" });
	for (const Student &s : students) {
		for (const Item &it : s.items) {
			out += csv_line({ s.file, s.experiment, it.label, it.unit, it.answer, optional_number(it.prediction), optional_number(it.truth), optional_number(it.distance),
					optional_number(it.share), exports::number(it.tolerance), it.relative ? "yes" : "no", it.within ? "yes" : "no", it.checked ? "yes" : "no",
					it.checked ? (it.checked_within ? "yes" : "no") : "", it.holds, it.why });
		}
	}
	return out;
}

std::string class_html(const std::vector<Student> &students, std::string_view title) {
	std::string o = "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\"/>\n<title>" + h(title) + "</title>\n<style>\n"
					"body { font-family: system-ui, sans-serif; margin: 2em auto; max-width: 70em; color: #222; line-height: 1.4; }\n"
					"table { border-collapse: collapse; margin: 0.5em 0 1.5em; }\nth, td { padding: 0.25em 0.6em; border-bottom: 1px solid #ddd; text-align: left; }\n"
					"th { border-bottom: 2px solid #444; }\ntd.n { text-align: right; font-variant-numeric: tabular-nums; }\n.bad { color: #b00020; }\n.good { color: #1b6e20; }\n"
					".bar { position: relative; height: 1.4em; background: #f2f2f2; margin: 0.15em 0; }\n.bar span { position: absolute; top: 0; height: 100%; background: #9cc3e6; }\n"
					".bar span.failed { background: #f2a0a0; }\n.bar em { position: relative; font-style: normal; font-size: 0.85em; padding-left: 0.3em; }\n"
					"section { border-top: 1px solid #bbb; margin-top: 2em; }\n</style>\n</head>\n<body>\n<h1>" +
			h(title) + "</h1>\n<p>Every number is read from replaying each submission's journal; a submission that does not verify is listed with why, and nothing else is read from it.</p>\n";
	o += "<table>\n<tr><th>file</th><th>experiment</th><th>verified</th><th>within</th><th>tutorial</th><th>screen</th><th>active</th><th>lab</th><th>first reading</th><th>refused</th><th>warnings</th></tr>\n";
	for (const Student &s : students) {
		if (!s.verified) {
			o += "<tr><td><a href=\"#" + h(s.file) + "\">" + h(s.file) + "</a></td><td></td><td class=\"bad\">no: " + h(s.why) + "</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr>\n";
			continue;
		}
		o += "<tr><td><a href=\"#" + h(s.file) + "\">" + h(s.file) + "</a></td><td>" + h(s.title.empty() ? s.experiment : s.title) + "</td><td class=\"good\">yes" +
			 (s.same_build ? std::string() : " (another build)") + "</td><td class=\"n\">" + std::to_string(s.within) + " of " + std::to_string(s.items.size()) + "</td><td>" + h(s.tutorial) +
			 (s.steps > 0 ? " (" + std::to_string(std::min(s.step, s.steps)) + " of " + std::to_string(s.steps) + ")" : std::string()) + "</td><td class=\"n\">" + clock(s.screen_s) +
			 "</td><td class=\"n\">" + clock(s.active_s) + "</td><td class=\"n\">" + lab_clock(s.lab_s) + "</td><td class=\"n\">" + (s.first_reading_s ? clock(*s.first_reading_s) : std::string("—")) +
			 "</td><td class=\"n\">" + std::to_string(s.refused) + "</td><td class=\"n\">" + std::to_string(s.warnings + s.dangers) + "</td></tr>\n";
	}
	o += "</table>\n";
	for (const Student &s : students) {
		o += "<section id=\"" + h(s.file) + "\">\n<h2>" + h(s.file) + "</h2>\n";
		if (!s.verified) {
			o += "<p class=\"bad\">Does not verify: " + h(s.why) + "</p>\n</section>\n";
			continue;
		}
		o += "<p>" + h(s.title.empty() ? s.experiment : s.title) + ". Screen time " + clock(s.screen_s) + ", active " + clock(s.active_s) + ", the lab's " + lab_clock(s.lab_s) + "; " +
			 std::to_string(s.commands) + " commands (" + std::to_string(s.refused) + " refused), " + std::to_string(s.notebook) + " notebook entries (" + std::to_string(s.by_instruments) +
			 " by instruments), " + std::to_string(s.rollbacks) + " rollbacks" + (s.invariants_held ? "" : "; <span class=\"bad\">an invariant failed</span>") + ".</p>\n";
		if (!s.items.empty()) {
			o += "<table>\n<tr><th>item</th><th>prediction</th><th>answer</th><th>truth</th><th>distance</th><th>within</th><th>checked</th></tr>\n";
			for (const Item &it : s.items) {
				o += "<tr><td>" + h(it.label) + "</td><td class=\"n\">" + (it.prediction ? printed("%.6g", *it.prediction) : std::string()) + "</td><td class=\"n\">" + h(it.answer.empty() ? "—" : it.answer + (it.unit.empty() ? "" : " " + it.unit)) + "</td><td class=\"n\">" +
					 h(it.truth ? printed("%.6g", *it.truth) : it.holds) + "</td><td class=\"n\">" +
					 (it.distance ? printed("%+.4g", *it.distance) + (it.share ? printed(" (%+.1f%%)", 100.0 * *it.share) : std::string()) : std::string()) + "</td><td class=\"" +
					 (it.within ? "good\">yes" : "bad\">no") + "</td><td>" + (it.checked ? (it.checked_within ? "yes, within" : "yes, not within") : "no") + "</td></tr>\n";
			}
			o += "</table>\n";
		}
		if (!s.timeline.empty() && s.screen_s > 0.0) {
			o += "<h3>The tutorial's steps</h3>\n";
			for (const Step &st : s.timeline) {
				const double end = st.left_s < 0.0 ? s.screen_s : st.left_s;
				o += "<div class=\"bar\"><span" + std::string(st.failed ? " class=\"failed\"" : "") + " style=\"left: " + printed("%.2f", 100.0 * st.entered_s / s.screen_s) +
					 "%; width: " + printed("%.2f", std::max(0.3, 100.0 * (end - st.entered_s) / s.screen_s)) + "%\"></span><em>" + std::to_string(st.index + 1) + ". " + h(st.title) + " (" +
					 clock(st.entered_s) + "–" + clock(end) + ")</em></div>\n";
			}
		}
		if (!s.events.empty()) {
			o += "<h3>Events</h3>\n<table>\n<tr><th>screen</th><th>lab</th><th>what</th></tr>\n";
			for (const Event &e : s.events) {
				o += "<tr><td class=\"n\">" + clock(e.s) + "</td><td class=\"n\">" + lab_clock(static_cast<double>(e.ticks) / 6.0e7) + "</td><td" +
					 (e.kind == "danger" || e.kind == "failed" ? " class=\"bad\"" : "") + ">" + h(e.kind) + ": " + h(e.text) + "</td></tr>\n";
			}
			o += "</table>\n";
		}
		o += "</section>\n";
	}
	return o + "</body>\n</html>\n";
}

} // namespace lab::analytics
