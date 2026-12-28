// The journal's screen layer and the visual replay (Stage 200, GAME_SPEC §13.9, §18: D9; docs/TDD_200_VISUAL_REPLAY.md):
// a session recorded through the screen, played again on a screen from its inputs and frames, does to its lab what
// was recorded, line for line.
#include "lab/journal.hpp"
#include "lab/play.hpp"
#include "lab/schema.hpp"
#include "lab/screen_replay.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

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

bool with_catalogue(const std::string &play) {
	return play == "data/plays/experiments.json";
}

void catalogue(lab::Ui &ui) {
	std::string why;
	REQUIRE_MESSAGE(ui.experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
}

struct Recorded {
	std::string journal, digest;
	int frames = 0;
	int pour_frames = 0; // (Stage 1673) the frames begun with a hand pouring: each recorded as HAND_POUR_PACE rounds
};

// a play through a screen that records, its frames at `seconds` (or, varied, as a host's are), its steps on a thread
// of their own or not, under a budget or not, a checkpoint every `every` seconds of its clock
Recorded record_play(const std::string &play_file, bool threaded, double budget_ms, double every, bool varied = false) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	if (with_catalogue(play_file)) {
		catalogue(*ui);
	}
	ui->set_checkpoint_every(every);
	ui->record("test");
	ui->set_threaded(threaded);
	ui->set_budget(budget_ms);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read(play_file), play, why), why);
	Recorded out;
	for (int i = 0; i < 6000 && play.next(*ui); ++i, ++out.frames) {
		for (const lab::ItemView &v : ui->lab().view().items) { // (a vessel held and pouring: the screen's hand pours)
			if (v.pours_into >= 0) {
				++out.pour_frames;
				break;
			}
		}
		ui->frame(varied ? (i % 7 == 0 ? 0.010417 : 0.008333) : 1.0 / 120.0);
	}
	CHECK(play.over());
	ui->mark_journal();
	out.journal = ui->take_journal();
	out.digest = ui->lab().digest();
	return out;
}

lab::ScreenReplay::Prepare prepare_for(const std::string &play) {
	return with_catalogue(play) ? lab::ScreenReplay::Prepare(catalogue) : lab::ScreenReplay::Prepare();
}

} // namespace

TEST_CASE("screen replay: a play recorded through the screen (a bench set up, a bottle carried, poured by hand, stirred, run at 600x) replays on a screen from its inputs and frames to every lab record (Stage 200: D9)") {
	const Recorded r = record_play("data/plays/cost.json", false, 0.0, 300.0);
	std::string why;
	// every line of its formats, the screen's layer with them (GAME_SPEC §13.8)
	size_t inputs = 0, frames = 0, journal_frames = 0;
	for (const json &l : lines_of(r.journal)) {
		if (l.contains("r")) {
			CHECK_MESSAGE(lab::schema::check(l.dump(), "chem-journal-record", why), why);
			inputs += l.at("r") == "in" ? 1 : 0;
			frames += l.at("r") == "f" ? 1 : 0;
			if (l.at("r") == "f" && l.at("s").is_array()) { // (runs of frames: each a triple, the seconds of a frame, how many such frames, the cut)
				const json &runs = l.at("s");
				for (size_t k = 0; k + 2 < runs.size(); k += 3) {
					journal_frames += static_cast<size_t>(runs[k + 1].get<double>());
				}
			}
		}
	}
	CHECK(inputs > 10);
	CHECK(frames > 1);
	std::unique_ptr<lab::ScreenReplay> replay = lab::ScreenReplay::open(r.journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	// (Stage 1673: a hand's pour is recorded in its rounds, each a frame of the journal: the frames it holds are the "f" lines: those played, and for each begun with a hand pouring, its other round, exactly)
	CHECK(static_cast<size_t>(replay->frames()) == journal_frames);
	// (Stage 1673) exactly: a frame played, and for each begun with a hand pouring, its other round
	CHECK(r.pour_frames > 0);
	CHECK(journal_frames == static_cast<size_t>(r.frames + r.pour_frames * (static_cast<int>(lab::HAND_POUR_PACE) - 1)));
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->over());
	CHECK(replay->ui().lab().digest() == r.digest);
	CHECK(static_cast<size_t>(replay->frame()) == journal_frames);
	// and the lab's layer alone, headless, as before (D5)
	std::unique_ptr<lab::Replay> lab_only = lab::Replay::open(r.journal, why);
	REQUIRE(lab_only != nullptr);
	CHECK_MESSAGE(lab_only->verify(), "record " << lab_only->differs_at() << ": " << lab_only->difference());
}

