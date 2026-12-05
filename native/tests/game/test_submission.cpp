// The submission bundle (Stage 205, GAME_SPEC §13.9, §18 D10; docs/TDD_205_LAB_REPORT.md §2.4)
#include "lab/play.hpp"
#include "lab/sha256.hpp"
#include "lab/submission.hpp"
#include "lab/ui.hpp"
#include "lab/zip.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::string sha(const std::string &text) {
	lab::Sha256 h;
	h.update(text.data(), text.size());
	return h.hex();
}

// the cost play's first 250 frames through a screen that records (the bench set up, the malachite tipped, the acid
// placed: chem_tool_submission's 900 pour by hand too), then the notebook's "submit", and a few frames after
struct Submitted {
	std::string bundle, journal;
};
Submitted submitted() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->record("test");
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 250 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
	}
	std::string missed;
	REQUIRE_MESSAGE(lab::tap(*ui, "notebook", missed), missed);
	ui->frame(1.0 / 120.0);
	REQUIRE_MESSAGE(lab::tap(*ui, "notebook:submit", missed), missed);
	CHECK(ui->take_submit_asked());
	CHECK_FALSE(ui->take_submit_asked());
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 120.0);
	}
	Submitted out;
	out.journal = ui->take_journal();
	out.bundle = ui->submission(out.journal, why);
	REQUIRE_MESSAGE(!out.bundle.empty(), why);
	return out;
}

// the bundle with one entry's text changed, its manifest's line for it made to agree (or not)
std::string changed(const std::string &bundle, const std::string &name, const std::string &from, const std::string &to, bool hash_too) {
	std::vector<lab::zip::Entry> entries;
	std::string why;
	REQUIRE(lab::zip::read(bundle, entries, why));
	for (lab::zip::Entry &e : entries) {
		if (e.name == name) {
			const size_t at = e.data.find(from);
			REQUIRE_MESSAGE(at != std::string::npos, from);
			e.data.replace(at, from.size(), to);
			if (hash_too) {
				for (lab::zip::Entry &m : entries) {
					if (m.name == "manifest.json") {
						nlohmann::ordered_json j = nlohmann::ordered_json::parse(m.data);
						for (auto &l : j["entries"]) {
							if (l["name"] == name) {
								l["bytes"] = e.data.size();
								l["sha256"] = sha(e.data);
							}
						}
						m.data = j.dump(1, '\t') + "\n";
					}
				}
			}
		}
	}
	return lab::zip::stored(entries);
}

} // namespace

TEST_CASE("submission: the notebook's submit makes a bundle of the journal to its mark, the lab report in three formats, the exports and where the game stood, with a manifest of their hashes; it verifies by replay (Stage 205: D10)") {
	const Submitted s = submitted();
	std::vector<lab::zip::Entry> entries;
	std::string why;
	REQUIRE(lab::zip::read(s.bundle, entries, why));
	std::vector<std::string> names;
	for (const lab::zip::Entry &e : entries) {
		names.push_back(e.name);
	}
	CHECK(names.front() == "manifest.json");
	for (const char *name : { "journal.jsonl", "lab-report.docx", "lab-report.html", "lab-report.md", "lab-report.tex", "notebook.csv", "resume.json" }) {
		CHECK_MESSAGE(std::find(names.begin(), names.end(), name) != names.end(), name);
	}
	// the journal to its mark: the frames after the press are not the submission's
	const std::string journal = entries[1].data;
	CHECK(journal.size() < s.journal.size());
	CHECK(journal.rfind("\"r\":\"mark\"") != std::string::npos);
	lab::SubmissionChecked checked;
	CHECK_MESSAGE(lab::verify_submission(s.bundle, {}, checked, why), why);
	CHECK(checked.entries == entries.size());
}

TEST_CASE("submission: D10's self-test: a report's line edited (its hash made to agree), a file changed (its hash not), a journal's command edited (its hash made to agree): each found, named (Stage 205)") {
	const Submitted s = submitted();
	lab::SubmissionChecked checked;
	std::string why;
	CHECK_FALSE(lab::verify_submission(changed(s.bundle, "lab-report.md", "## Procedure", "## Method", true), {}, checked, why));
	CHECK_MESSAGE(why.find("lab-report.md: not what the replay makes") != std::string::npos, why);
	CHECK_FALSE(lab::verify_submission(changed(s.bundle, "lab-report.docx", ">Procedure<", ">Procedura<", true), {}, checked, why)); // (Stage 206)
	CHECK_MESSAGE(why.find("lab-report.docx: not what the replay makes") != std::string::npos, why);
	CHECK_FALSE(lab::verify_submission(changed(s.bundle, "notebook.csv", "index", "Index", false), {}, checked, why));
	CHECK_MESSAGE(why.find("notebook.csv: not as its manifest says") != std::string::npos, why);
	CHECK_FALSE(lab::verify_submission(changed(s.bundle, "journal.jsonl", "\"supply\":\"jar\"", "\"supply\":\"flask\"", true), {}, checked, why));
	CHECK_MESSAGE(why.find("journal.jsonl does not replay") != std::string::npos, why);
	// an entry its manifest does not list
	std::vector<lab::zip::Entry> entries;
	REQUIRE(lab::zip::read(s.bundle, entries, why));
	entries.push_back({ "extra.txt", "added after" });
	CHECK_FALSE(lab::verify_submission(lab::zip::stored(entries), {}, checked, why));
	CHECK_MESSAGE(why.find("an entry its manifest does not list") != std::string::npos, why);
}
