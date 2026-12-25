// The lab journal and its replay (Stage 186, GAME_SPEC §13.9, §18: D5; docs/TDD_186_JOURNAL.md): everything done to a
// lab, kept as it is played, replays to the same state bit for bit.
#include "chem/sim.hpp"
#include "lab/journal.hpp"
#include "lab/lab.hpp"
#include "lab/schema.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;
constexpr int64_t STEP = 1'000'000; // 1/60 s

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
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

// A frame as the screen runs one (Ui::frame): its steps whole, at most `longest` each, the first checked, the clock on
// by `ticks` (what the frame owes: what one overran is owed back)
void frame(lab::Lab &lab, int64_t &owed, int64_t ticks, int64_t longest) {
	owed += ticks;
	std::string why;
	bool first = true;
	while (owed > 0) {
		lab.set_checking(first);
		lab::Lab::RunOptions o;
		o.stop_on_ring = true;
		o.longest = longest;
		o.whole = true;
		o.most_steps = first ? 1 : 1200;
		int64_t done = 0;
		REQUIRE_MESSAGE(lab.run(owed, why, o, &done), why);
		lab.set_checking(false);
		first = false;
		owed -= done;
		if (done == 0) {
			break;
		}
	}
}

// The demo's bench, its first commands among frames at 1x and at 10x, a refused command, an advance: what a journal
// recorded of it
struct Played {
	std::string journal;
	std::string digest;
	size_t frames = 0;
};

Played play_demo(int64_t digest_every = 0) {
	std::string why;
	std::unique_ptr<lab::Lab> lab = lab::Lab::open(read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	lab::Journal journal("test", *lab);
	journal.set_digest_every(digest_every);
	journal.opened(*lab, "open");
	lab->set_journal(&journal);
	Played out;
	int64_t owed = 0;
	const auto frames = [&](int n, int64_t speed) {
		for (int i = 0; i < n; ++i, ++out.frames) {
			frame(*lab, owed, STEP * speed, STEP * speed);
		}
	};
	const auto command = [&](const json &c, bool runs) {
		std::string no;
		CHECK_MESSAGE(lab->command(c.dump(), no) == runs, c.dump() << ": " << no);
	};
	frames(30, 1);
	command({ { "do", "heat" }, { "burner", "burner" }, { "vessel", "flask" } }, true);
	command({ { "do", "tip" }, { "species", "malachite" }, { "from", "jar" }, { "to", "flask" }, { "all", true } }, true);
	frames(60, 1);
	command({ { "do", "attach" }, { "item", "balloon" }, { "to", "nowhere" } }, false); // (refused: no such item)
	command({ { "do", "attach" }, { "item", "balloon" }, { "to", "flask" } }, true);
	command({ { "do", "valve" }, { "burner", "burner" }, { "to", 1 } }, true);
	frames(120, 10);
	REQUIRE(lab->advance(7, why));
	frames(60, 1);
	journal.mark(*lab);
	out.journal = journal.text();
	out.digest = lab->digest();
	return out;
}

} // namespace

