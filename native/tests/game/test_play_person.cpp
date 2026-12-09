// A play's person step (Stage 311): the tutorial open played as a person plays it, by the pupil `chem_tool verify`
// plays, on the play's own frames: what a host times frame by frame through an experiment (tools/census.py).
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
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
