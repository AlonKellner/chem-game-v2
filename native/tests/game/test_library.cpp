// The replay library (Stage 243, GAME_SPEC §13.14, §18 D23; docs/TDD_243_REPLAY_LIBRARY.md; the roadmap's T-COM-3): a
// journal read from its lines alone, held to its replay; the library's rows, sorted, filtered, opened at a level or a
// chapter, at a person's pace; the replay's "next step".
#include "lab/library.hpp"
#include "lab/schema.hpp"
#include "lab/screen_replay.hpp"
#include "lab/ui.hpp"
#include "fixtures.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <sstream>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::string game_catalogue() {
	return pupil::read("data/experiments.json");
}

std::vector<json> lines_of(const std::string &text) {
	std::vector<json> out;
	std::istringstream in(text);
	for (std::string line; std::getline(in, line);) {
		if (!line.empty()) {
			out.push_back(json::parse(line));
		}
	}
	return out;
}

std::string text_of(const std::vector<json> &lines) {
	std::string out;
	for (const json &l : lines) {
		out += l.dump() + "\n";
	}
	return out;
}

const lab::ScreenReplay::Prepare with_catalogue = [](lab::Ui &ui) {
	std::string why;
	REQUIRE_MESSAGE(ui.experiments(game_catalogue(), why, data_file), why);
};

// Ada plays the dilution through to its end, then Beer's line a little, then leaves for the free lab: played by the
// fixture's setup, read by the rest
std::string play_two_levels() {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->set_settings(R"({"format":"chem-settings/1","player":"Ada"})", why), why);
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	REQUIRE_MESSAGE(p.ui->choose("dilution", why), why);
	p.ui->record("test");
	p.frames(30);
	pupil::follow_through(p, 600.0);
	p.frames(30);
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	// (a person's choices: the list's rows pressed, so a replay chooses them again)
	p.click("menu:experiments");
	p.frames(20);
	p.click("experiment:beer");
	p.frames(60);
	p.click("menu:experiments");
	p.frames(20);
	p.click("menu:author:new"); // (the free lab: the author mode)
	p.frames(30);
	p.ui->mark_journal();
	return p.ui->take_journal();
}

// the experiments' list opened on its replays (the list keeps the view it was left on)
void open_library(pupil::Pupil &p) {
	p.click("menu:experiments");
	p.frames(20);
	float x = 0, y = 0;
	if (!p.ui->locate("library:filter", x, y)) {
		p.click("menu:replays");
		p.frames(20);
	}
}

std::string two_levels() {
	return fixtures::read("library", "two.jsonl");
}

} // namespace

// ctest: fixture setup library
TEST_CASE("library: a journal read from its lines: its player, each level with how it ended, its length and chapters; held to its replay (Stage 243: D23)") {
	const std::string journal = play_two_levels();
	fixtures::fresh("library");
	fixtures::write("library", "two.jsonl", journal);
	lab::ReplaySummary s;
	std::string why;
	REQUIRE_MESSAGE(lab::summarize_journal(journal, s, why), why);
	CHECK(s.player == "Ada");
	REQUIRE(s.levels.size() == 2);
	CHECK(s.levels[0].level.id == "dilution");
	CHECK(s.levels[0].level.title == "Diluting an acid");
	CHECK(s.levels[0].outcome() == "complete");
	CHECK(s.levels[1].level.id == "beer");
	CHECK(s.levels[1].state == "running");
	CHECK(s.levels[1].outcome().rfind("to step 1 of ", 0) == 0);
	CHECK(s.levels[0].end_frame == s.levels[1].frame);
	CHECK(s.levels[1].end_frame < s.frames); // (left for the free lab)
	CHECK(s.frames > 0);
	CHECK(s.seconds == doctest::Approx(static_cast<double>(s.frames) / 60.0).epsilon(0.01));
	CHECK(s.levels[0].end_seconds > s.levels[0].seconds);
	// its chapters: each level begun, and the steps between, in order
	REQUIRE(s.chapters.size() > 3);
	CHECK(s.chapters.front().level);
	CHECK(s.chapters.front().words == "Diluting an acid");
	size_t levels = 0;
	for (size_t k = 0; k < s.chapters.size(); ++k) {
		levels += s.chapters[k].level ? 1 : 0;
		if (k > 0) {
			CHECK(s.chapters[k].frame >= s.chapters[k - 1].frame);
		}
	}
	CHECK(levels == 2);
	CHECK(lab::length_text(s.seconds).find(':') != std::string::npos);

	// D23: the summary is the journal's, as its replay plays
	CHECK_MESSAGE(lab::summary_holds(journal, s, with_catalogue, why), why);
}

