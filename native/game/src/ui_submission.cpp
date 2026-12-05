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

bool verify_submission(std::string_view bundle, const ScreenReplay::Prepare &prepare, SubmissionChecked &out, std::string &why, const std::function<void(ScreenReplay &)> &each,
		const std::function<void(ScreenReplay &)> &at_end) {
	std::vector<zip::Entry> entries;
	if (!zip::read(bundle, entries, why)) {
		return false;
	}
	const auto find = [&](const std::string &name) -> const zip::Entry * {
		for (const zip::Entry &e : entries) {
			if (e.name == name) {
				return &e;
			}
		}
		return nullptr;
	};
	const zip::Entry *manifest_entry = find("manifest.json");
	if (manifest_entry == nullptr) {
		why = "no manifest.json";
		return false;
	}
	const nlohmann::json manifest = nlohmann::json::parse(manifest_entry->data, nullptr, false);
	if (!manifest.is_object() || manifest.value("format", "") != "chem-submission/1" || !manifest.contains("entries") || !manifest.at("entries").is_array()) {
		why = "manifest.json is not a chem-submission/1 manifest";
		return false;
	}
	// every entry as its manifest says, and none it does not list
	size_t listed = 0;
	for (const nlohmann::json &l : manifest.at("entries")) {
		const zip::Entry *e = find(l.value("name", ""));
		if (e == nullptr) {
			why = l.value("name", "") + ": listed, and not in the bundle";
			return false;
		}
		if (e->data.size() != l.value("bytes", size_t{ 0 }) || sha256_hex(e->data) != l.value("sha256", "")) {
			why = e->name + ": not as its manifest says (changed since it was made)";
			return false;
		}
		++listed;
	}
	if (listed + 1 != entries.size()) {
		why = "the bundle holds an entry its manifest does not list";
		return false;
	}
	// the journal replayed through a screen to its mark: every lab record reproduced (D9)
	const zip::Entry *journal = find("journal.jsonl");
	if (journal == nullptr) {
		why = "no journal.jsonl";
		return false;
	}
	std::unique_ptr<ScreenReplay> replay = ScreenReplay::open(journal->data, why, prepare);
	if (!replay) {
		why = "journal.jsonl: " + why;
		return false;
	}
	if (each) {
		while (replay->step()) {
			each(*replay);
		}
	}
	if (!replay->verify()) {
		why = "journal.jsonl does not replay: record " + std::to_string(replay->differs_at()) + ": " + replay->difference();
		return false;
	}
	const std::string digest = manifest.contains("mark") ? manifest.at("mark").value("digest", "") : std::string();
	if (replay->ui().lab().digest() != digest) {
		why = "the replay ends at another lab than the manifest's mark";
		return false;
	}
	// the files the replaying screen made as "submit" was pressed: the bundle's, byte for byte
	const std::vector<exports::File> made = replay->ui().submission_files();
	if (made.empty()) {
		why = "the replay pressed no \"submit\"";
		return false;
	}
	for (const exports::File &f : made) {
		const zip::Entry *e = find(f.name);
		if (e == nullptr) {
			why = f.name + ": made by the replay, and not in the bundle";
			return false;
		}
		if (e->data != f.text) {
			size_t at = 0;
			while (at < e->data.size() && at < f.text.size() && e->data[at] == f.text[at]) {
				++at;
			}
			why = f.name + ": not what the replay makes (from byte " + std::to_string(at) + ")";
			// (Stage 211) a catalogue other than the student's names the experiment otherwise: said so
			std::string unused;
			std::vector<zip::Entry> again;
			if (zip::read(replay->ui().submission(journal->data, unused), again, unused) && !again.empty()) {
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
	if (made.size() + 2 != entries.size()) {
		why = "the bundle holds files the replay did not make";
		return false;
	}
	out.experiment = manifest.value("experiment", "");
	out.title = manifest.value("title", "");
	out.build = manifest.value("build", "");
	out.files.clear();
	for (const zip::Entry &e : entries) {
		out.files.emplace_back(e.name, e.data);
	}
	out.ticks = manifest.value("ticks", int64_t{ 0 });
	out.entries = entries.size();
	if (at_end) {
		at_end(*replay);
	}
	return true;
}

} // namespace lab