// ctest: threads 2
TEST_CASE("screen replay: recorded with the steps on their own thread under a budget, its frames of a host's lengths, each frame the budget cut short is replayed to the ticks it ran (Stage 200: D9)") {
	const Recorded r = record_play("data/plays/cost.json", true, 0.5, 300.0, true);
	size_t cut = 0;
	for (const json &l : lines_of(r.journal)) {
		if (l.value("r", "") == "f") {
			const std::vector<double> s = l.at("s").get<std::vector<double>>();
			for (size_t k = 0; k + 2 < s.size(); k += 3) {
				cut += s[k + 2] >= 0.0 ? 1 : 0;
			}
		}
	}
	MESSAGE(cut << " frames cut short by the budget");
	std::string why;
	std::unique_ptr<lab::ScreenReplay> replay = lab::ScreenReplay::open(r.journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->ui().lab().digest() == r.digest);
}

TEST_CASE("screen replay: the pour panel's pours run beside the frames, the hand going on meanwhile: the frames drawn meanwhile are recorded as frames of no steps, and the replay, which waits for each pour, is the session to every record (Stage 527: D9)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->record("test");
	ui->set_threaded(true, 6.0);
	const auto click = [&](const std::string &what, int mods = 0) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), what);
		for (const bool down : { false, true, false }) {
			ui->pointer(x, y, down, down ? mods : 0);
			ui->frame(1.0 / 120.0);
		}
	};
	int drawn = 0;
	for (const auto &[from, to] : { std::pair<const char *, const char *>{ "acid", "flask" }, { "flask", "beaker" }, { "acid", "beaker" } }) {
		click(std::string("item:") + from);
		click(std::string("item:") + to, lab::Ui::ModRight);
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "panel:pour", x, y));
		ui->pointer(x, y, true);
		CHECK(ui->command_running());
		ui->pointer(x, y, false);
		for (int k = 0; k < 400 && ui->command_running(); ++k, ++drawn) { // (a hand that goes on: the pointer, the clock's speed)
			ui->frame(1.0 / 120.0);
			ui->pointer(900.0f + static_cast<float>(k % 40), 600.0f, false);
			if (k == 2) {
				ui->key(lab::Ui::KeyText, '=');
			}
		}
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 120.0);
		}
	}
	CHECK(drawn > 10);
	ui->mark_journal();
	const std::string journal = ui->take_journal(), digest = ui->lab().digest();
	size_t still = 0;
	for (const json &l : lines_of(journal)) {
		if (l.value("r", "") == "f") {
			const std::vector<double> s = l.at("s").get<std::vector<double>>();
			for (size_t k = 0; k + 2 < s.size(); k += 3) {
				still += s[k + 2] == 0.0 ? 1 : 0;
			}
		}
	}
	CHECK(still >= 3);
	std::unique_ptr<lab::ScreenReplay> replay = lab::ScreenReplay::open(journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->ui().lab().digest() == digest);
}

