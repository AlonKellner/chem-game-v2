// The tutorial's texts and "test" in the author mode (Stage 237, GAME_SPEC §13.11; §18 D19; the redesign's T-ED-4):
// a tutorial's title, each step's part, title, text and why, and each check's text typed in the readout; steps moved
// and taken out; nothing but text and order moves. "test" says what verify says of the same files.
#include "authoring.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <string>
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
