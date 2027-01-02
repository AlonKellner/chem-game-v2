// (Stage 1909, docs/TDD_1909_TWO_AT_ONE_FOOT.md; GAME_SPEC §13.5) two things at one foot (a jar in its rectangle, a funnel on its flask):
// their labels stand side by side, each whole where there is room, and never one on the other.
#include "lab/a11y.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

nlohmann::json pinch(const std::map<std::string, std::string> &in) {
	nlohmann::json b = nlohmann::json::parse(pupil::read("data/puzzles/pinch_of_each.json"));
	const auto at = [&](const std::string &id) -> nlohmann::json & {
		for (nlohmann::json &i : b["items"]) {
			if (i["id"] == id) {
				return i["at"];
			}
		}
		FAIL("no " << id);
		return b;
	};
	for (const auto &[jar, place] : in) {
		const nlohmann::json p = at(place);
		at(jar) = { p[0].get<int>() + 3, p[1].get<int>() + 1 };
	}
	return b;
}

std::unique_ptr<lab::Ui> opened(const nlohmann::json &b) {
	std::string why;
	auto ui = lab::Ui::open(b.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int k = 0; k < 120; ++k) {
		ui->frame(1.0 / 60.0);
	}
	return ui;
}

// how many times each whole text is drawn
std::map<std::string, int> drawn(lab::Ui &ui) {
	std::map<std::string, int> out;
	const auto &d = ui.draw();
	for (const auto &c : d.commands) {
		if (c.type == lab::DrawCommand::Text) {
			++out[&d.text[c.first]];
		}
	}
	return out;
}

// no label of the bench stands on another
void apart(lab::Ui &ui) {
	std::vector<lab::a11y::Element> labels;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("label:", 0) == 0 && !e.label.empty()) {
			labels.push_back(e);
		}
	}
	CHECK(labels.size() >= 6);
	for (size_t i = 0; i < labels.size(); ++i) {
		for (size_t j = i + 1; j < labels.size(); ++j) {
			const lab::a11y::Element &a = labels[i], &b = labels[j];
			CHECK_MESSAGE((a.x + a.w <= b.x + 0.5f || b.x + b.w <= a.x + 0.5f || a.y + a.h <= b.y + 0.5f || b.y + b.h <= a.y + 0.5f), a.name << " on " << b.name);
		}
	}
}

// under each rectangle: its name, and under that its jar's
void read_down(lab::Ui &ui) {
	const std::vector<lab::a11y::Element> all = ui.elements();
	const auto at = [&](const std::string &item) {
		for (const lab::a11y::Element &e : all) {
			if (e.name.rfind("label:" + item + ":given", 0) == 0) {
				return e;
			}
		}
		FAIL("no label of " << item);
		return lab::a11y::Element{};
	};
	for (const auto &[jar, place] : std::map<std::string, std::string>{ { "jar_1", "place_nitre" }, { "jar_2", "place_chalk" }, { "jar_3", "place_salt" } }) {
		const lab::a11y::Element name = at(place), powder = at(jar);
		const float mid = powder.x + powder.w / 2; // (either may be moved a little, clear of a line beside it)
		CHECK_MESSAGE((mid > name.x && mid < name.x + name.w), place);
		CHECK_MESSAGE(powder.y > name.y + name.h, place);
	}
}

} // namespace

TEST_CASE("label pairs: each jar in its rectangle, the jar's name and the rectangle's stand whole beside one another, at either view (Stage 1909)") {
	auto ui = opened(pinch({ { "jar_3", "place_salt" }, { "jar_1", "place_nitre" }, { "jar_2", "place_chalk" } }));
	for (const bool whole : { false, true }) {
		if (whole) {
			ui->whole_view();
			for (int k = 0; k < 120; ++k) {
				ui->frame(1.0 / 60.0);
			}
		}
		const std::map<std::string, int> said = drawn(*ui);
		CAPTURE(whole);
		for (const char *name : { "table salt", "saltpetre", "chalk" }) {
			CHECK_MESSAGE(said.count(name) == 1, name);
		}
		CHECK(said.count("powder") == 1);
		CHECK((said.count("powder") == 0 || said.at("powder") == 3));
		for (const auto &[text, n] : said) {
			CHECK_MESSAGE(text.find("...") == std::string::npos, text);
		}
		apart(*ui);
		if (!whole) { // (the whole view is small: there a jar's may stand at the side)
			read_down(*ui);
		}
	}
}

TEST_CASE("label pairs: at a person's pace: three jars carried into their rectangles and put down leave every name whole (Stage 1909)") {
	auto ui = opened(pinch({}));
	const auto held = [&](float px, float py, bool down, int frames) {
		for (int k = 0; k < frames; ++k) {
			ui->pointer(px, py, down);
			ui->frame(1.0 / 60.0);
		}
	};
	for (const auto &[jar, place] : std::map<std::string, std::string>{ { "jar_1", "place_nitre" }, { "jar_2", "place_chalk" }, { "jar_3", "place_salt" } }) {
		float x = 0.0f, y = 0.0f, to_x = 0.0f, to_y = 0.0f;
		REQUIRE(ui->locate("item:" + jar, x, y));
		REQUIRE(ui->locate("item:" + place, to_x, to_y));
		float salt = 0.0f, nitre = 0.0f, same = 0.0f;
		REQUIRE(ui->locate("item:place_salt", salt, same));
		REQUIRE(ui->locate("item:place_nitre", nitre, same));
		to_y += 3.0f * (nitre - salt) / 9.0f; // (to its foot, three squares under its middle; the two rectangles are nine apart)
		held(x, y, false, 20);
		held(x, y, true, 6);
		for (int k = 1; k <= 60; ++k) { // (a second on the way)
			const float t = static_cast<float>(k) / 60.0f;
			held(x + (to_x - x) * t, y + (to_y - y) * t, true, 1);
		}
		held(to_x, to_y, true, 20);
		held(to_x, to_y, false, 30);
	}
	held(1000.0f, 130.0f, false, 180); // (the pointer away: a plate under it says its whole line)
	REQUIRE(ui->lab().view().solved);
	const std::map<std::string, int> said = drawn(*ui);
	for (const char *name : { "table salt", "saltpetre", "chalk" }) {
		CHECK_MESSAGE(said.count(name) == 1, name);
	}
	CHECK((said.count("powder") == 1 && said.at("powder") == 3));
	CHECK(said.count("table...") == 0);
	apart(*ui);
	read_down(*ui);
}

// (Stage 1940, owed since Stage 1909) a tap is over what stands under it, and its sink is about it
TEST_CASE("label pairs: a cup of salt under a tap keeps its name whole (Stage 1940)") {
	nlohmann::json b = nlohmann::json::parse(pupil::read("data/puzzles/too_much_salt.json"));
	bool found = false;
	for (nlohmann::json &i : b["items"]) {
		if (i["id"] == "salt") {
			i["at"] = { 18, 23 };
			found = true;
		}
	}
	REQUIRE(found);
	auto ui = opened(b);
	const std::map<std::string, int> said = drawn(*ui);
	CHECK(said.count("table salt") == 1);
	for (const auto &[text, n] : said) {
		CHECK_MESSAGE(text.find("...") == std::string::npos, text);
	}
}
