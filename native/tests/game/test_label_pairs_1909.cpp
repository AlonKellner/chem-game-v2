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

// (Stage 1949) the puzzles that ask which is which of three: each thing's rectangle, the rectangles' names, and what every thing's own label says
struct Three {
	std::string puzzle;
	std::map<std::string, std::string> in;
	std::vector<std::string> names;
	std::string says;
	bool whole_too; // (held to at the whole room's view as well: there "dyed water" and "caustic soda" are cut, as most benches' labels are)
};
const std::vector<Three> THREES = {
	{ "pinch_of_each", { { "jar_1", "place_nitre" }, { "jar_2", "place_chalk" }, { "jar_3", "place_salt" } }, { "table salt", "saltpetre", "chalk" }, "powder", true },
	{ "sooner_or_later", { { "cup_1", "place_zinc" }, { "cup_2", "place_magnesium" }, { "cup_3", "place_aluminium" } }, { "aluminium", "zinc", "magnesium" }, "dyed water", false },
	{ "other_half", { { "cup_1", "place_sulfate" }, { "cup_2", "place_soda" }, { "cup_3", "place_salt" } }, { "washing soda", "sodium sulfate", "table salt" }, "a salt in water", false }, // (Stage 1986)
};

nlohmann::json bench_of(const std::string &puzzle, const std::map<std::string, std::string> &in) {
	nlohmann::json b = nlohmann::json::parse(pupil::read("data/puzzles/" + puzzle + ".json"));
	const auto at = [&](const std::string &id) -> nlohmann::json & {
		for (nlohmann::json &i : b["items"]) {
			if (i["id"] == id) {
				return i;
			}
		}
		FAIL("no " << id);
		return b;
	};
	for (const auto &[jar, place] : in) {
		const nlohmann::json r = at(place); // (a jar or a cup is 2 squares wide and 6 high: in the middle, on the rectangle's floor)
		at(jar)["at"] = { r["at"][0].get<int>() + (r["size"][0].get<int>() - 2) / 2, r["at"][1].get<int>() + r["size"][1].get<int>() - 6 };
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
void read_down(lab::Ui &ui, const std::map<std::string, std::string> &in) {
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
	for (const auto &[jar, place] : in) {
		const lab::a11y::Element name = at(place), powder = at(jar);
		const float mid = powder.x + powder.w / 2; // (either may be moved a little, clear of a line beside it)
		CHECK_MESSAGE((mid > name.x && mid < name.x + name.w), place);
		CHECK_MESSAGE(powder.y > name.y + name.h, place);
	}
}

} // namespace

TEST_CASE("label pairs: each jar in its rectangle, the jar's name and the rectangle's stand whole beside one another, at either view (Stage 1909)") {
	for (const Three &three : THREES) {
		CAPTURE(three.puzzle);
		auto ui = opened(bench_of(three.puzzle, three.in));
		for (const bool whole : { false, true }) {
			if (whole && !three.whole_too) {
				continue;
			}
			if (whole) {
				ui->whole_view();
				for (int k = 0; k < 120; ++k) {
					ui->frame(1.0 / 60.0);
				}
			}
			const std::map<std::string, int> said = drawn(*ui);
			CAPTURE(whole);
			for (const std::string &name : three.names) {
				CHECK_MESSAGE(said.count(name) == 1, name);
			}
			CHECK(said.count(three.says) == 1);
			CHECK((said.count(three.says) == 0 || said.at(three.says) == 3));
			for (const auto &[text, n] : said) {
				CHECK_MESSAGE(text.find("...") == std::string::npos, text);
			}
			apart(*ui);
			if (!whole) { // (the whole view is small: there a jar's may stand at the side)
				read_down(*ui, three.in);
			}
		}
	}
}

TEST_CASE("label pairs: at a person's pace: three jars carried into their rectangles and put down leave every name whole (Stage 1909)") {
	for (const Three &three : THREES) {
		CAPTURE(three.puzzle);
		auto ui = opened(bench_of(three.puzzle, {}));
		const auto held = [&](float px, float py, bool down, int frames) {
			for (int k = 0; k < frames; ++k) {
				ui->pointer(px, py, down);
				ui->frame(1.0 / 60.0);
			}
		};
		for (const auto &[jar, place] : three.in) {
			float x = 0.0f, y = 0.0f, to_x = 0.0f, to_y = 0.0f;
			REQUIRE(ui->locate("item:" + jar, x, y));
			REQUIRE(ui->locate("item:" + place, to_x, to_y));
			for (const lab::a11y::Element &e : ui->elements()) {
				if (e.name == "item:" + place) {
					to_y = e.y + e.h - 2.0f; // (to its foot)
				}
			}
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
		for (const std::string &name : three.names) {
			CHECK_MESSAGE(said.count(name) == 1, name);
		}
		CHECK((said.count(three.says) == 1 && said.at(three.says) == 3));
		CHECK(said.count("table...") == 0);
		apart(*ui);
		read_down(*ui, three.in);
	}
}
