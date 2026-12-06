// The submission bundle (Stage 205, GAME_SPEC §13.9, docs/TDD_205_LAB_REPORT.md §2.4; D10): made by the notebook's
// "submit", verified by replay
#include "ui_impl.hpp"

#include "lab/report_doc.hpp"
#include "lab/sha256.hpp"
#include "lab/submission.hpp"
#include "lab/tables.hpp"
#include "lab/zip.hpp"

#include <sstream>

namespace lab {

namespace {

std::string sha256_hex(std::string_view text) {
	Sha256 h;
	h.update(text.data(), text.size());
	return h.hex();
}

// the journal to its mark of this digest (the last such): what follows it is not the submission's
std::optional<std::string> to_mark(std::string_view journal, const std::string &digest) {
	size_t end = std::string_view::npos;
	size_t from = 0;
	while (from < journal.size()) {
		size_t eol = journal.find('\n', from);
		if (eol == std::string_view::npos) {
			eol = journal.size();
		}
		const std::string_view line = journal.substr(from, eol - from);
		if (line.find("\"r\":\"mark\"") != std::string_view::npos && line.find("\"digest\":\"" + digest + "\"") != std::string_view::npos) {
			end = eol;
		}
		from = eol + 1;
	}
	if (end == std::string_view::npos) {
		return std::nullopt;
	}
	return std::string(journal.substr(0, std::min(end + 1, journal.size())));
}

} // namespace

void Ui::Impl::submit() {
	if (!journal) {
		message = "a submission is the session's journal with its report: this screen keeps no journal";
		return;
	}
	collect();
	journal->mark(*lab.held, "submit");
	Submission s;
	s.digest = lab->digest();
	s.save_sha256 = sha256_hex(lab->save());
	s.ticks = lab->ticks();
	if (shown_k >= 0 && shown_k < static_cast<int>(catalogue.size())) {
		s.experiment = catalogue[static_cast<size_t>(shown_k)].id;
		s.title = catalogue[static_cast<size_t>(shown_k)].title;
	}
	const doc::Document report = lab_report();
	for (const char *format : doc::REPORT_FORMATS) { // (Stage 206: Word's too)
		s.files.push_back({ std::string("lab-report.") + format, doc::written(report, format) });
	}
	for (exports::File &f : make_exports()) {
		s.files.push_back(std::move(f));
	}
	s.files.push_back({ "resume.json", json{ { "format", "chem-resume/1" }, { "save", lab->save() }, { "screen", screen_work() } }.dump() }); // (as Ui::resume_point)
	submitted = std::move(s);
	submit_asked = true;
	message = "a submission made: " + std::to_string(submitted->files.size() + 2) + " files, the journal marked";
}

bool Ui::take_merge_asked() {
	impl_->collect();
	const bool asked = impl_->merge_asked;
	impl_->merge_asked = false;
	return asked;
}

// (Stage 229, GAME_SPEC §13, the notebook) a member's notebook.json merged in: the input journalled with its text, then
// its entries as a lab command (journalled as any), each marked with the member
bool Ui::merge_notebook(std::string_view notebook_json, std::string &why) {
	impl_->collect();
	Impl &m = *impl_;
	if (m.journal) {
		m.journal->input_text("n", notebook_json);
	}
	const json file = json::parse(notebook_json, nullptr, false);
	if (file.is_discarded() || !file.is_object() || file.value("format", "") != "chem-notebook/1" || !file.contains("entries") || !file.at("entries").is_array()) {
		why = "not a notebook (chem-notebook/1, a notebook.json the notebook's export wrote)";
		m.message = why;
		return false;
	}
	std::string member = file.contains("student") && file.at("student").is_string() ? file.at("student").get<std::string>() : std::string();
	if (member.empty()) { // (a notebook of no one named: the next member's number)
		std::set<std::string> members;
		for (const NoteEntry &e : m.view.notebook) {
			if (!e.member.empty()) {
				members.insert(e.member);
			}
		}
		member = "member " + std::to_string(members.size() + 1);
	}
	json entries = json::array();
	for (const json &e : file.at("entries")) {
		if (!e.is_object()) {
			continue;
		}
		json c = json::object();
		for (const char *key : { "label", "value", "unit", "step", "seconds", "item", "quantity", "measure" }) {
			if (e.contains(key)) {
				c[key] = e.at(key);
			}
		}
		c["instrument"] = e.value("source", "") == "instrument";
		entries.push_back(std::move(c));
	}
	const size_t before = m.view.notebook.size();
	if (!m.act({ { "do", "merge" }, { "member", member }, { "entries", std::move(entries) } })) {
		why = m.message;
		return false;
	}
	m.message = "merged " + member + "'s notebook: " + std::to_string(m.view.notebook.size() - before) + " entries";
	return true;
}

bool Ui::take_submit_asked() {
	impl_->collect();
	const bool asked = impl_->submit_asked;
	impl_->submit_asked = false;
	return asked;
}

std::vector<exports::File> Ui::submission_files() const {
	impl_->collect();
	return impl_->submitted ? impl_->submitted->files : std::vector<exports::File>{};
}

std::string Ui::submission(std::string_view journal, std::string &why) const {
	impl_->collect();
	if (!impl_->submitted) {
		why = "no submission was made (the notebook's \"submit\")";
		return {};
	}
	const Impl::Submission &s = *impl_->submitted;
	const std::optional<std::string> cut = to_mark(journal, s.digest);
	if (!cut) {
		why = "the journal holds no mark of this submission";
		return {};
	}
	std::vector<zip::Entry> entries{ { "journal.jsonl", *cut } };
	for (const exports::File &f : s.files) {
		entries.push_back({ f.name, f.text });
	}
	nlohmann::ordered_json listed = nlohmann::ordered_json::array();
	for (const zip::Entry &e : entries) {
		listed.push_back({ { "name", e.name }, { "bytes", e.data.size() }, { "sha256", sha256_hex(e.data) } });
	}
	const nlohmann::ordered_json manifest{ { "format", "chem-submission/1" }, { "build", build_name() }, { "tables", table_ids(impl_->lab->tables()).hash }, { "experiment", s.experiment },
		{ "title", s.title }, { "ticks", s.ticks }, { "mark", { { "digest", s.digest }, { "save_sha256", s.save_sha256 } } }, { "entries", listed } };
	entries.insert(entries.begin(), { "manifest.json", manifest.dump(1, '\t') + "\n" });
	return zip::stored(entries);
}

bool SubmissionCheck::open(std::string_view bundle, const ScreenReplay::Prepare &prepare, std::string &why) {
	std::vector<zip::Entry> entries;
	if (!zip::read(bundle, entries, why)) {
		return false;
	}
	entries_.clear();
	for (zip::Entry &e : entries) {
		entries_.emplace_back(std::move(e.name), std::move(e.data));
	}
	const auto find = [&](const std::string &name) -> const std::pair<std::string, std::string> * {
		for (const auto &e : entries_) {
			if (e.first == name) {
				return &e;
			}
		}
		return nullptr;
	};
	if (const auto *j = find("journal.jsonl")) {
		journal_ = j->second; // (Stage 218: watchable, verified or not)
	}
	const auto *manifest_entry = find("manifest.json");
	if (manifest_entry == nullptr) {
		why = "no manifest.json";
		return false;
	}
	manifest_text_ = manifest_entry->second;
	const nlohmann::json manifest = nlohmann::json::parse(manifest_text_, nullptr, false);
	if (!manifest.is_object() || manifest.value("format", "") != "chem-submission/1" || !manifest.contains("entries") || !manifest.at("entries").is_array()) {
		why = "manifest.json is not a chem-submission/1 manifest";
		return false;
	}
	// every entry as its manifest says, and none it does not list
	size_t listed = 0;
	for (const nlohmann::json &l : manifest.at("entries")) {
		const auto *e = find(l.value("name", ""));
		if (e == nullptr) {
			why = l.value("name", "") + ": listed, and not in the bundle";
			return false;
		}
		if (e->second.size() != l.value("bytes", size_t{ 0 }) || sha256_hex(e->second) != l.value("sha256", "")) {
			why = e->first + ": not as its manifest says (changed since it was made)";
			return false;
		}
		++listed;
	}
	if (listed + 1 != entries_.size()) {
		why = "the bundle holds an entry its manifest does not list";
		return false;
	}
	// the journal replayed through a screen to its mark: every lab record reproduced (D9)
	if (find("journal.jsonl") == nullptr) {
		why = "no journal.jsonl";
		return false;
	}
	replay_ = ScreenReplay::open(journal_, why, prepare);
	if (!replay_) {
		why = "journal.jsonl: " + why;
		return false;
	}
	return true;
}

bool SubmissionCheck::step() {
	stepping_ = stepping_ && replay_ && replay_->step();
	return stepping_;
}

bool SubmissionCheck::finish(SubmissionChecked &out, std::string &why) {
	if (!replay_) {
		why = "not opened";
		return false;
	}
	const auto find = [&](const std::string &name) -> const std::pair<std::string, std::string> * {
		for (const auto &e : entries_) {
			if (e.first == name) {
				return &e;
			}
		}
		return nullptr;
	};
	const nlohmann::json manifest = nlohmann::json::parse(manifest_text_, nullptr, false);
	if (!replay_->verify()) {
		why = "journal.jsonl does not replay: record " + std::to_string(replay_->differs_at()) + ": " + replay_->difference();
		return false;
	}
	const std::string digest = manifest.contains("mark") ? manifest.at("mark").value("digest", "") : std::string();
	if (replay_->ui().lab().digest() != digest) {
		why = "the replay ends at another lab than the manifest's mark";
		return false;
	}
	// the files the replaying screen made as "submit" was pressed: the bundle's, byte for byte
	const std::vector<exports::File> made = replay_->ui().submission_files();
	if (made.empty()) {
		why = "the replay pressed no \"submit\"";
		return false;
	}
	for (const exports::File &f : made) {
		const auto *e = find(f.name);
		if (e == nullptr) {
			why = f.name + ": made by the replay, and not in the bundle";
			return false;
		}
		if (e->second != f.text) {
			size_t at = 0;
			while (at < e->second.size() && at < f.text.size() && e->second[at] == f.text[at]) {
				++at;
			}
			why = f.name + ": not what the replay makes (from byte " + std::to_string(at) + ")";
			// (Stage 211) a catalogue other than the student's names the experiment otherwise: said so
			std::string unused;
			std::vector<zip::Entry> again;
			if (zip::read(replay_->ui().submission(journal_, unused), again, unused) && !again.empty()) {
				const nlohmann::json ours = nlohmann::json::parse(again.front().data, nullptr, false);
				if (ours.is_object() && (ours.value("experiment", "") != manifest.value("experiment", "") || ours.value("title", "") != manifest.value("title", ""))) {
					const auto named = [](const nlohmann::json &m) {
						const std::string e = m.value("experiment", "");
						return e.empty() ? std::string("no experiment") : "\"" + e + "\"";
					};
					why += "; the catalogue given is not the student's: the bundle's experiment is " + named(manifest) + ", the replay's " + named(ours);
				}
			}
			return false;
		}
	}
	if (made.size() + 2 != entries_.size()) {
		why = "the bundle holds files the replay did not make";
		return false;
	}
	out.experiment = manifest.value("experiment", "");
	out.title = manifest.value("title", "");
	out.build = manifest.value("build", "");
	out.files = entries_;
	out.ticks = manifest.value("ticks", int64_t{ 0 });
	out.entries = entries_.size();
	return true;
}

bool verify_submission(std::string_view bundle, const ScreenReplay::Prepare &prepare, SubmissionChecked &out, std::string &why, const std::function<void(ScreenReplay &)> &each,
		const std::function<void(ScreenReplay &)> &at_end) {
	SubmissionCheck check;
	if (!check.open(bundle, prepare, why)) {
		return false;
	}
	if (each) {
		while (check.step()) {
			each(*check.replay());
		}
	}
	if (!check.finish(out, why)) {
		return false;
	}
	if (at_end) {
		at_end(*check.replay());
	}
	return true;
}

} // namespace lab