// a play recorded with a checkpoint every `every` seconds of the screen's clock (at a quiet moment), replayed: ahead it
// plays on; back, to each checkpoint and a frame after it, from the lab as it was there; on to every record each time
void seeks_everywhere(const std::string &play, double every) {
	const Recorded r = record_play(play, false, 0.0, every);
	std::string why;
	std::unique_ptr<lab::ScreenReplay> replay = lab::ScreenReplay::open(r.journal, why, prepare_for(play));
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK(replay->seekable().size() >= 2); // (the start and a checkpoint at least)
	REQUIRE(replay->seek(replay->frames() / 3));
	CHECK(replay->frame() == replay->frames() / 3);
	REQUIRE_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->ui().lab().digest() == r.digest);
	// (from the last checkpoint back, each to the next: every stretch of the play replayed from a seek)
	const std::vector<int64_t> at = replay->seekable();
	for (size_t k = at.size(); k-- > 0;) {
		CAPTURE(at[k]);
		REQUIRE_MESSAGE(replay->seek(at[k] + 7), "record " << replay->differs_at() << ": " << replay->difference());
		CHECK(replay->frame() == at[k] + 7);
		CHECK_MESSAGE(replay->to_frame(k + 1 < at.size() ? at[k + 1] + 7 : replay->frames()), "record " << replay->differs_at() << ": " << replay->difference());
	}
	REQUIRE(replay->seek(0));
	CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	CHECK(replay->ui().lab().digest() == r.digest);
}

TEST_CASE("screen replay: played through, it seeks back to every checkpoint of the cost play and on to a frame after it, and goes on to every record (Stage 200: D9)") {
	seeks_everywhere("data/plays/cost.json", 4.0);
}

TEST_CASE("screen replay: an experiment chosen from the list is replayed and sought across like any other input (Stage 200: D9)") {
	seeks_everywhere("data/plays/experiments.json", 1.0);
}