TEST_CASE("journal: the demo's commands among frames at two speeds, a refusal and an advance replay to every record, bit for bit (Stage 186: D5)") {
	const Played p = play_demo();
	const std::vector<json> lines = lines_of(p.journal);
	REQUIRE(lines.size() > 2);
	CHECK(lines[0].at("format") == "chem-journal/1");
	// every line of its format (GAME_SPEC §13.8)
	std::string why;
	CHECK_MESSAGE(lab::schema::check(lines[0].dump(), "chem-journal/1", why), why);
	size_t runs = 0, commands = 0, refused = 0;
	for (size_t i = 1; i < lines.size(); ++i) {
		CHECK_MESSAGE(lab::schema::check(lines[i].dump(), "chem-journal-record", why), why);
		runs += lines[i].at("r") == "run" ? 1 : 0;
		commands += lines[i].at("r") == "cmd" ? 1 : 0;
		refused += lines[i].at("r") == "cmd" && !lines[i].at("ok").get<bool>() ? 1 : 0;
	}
	CHECK(commands == 5);
	CHECK(refused == 1);
	// frames at one speed with nothing between are one run (D1): four runs of 270 frames (30, 60 at 1x; 120 at 10x; 60)
	CHECK(runs == 4);
	CHECK(p.frames == 270);

	std::unique_ptr<lab::Replay> replay = lab::Replay::open(p.journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK(replay->size() == lines.size() - 1);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	REQUIRE(replay->lab() != nullptr);
	CHECK(replay->lab()->digest() == p.digest);
}

TEST_CASE("journal: a replay checked step by step reproduces it too, and a lab with no journal is as one with (Stage 186: D5, D1)") {
	const Played p = play_demo();
	std::string why;
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(p.journal, why);
	REQUIRE(replay != nullptr);
	replay->set_checking(true);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	// the same play without a journal ends at the same digest: a journal changes nothing in the lab
	std::unique_ptr<lab::Lab> lab = lab::Lab::open(read("data/benches/demo.json"), why);
	REQUIRE(lab != nullptr);
	std::unique_ptr<lab::Replay> again = lab::Replay::open(p.journal, why);
	REQUIRE(again != nullptr);
	CHECK(again->verify());
	CHECK(again->lab()->digest() == p.digest);
}

TEST_CASE("journal: D5's self-test: a run a tick too long, a command with a digit changed, a checkpoint's save edited, each found at its record (Stage 186)") {
	const Played p = play_demo();
	const std::vector<json> lines = lines_of(p.journal);
	std::string why;
	// a run a tick too long: the replay's steps end elsewhere, and it says where
	{
		std::vector<json> bad = lines;
		size_t at = 0;
		for (size_t i = 1; i < bad.size(); ++i) {
			if (bad[i].at("r") == "run" && at == 0 && i > 3) {
				bad[i]["ticks"] = bad[i].at("ticks").get<int64_t>() + 1;
				at = i;
			}
		}
		REQUIRE(at > 0);
		std::unique_ptr<lab::Replay> r = lab::Replay::open(text_of(bad), why);
		REQUIRE(r != nullptr);
		CHECK_FALSE(r->verify());
		CHECK(r->line_of(r->differs_at()) == at + 1);
		CHECK_MESSAGE(r->difference().find("ticks") != std::string::npos, r->difference());
	}
	// a command with a digit changed (the valve opened to another setting): its digest differs
	{
		std::vector<json> bad = lines;
		size_t at = 0;
		for (size_t i = 1; i < bad.size(); ++i) {
			if (bad[i].at("r") == "cmd" && bad[i].at("do").value("do", "") == "valve") {
				bad[i]["do"]["to"] = 0.5;
				at = i;
			}
		}
		REQUIRE(at > 0);
		std::unique_ptr<lab::Replay> r = lab::Replay::open(text_of(bad), why);
		REQUIRE(r != nullptr);
		CHECK_FALSE(r->verify());
		CHECK(r->line_of(r->differs_at()) == at + 1);
		CHECK_MESSAGE(r->difference().find("digest") != std::string::npos, r->difference());
		CHECK(r->checkpoint_before() == 0); // (the open it began from)
	}
	// a refused command that now runs: its outcome differs
	{
		std::vector<json> bad = lines;
		for (size_t i = 1; i < bad.size(); ++i) {
			if (bad[i].at("r") == "cmd" && !bad[i].at("ok").get<bool>()) {
				bad[i]["do"]["to"] = "flask";
			}
		}
		std::unique_ptr<lab::Replay> r = lab::Replay::open(text_of(bad), why);
		REQUIRE(r != nullptr);
		CHECK_FALSE(r->verify());
		CHECK_MESSAGE(r->difference().find("ran, where it was refused") != std::string::npos, r->difference());
	}
	// the mark's save: a byte of what the digest leaves out (where things stand) is found by the save's hash
	{
		std::vector<json> bad = lines;
		REQUIRE(bad.back().at("r") == "mark");
		std::string h = bad.back().at("save_sha256").get<std::string>();
		h[0] = h[0] == '0' ? '1' : '0';
		bad.back()["save_sha256"] = h;
		std::unique_ptr<lab::Replay> r = lab::Replay::open(text_of(bad), why);
		REQUIRE(r != nullptr);
		CHECK_FALSE(r->verify());
		CHECK(r->differs_at() == bad.size() - 2);
	}
}

TEST_CASE("journal: with a command's digest only now and then (as a screen writes them), a command changed is found at the next digest, after the last record that agreed (Stage 186: D5's self-test)") {
	const Played p = play_demo(15 * STEP);
	const std::vector<json> lines = lines_of(p.journal);
	size_t digests = 0, commands = 0, at = 0;
	for (size_t i = 1; i < lines.size(); ++i) {
		if (lines[i].at("r") == "cmd") {
			++commands;
			digests += lines[i].contains("digest") ? 1 : 0;
			at = lines[i].at("do").value("do", "") == "valve" ? i : at;
		}
	}
	CHECK(commands == 5);
	CHECK(digests < commands); // (those given at once after another: none)
	CHECK_FALSE(lines[at].contains("digest")); // (the valve, given at once after the attach)
	std::string why;
	std::unique_ptr<lab::Replay> good = lab::Replay::open(p.journal, why);
	REQUIRE(good != nullptr);
	CHECK(good->verify());
	CHECK(good->lab()->digest() == p.digest);
	std::vector<json> bad = lines;
	bad[at]["do"]["to"] = 0.5;
	std::unique_ptr<lab::Replay> r = lab::Replay::open(text_of(bad), why);
	REQUIRE(r != nullptr);
	CHECK_FALSE(r->verify());
	CHECK(r->line_of(r->differs_at()) > at + 1); // found later: at the next digest (the mark)
	CHECK(r->line_of(r->last_agreed()) < at + 1); // and what agreed last was before it
}

TEST_CASE("journal: one that is not is refused with the reason, one of other tables warned of and compared with nothing; a record of no kind is named by its line (Stage 186; Stage 1225)") {
	std::string why;
	CHECK(lab::Replay::open("", why) == nullptr);
	CHECK(why.find("empty") != std::string::npos);
	CHECK(lab::Replay::open(R"({"format": "chem-save/2"})", why) == nullptr);
	CHECK(why.find("not a journal") != std::string::npos);
	const std::string head = R"({"format":"chem-journal/1","build":"b","tables":"x","host":"test","arch":"arm64"})";
	const std::unique_ptr<lab::Replay> other = lab::Replay::open(head + "\n", why); // (Stage 1225: warned, never refused)
	REQUIRE_MESSAGE(other != nullptr, why);
	CHECK(!other->compares());
	CHECK_MESSAGE(other->warning().find("other tables") != std::string::npos, other->warning());
	const Played p = play_demo();
	std::vector<json> lines = lines_of(p.journal);
	lines.insert(lines.begin() + 2, json{ { "r", "dance" } });
	CHECK(lab::Replay::open(text_of(lines), why) == nullptr);
	CHECK_MESSAGE(why.find("line 3") != std::string::npos, why);
}

TEST_CASE("journal: seeking goes from the last lab placed or checkpoint at or before the clock, and goes on from there (Stage 186)") {
	std::string why;
	std::unique_ptr<lab::Lab> lab = lab::Lab::open(read("data/benches/demo.json"), why);
	REQUIRE(lab != nullptr);
	lab::Journal journal("test", *lab);
	journal.opened(*lab, "open");
	lab->set_journal(&journal);
	int64_t owed = 0;
	for (int i = 0; i < 120; ++i) {
		frame(*lab, owed, STEP, STEP);
	}
	journal.checkpoint(*lab);
	const int64_t at_checkpoint = lab->ticks();
	std::string no;
	REQUIRE(lab->command(json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", "flask" } }.dump(), no));
	for (int i = 0; i < 120; ++i) {
		frame(*lab, owed, STEP, STEP);
	}
	journal.mark(*lab);
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(journal.text(), why);
	REQUIRE(replay != nullptr);
	CHECK(replay->seek(at_checkpoint + 1));
	CHECK(replay->checkpoint_before() == 2); // (open, run, checkpoint)
	CHECK(replay->lab()->ticks() >= at_checkpoint + 1);
	CHECK(replay->verify());
	CHECK(replay->lab()->digest() == lab->digest());
	CHECK(replay->seek(0));
	CHECK(replay->checkpoint_before() == 0);
	CHECK(replay->verify());
}

// ---------------------------------------------------------------- the screen records (Stage 186)

#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <chrono>

namespace {

struct Recorded {
	std::string journal, digest;
	double ms = 0.0; // the frames' time
	int frames = 0;
};

// a play on a bench, through the screen, its frames at 1/120 s, recording or not, its steps on a thread of their own or not
Recorded record_play(const std::string &bench, const std::string &play_file, bool recording, bool threaded) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read(bench), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	if (play_file == "data/plays/experiments.json") {
		REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	}
	if (recording) {
		ui->record("test");
	}
	ui->set_threaded(threaded);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read(play_file), play, why), why);
	Recorded out;
	const auto start = std::chrono::steady_clock::now();
	for (int i = 0; i < 6000 && play.next(*ui); ++i, ++out.frames) {
		ui->frame(1.0 / 120.0);
	}
	out.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), play.missed());
	ui->mark_journal();
	out.journal = ui->take_journal();
	CHECK(ui->take_journal().empty()); // (taken)
	out.digest = ui->lab().digest();
	return out;
}