// ctest: fixture library
TEST_CASE("library: D23's self-test: a summary whose outcome, frames or level identity is not its journal's is found (Stage 243)") {
	const std::string journal = two_levels();
	lab::ReplaySummary s;
	std::string why;
	REQUIRE_MESSAGE(lab::summarize_journal(journal, s, why), why);
	lab::ReplaySummary wrong = s;
	wrong.levels[1].state = "complete";
	CHECK_FALSE(lab::summary_holds(journal, wrong, with_catalogue, why));
	CHECK(why.find("Beer") != std::string::npos);
	wrong = s;
	wrong.frames += 1;
	CHECK_FALSE(lab::summary_holds(journal, wrong, with_catalogue, why));
	wrong = s;
	wrong.levels[0].level.sha256 = std::string(64, '0');
	CHECK_FALSE(lab::summary_holds(journal, wrong, with_catalogue, why));
	// a journal edited by hand: the last level's ending said complete, which its replay does not reach
	std::vector<json> lines = lines_of(journal);
	for (json &l : lines) {
		if (l.value("r", "") == "screen" && l.at("screen").contains("level") && l.at("screen").at("level").value("id", "") == "beer") {
			l["screen"]["tutorial_state"]["state"] = "complete";
		}
	}
	lab::ReplaySummary edited;
	REQUIRE_MESSAGE(lab::summarize_journal(text_of(lines), edited, why), why);
	CHECK(edited.levels[1].outcome() == "complete");
	CHECK_FALSE(lab::summary_holds(text_of(lines), edited, with_catalogue, why));
}

// ctest: fixture library
TEST_CASE("library: the screen's work this stage writes splits no record of the lab's, so a journal kept before it replays as it did (Stage 243)") {
	// each screen record but the first is written beside a lab placed or the mark: where the journal is flushed
	// already, so the runs and frames around it are those an earlier build wrote
	const std::vector<json> lines = lines_of(two_levels());
	const auto kind = [&](size_t k) { return lines[k].value("r", ""); };
	size_t added = 0;
	for (size_t k = 2; k < lines.size(); ++k) {
		if (kind(k) != "screen") {
			continue;
		}
		size_t before = k - 1, after = k + 1;
		while (before > 0 && (kind(before) == "f" || kind(before) == "in")) {
			--before;
		}
		while (after < lines.size() && kind(after) == "f") {
			++after;
		}
		const bool beside = kind(before) == "open" || (after < lines.size() && (kind(after) == "open" || kind(after) == "mark"));
		CHECK_MESSAGE(beside, "the screen record at line " << k + 1 << " is between " << kind(before) << " and " << (after < lines.size() ? kind(after) : std::string("the end")));
		++added;
	}
	CHECK(added >= 4); // (dilution left, Beer's line placed and left, the free lab placed, the mark)
	// and a journal without them still replays, and is read as far as it says
	std::vector<json> old;
	bool first = true;
	for (const json &l : lines) {
		if (l.value("r", "") == "screen") {
			if (!first) {
				continue;
			}
			first = false;
		}
		old.push_back(l);
	}
	std::string why;
	std::unique_ptr<lab::ScreenReplay> replay = lab::ScreenReplay::open(text_of(old), why, with_catalogue);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), replay->difference());
	lab::ReplaySummary s;
	REQUIRE_MESSAGE(lab::summarize_journal(text_of(old), s, why), why);
	REQUIRE(!s.levels.empty());
	CHECK(s.levels[0].level.id == "dilution");
}

// ctest: fixture library
TEST_CASE("library: the replay's \"next step\" goes on to where the next chapter begins, and says it (Stage 243)") {
	const std::string journal = two_levels();
	std::string why;
	std::unique_ptr<lab::ScreenReplay> replay = lab::ScreenReplay::open(journal, why, with_catalogue);
	REQUIRE_MESSAGE(replay != nullptr, why);
	lab::ReplaySummary s;
	REQUIRE(lab::summarize_journal(journal, s, why));
	int64_t expected = -1;
	for (const lab::ReplayChapter &c : s.chapters) {
		if (c.frame > replay->frame()) {
			expected = c.frame;
			break;
		}
	}
	REQUIRE(expected > 0);
	float x = 0, y = 0;
	REQUIRE(replay->next_chapter());
	CHECK(replay->frame() == expected);
	CHECK(replay->difference().empty());
	// the bar's button does it too, and the bar says what comes next
	const int64_t at = replay->frame();
	REQUIRE(replay->ui().locate("replay:next", x, y));
	replay->pointer(x, y, true);
	replay->pointer(x, y, false);
	CHECK(replay->frame() > at);
	CHECK(replay->ui().draw().text.find("next step") != std::string::npos);
	CHECK(replay->ui().draw().text.find("next: ") != std::string::npos);
}

