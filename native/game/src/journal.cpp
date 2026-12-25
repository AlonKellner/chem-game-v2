// The lab journal and its replay (Stage 186, GAME_SPEC §13.9, docs/TDD_186_JOURNAL.md; D5)
#include "lab/journal.hpp"
#include "lab/reasons.hpp"

#include "lab/schema.hpp"
#include "lab/sha256.hpp"
#include "lab/tables.hpp"

#include "chemdata/model.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <utility>

namespace lab {

namespace {

using json = nlohmann::json;

const char *architecture() {
#if defined(__aarch64__) || defined(_M_ARM64)
	return "arm64";
#elif defined(__x86_64__) || defined(_M_X64)
	return "x86-64";
#elif defined(__wasm__)
	return "wasm";
#else
	return "other";
#endif
}

std::string sha256_of(const std::string &text) {
	Sha256 h;
	h.update(text.data(), text.size());
	return h.hex();
}

// (Stage 404) a run's watches as the journal writes them, and read back
nlohmann::json watches_json(const std::vector<Watch> &until) {
	nlohmann::json out = nlohmann::json::array();
	for (const Watch &w : until) {
		out.push_back({ { "item", w.quantity.item }, { "what", w.quantity.what }, { "measure", w.quantity.measure }, { "op", static_cast<int>(w.comparison.op) },
				{ "a", w.comparison.a }, { "b", w.comparison.b } });
	}
	return out;
}

std::vector<Watch> watches_of(const nlohmann::json &j) {
	std::vector<Watch> out;
	for (const nlohmann::json &w : j) {
		Watch x;
		x.quantity = Quantity{ w.at("item").get<std::string>(), w.at("what").get<std::string>(), w.at("measure").get<std::string>() };
		x.comparison.op = static_cast<Comparison::Op>(w.at("op").get<int>());
		x.comparison.a = w.at("a").get<double>();
		x.comparison.b = w.at("b").get<double>();
		out.push_back(std::move(x));
	}
	return out;
}

} // namespace

// ---------------------------------------------------------------- the writer

Journal::Journal(std::string_view host, const Lab &lab, std::string_view player) {
	json header{ { "format", "chem-journal/1" }, { "build", build_name() }, { "tables", table_ids(lab.tables()).hash }, { "host", std::string(host) }, { "arch", architecture() } };
	if (!player.empty()) {
		header["player"] = std::string(player); // (Stage 238)
	}
	// (Stage 1225, GAME_SPEC §4.1 "A model"; MODELS.md §6) the engine that ran it and the model its labs are on
	const chemdata::ModelName model = model_of(lab.tables());
	header["engine"] = model.engine;
	header["model"] = json{ { "id", model.id }, { "version", model.version }, { "hash", model.hash } };
	line(header.dump());
	records_ = 0; // (the header is not a record)
}

void Journal::line(std::string text) {
	text_ += text;
	text_ += '\n';
	++records_;
}

void Journal::flush_run() {
	if (open_run_) {
		open_run_ = false;
		json r{ { "r", "run" }, { "ticks", run_ticks_ }, { "longest", run_longest_ } };
		if (!run_until_.empty()) {
			r["until"] = watches_json(run_until_); // (Stage 404)
		}
		line(r.dump());
	}
}

// (Stage 200) frames with nothing of the screen's between: one record
void Journal::flush_frames() {
	if (!frames_.empty()) {
		line(json{ { "r", "f" }, { "s", frames_ } }.dump());
		frames_.clear();
	}
}

void Journal::input(std::string_view kind, const std::vector<double> &values) {
	const std::lock_guard<std::mutex> hold(mutex_);
	flush_run();
	flush_frames();
	line(json{ { "r", "in" }, { std::string(kind), values } }.dump());
}

void Journal::framed(double seconds, int64_t cut) {
	const std::lock_guard<std::mutex> hold(mutex_);
	const size_t n = frames_.size();
	if (cut < 0 && n >= 3 && frames_[n - 3] == seconds && frames_[n - 1] < 0.0) {
		frames_[n - 2] += 1.0;
		return;
	}
	frames_.insert(frames_.end(), { seconds, 1.0, static_cast<double>(cut) });
}

void Journal::screen(std::string_view screen_json, std::string_view frame) {
	json r{ { "r", "screen" }, { "screen", json::parse(screen_json) } };
	if (!frame.empty()) {
		r["frame"] = json::parse(frame);
	}
	const std::lock_guard<std::mutex> hold(mutex_);
	flush_run();
	flush_frames();
	line(r.dump());
}

void Journal::set_digest_every(int64_t ticks) {
	const std::lock_guard<std::mutex> hold(mutex_);
	digest_every_ = ticks;
}

void Journal::commanding(std::string_view text, const Lab &lab) {
	std::vector<ProcedureEntry::Held> held = procedure_reads(text) ? procedure_held(text, lab) : std::vector<ProcedureEntry::Held>{};
	const std::lock_guard<std::mutex> hold(mutex_);
	commanding_ticks_ = lab.ticks();
	commanding_held_ = std::move(held);
}

void Journal::clear_procedure() {
	const std::lock_guard<std::mutex> hold(mutex_);
	procedure_.clear();
}

std::vector<ProcedureEntry> Journal::procedure_of(std::string_view puzzle) const {
	const std::lock_guard<std::mutex> hold(mutex_);
	const auto it = puzzles_.find(puzzle);
	return it == puzzles_.end() ? std::vector<ProcedureEntry>{} : it->second;
}

// (Stage 1482) the header, then each run of records a lab placed as the puzzle's bench begins (an `open` naming it), to
// the next lab placed that is not
std::string journal_of(std::string_view journal, std::string_view puzzle) {
	std::string out;
	bool header = true, in = false, any = false;
	size_t at = 0;
	while (at < journal.size()) {
		const size_t end = std::min(journal.find('\n', at), journal.size());
		const std::string_view line = journal.substr(at, end - at);
		at = end + 1;
		if (line.empty()) {
			continue;
		}
		if (header) {
			header = false;
			out.append(line);
			out += '\n';
			continue;
		}
		if (line.find("\"r\":\"open\"") != std::string_view::npos) { // (a save inside is a string: its quotes escaped)
			const json r = json::parse(line, nullptr, false);
			if (r.is_object() && r.value("r", "") == "open") {
				in = r.value("puzzle", "") == puzzle;
				any = any || in;
			}
		}
		if (in) {
			out.append(line);
			out += '\n';
		}
	}
	return any && !puzzle.empty() ? out : std::string();
}

std::vector<ProcedureEntry> Journal::procedure() const {
	const std::lock_guard<std::mutex> hold(mutex_);
	return procedure_;
}

void Journal::command(std::string_view text, bool ok, const Lab &lab) {
	// (Stage 205) the procedure's entry: its vessels read again, after
	ProcedureEntry entry;
	entry.command = std::string(text);
	entry.ok = ok;
	if (!ok) {
		const std::optional<Reason> why = lab.refusal();
		entry.reason = why ? say_of(*why) : std::string();
	}
	std::vector<ProcedureEntry::Held> after = commanding_held_.empty() ? std::vector<ProcedureEntry::Held>{} : procedure_held(text, lab);
	const std::lock_guard<std::mutex> hold(mutex_);
	entry.ticks = commanding_ticks_ >= 0 ? commanding_ticks_ : lab.ticks();
	entry.held = std::move(commanding_held_);
	for (ProcedureEntry::Held &h : entry.held) {
		for (const ProcedureEntry::Held &a : after) {
			if (a.item == h.item) {
				h.after_g = a.before_g;
				h.after_ml = a.before_ml;
			}
		}
	}
	commanding_held_.clear();
	commanding_ticks_ = -1;
	entry.puzzle = puzzle_; // (Stage 1482) the puzzle whose bench it was done on, and its own entries, all its visits
	if (!puzzle_.empty()) {
		procedure_add(puzzles_[puzzle_], entry);
	}
	procedure_add(procedure_, std::move(entry));
	const int64_t now = lab.ticks();
	const bool digested = !ok || digest_every_ <= 0 || digested_at_ < 0 || now - digested_at_ >= digest_every_ || now < digested_at_;
	json r{ { "r", "cmd" } };
	const json c = json::parse(text, nullptr, false, true);
	if (c.is_object()) {
		r["do"] = c;
	} else {
		r["text"] = std::string(text); // (not JSON: refused, as given)
	}
	r["ok"] = ok;
	if (!ok) {
		const std::optional<Reason> why = lab.refusal();
		r["reason"] = why ? why->id : std::string("unnamed");
	}
	if (digested) {
		r["digest"] = lab.digest();
		digested_at_ = now;
	}
	flush_run();
	line(r.dump());
}

void Journal::ran(int64_t ticks, const Lab::RunOptions &o, int64_t done) {
	const std::lock_guard<std::mutex> hold(mutex_);
	if (o.whole) {
		// whole steps: a function of the state and the longest alone, so one run at a longest after another, nothing
		// between, is the run straight through (D1)
		// (Stage 404) and its watches: a watched run's steps are cut by what it watches, and remember it from run to run
		if (open_run_ && run_longest_ == o.longest && run_until_ == o.until) {
			run_ticks_ += done;
			return;
		}
		flush_run();
		if (done > 0) {
			open_run_ = true;
			run_ticks_ = done;
			run_longest_ = o.longest;
			run_until_ = o.until;
		}
		return;
	}
	flush_run();
	json r{ { "r", "run" }, { "ticks", done }, { "longest", o.longest }, { "asked", ticks } };
	if (o.most_steps != INT64_MAX) {
		r["most"] = o.most_steps;
	}
	if (o.stop_on_ring) {
		r["ring"] = true;
	}
	if (!o.until.empty()) {
		r["until"] = watches_json(o.until); // (Stage 404)
	}
	line(r.dump());
}

void Journal::advanced(int64_t steps) {
	const std::lock_guard<std::mutex> hold(mutex_);
	flush_run();
	line(json{ { "r", "adv" }, { "steps", steps } }.dump());
}

void Journal::paced(int64_t step_ticks) {
	const std::lock_guard<std::mutex> hold(mutex_);
	flush_run();
	line(json{ { "r", "pace" }, { "step_ticks", step_ticks } }.dump());
}

void Journal::guided(const std::vector<double> &limits, double gas) {
	const std::lock_guard<std::mutex> hold(mutex_);
	flush_run();
	json r{ { "r", "guide" }, { "limits", limits } };
	if (gas >= 0.0) {
		r["gas"] = gas; // (Stage 195)
	}
	line(r.dump());
}

void Journal::failed(std::string_view why) {
	const std::lock_guard<std::mutex> hold(mutex_);
	flush_run();
	line(json{ { "r", "fail" }, { "why", std::string(why) } }.dump());
}

void Journal::opened(const Lab &lab, std::string_view why, std::string_view puzzle) {
	json r{ { "r", "open" }, { "why", std::string(why) }, { "ticks", lab.ticks() }, { "save", lab.save() }, { "digest", lab.digest() } };
	if (!puzzle.empty()) {
		r["puzzle"] = std::string(puzzle); // (Stage 1482) the puzzle it is the bench of: what follows is that puzzle's
	}
	const std::lock_guard<std::mutex> hold(mutex_);
	puzzle_ = std::string(puzzle);
	digested_at_ = lab.ticks();
	if (why == "open" || why == "choose" || why == "reset") {
		procedure_.clear(); // (Stage 205: another lab's procedure begins)
	}
	flush_run();
	flush_frames(); // (Stage 200: a screen replay places it after the frames before it)
	line(r.dump());
}

void Journal::checkpoint(const Lab &lab, std::string_view screen, std::string_view frame) {
	json r{ { "r", "checkpoint" }, { "ticks", lab.ticks() }, { "save", lab.save() }, { "digest", lab.digest() } };
	if (!screen.empty()) {
		r["screen"] = json::parse(screen);
	}
	if (!frame.empty()) {
		r["frame"] = json::parse(frame);
	}
	const std::lock_guard<std::mutex> hold(mutex_);
	digested_at_ = lab.ticks();
	flush_run();
	flush_frames();
	line(r.dump());
}

void Journal::mark(const Lab &lab, std::string_view by) {
	json r{ { "r", "mark" }, { "digest", lab.digest() }, { "save_sha256", sha256_of(lab.save()) } };
	if (!by.empty()) {
		r["by"] = by; // (Stage 205) "submit": the notebook's, which a replaying screen makes itself
	}
	const std::lock_guard<std::mutex> hold(mutex_);
	flush_run();
	flush_frames();
	line(r.dump());
}

std::string Journal::take() {
	// (a run held open is not taken: the next record, or a mark, closes it)
	const std::lock_guard<std::mutex> hold(mutex_);
	std::string out = text_.substr(taken_);
	taken_ = text_.size();
	return out;
}

std::string Journal::text() const {
	const std::lock_guard<std::mutex> hold(mutex_);
	std::string out = text_;
	if (open_run_) {
		out += json{ { "r", "run" }, { "ticks", run_ticks_ }, { "longest", run_longest_ } }.dump() + "\n";
	}
	if (!frames_.empty()) {
		out += json{ { "r", "f" }, { "s", frames_ } }.dump() + "\n";
	}
	return out;
}

size_t Journal::records() const {
	const std::lock_guard<std::mutex> hold(mutex_);
	return records_ + (open_run_ ? 1 : 0) + (frames_.empty() ? 0 : 1);
}

// ---------------------------------------------------------------- the replay

std::unique_ptr<Replay> Replay::open(std::string_view journal, std::string &why) {
	return open(journal, why, builtin_tables());
}

std::unique_ptr<Replay> Replay::open(std::string_view journal, std::string &why, const Tables &on) {
	auto out = std::unique_ptr<Replay>(new Replay());
	out->on_ = on;
	size_t at = 0;
	bool header = true;
	while (at < journal.size()) {
		size_t end = journal.find('\n', at);
		if (end == std::string_view::npos) {
			end = journal.size();
		}
		const std::string_view text = journal.substr(at, end - at);
		at = end + 1;
		if (text.empty()) {
			continue;
		}
		if (header) {
			header = false;
			if (!schema::check(text, "chem-journal/1", why)) {
				why = "not a journal: " + why;
				return nullptr;
			}
			const json h = json::parse(text);
			out->build_ = h.at("build").get<std::string>();
			// (Stage 1225, MODELS.md §6: warned, never refused) its model, and the engine that ran it (none: an older
			// journal, the official model, any version, under any engine): its digests are held to a replay under the
			// same alone
			chemdata::ModelName made = chemdata::official_name();
			made.hash.clear();
			made.version.clear();
			if (h.contains("model")) {
				const json &m = h.at("model");
				made = chemdata::ModelName{ made.engine, m.at("id").get<std::string>(), m.at("version").get<std::string>(), m.value("hash", std::string()) };
			}
			const chemdata::ModelName now = model_of(on);
			made.engine = h.value("engine", now.engine);
			out->made_ = made;
			// (Stage 1225) digests are compared under the model's own id, whatever its version, files or engine: the official
			// model's files change with every stage that changes data/, and a journal of it must still fail on a moved
			// digest, never pass uncompared; another version or other files are said beside the comparison
			const bool one = made.id == now.id;
			out->compares_ = one;
			std::string was = model_words(made), is = model_words(now);
			if (was == is && !made.hash.empty() && made.hash != now.hash) { // (one id and version, other files: the hash says so)
				was += " (its files " + made.hash.substr(0, 12) + ")";
				is += " (its files " + now.hash.substr(0, 12) + ")";
			}
			if (!one) {
				out->warning_ = "Made on " + was + " (engine " + made.engine + "), played on " + is + " (engine " + now.engine + "): readings may differ, and none is compared.";
			} else if (h.at("tables").get<std::string>() != table_ids(on).hash) {
				out->warning_ = "The journal is of other tables than these: readings may differ, and none is compared.";
				out->compares_ = false;
			} else if (!same_model(made, now)) {
				out->warning_ = "Made on " + was + " (engine " + made.engine + "), played on " + is + " (engine " + now.engine + "): its readings are compared.";
			}
			continue;
		}
		if (!schema::check(text, "chem-journal-record", why)) {
			why = "line " + std::to_string(out->records_.size() + 2) + ": " + why;
			return nullptr;
		}
		out->records_.emplace_back(text);
	}
	if (header) {
		why = "not a journal: it is empty";
		return nullptr;
	}
	return out;
}

bool Replay::differs(size_t n, std::string what) {
	difference_ = std::move(what);
	differs_at_ = n;
	return false;
}

bool Replay::apply(size_t n) {
	const json r = json::parse(records_[n]);
	const std::string kind = r.at("r").get<std::string>();
	std::string why;
	if (kind == "in" || kind == "f" || kind == "screen") {
		return true; // (Stage 200: the screen's layer, a screen replay's; the lab's is what follows from it)
	}
	if (kind == "open" || (kind == "checkpoint" && lab_ == nullptr)) {
		std::string told;
		lab_ = Lab::load(r.at("save").get<std::string>(), why, on_, compares_ ? nullptr : &told); // (Stage 1225: on the model chosen)
		if (!lab_) {
			return differs(n, "its save does not load: " + why);
		}
		broken_ = false;
		checkpoint_before_ = n;
		if (compares_ && lab_->digest() != r.at("digest").get<std::string>()) {
			return differs(n, "its save loads to another digest");
		}
		last_agreed_ = n;
		return true;
	}
	if (lab_ == nullptr) {
		return differs(n, "a record before the first lab was opened");
	}
	if (broken_) {
		return true; // (the lab took nothing more: what was given it was refused, until the next `open`)
	}
	lab_->set_checking(checking_);
	if (kind == "cmd") {
		const std::string text = r.contains("do") ? r.at("do").dump() : r.at("text").get<std::string>();
		if (!r.at("ok").get<bool>() && r.at("reason").get<std::string>() == "invariant_failed") {
			// the command's own steps failed an invariant, checked: the lab took nothing more (a checked replay finds it
			// there too; an unchecked one, as `fail`)
			std::string no;
			if (checking_ && lab_->command(text, no)) {
				return differs(n, "the command ran, where an invariant failed in its steps");
			}
			broken_ = true;
			return true;
		}
		const bool ok = lab_->command(text, why);
		if (!compares_) {
			return true; // (Stage 1225: under another model, played and not compared)
		}
		if (ok != r.at("ok").get<bool>()) {
			return differs(n, ok ? "the command ran, where it was refused (" + r.value("reason", std::string()) + ")" : "the command was refused (" + why + "), where it ran");
		}
		if (!ok) {
			const std::optional<Reason> reason = lab_->refusal();
			const std::string id = reason ? reason->id : std::string("unnamed");
			if (id != r.at("reason").get<std::string>()) {
				return differs(n, "the command was refused for " + id + ", where it was for " + r.at("reason").get<std::string>());
			}
		}
		if (r.contains("digest")) {
			if (lab_->digest() != r.at("digest").get<std::string>()) {
				return differs(n, "the digest after the command differs");
			}
			last_agreed_ = n;
		}
		return true;
	}
	if (kind == "run") {
		Lab::RunOptions o;
		o.longest = r.at("longest").get<int64_t>();
		const int64_t ticks = r.at("ticks").get<int64_t>();
		int64_t done = 0;
		bool ok = true;
		if (r.contains("until")) {
			o.until = watches_of(r.at("until")); // (Stage 404)
		}
		if (r.contains("asked")) {
			o.most_steps = r.value("most", INT64_MAX);
			o.stop_on_ring = r.value("ring", false);
			ok = lab_->run(r.at("asked").get<int64_t>(), why, o, &done);
		} else {
			o.whole = true;
			// (Stage 404) runs held open as one may have stopped where their watches were met, and gone on
			for (int64_t ran = 0; ok && done < ticks; done += ran) {
				ok = lab_->run(ticks - done, why, o, &ran);
				if (ran == 0) {
					break;
				}
			}
		}
		if (!ok) {
			return differs(n, "the run failed: " + why);
		}
		if (!compares_) {
			return true; // (Stage 1225)
		}
		if (done != ticks) {
			return differs(n, "the run ran " + std::to_string(done) + " ticks, where it ran " + std::to_string(ticks));
		}
		return true;
	}
	if (kind == "adv") {
		const int64_t before = lab_->step();
		if (!lab_->advance(r.at("steps").get<int64_t>(), why)) {
			return differs(n, "the advance failed: " + why);
		}
		if (compares_ && lab_->step() - before != r.at("steps").get<int64_t>()) {
			return differs(n, "the advance ran another number of steps");
		}
		return true;
	}
	if (kind == "pace") {
		lab_->set_step_ticks(r.at("step_ticks").get<int64_t>());
		return true;
	}
	if (kind == "guide") {
		const std::vector<double> l = r.at("limits").get<std::vector<double>>();
		if (l.size() != 10) {
			return differs(n, "the guide's limits are not ten");
		}
		lab_->set_guide_limits(l[0], l[1], l[2], l[3], l[4], l[5], static_cast<int>(l[6]), l[7], l[8], l[9], r.contains("gas") ? r.at("gas").get<double>() : -1.0);
		return true;
	}
	if (kind == "fail") {
		// the original lab failed an invariant on a checked step and took nothing more. A checked replay fails there
		// too (its run, before this record, found it); an unchecked one stops taking records until the next `open`
		broken_ = true;
		return true;
	}
	if (!compares_ && (kind == "checkpoint" || kind == "mark")) {
		checkpoint_before_ = kind == "checkpoint" ? n : checkpoint_before_;
		last_agreed_ = n;
		return true; // (Stage 1225: under another model, nothing compared)
	}
	if (kind == "checkpoint") {
		const std::string save = lab_->save();
		if (lab_->digest() != r.at("digest").get<std::string>()) {
			return differs(n, "the digest at the checkpoint differs");
		}
		if (save != r.at("save").get<std::string>()) {
			return differs(n, "the save at the checkpoint differs (where things stand, or what happened)");
		}
		checkpoint_before_ = n;
		last_agreed_ = n;
		return true;
	}
	if (kind == "mark") {
		if (lab_->digest() != r.at("digest").get<std::string>()) {
			return differs(n, "the digest at the mark differs");
		}
		if (sha256_of(lab_->save()) != r.at("save_sha256").get<std::string>()) {
			return differs(n, "the save at the mark differs (where things stand, or what happened)");
		}
		last_agreed_ = n;
		return true;
	}
	return differs(n, "a record of an unknown kind: " + kind);
}

bool Replay::run_to(int64_t ticks) {
	// (unchecked, as the screen runs a frame's first step: a step that was not checked does not stop it short)
	const auto unchecked = [&] {
		if (lab_ != nullptr) {
			lab_->set_checking(false);
		}
	};
	unchecked();
	while (at_ < records_.size() && difference_.empty()) {
		if (lab_ != nullptr && !broken_ && lab_->ticks() >= ticks) {
			break;
		}
		const json r = json::parse(records_[at_]);
		const std::string kind = r.at("r").get<std::string>();
		if (lab_ != nullptr && !broken_ && kind == "run" && !r.contains("asked") && lab_->ticks() + r.at("ticks").get<int64_t>() > ticks) {
			Lab::RunOptions o;
			o.longest = r.at("longest").get<int64_t>();
			o.whole = true;
			std::string why;
			for (int64_t ran = 0; lab_->ticks() < ticks; ) {
				if (!lab_->run(ticks - lab_->ticks(), why, o, &ran) || ran == 0) {
					break;
				}
			}
			return lab_->ticks() == ticks;
		}
		if (lab_ != nullptr && !broken_ && (kind == "cmd" || kind == "run" || kind == "adv")) {
			std::unique_ptr<Lab> was = lab_->copy();
			was->set_checking(false);
			if (!apply(at_)) {
				return false;
			}
			if (lab_->ticks() > ticks) {
				lab_ = std::move(was); // (its own steps passed it: the lab as it began)
				return false;
			}
			++at_;
			continue;
		}
		if (!apply(at_)) {
			return false;
		}
		unchecked(); // (a lab opened)
		++at_;
	}
	return lab_ != nullptr && lab_->ticks() == ticks;
}

bool Replay::step() {
	if (at_ >= records_.size() || !difference_.empty()) {
		return false;
	}
	if (!apply(at_)) {
		return false;
	}
	++at_;
	return true;
}

bool Replay::step_to(size_t n) {
	while (at_ < n && at_ < records_.size()) {
		if (!step()) {
			return false;
		}
	}
	return difference_.empty();
}

bool Replay::seek(int64_t ticks) {
	// the last `open` or checkpoint whose lab's clock is at or before `ticks`, then forward while the clock is behind
	size_t from = records_.size();
	for (size_t n = 0; n < records_.size(); ++n) {
		const json r = json::parse(records_[n]);
		const std::string kind = r.at("r").get<std::string>();
		if (kind != "open" && kind != "checkpoint") {
			continue;
		}
		const int64_t at = r.at("ticks").get<int64_t>();
		if (at > ticks && from < records_.size()) {
			break;
		}
		from = n;
	}
	if (from >= records_.size()) {
		return false;
	}
	difference_.clear();
	last_agreed_ = 0;
	lab_.reset();
	broken_ = false;
	at_ = from;
	// a checkpoint is applied as an `open` where no lab is (apply)
	while (at_ < records_.size() && (lab_ == nullptr || lab_->ticks() < ticks)) {
		if (!step()) {
			return difference_.empty() && lab_ != nullptr;
		}
	}
	return difference_.empty();
}

bool Replay::verify() {
	return step_to(records_.size());
}

} // namespace lab
