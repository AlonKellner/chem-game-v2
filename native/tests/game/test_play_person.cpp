// A play's person step (Stage 311): the tutorial open played as a person plays it, by the pupil `chem_tool verify`
// plays, on the play's own frames: what a host times frame by frame through an experiment (tools/census.py).
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include "part.hpp"
#include "scene_file.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// the experiment's bench and tutorial, strict, as `chem_tool verify` opens them for its person run
std::unique_ptr<lab::Ui> opened(const std::string &id) {
	const nlohmann::json doc = nlohmann::json::parse(read("data/experiments.json"));
	for (const nlohmann::json &e : doc["experiments"]) {
		if (e["id"] == id) {
			std::string why;
			std::unique_ptr<lab::Pupil> p = lab::Pupil::open(read("data/" + e["bench"].get<std::string>()), read("data/" + e["tutorial"].get<std::string>()), true, why);
			REQUIRE_MESSAGE(p != nullptr, why);
			return std::move(p->ui);
		}
	}
	FAIL("no experiment " << id);
	return nullptr;
}

constexpr double FRAME_S = 1.0 / 120.0; // a host's frame under a play (Stage 280)

// the play's frames given to the screen until it is over (at most `most`): each mark's frames
std::map<std::string, int> played(lab::Play &play, lab::Ui &ui, int most) {
	std::map<std::string, int> marks;
	for (int i = 0; i < most && play.next(ui, FRAME_S); ++i) {
		++marks[play.mark()];
		ui.frame(FRAME_S);
	}
	return marks;
}

int of(const std::map<std::string, int> &marks, const std::string &mark) {
	const auto it = marks.find(mark);
	return it == marks.end() ? 0 : it->second;
}

std::string said(const std::map<std::string, int> &marks) {
	std::string out;
	for (const auto &[m, n] : marks) {
		out += "[" + m + ": " + std::to_string(n) + "] ";
	}
	return out;
}

lab::Play person_play(double seconds) {
	lab::Play play;
	std::string why;
	REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"person": )" + std::to_string(seconds) + R"(, "mark": "p"}, {"frames": 3, "mark": "after"}]})", play, why), why);
	return play;
}

} // namespace

// (Stage 312) The scene composed on the thread that composed every frame before it (its vessels' shapes, levels and
// widths, its rows' hashes kept from those frames) and composed again on a thread of its own, where nothing is kept:
// the same scene to the bit, every number of it, through the first frames of experiments a person plays (many
// vessels, liquids evaporating, streams poured, a burette's drops, burners' flames). The screen's clock is the play's
// frames, and stands within a frame (a flame's field moves by it), so the two are asked of the one moment. (No bench with
// an instrument's screen: its reading goes on by rays at every call, and its picture with it.)
// ctest: parts 3
TEST_CASE("compose: the scene composed with every answer kept from the frames before is the scene composed afresh on a thread that kept nothing, bit for bit, through experiments a person plays (Stage 312)") {
	int each = 0;
	for (const std::string id : { "ksp", "titration", "boiling_point" }) {
		if (each++ % part().count != part().index) {
			continue;
		}
		CAPTURE(id);
		std::unique_ptr<lab::Ui> ui = opened(id);
		double clock_ms = 0.0;
		ui->set_clock([&clock_ms] { return clock_ms; });
		lab::Play play = person_play(600.0);
		int compared = 0, flames = 0;
		for (int i = 0; i < 4800 && play.next(*ui, FRAME_S); ++i) {
			clock_ms = 1000.0 * FRAME_S * i; // (the frame's moment, the same double each time it is asked)
			ui->frame(FRAME_S);
			(void)ui->optics(); // (as a host does each frame)
			if (i % 160 != 159) {
				continue;
			}
			// (asked again of the same moment on each thread: how far the bubbles' phase moved is since the last asking)
			const std::string kept = scene_file::write(ui->optics());
			std::string afresh;
			std::thread([&] { afresh = scene_file::write(ui->optics()); }).join();
			INFO("frame " << i << " (" << play.mark() << ")");
			REQUIRE(afresh.size() == kept.size());
			CHECK(afresh == kept);
			++compared;
			// (a flame burning: a burner's open valve, or a spirit burner's wick; Stage 345: no longer the images, which hold
			// a graduated vessel's print too)
			bool burning = false;
			for (const lab::ItemView &v : ui->lab().view().items) {
				burning = burning || (v.kind == "burner" && v.lamp.empty() && !v.oven && (v.valve > 0.0 || v.burning > 0.0));
			}
			flames += burning ? 1 : 0;
		}
		CHECK_MESSAGE(compared == 30, play.missed());
		CHECK((flames > 0) == (id == "boiling_point"));
	}
}

TEST_CASE("play: a person step plays the open tutorial to its end as verify's person does, on the play's own frames, acting and waiting by turns (Stage 311)") {
	for (const std::string id : { "capillary", "divider" }) {
		CAPTURE(id);
		std::unique_ptr<lab::Ui> ui = opened(id);
		lab::Play play = person_play(600.0);
		const std::map<std::string, int> marks = played(play, *ui, 600 * 120);
		INFO(said(marks));
		CHECK(play.over());
		CHECK_MESSAGE(play.person_ended().empty(), play.person_ended());
		CHECK(ui->tutorial()->view().state == lab::TutorialView::Complete);
		CHECK(of(marks, "p: acting") > 0);
		CHECK((of(marks, "p: waiting") > 0) == (id == "capillary")); // (capillary's rise is waited on; divider's steps pass on their gestures)
		CHECK(of(marks, "after") == 3); // the steps after it are played
		// as long on the screen as verify's person run (data/times.json, `chem_tool verify --times`): the same pupil
		const double seconds = (of(marks, "p: acting") + of(marks, "p: waiting")) * FRAME_S;
		const double recorded = nlohmann::json::parse(read("data/times.json"))["experiments"][id]["screen_s"].get<double>();
		INFO("played " << seconds << " s, verify's person " << recorded << " s");
		CHECK(std::abs(seconds - recorded) <= 0.1 * recorded + 1.0);
	}
}

