// The tutorial's texts and "test" in the author mode (Stage 237, GAME_SPEC §13.11; §18 D19; the redesign's T-ED-4):
// a tutorial's title, each step's part, title, text and why, and each check's text typed in the readout; steps moved
// and taken out; nothing but text and order moves. "test" says what verify says of the same files.
#include "authoring.hpp"
#include "lab/lab.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <chrono>
#include <map>
#include <string>
#include <thread>
#include <vector>

namespace {

using nlohmann::json;

// what a text panel must not move: each step's gestures and its checks' conditions, in order
json gestures_and_conditions(const json &tutorial) {
	json out = json::array();
	for (const json &s : tutorial.at("steps")) {
		json whens = json::array();
		for (const json &c : s.value("checks", json::array())) {
			whens.push_back(c.at("when"));
		}
		out.push_back({ { "play", s.value("play", json::array()) }, { "when", whens } });
	}
	return out;
}

json tutorial_of(pupil::Pupil &p) {
	const std::string t = p.ui->authored_tutorial();
	return t.empty() ? json() : json::parse(t);
}

void typed_in(pupil::Pupil &p, const std::string &field, const std::string &text) {
	p.click(field);
	p.frames(2);
	authoring::typed(p, text);
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
}

} // namespace

TEST_CASE("text panels: every tutorial of the game authored as one's own: its title, a step's part, title, text and why, and a check's text typed; a step moved down and back, the last taken out; every step's gestures and conditions as they were (D19) (Stage 237)") {
	pupil::Pupil p;
	std::string why;
	const json catalogue = json::parse(pupil::read("data/experiments.json"));
	const auto read = [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); };
	REQUIRE_MESSAGE(p.ui->authored(catalogue.dump(), why, read), why);
	int tutorials = 0;
	for (const json &e : catalogue.at("experiments")) {
		if (!e.contains("tutorial") || !e.at("tutorial").is_string() || !e.contains("bench") || !e.at("bench").is_string()) {
			continue;
		}
		const std::string id = e.at("id").get<std::string>();
		REQUIRE_MESSAGE(p.ui->author(id, why), id << ": " << why);
		p.frames(2);
		const json was = tutorial_of(p);
		REQUIRE_MESSAGE(was.is_object(), id << ": its tutorial not read back");
		++tutorials;
		const json kept = gestures_and_conditions(was);
		p.click("author:tutorial");
		p.frames(2);
		REQUIRE_MESSAGE(authoring::on_screen(*p.ui, "tutor:title"), id);
		const auto same = [&](const char *after) {
			CHECK_MESSAGE(gestures_and_conditions(tutorial_of(p)) == kept, id << ", after " << after << ": a step's gestures or conditions moved");
		};
		typed_in(p, "tutor:title", "A title typed");
		CHECK(tutorial_of(p).at("title") == "A title typed");
		same("the title");
		const int steps = static_cast<int>(was.at("steps").size()), k = std::min(3, steps - 1);
		p.click("tutor:step:" + std::to_string(k));
		p.frames(2);
		typed_in(p, "tutor:part", "A part");
		typed_in(p, "tutor:step_title", "A step typed");
		typed_in(p, "tutor:text", " And more.");
		typed_in(p, "tutor:why", " Because.");
		const json step = tutorial_of(p).at("steps").at(static_cast<size_t>(k));
		CHECK(step.at("part") == "A part");
		CHECK(step.at("title") == "A step typed");
		CHECK(step.at("text") == was.at("steps").at(static_cast<size_t>(k)).value("text", "") + " And more."); // (onto its end: the draft kept)
		CHECK(step.at("why") == was.at("steps").at(static_cast<size_t>(k)).value("why", "") + " Because.");
		if (!step.value("checks", json::array()).empty()) {
			typed_in(p, "tutor:check:0", "a check typed");
			CHECK(tutorial_of(p).at("steps").at(static_cast<size_t>(k)).at("checks").at(0).at("text") == "a check typed");
		}
		same("a step's texts");
		if (k + 1 < steps) {
			p.click("tutor:down:" + std::to_string(k));
			p.frames(2);
			json moved = kept;
			std::swap(moved[static_cast<size_t>(k)], moved[static_cast<size_t>(k + 1)]);
			CHECK_MESSAGE(gestures_and_conditions(tutorial_of(p)) == moved, id << ": moved down");
			p.click("tutor:up:" + std::to_string(k + 1));
			p.frames(2);
			same("moved down and back");
		}
		for (int page = 0; page < 20 && !authoring::on_screen(*p.ui, "tutor:out:" + std::to_string(steps - 1)); ++page) {
			p.click("tutor:page:down");
			p.frames(1);
		}
		p.click("tutor:out:" + std::to_string(steps - 1));
		p.frames(2);
		json shorter = kept;
		shorter.erase(static_cast<size_t>(steps - 1));
		const json left = tutorial_of(p);
		if (steps == 1) {
			CHECK_MESSAGE(left.is_null(), id << ": its one step taken out leaves no tutorial");
		} else {
			CHECK_MESSAGE(gestures_and_conditions(left) == shorter, id << ": the last step taken out");
		}
		CHECK_MESSAGE(p.ui->message().rfind("not so", 0) != 0, id << ": " << p.ui->message());
		p.click("author:leave");
		p.frames(1);
		p.click("author:leave"); // (unkept: asked once)
		p.frames(1);
	}
	CHECK(tutorials >= 70);
}

