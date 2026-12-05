// What the instructor sees (Stage 211, GAME_SPEC §13.9, docs/TDD_211_ANALYTICS.md; D11): a submission verified and
// replayed, read along the way; a class's as one page and two CSVs
#include "lab/analytics.hpp"

#include "lab/lab.hpp"
#include "lab/reasons.hpp"
#include "lab/export.hpp"
#include "lab/submission.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <thread>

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
				++s.refused_by_reason[r.value("reason", std::string("unnamed"))]; // (Stage 222)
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

// (Stage 222) a command as a step's word: its verb and the items it names, in its keys' order
std::string step_word(const json &command) {
	std::string word = command.value("do", std::string("?"));
	for (const auto &[key, value] : command.items()) {
		if (key != "do" && value.is_string()) {
			word += " " + value.get<std::string>();
		}
	}
	return word;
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

// ---- (Stage 222) the procedure as steps, its deviation, the class's mistakes

std::vector<std::string> procedure_steps(const std::vector<ProcedureEntry> &procedure) {
	std::vector<std::string> out;
	for (const ProcedureEntry &e : procedure) {
		const json c = json::parse(e.command, nullptr, false);
		if (!e.ok || !c.is_object()) {
			continue;
		}
		std::string word = step_word(c);
		if (out.empty() || out.back() != word) {
			out.push_back(std::move(word));
		}
	}
	return out;
}

Student::Deviation deviation(const std::vector<std::string> &student, const std::vector<std::string> &reference, std::string reference_name) {
	const size_t n = student.size(), m = reference.size();
	std::vector<std::vector<int>> d(n + 1, std::vector<int>(m + 1, 0));
	for (size_t i = 0; i <= n; ++i) {
		d[i][0] = static_cast<int>(i);
	}
	for (size_t j = 0; j <= m; ++j) {
		d[0][j] = static_cast<int>(j);
	}
	for (size_t i = 1; i <= n; ++i) {
		for (size_t j = 1; j <= m; ++j) {
			d[i][j] = std::min({ d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (student[i - 1] == reference[j - 1] ? 0 : 1) });
		}
	}
	Student::Deviation out;
	out.reference = std::move(reference_name);
	out.distance = d[n][m];
	out.share = std::max(n, m) > 0 ? static_cast<double>(out.distance) / static_cast<double>(std::max(n, m)) : 0.0;
	// the alignment, walked back: a substitution is a step missed and one added
	size_t i = n, j = m;
	std::vector<std::string> missed, added;
	while (i > 0 || j > 0) {
		if (i > 0 && j > 0 && student[i - 1] == reference[j - 1] && d[i][j] == d[i - 1][j - 1]) {
			--i;
			--j;
		} else if (i > 0 && j > 0 && d[i][j] == d[i - 1][j - 1] + 1) {
			missed.push_back(reference[--j]);
			added.push_back(student[--i]);
		} else if (j > 0 && d[i][j] == d[i][j - 1] + 1) {
			missed.push_back(reference[--j]);
		} else {
			added.push_back(student[--i]);
		}
	}
	out.missed.assign(missed.rbegin(), missed.rend());
	out.added.assign(added.rbegin(), added.rend());
	return out;
}

namespace {

// a group of mistakes counted, by what it was, with the students it came from
struct Tally {
	std::map<std::string, Mistake> by;
	void add(const std::string &what, int count, const std::string &student, std::map<std::string, std::set<std::string>> &who, const std::string &words = {}, bool power = false) {
		Mistake &m = by[what];
		m.what = what;
		m.count += count;
		if (m.words.empty()) {
			m.words = words;
		}
		m.power_of_ten = m.power_of_ten || power;
		who[what].insert(student);
		m.students = static_cast<int>(who[what].size());
	}
	std::vector<Mistake> most_first() const {
		std::vector<Mistake> out;
		for (const auto &[what, m] : by) {
			out.push_back(m);
		}
		std::stable_sort(out.begin(), out.end(), [](const Mistake &a, const Mistake &b) { return a.count > b.count; });
		return out;
	}
};

// a wrong number's group, and whether it is the truth off by a power of ten (within the item's tolerance)
std::string answer_group(const Item &it, bool &power) {
	power = false;
	if (!it.truth || !it.distance) {
		return it.answer;
	}
	const double answer = *it.truth + *it.distance, truth = *it.truth;
	if (truth != 0.0 && answer != 0.0) {
		const double k = std::round(std::log10(std::fabs(answer / truth)));
		if (k != 0.0) {
			const double scaled = answer / std::pow(10.0, k);
			power = std::fabs(scaled - truth) <= (it.relative ? it.tolerance * std::fabs(truth) : it.tolerance);
		}
	}
	return printed("%.2g", answer);
}

} // namespace

std::vector<ExperimentMistakes> mistakes(const std::vector<Student> &students) {
	struct Gathered {
		ExperimentMistakes e;
		Tally refusals, notices, answers;
		std::map<std::string, std::set<std::string>> refusal_who, notice_who, answer_who;
		std::map<int, StepFigures> steps;
		std::map<int, double> dwell;
	};
	std::map<std::string, Gathered> by;
	std::vector<std::string> order;
	for (const Student &s : students) {
		if (!s.verified) {
			continue;
		}
		const std::string key = s.experiment.empty() ? std::string("(no experiment)") : s.experiment;
		if (by.count(key) == 0) {
			order.push_back(key);
		}
		Gathered &g = by[key];
		g.e.experiment = key;
		g.e.title = s.title;
		++g.e.students;
		g.e.invariant_stops += s.invariants_held ? 0 : 1;
		g.e.rollbacks += s.rollbacks;
		for (const auto &[reason, count] : s.refused_by_reason) {
			const auto words = s.reason_words.find(reason);
			g.refusals.add(reason, count, s.file, g.refusal_who, words != s.reason_words.end() ? words->second : std::string());
		}
		for (const Event &ev : s.events) {
			if (ev.kind == "danger" || ev.kind == "warning") {
				g.notices.add(ev.kind + ": " + ev.text, 1, s.file, g.notice_who);
			}
		}
		for (const Item &it : s.items) {
			if (it.within || it.answer.empty()) {
				continue;
			}
			bool power = false;
			const std::string group = answer_group(it, power);
			g.answers.add(it.label + ": " + group, 1, s.file, g.answer_who, {}, power);
		}
		for (const Step &st : s.timeline) {
			StepFigures &f = g.steps[st.index];
			f.index = st.index;
			f.title = st.title;
			++f.entered;
			f.failed += st.failed ? 1 : 0;
			const double spent = (st.left_s < 0.0 ? s.screen_s : st.left_s) - st.entered_s;
			g.dwell[st.index] += spent;
			f.longest_s = std::max(f.longest_s, spent);
		}
	}
	std::vector<ExperimentMistakes> out;
	for (const std::string &key : order) {
		Gathered &g = by[key];
		g.e.refusals = g.refusals.most_first();
		g.e.notices = g.notices.most_first();
		g.e.answers = g.answers.most_first();
		for (auto &[index, f] : g.steps) {
			f.mean_s = f.entered > 0 ? g.dwell[index] / f.entered : 0.0;
			g.e.steps.push_back(f);
		}
		out.push_back(std::move(g.e));
	}
	return out;
}

std::string mistakes_csv(const std::vector<Student> &students) {
	std::string out(exports::BOM);
	out += csv_line({ "experiment", "kind", "what", "words", "count", "students", "power of ten" });
	for (const ExperimentMistakes &e : mistakes(students)) {
		for (const auto &[kind, list] : { std::pair<const char *, const std::vector<Mistake> *>{ "refusal", &e.refusals }, { "notice", &e.notices }, { "wrong answer", &e.answers } }) {
			for (const Mistake &m : *list) {
				out += csv_line({ e.experiment, kind, m.what, m.words, std::to_string(m.count), std::to_string(m.students), m.power_of_ten ? "yes" : "" });
			}
		}
		for (const StepFigures &f : e.steps) {
			if (f.failed > 0) {
				out += csv_line({ e.experiment, "step failed", std::to_string(f.index + 1) + ". " + f.title, "", std::to_string(f.failed), std::to_string(f.failed), "" });
			}
		}
		if (e.invariant_stops > 0) {
			out += csv_line({ e.experiment, "invariant stop", "a lab stopped by a failed invariant", "", std::to_string(e.invariant_stops), std::to_string(e.invariant_stops), "" });
		}
	}
	return out;
}

struct Reading::Impl {
	std::string bundle;
	ScreenReplay::Prepare prepare;
	Student s;
	SubmissionCheck check;
	bool opened = false, finished = false;
	std::optional<std::pair<std::string, std::string>> files; // (Stage 222) its experiment's bench and tutorial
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
	// (Stage 222) a refusal's words, as the replaying lab said them the first time
	if (const std::optional<Reason> why = ui.lab().refusal(); why && s.reason_words.count(why->id) == 0) {
		s.reason_words[why->id] = say_of(*why);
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
	s.procedure = procedure_steps(ui.procedure()); // (Stage 222: the lab shown's, as its lab report's procedure is)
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
	for (const NoteEntry &e : view.notebook) {
		if (!e.member.empty()) { // (Stage 229) a member's, merged in: not the student's own
			++s.merged;
			continue;
		}
		++s.notebook;
		(e.quantity.item.empty() ? s.written : s.by_instruments) += 1;
		if (!e.quantity.item.empty()) { // (Stage 222) by the kind of what read it
			std::string kind = e.quantity.item;
			for (const ItemView &it : view.items) {
				if (it.id == e.quantity.item) {
					kind = it.kind;
				}
			}
			++s.readings_by_instrument[kind];
		}
	}
	s.loggers = static_cast<int>(view.loggers.size());
	const json work = json::parse(ui.screen_work(), nullptr, false);
	if (work.is_object() && work.contains("plot") && work.at("plot").is_object()) {
		const json &p = work.at("plot");
		const std::string y = p.value("y", std::string()), x = p.value("x", std::string());
		if (!y.empty()) {
			s.plot = y + " against " + (x.empty() ? std::string("time") : x);
			s.fitted = p.value("fit", false);
		}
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
			const Limits named = m.check.replay()->ui().lab().view().limits; // (Stage 229) whose
			s.student = named.student;
			s.group = named.group;
			m.files = m.check.replay()->ui().experiment_files(s.experiment);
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

const std::optional<std::pair<std::string, std::string>> &Reading::experiment_files() const {
	return impl_->files;
}

std::optional<std::vector<std::string>> tutorial_procedure(std::string_view bench, std::string_view tutorial, std::string &why, const std::atomic<bool> *stop) {
	Pupil p;
	p.stop = stop;
	p.ui = Ui::open(bench, why);
	if (p.ui == nullptr) {
		why = "the bench: " + why;
		return std::nullopt;
	}
	p.ui->record("reference"); // (the procedure is the journal's)
	p.ui->set_strict(true);
	if (!p.ui->tutor(tutorial, why)) {
		why = "the tutorial: " + why;
		return std::nullopt;
	}
	if (!follow_through(p, VerifyOptions{}.wait_s, why)) {
		return std::nullopt;
	}
	return procedure_steps(p.ui->procedure());
}

Student analyse(std::string_view bundle, std::string file, const ScreenReplay::Prepare &prepare) {
	Reading r{ std::string(bundle), std::move(file), prepare };
	while (r.work(std::chrono::steady_clock::time_point::max())) {
	}
	return r.student();
}

// (Stage 222) an experiment's tutorial played beside the screen: its steps once done
struct Class::Played {
	std::atomic<bool> stop{ false }, done{ false };
	std::optional<std::vector<std::string>> steps; // (written before done is set)
	std::string why;
	std::thread thread;
	~Played() {
		stop = true;
		if (thread.joinable()) {
			thread.join();
		}
	}
};

Class::Class(ScreenReplay::Prepare prepare) : prepare_(std::move(prepare)) {}

Class::~Class() = default;

void Class::add(std::string name, std::string bundle) {
	readings_.emplace_back(std::move(bundle), std::move(name), prepare_);
}

void Class::add_reference(std::string name, std::string bundle) {
	references_.emplace_back(std::move(bundle), std::move(name), prepare_);
}

bool Class::work(double seconds) {
	const auto deadline = seconds >= 1e9 ? std::chrono::steady_clock::time_point::max()
										 : std::chrono::steady_clock::now() + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(seconds));
	// the references first: a student's experiment's tutorial is played only where no reference was added for it
	for (std::vector<Reading> *list : { &references_, &readings_ }) {
		size_t &next = list == &references_ ? next_reference_ : next_;
		while (next < list->size()) {
			Reading &r = (*list)[next];
			if (r.work(deadline) || !r.done()) {
				return true; // (the deadline: on next frame)
			}
			++next;
			if (list == &readings_) {
				start_tutorial(r);
			}
			if (std::chrono::steady_clock::now() >= deadline) {
				return next_reference_ < references_.size() || next_ < readings_.size();
			}
		}
	}
	return false;
}

void Class::start_tutorial(const Reading &r) {
	const Student &s = r.student();
	if (!s.verified || !r.experiment_files() || played_.count(s.experiment) > 0) {
		return;
	}
	for (const Reading &ref : references_) {
		if (ref.done() && ref.student().verified && ref.student().experiment == s.experiment) {
			return;
		}
	}
	auto played = std::make_unique<Played>();
	Played *p = played.get();
	p->thread = std::thread([p, bench = r.experiment_files()->first, tutorial = r.experiment_files()->second] {
		std::string why;
		p->steps = tutorial_procedure(bench, tutorial, why, &p->stop);
		p->why = why;
		p->done = true;
	});
	played_.emplace(s.experiment, std::move(played));
}

const std::vector<std::string> *Class::reference_of(const std::string &experiment, std::string &name) const {
	if (const auto m = marked_.find(experiment); m != marked_.end()) {
		name = readings_[m->second].student().file;
		return &readings_[m->second].student().procedure;
	}
	for (const Reading &ref : references_) {
		if (ref.done() && ref.student().verified && ref.student().experiment == experiment) {
			name = ref.student().file;
			return &ref.student().procedure;
		}
	}
	if (const auto p = played_.find(experiment); p != played_.end() && p->second->done && p->second->steps) {
		name = "the tutorial";
		return &*p->second->steps;
	}
	return nullptr;
}

bool Class::set_reference(size_t i) {
	if (i >= readings_.size() || !readings_[i].done() || !readings_[i].student().verified) {
		return false;
	}
	marked_[readings_[i].student().experiment] = i;
	return true;
}

bool Class::is_reference(size_t i) const {
	if (i >= readings_.size() || !readings_[i].done()) {
		return false;
	}
	const auto m = marked_.find(readings_[i].student().experiment);
	return m != marked_.end() && m->second == i;
}

std::string Class::reference_name(const std::string &experiment) const {
	std::string name;
	return reference_of(experiment, name) != nullptr ? name : std::string();
}

std::string Class::reference_why(const std::string &experiment) const {
	const auto p = played_.find(experiment);
	return p != played_.end() && p->second->done && !p->second->steps ? p->second->why : std::string();
}

std::optional<Student::Deviation> Class::deviation(size_t i) const {
	if (i >= readings_.size() || !readings_[i].done() || !readings_[i].student().verified) {
		return std::nullopt;
	}
	const Student &s = readings_[i].student();
	std::string name;
	const std::vector<std::string> *reference = reference_of(s.experiment, name);
	if (reference == nullptr) {
		return std::nullopt;
	}
	return analytics::deviation(s.procedure, *reference, name);
}

bool Class::references_pending() const {
	for (const auto &[experiment, p] : played_) {
		if (!p->done) {
			return true;
		}
	}
	return false;
}

void Class::wait() {
	for (auto &[experiment, p] : played_) {
		if (p->thread.joinable()) {
			p->thread.join();
		}
	}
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
	for (size_t i = 0; i < readings_.size(); ++i) {
		if (readings_[i].done()) {
			out.push_back(readings_[i].student());
			out.back().deviation = deviation(i); // (Stage 222)
		}
	}
	return out;
}

namespace {

std::string joined(const std::vector<std::string> &parts, std::string_view between) {
	std::string out;
	for (const std::string &p : parts) {
		out += (out.empty() ? "" : std::string(between)) + p;
	}
	return out;
}

// the notebook's readings by the kind of the item that read them, "spectrophotometer 3; balance 1"
std::string instruments(const Student &s) {
	std::vector<std::string> parts;
	for (const auto &[kind, count] : s.readings_by_instrument) {
		parts.push_back(kind + " " + std::to_string(count));
	}
	return joined(parts, "; ");
}

std::string mistakes_html(const std::vector<Student> &students) {
	const std::vector<ExperimentMistakes> all = mistakes(students);
	if (all.empty()) {
		return {};
	}
	std::string o = "<h2>The class's mistakes</h2>\n";
	for (const ExperimentMistakes &e : all) {
		o += "<h3>" + h(e.title.empty() ? e.experiment : e.title) + " (" + std::to_string(e.students) + (e.students == 1 ? " student" : " students") + ")</h3>\n";
		const auto list = [&](const char *heading, const std::vector<Mistake> &ms) {
			if (ms.empty()) {
				return;
			}
			o += "<table>\n<tr><th>" + std::string(heading) + "</th><th>times</th><th>students</th></tr>\n";
			for (const Mistake &m : ms) {
				o += "<tr><td>" + h(m.words.empty() ? m.what : m.words + " (" + m.what + ")") + (m.power_of_ten ? " <span class=\"bad\">a power of ten off</span>" : std::string()) +
					 "</td><td class=\"n\">" + std::to_string(m.count) + "</td><td class=\"n\">" + std::to_string(m.students) + "</td></tr>\n";
			}
			o += "</table>\n";
		};
		list("refused", e.refusals);
		list("dangers and warnings", e.notices);
		list("wrong answers", e.answers);
		if (!e.steps.empty()) {
			o += "<table>\n<tr><th>the tutorial's step</th><th>entered</th><th>failed</th><th>mean time</th><th>longest</th></tr>\n";
			for (const StepFigures &f : e.steps) {
				o += "<tr><td>" + std::to_string(f.index + 1) + ". " + h(f.title) + "</td><td class=\"n\">" + std::to_string(f.entered) + "</td><td class=\"n" + (f.failed > 0 ? " bad" : "") + "\">" +
					 std::to_string(f.failed) + "</td><td class=\"n\">" + clock(f.mean_s) + "</td><td class=\"n\">" + clock(f.longest_s) + "</td></tr>\n";
			}
			o += "</table>\n";
		}
		if (e.invariant_stops > 0 || e.rollbacks > 0) {
			o += "<p>" + std::to_string(e.invariant_stops) + " labs stopped by a failed invariant; " + std::to_string(e.rollbacks) + " rollbacks.</p>\n";
		}
	}
	return o;
}

} // namespace

// ---- the class
std::string class_csv(const std::vector<Student> &students) {
	std::string out(exports::BOM);
	out += csv_line({ "file", "group", "student", "experiment", "title", "verified", "why", "same build", "items", "within", "tutorial", "step", "steps", "invariants held", "screen s", "active s", "lab s",
			"first reading s", "notebook", "by instruments", "written", "merged", "commands", "refused", "rollbacks", "warnings", "dangers", "checks", "instruments", "loggers", "plot", "fitted",
			"procedure steps", "reference", "deviation", "deviation share", "missed", "added" });
	for (const Student &s : students) {
		if (!s.verified) { // nothing else read: blanks, not a default's numbers
			std::vector<std::string> row(38);
			row[0] = s.file;
			row[5] = "no";
			row[6] = s.why;
			out += csv_line(row);
			continue;
		}
		out += csv_line({ s.file, s.group, s.student, s.experiment, s.title, s.verified ? "yes" : "no", s.why, s.same_build ? "yes" : "no", std::to_string(s.items.size()), std::to_string(s.within), s.tutorial,
				std::to_string(s.step), std::to_string(s.steps), s.invariants_held ? "yes" : "no", exports::number(s.screen_s), exports::number(s.active_s), exports::number(s.lab_s),
				optional_number(s.first_reading_s), std::to_string(s.notebook), std::to_string(s.by_instruments), std::to_string(s.written), std::to_string(s.merged), std::to_string(s.commands),
				std::to_string(s.refused), std::to_string(s.rollbacks), std::to_string(s.warnings), std::to_string(s.dangers), std::to_string(s.checks), instruments(s),
				std::to_string(s.loggers), s.plot, s.plot.empty() ? "" : (s.fitted ? "yes" : "no"), std::to_string(s.procedure.size()), s.deviation ? s.deviation->reference : "",
				s.deviation ? std::to_string(s.deviation->distance) : "", s.deviation ? exports::number(s.deviation->share) : "", s.deviation ? joined(s.deviation->missed, "; ") : "",
				s.deviation ? joined(s.deviation->added, "; ") : "" });
	}
	return out;
}

std::string items_csv(const std::vector<Student> &students) {
	std::string out(exports::BOM);
	out += csv_line({ "file", "group", "student", "experiment", "item", "unit", "answer", "prediction", "truth", "distance", "share", "tolerance", "relative", "within", "checked", "checked within", "holds", "why" });
	for (const Student &s : students) {
		for (const Item &it : s.items) {
			out += csv_line({ s.file, s.group, s.student, s.experiment, it.label, it.unit, it.answer, optional_number(it.prediction), optional_number(it.truth), optional_number(it.distance),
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
	o += "<table>\n<tr><th>file</th><th>group</th><th>student</th><th>experiment</th><th>verified</th><th>within</th><th>tutorial</th><th>screen</th><th>active</th><th>lab</th><th>first reading</th><th>refused</th><th>warnings</th></tr>\n";
	for (const Student &s : students) {
		if (!s.verified) {
			o += "<tr><td><a href=\"#" + h(s.file) + "\">" + h(s.file) + "</a></td><td></td><td></td><td></td><td class=\"bad\">no: " + h(s.why) + "</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr>\n";
			continue;
		}
		o += "<tr><td><a href=\"#" + h(s.file) + "\">" + h(s.file) + "</a></td><td>" + h(s.group) + "</td><td>" + h(s.student) + "</td><td>" + h(s.title.empty() ? s.experiment : s.title) + "</td><td class=\"good\">yes" +
			 (s.same_build ? std::string() : " (another build)") + "</td><td class=\"n\">" + std::to_string(s.within) + " of " + std::to_string(s.items.size()) + "</td><td>" + h(s.tutorial) +
			 (s.steps > 0 ? " (" + std::to_string(std::min(s.step, s.steps)) + " of " + std::to_string(s.steps) + ")" : std::string()) + "</td><td class=\"n\">" + clock(s.screen_s) +
			 "</td><td class=\"n\">" + clock(s.active_s) + "</td><td class=\"n\">" + lab_clock(s.lab_s) + "</td><td class=\"n\">" + (s.first_reading_s ? clock(*s.first_reading_s) : std::string("—")) +
			 "</td><td class=\"n\">" + std::to_string(s.refused) + "</td><td class=\"n\">" + std::to_string(s.warnings + s.dangers) + "</td></tr>\n";
	}
	o += "</table>\n";
	// (Stage 229) a group's members together: who, and their answers within
	std::map<std::string, std::vector<const Student *>> groups;
	for (const Student &s : students) {
		if (s.verified && !s.group.empty()) {
			groups[s.group].push_back(&s);
		}
	}
	if (!groups.empty()) {
		o += "<h2>Groups</h2>\n<table>\n<tr><th>group</th><th>members</th><th>within</th></tr>\n";
		for (const auto &[group, members] : groups) {
			std::string names;
			int within = 0;
			size_t items = 0;
			for (const Student *m : members) {
				names += (names.empty() ? "" : ", ") + h(m->student.empty() ? m->file : m->student);
				within += m->within;
				items += m->items.size();
			}
			o += "<tr><td>" + h(group) + "</td><td>" + names + "</td><td class=\"n\">" + std::to_string(within) + " of " + std::to_string(items) + "</td></tr>\n";
		}
		o += "</table>\n";
	}
	o += mistakes_html(students);
	for (const Student &s : students) {
		o += "<section id=\"" + h(s.file) + "\">\n<h2>" + h(s.file) + "</h2>\n";
		if (!s.verified) {
			o += "<p class=\"bad\">Does not verify: " + h(s.why) + "</p>\n</section>\n";
			continue;
		}
		o += "<p>" + h(s.title.empty() ? s.experiment : s.title) + ". Screen time " + clock(s.screen_s) + ", active " + clock(s.active_s) + ", the lab's " + lab_clock(s.lab_s) + "; " +
			 std::to_string(s.commands) + " commands (" + std::to_string(s.refused) + " refused), " + std::to_string(s.notebook) + " notebook entries (" + std::to_string(s.by_instruments) +
			 " by instruments), " + std::to_string(s.rollbacks) + " rollbacks" + (s.invariants_held ? "" : "; <span class=\"bad\">an invariant failed</span>") + ".</p>\n";
		o += "<p>Instruments: " + h(s.readings_by_instrument.empty() ? std::string("none read into the notebook") : instruments(s)) +
			 (s.loggers > 0 ? "; " + std::to_string(s.loggers) + (s.loggers == 1 ? " logger" : " loggers") : std::string()) +
			 (s.plot.empty() ? std::string("; no plot") : "; plotted " + h(s.plot) + (s.fitted ? ", fitted" : "")) + ".</p>\n";
		if (s.deviation) {
			const Student::Deviation &d = *s.deviation;
			o += "<p>Against " + h(d.reference) + ": " + std::to_string(s.procedure.size()) + " steps, " + std::to_string(d.distance) + " apart (" + printed("%.0f", 100.0 * d.share) + "%)" +
				 (d.missed.empty() ? std::string() : "; missed: " + h(joined(d.missed, ", "))) + (d.added.empty() ? std::string() : "; added: " + h(joined(d.added, ", "))) + ".</p>\n";
		}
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