// (Open, docs/TDD_200_VISUAL_REPLAY.md: a save made while a rated reaction runs does not continue as its lab does, D2;
// run with --no-skip) from the journal's own saves
TEST_CASE("screen replay: from each checkpoint's save the replay goes on to every record (Stage 200: D9, D2)") {
	const Recorded r = record_play("data/plays/cost.json", false, 0.0, 2.0);
	std::string why;
	std::unique_ptr<lab::ScreenReplay> replay = lab::ScreenReplay::open(r.journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	for (const int64_t at : replay->seekable()) {
		CAPTURE(at);
		REQUIRE(replay->seek_by_saves(at));
		CHECK_MESSAGE(replay->verify(), "record " << replay->differs_at() << ": " << replay->difference());
	}
}

TEST_CASE("screen replay: D9's self-test: the hand's inputs moved, a frame longer, each found at the first lab record that differs (Stage 200)") {
	const Recorded r = record_play("data/plays/cost.json", false, 0.0, 300.0);
	const std::vector<json> lines = lines_of(r.journal);
	std::string why;
	const auto found = [&](const std::vector<json> &bad, const char *what) {
		CAPTURE(std::string(what));
		std::unique_ptr<lab::ScreenReplay> replay = lab::ScreenReplay::open(text_of(bad), why);
		REQUIRE_MESSAGE(replay != nullptr, why);
		CHECK_FALSE(replay->verify());
		CHECK_FALSE(replay->difference().empty());
		MESSAGE(what << ": at record " << replay->differs_at() << " (" << replay->last_agreed() << " agreed): " << replay->difference().substr(0, 160));
	};
	// the hand's inputs from the play's middle on, moved: what they land on differs
	{
		std::vector<json> bad = lines;
		size_t moved = 0;
		for (size_t i = bad.size() / 2; i < bad.size(); ++i) {
			if (bad[i].value("r", "") == "in" && bad[i].contains("p")) {
				bad[i]["p"][1] = bad[i].at("p")[1].get<double>() + 300.0;
				++moved;
			}
		}
		REQUIRE(moved > 0);
		found(bad, "inputs moved");
	}
	// a frame longer: the lab's clock runs on further
	{
		std::vector<json> bad = lines;
		for (size_t i = bad.size() / 2; i > 0; --i) {
			if (bad[i].value("r", "") == "f") {
				bad[i]["s"][0] = bad[i].at("s")[0].get<double>() + 0.5;
				break;
			}
		}
		found(bad, "a frame longer");
	}
}

// ctest: threads 2
TEST_CASE("screen replay: D9's self-test: a frame the budget cut short, replayed to other ticks, is found (Stage 200)") {
	const Recorded r = record_play("data/plays/cost.json", true, 0.5, 300.0, true);
	std::vector<json> bad = lines_of(r.journal);
	bool changed = false;
	for (size_t i = bad.size() / 3; i < bad.size() && !changed; ++i) {
		if (bad[i].value("r", "") == "f") {
			for (size_t k = 0; k + 2 < bad[i].at("s").size() && !changed; k += 3) {
				if (bad[i].at("s")[k + 2].get<double>() > 0.0) {
					bad[i]["s"][k + 2] = 0.0; // (it ran nothing)
					changed = true;
				}
			}
		}
	}
	REQUIRE(changed);
	std::string why;
	std::unique_ptr<lab::ScreenReplay> replay = lab::ScreenReplay::open(text_of(bad), why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_FALSE(replay->verify());
	MESSAGE("a cut frame's ticks changed: at record " << replay->differs_at() << ": " << replay->difference().substr(0, 160));
}

TEST_CASE("screen replay: a journal no screen recorded, or not a journal, is refused with the reason (Stage 200)") {
	std::string why;
	CHECK(lab::ScreenReplay::open("", why) == nullptr);
	CHECK(lab::ScreenReplay::open(R"({"format": "chem-save/2"})", why) == nullptr);
	CHECK(why.find("not a journal") != std::string::npos);
	// a lab's journal written without a screen
	std::unique_ptr<lab::Lab> lab = lab::Lab::open(read("data/benches/demo.json"), why);
	REQUIRE(lab != nullptr);
	lab::Journal journal("test", *lab);
	journal.opened(*lab, "open");
	journal.mark(*lab);
	CHECK(lab::ScreenReplay::open(journal.text(), why) == nullptr);
	CHECK(why.find("headless") != std::string::npos);
}

// (Open: D2 while a rated reaction runs; run with --no-skip) a copy and a load of the same lab, from the first step on
TEST_CASE("screen replay: a lab loaded from a save mid-play steps as a copy of it does (D2)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	lab::Play play;
	REQUIRE(lab::Play::read(read("data/plays/cost.json"), play, why));
	for (int i = 0; i <= 479 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
	}
	std::unique_ptr<lab::Lab> copied = ui->lab().copy();
	std::unique_ptr<lab::Lab> loaded = lab::Lab::load(ui->lab().save(), why);
	for (int k = 0; k < 12; ++k) {
		int64_t t1 = 0, t2 = 0;
		lab::Lab::RunOptions o;
		o.whole = true;
		o.longest = 1000000;
		o.most_steps = 1;
		copied->run(1, why, o, &t1);
		loaded->run(1, why, o, &t2);
		CHECK_MESSAGE(copied->digest() == loaded->digest(), "step " << k << ": copy " << t1 << " " << copied->guide_reason() << ", loaded " << t2 << " " << loaded->guide_reason());
	}
}

TEST_CASE("screen replay: the closing question takes every press while it stands and records none; answered, it says how (Stage 200)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE(ui != nullptr);
	ui->record("test");
	ui->take_journal();
	float x = 0, y = 0;
	CHECK_FALSE(ui->locate("journal:keep", x, y));
	ui->ask_keep_journal("");
	CHECK(ui->asking_keep());
	CHECK(ui->take_keep_answer().empty());
	// a press elsewhere: nothing, not recorded
	REQUIRE(reach::locate(*ui, "menu:experiments", x, y) == false); // (no catalogue)
	ui->pointer(100.0f, 900.0f, true);
	ui->pointer(100.0f, 900.0f, false);
	ui->key(lab::Ui::KeyText, 'a');
	CHECK(ui->asking_keep());
	REQUIRE(reach::locate(*ui, "journal:discard", x, y));
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	CHECK_FALSE(ui->asking_keep());
	CHECK(ui->take_keep_answer() == "discard");
	CHECK(ui->take_keep_answer().empty());
	ui->mark_journal();
	const std::string after = ui->take_journal();
	CHECK_MESSAGE(after.find(R"("r":"in")") == std::string::npos, after.substr(0, 300));
	// drawn over all while it stands
	ui->ask_keep_journal("Keep the last session's journal?");
	CHECK(ui->draw().text.find("Keep the last session") != std::string::npos);
	REQUIRE(reach::locate(*ui, "journal:keep", x, y));
	ui->pointer(x, y, true);
	CHECK(ui->take_keep_answer() == "keep");
}

TEST_CASE("screen replay: the experiments' list's replays name the journals kept; one chosen is asked of the host, and the list closes (Stage 200)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE(ui != nullptr);
	catalogue(*ui);
	ui->set_journals({ { "2026-12-05_10-00-00.jsonl", "5 December 2026, 10:00" }, { "2026-12-04_09-00-00.jsonl", "4 December 2026, 09:00" } });
	std::string missed;
	REQUIRE(lab::tap(*ui, "menu:experiments", missed));
	float x = 0, y = 0;
	CHECK_FALSE(ui->locate("replay:2026-12-04_09-00-00.jsonl", x, y)); // (the experiments shown first)
	REQUIRE(lab::tap(*ui, "menu:replays", missed));
	REQUIRE(lab::tap(*ui, "replay:2026-12-04_09-00-00.jsonl", missed));
	CHECK(ui->take_replay_asked() == "2026-12-04_09-00-00.jsonl");
	CHECK(ui->take_replay_asked().empty());
	CHECK_FALSE(ui->locate("menu:replays", x, y)); // (closed)
	// with no catalogue, the menu is the replays' alone, there while one is kept
	std::unique_ptr<lab::Ui> bare = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE(bare != nullptr);
	CHECK_FALSE(bare->locate("menu:experiments", x, y));
	bare->set_journals({ { "2026-12-05_10-00-00.jsonl", "5 December 2026, 10:00" } });
	REQUIRE(lab::tap(*bare, "menu:experiments", missed));
	CHECK_FALSE(bare->locate("menu:replays", x, y)); // (nothing to switch to)
	REQUIRE(lab::tap(*bare, "replay:2026-12-05_10-00-00.jsonl", missed));
	CHECK(bare->take_replay_asked() == "2026-12-05_10-00-00.jsonl");
}

TEST_CASE("screen replay: watched at 32x from the host's frames to its end, the bar's controls play, pause, seek and go back (Stage 200: D9)") {
	const Recorded r = record_play("data/plays/cost.json", false, 0.0, 4.0);
	std::string why;
	std::unique_ptr<lab::ScreenReplay> replay = lab::ScreenReplay::open(r.journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK(replay->ui().replaying());
	float x = 0, y = 0;
	REQUIRE(replay->ui().locate("replay:play", x, y));
	replay->pointer(x, y, true);
	replay->pointer(x, y, false);
	CHECK(replay->playing());
	REQUIRE(replay->ui().locate("replay:speed", x, y));
	for (int i = 0; i < 5; ++i) { // 1x to 32x
		replay->pointer(x, y, true);
		replay->pointer(x, y, false);
	}
	CHECK(replay->speed() == 32.0);
	for (int i = 0; i < 20000 && replay->playing(); ++i) {
		replay->watch(1.0 / 60.0);
	}
	CHECK(replay->over());
	CHECK_FALSE(replay->playing());
	CHECK_MESSAGE(replay->difference().empty(), replay->difference());
	CHECK(replay->ui().lab().digest() == r.digest);
	// the hand and the bar drawn over the screen
	CHECK(replay->ui().draw().text.find("back to the lab") != std::string::npos);
	// the track: halfway along it, halfway through
	REQUIRE(replay->ui().locate("replay:track", x, y));
	replay->pointer(x, y, true);
	replay->pointer(x, y, false);
	CHECK(std::abs(static_cast<double>(replay->frame()) - static_cast<double>(replay->frames()) / 2.0) < replay->frames() / 50.0 + 2.0);
	CHECK_MESSAGE(replay->difference().empty(), replay->difference());
	CHECK_FALSE(replay->back_asked());
	REQUIRE(replay->ui().locate("replay:back", x, y));
	replay->pointer(x, y, true);
	CHECK(replay->back_asked());
}