namespace {

// the demo's bench authored, a tutorial of two steps recorded on it and played back (Stage 234's): the burner under
// the flask; the burner lit
void recorded(pupil::Pupil &p) {
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(authoring::inspector_catalogue(), why), why);
	REQUIRE_MESSAGE(p.ui->author("demo", why), why);
	p.frames(2);
	p.click("author:record");
	p.frames(3);
	p.drag("item:burner", "item:flask");
	p.frames(3);
	p.click("recorder:end");
	p.frames(2);
	p.click("recorder:next");
	p.frames(2);
	p.click("item:burner");
	p.frames(2);
	p.click("valve:burner@1");
	p.frames(2);
	p.click("recorder:stop");
	for (int i = 0; i < 1200 && p.ui->message().find("plays to its end") == std::string::npos && p.ui->message().find("not kept") == std::string::npos; ++i) {
		p.frames(1);
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
	REQUIRE_MESSAGE(p.ui->message().find("plays to its end") != std::string::npos, p.ui->message());
}

// frames, the test's thread given time between them, until its verdict (at most three minutes)
std::string tested(pupil::Pupil &p) {
	for (int i = 0; i < 3600; ++i) {
		p.frames(1);
		const std::string said = p.ui->message();
		if (said.rfind("test:", 0) == 0) {
			return said;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	}
	return "(no verdict in three minutes)";
}

} // namespace

TEST_CASE("text panels: a recorded step's text written over in the readout, kept with the bench, and shown on the card as it is played from the list (Stage 237)") {
	pupil::Pupil p;
	recorded(p);
	p.click("author:tutorial");
	p.frames(2);
	CHECK(p.drawn("2 steps"));
	CHECK(p.drawn("1. Put the burner under the flask"));
	p.click("tutor:step:0");
	p.frames(2);
	const std::string drafted = tutorial_of(p).at("steps").at(0).at("text").get<std::string>();
	p.click("tutor:text");
	p.frames(1);
	CHECK(p.drawn(drafted + "_")); // (typed onto its end: the draft shown, the cursor after it)
	for (size_t k = 0; k < drafted.size(); ++k) {
		p.ui->key(lab::Ui::KeyBackspace);
	}
	authoring::typed(p, "Slide the burner under the flask.");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
	CHECK(tutorial_of(p).at("steps").at(0).at("text") == "Slide the burner under the flask.");
	p.click("author:keep");
	p.frames(3);
	authoring::typed(p, "written");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	const std::vector<lab::exports::File> files = p.ui->take_authored();
	std::string catalogue;
	for (const lab::exports::File &f : files) {
		catalogue = f.name == "experiments.json" ? f.text : catalogue;
	}
	REQUIRE(!catalogue.empty());
	pupil::Pupil next;
	std::string why;
	REQUIRE_MESSAGE(next.ui->authored(catalogue, why, [&](const std::string &path) -> std::optional<std::string> {
		for (const lab::exports::File &f : files) {
			if (f.name == path) {
				return f.text;
			}
		}
		return std::nullopt;
	}),
			why);
	REQUIRE_MESSAGE(next.ui->choose("written", why), why);
	next.frames(2);
	CHECK(next.drawn("Slide the burner under the flask."));
}

TEST_CASE("text panels: test: a recorded tutorial passes strict, at a person's pace and free; with the burner sent from the bench it fails, saying why; an edit while it runs stops it (Stage 237)") {
	pupil::Pupil p;
	recorded(p);
	REQUIRE(authoring::on_screen(*p.ui, "author:test"));
	p.click("author:test");
	p.frames(1);
	CHECK(authoring::on_screen(*p.ui, "test:close"));
	std::string said = tested(p);
	CHECK_MESSAGE(said == "test: passed", said);
	CHECK(p.drawn("test: passed"));
	CHECK(p.drawn("strict: passed"));
	CHECK(p.drawn("person: passed"));
	CHECK(p.drawn("free: passed"));

	// the burner sent from the bench: its tutorial's gestures name a thing not there
	p.click("test:close");
	p.frames(1);
	p.drag("item:burner", "outbox");
	p.frames(3);
	p.click("author:test");
	said = tested(p);
	CHECK_MESSAGE(said.find("failed") != std::string::npos, said);
	CHECK(p.drawn("burner"));

	// the demo's whole tutorial as one's own: an edit while it is tested stops the run
	pupil::Pupil q;
	std::string why;
	const json catalogue = json::parse(pupil::read("data/experiments.json"));
	REQUIRE_MESSAGE(q.ui->authored(catalogue.dump(), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	REQUIRE_MESSAGE(q.ui->author("demo", why), why);
	q.frames(2);
	q.click("author:test");
	q.frames(2);
	CHECK(q.drawn("testing ..."));
	q.click("author:tutorial");
	q.frames(1);
	q.click("tutor:title");
	q.ui->key(lab::Ui::KeyText, 'X');
	q.ui->key(lab::Ui::KeyEnter); // (no frame between: the run cannot have ended)
	said = tested(q);
	CHECK_MESSAGE(said == "test: stopped: the file changed", said);
	CHECK(tutorial_of(q).at("title") == "X");
}

TEST_CASE("text panels: played at a person's pace (data/plays/text_panels.json): a tutorial recorded, its first step's text added to and its title typed over in the readout, tested and kept (Stage 237)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(authoring::inspector_catalogue(), why), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/text_panels.json"), play, why), why);
	std::map<std::string, json> at; // the tutorial at each mark's last frame
	std::map<std::string, std::string> said;
	std::vector<lab::exports::File> files;
	for (int i = 0; i < 6000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		if (play.mark() == "recorded" || play.mark() == "testing") {
			std::this_thread::sleep_for(std::chrono::milliseconds(20)); // (a thread's run given its time, as a person waits)
		}
		for (int k = 0; k < 600 && play.mark() == "tested" && p.ui->message().rfind("test:", 0) != 0; ++k) {
			p.ui->frame(1.0 / 60.0); // (a slow machine: the verdict waited for, a minute at most)
			std::this_thread::sleep_for(std::chrono::milliseconds(100));
		}
		if (!play.mark().empty()) {
			at[play.mark()] = tutorial_of(p);
			said[play.mark()] = p.ui->message();
		}
		for (lab::exports::File &f : p.ui->take_authored()) {
			files.push_back(std::move(f));
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not on the screen when its step came: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	REQUIRE(at["recorded"].is_object());
	const std::string drafted = at["recorded"].at("steps").at(0).at("text").get<std::string>();
	CHECK(at["text"].at("steps").at(0).at("text") == drafted + " Gently.");
	CHECK(at["title"].at("steps").at(0).at("title") == "Under");
	CHECK(gestures_and_conditions(at["title"]) == gestures_and_conditions(at["recorded"]));
	CHECK_MESSAGE(said["tested"] == "test: passed", said["tested"]);
	json kept;
	for (const lab::exports::File &f : files) {
		kept = f.name == "txt/tutorial.json" ? json::parse(f.text) : kept;
	}
	REQUIRE(kept.is_object());
	CHECK(kept.at("steps") == at["title"].at("steps"));
}