size_t count(const std::string &journal, const std::string &kind) {
	size_t n = 0;
	for (const json &l : lines_of(journal)) {
		n += l.value("r", "") == kind ? 1 : 0;
	}
	return n;
}

} // namespace

// ctest: threads 2
TEST_CASE("journal: a play through the screen (a bench set up, a bottle carried, poured by hand, stirred, run at 600x) is recorded as it is played, and replays to every record (Stage 186: D5)") {
	const Recorded with = record_play("data/benches/lab.json", "data/plays/cost.json", true, false);
	const Recorded without = record_play("data/benches/lab.json", "data/plays/cost.json", false, false);
	// recording changes nothing in the lab
	CHECK(with.digest == without.digest);
	CHECK(without.journal.empty());
	std::string why;
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(with.journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->lab()->digest() == with.digest);
	CHECK(count(with.journal, "open") == 1);
	CHECK(count(with.journal, "mark") == 1);
	size_t digested = 0;
	for (const json &l : lines_of(with.journal)) {
		digested += l.value("r", "") == "cmd" && l.contains("digest") ? 1 : 0;
	}
	CHECK(digested < count(with.journal, "cmd") / 4); // (a hand's pour: a command a frame, a digest a quarter second)
	MESSAGE(digested << " digests; cost play: " << with.frames << " frames, " << lines_of(with.journal).size() << " lines, " << with.journal.size() << " bytes, " << count(with.journal, "cmd") << " commands, "
								 << count(with.journal, "run") << " runs; " << with.ms << " ms recording, " << without.ms << " ms not");
}