// ctest: fixture library
TEST_CASE("library: the replays at a person's pace: a level played a row with its player, standing, length and outcome; sorted, filtered, its chapters, opened where it begins; a folder of others' added and taken away (Stage 243)") {
	const std::string journal = two_levels();
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(game_catalogue(), why, data_file), why);
	// the player's own journal and a friend's (another player, from a folder)
	std::vector<json> lines = lines_of(journal);
	lines[0]["player"] = "Bo";
	const std::string theirs = text_of(lines);
	REQUIRE_MESSAGE(p.ui->set_journals(R"([["2026-12-06_10-00-00.jsonl","2026-12-06 10:00:00"],["/friends/bo.jsonl","2026-12-05 09:00:00","friends"]])", why), why);
	REQUIRE_MESSAGE(p.ui->read_journal("2026-12-06_10-00-00.jsonl", journal, why), why);
	REQUIRE_MESSAGE(p.ui->read_journal("/friends/bo.jsonl", theirs, why), why);
	CHECK_FALSE(p.ui->read_journal("/friends/bad.jsonl", "{}", why));
	open_library(p);
	CHECK(p.drawn("Ada"));
	CHECK(p.drawn("Bo"));
	CHECK(p.drawn("Diluting an acid"));
	CHECK(p.drawn("complete"));
	CHECK(p.drawn("the published challenge - from friends"));
	CHECK(p.drawn("add a folder of replays"));

	// sorted by player: Ada's rows first, then by player again: Bo's first
	p.click("library:sort:player");
	p.frames(3);
	CHECK(p.drawn("player ^")); // (a player's name from A)
	p.click("library:sort:player");
	p.frames(3);
	CHECK(p.drawn("player v"));

	// filtered: Bo's Beer's line alone
	p.click("library:filter");
	p.frames(3);
	for (const char c : std::string("bo beer")) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		p.frames(2);
	}
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	float x = 0, y = 0;
	CHECK(reach::locate(*p.ui, "library:row:0", x, y));
	CHECK_FALSE(p.ui->locate("library:row:1", x, y));
	CHECK_FALSE(p.drawn("Diluting an acid"));

	// its chapters: Beer's line's, one opened where it begins
	p.click("library:chapters:0");
	p.frames(5);
	CHECK(p.drawn("chapters of Bo - "));
	CHECK(p.drawn("the level begins: "));
	p.click("library:chapter:0");
	p.frames(3);
	CHECK(p.ui->take_replay_asked() == "/friends/bo.jsonl");
	lab::ReplaySummary s;
	REQUIRE(lab::summarize_journal(theirs, s, why));
	CHECK(p.ui->replay_asked_frame() == s.levels[1].frame);

	// a row opened: its level from where it begins (the journal's first, from its start)
	open_library(p);
	CHECK(p.drawn("chapters of Bo - ")); // (the list keeps the view it was left on)
	p.click("library:back");
	p.frames(3);
	p.click("library:filter");
	for (int k = 0; k < 7; ++k) {
		p.ui->key(lab::Ui::KeyBackspace);
	}
	for (const char c : std::string("ada dilution")) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
	}
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	p.click("library:row:0");
	p.frames(3);
	CHECK(p.ui->take_replay_asked() == "2026-12-06_10-00-00.jsonl");
	CHECK(p.ui->replay_asked_frame() == -1);

	// a folder asked for, added (kept in the settings), and taken away
	open_library(p);
	p.click("library:folder");
	CHECK(p.ui->take_replay_folder_asked());
	CHECK_FALSE(p.ui->take_replay_folder_asked());
	p.ui->take_settings_changed();
	p.ui->add_replay_folder("/friends");
	p.ui->add_replay_folder("/friends"); // (once)
	CHECK(p.ui->take_settings_changed());
	const json kept = json::parse(p.ui->settings());
	CHECK_MESSAGE(lab::schema::check(kept.dump(), "chem-settings/1", why), why);
	CHECK(kept.at("replay_folders") == json::array({ "/friends" }));
	p.frames(3);
	CHECK(p.drawn("friends  x"));
	p.click("library:folder:0");
	p.frames(3);
	CHECK(p.ui->replay_folders().empty());
	CHECK(p.ui->take_settings_changed());
}