TEST_CASE("play: a person step stops at its seconds, the pupil's thread ended at the frame it asks for, the play going on; with no tutorial open it ends at once (Stage 311)") {
	std::unique_ptr<lab::Ui> ui = opened("divider");
	lab::Play play = person_play(3.0);
	const std::map<std::string, int> marks = played(play, *ui, 600 * 120);
	CHECK(play.over());
	CHECK(play.person_ended() == "stopped");
	CHECK(ui->tutorial()->view().state == lab::TutorialView::Running);
	INFO(said(marks));
	const int person = of(marks, "p: acting") + of(marks, "p: waiting");
	CHECK(person >= 360); // 3 s of 1/120 s frames (a sum's last frame either side): stopped at the frame it next asks for
	CHECK(person <= 361);
	CHECK(of(marks, "after") == 3);
	// a play replaced while its person acts: its run stopped, the screen the play's
	std::unique_ptr<lab::Ui> other = opened("divider");
	{
		lab::Play long_one = person_play(600.0);
		played(long_one, *other, 120);
		CHECK_FALSE(long_one.over());
	}
	other->frame(FRAME_S); // still the screen's
	CHECK(other->tutorial()->view().state == lab::TutorialView::Running);
	// no tutorial: nothing to play
	std::string why;
	std::unique_ptr<lab::Ui> bare = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(bare != nullptr, why);
	lab::Play none = person_play(5.0);
	const std::map<std::string, int> left = played(none, *bare, 100);
	CHECK(none.person_ended() == "no tutorial open");
	CHECK(of(left, "p: acting") == 0);
	CHECK(of(left, "after") == 3);
}

TEST_CASE("play: a person step has no gestures of its own: one with a pointer, a button, text, a key, a zoom or a command is refused (Stage 311)") {
	for (const std::string extra : { R"("to": "item:acid")", R"("button": "click")", R"("type": "x")", R"("key": "tab")", R"("zoom": 1.25)", R"("do": {"do": "stand", "item": "a", "in": "b"})" }) {
		CAPTURE(extra);
		lab::Play play;
		std::string why;
		CHECK_FALSE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"person": 5, )" + extra + "}]}", play, why));
	}
	lab::Play play;
	std::string why;
	CHECK_FALSE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"person": 0}]})", play, why)); // (the schema: one second or more)
	CHECK(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"person": 5}]})", play, why));
	CHECK(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"person": 5, "to_wait": true}]})", play, why)); // (Stage 537)
	CHECK_FALSE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"frames": 5, "to_wait": true}]})", play, why));
}

TEST_CASE("play: the census's play (data/plays/census.json) opens capillary from the experiments' menu as a player opens it, then plays its tutorial to its end as a person (Stage 311)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why); // (the host's first bench, no tutorial)
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/census.json"), play, why), why);
	const std::map<std::string, int> marks = played(play, *ui, 200 * 120);
	INFO(said(marks));
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), play.missed());
	CHECK_MESSAGE(play.person_ended().empty(), play.person_ended());
	REQUIRE(ui->tutorial() != nullptr);
	CHECK(ui->tutorial()->view().state == lab::TutorialView::Complete);
	CHECK(ui->strict()); // as a player opens it
	CHECK(of(marks, "opening") == 150);
	CHECK(of(marks, "person: acting") > 0);
	CHECK(of(marks, "person: waiting") > 0);
}

TEST_CASE("play: \"busiest\" names the vessel on the bench there is the most to see in: the one others stand in, then the one that holds the most; the close census's play sees it six times closer (Stage 537)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/tubes.json"), play, why), why);
	for (int i = 0; i < 4000 && play.next(*ui) && play.mark().empty(); ++i) {
		ui->frame(1.0 / 120.0);
	}
	CHECK(lab::busiest(*ui) == "item:bath"); // (three tubes stand in it)
	CHECK(lab::busiest(*ui, "@0.5,0.6") == "item:bath@0.5,0.6");

	// the census's own play, on the experiment it is written for, the person's part cut short
	std::string text = read("data/plays/census_close.json");
	const std::string sixty = "\"person\": 60";
	REQUIRE(text.find(sixty) != std::string::npos);
	text.replace(text.find(sixty), sixty.size(), "\"person\": 4");
	std::unique_ptr<lab::Ui> other = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE(other->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }));
	REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
	const std::map<std::string, int> marks = played(play, *other, 60 * 120);
	float x = 0.0f, y = 0.0f, mx = 0.0f, my = 0.0f;
	REQUIRE(reach::locate(*other, "view:middle", mx, my));
	REQUIRE(reach::locate(*other, lab::busiest(*other, "@0.5,0.6"), x, y));
	CHECK(std::abs(x - mx) < 40.0f); // (six times closer, and in the middle of the view)
	CHECK(std::abs(y - my) < 120.0f);
	INFO(said(marks));
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), play.missed());
	// its seconds spent in the middle of a gesture, the person goes on to the next wait on the lab, and is left there
	CHECK(of(marks, "person: acting") + of(marks, "person: waiting") > 4 * 120 + 10);
	CHECK(of(marks, "person: acting") > 0);
	CHECK(play.person_ended() == "stopped");
	CHECK(of(marks, "held fit") == 60);
	for (const char *view : { "2.4x", "6x" }) {
		CHECK(of(marks, std::string("arrive ") + view) == 24);
		CHECK(of(marks, std::string("held ") + view) == 96);
	}
}