// ctest: threads 2
TEST_CASE("journal: the steps on a thread of their own are recorded as on the screen's (Stage 186: D5, Stage 164)") {
	const Recorded on = record_play("data/benches/lab.json", "data/plays/cost.json", true, true);
	std::string why;
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(on.journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->lab()->digest() == on.digest);
}

TEST_CASE("journal: an experiment chosen from the list replaces the lab, recorded as chosen with its save, and the replay goes on from it (Stage 186: D5)") {
	const Recorded r = record_play("data/benches/lab.json", "data/plays/experiments.json", true, false);
	std::string why;
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(r.journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->lab()->digest() == r.digest);
	size_t chosen = 0;
	for (const json &l : lines_of(r.journal)) {
		chosen += l.value("r", "") == "open" && l.value("why", "") == "choose" ? 1 : 0;
	}
	CHECK(chosen == 1);
}

TEST_CASE("journal: a refused command that would take a supply out leaves the lab as it was and keeps its journal and its settings: what follows is recorded and replays (Stage 196: D5)") {
	std::string why;
	std::unique_ptr<lab::Lab> lab = lab::Lab::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	lab::Journal journal("test", *lab);
	journal.opened(*lab, "open");
	lab->set_journal(&journal);
	lab->set_step_ticks(2 * STEP);
	int64_t owed = 0;
	for (int i = 0; i < 30; ++i) {
		frame(*lab, owed, STEP, STEP);
	}
	const std::string before = lab->digest();
	REQUIRE(lab->view().supplies.size() > 0);
	// the condenser, a supply none of whose copies is out: the command would take it out, and is refused
	CHECK_FALSE(lab->command(json{ { "do", "attach" }, { "item", "condenser" }, { "to", "nowhere" } }.dump(), why));
	CHECK(lab->digest() == before);
	CHECK(lab->step_ticks() == 2 * STEP);
	CHECK_MESSAGE(lab->command(json{ { "do", "place" }, { "item", "flask" }, { "at", json::array({ 8, 0 }) } }.dump(), why), why);
	for (int i = 0; i < 30; ++i) {
		frame(*lab, owed, STEP, STEP);
	}
	journal.mark(*lab);
	const std::vector<json> lines = lines_of(journal.text());
	size_t commands = 0;
	for (const json &l : lines) {
		commands += l.value("r", "") == "cmd" ? 1 : 0;
	}
	CHECK(commands == 2); // the refusal and the command after it
	CHECK(lines.back().at("r") == "mark");
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(journal.text(), why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
}

TEST_CASE("journal: the guide's limits set with a gas's own share are recorded with it, and replay to every record (Stage 195: D5)") {
	// malachite fizzing in open acid: its carbon dioxide's share a step is what the gas share sets, so a replay that
	// dropped it would take other steps
	const std::string bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [8, 8],
			"contents": {"water": {"g": 48.1}, "sulfuric_acid_aq": {"mol": 0.05}}},
		{"id": "jar", "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40, "at": [18, 9],
			"contents": {"malachite": {"g": 2, "particles": 1000000}}}]})";
	const auto play = [&](double gas, std::string *text) {
		std::string why;
		std::unique_ptr<lab::Lab> lab = lab::Lab::open(bench, why);
		REQUIRE_MESSAGE(lab != nullptr, why);
		lab::Journal journal("test", *lab);
		journal.opened(*lab, "open");
		lab->set_journal(&journal);
		lab->set_guide_limits(chem::GUIDE_KELVIN, chem::GUIDE_HIDDEN_KELVIN, chem::GUIDE_SHARE, chem::GUIDE_HIDDEN_SHARE, -1.0, -1.0, -1, -1.0, -1.0, -1.0, gas);
		REQUIRE(lab->command(R"({"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true})", why));
		int64_t owed = 0;
		for (int i = 0; i < 60; ++i) {
			frame(*lab, owed, STEP * 100, STEP * 100);
		}
		journal.mark(*lab);
		if (text != nullptr) {
			*text = journal.text();
		}
		lab->set_journal(nullptr);
		return lab->digest();
	};
	std::string text;
	const std::string digest = play(0.2, &text);
	CHECK(play(-1.0, nullptr) != digest); // (the share changes the steps)
	size_t guides = 0;
	std::string why;
	for (const json &line : lines_of(text)) {
		if (line.contains("r") && line.at("r") == "guide") {
			++guides;
			CHECK(line.at("gas").get<double>() == 0.2);
			CHECK_MESSAGE(lab::schema::check(line.dump(), "chem-journal-record", why), why);
		}
	}
	CHECK(guides == 1);
	std::unique_ptr<lab::Replay> replay = lab::Replay::open(text, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->lab()->digest() == digest);
}
