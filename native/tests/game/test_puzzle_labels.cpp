// The puzzles' benches wear typed labels (GAME_SPEC §13.10, Stage 1245; the user's q1181, the playtest of 2026-12-24): a
// label says what a vessel holds or only names it, and never what is wanted; what is wanted is the goal's own label.
#include "lab/ui.hpp"
#include "puzzle_opened.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// (Stage 1508) a bench's labels from its text; VESSELS: the vessels that hold anything, liquid or solid (an empty one, or
// one of gas alone, is told by its own name: Puzzle's rule, beside Stage 1247's "an empty cup is not said to hold anything")
std::map<std::string, std::string> labels_from(const std::string &text, const std::string &bench, std::vector<std::string> *vessels = nullptr) {
	const auto ui = opened_puzzle(text, bench);
	ui->draw();
	if (vessels != nullptr) {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.kind == "vessel" && (v.liquid_ml > 0.0 || v.solid_ml > 0.0)) {
				vessels->push_back(v.id);
			}
		}
	}
	std::map<std::string, std::string> out;
	for (const lab::a11y::Element &e : ui->elements()) {
		if (e.name.rfind("label:", 0) == 0) {
			out[e.name] = e.value;
		}
	}
	return out;
}

// (Stage 1921) every puzzle of the catalogue, by its id: a list written here had 28 of 81, and two stages that each added
// one met in it
std::vector<std::string> benches() {
	std::vector<std::string> out;
	const nlohmann::json catalogue = nlohmann::json::parse(read("data/puzzles.json"));
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		const std::string bench = e.at("bench").get<std::string>(); // "puzzles/ID.json"
		REQUIRE(bench == "puzzles/" + e.at("id").get<std::string>() + ".json");
		out.push_back(e.at("id").get<std::string>());
	}
	REQUIRE(out.size() > 80);
	return out;
}

std::map<std::string, std::string> labels_of(const std::string &bench, std::vector<std::string> *vessels = nullptr) {
	return labels_from(read("data/puzzles/" + bench + ".json"), bench, vessels);
}

} // namespace

TEST_CASE("puzzle labels: puzzle 1's cups wear a marker and their goal, and no label says what is wanted but a goal's (Stage 1247)") {
	const auto l = labels_of("pour_apart");
	CHECK(l.at("label:acid:given") == "given label: \"hydrochloric acid, dyed\""); // (Stage 1687: the dyes named; Stage 1815: in everyday words)
	CHECK(l.at("label:layers:given") == "given label: \"dyed oil on dyed water\"");
	for (const auto &[cup, letter, what] : { std::tuple{ "cup_a", "A", "#1 0.7 g acid, no oil" }, std::tuple{ "cup_b", "B", "#2 45 g water, no oil, no acid" },
		     std::tuple{ "cup_c", "C", "#3 20 g oil, dry" } }) {
		CHECK(l.at(std::string("label:") + cup + ":marker") == std::string("marker: \"") + letter + "\"");
		CHECK(l.at(std::string("label:") + cup + ":goal") == std::string("goal, not met: \"") + what + "\"");
		CHECK(l.count(std::string("label:") + cup + ":given") == 0); // (an empty cup is not said to hold anything)
	}
}

TEST_CASE("puzzle labels: puzzle 2's cups say what they hold, and none says what it wants (Stage 1247)") {
	const auto l = labels_of("one_cup_short");
	CHECK(l.at("label:cup_a:given") == "given label: \"dyed water with baking soda\"");
	CHECK(l.at("label:cup_b:given") == "given label: \"oil with iodine\"");
	CHECK(l.at("label:cup_c:given") == "given label: \"hydrochloric acid, dyed\"");
	for (const auto &[name, value] : l) {
		CHECK_MESSAGE((name.find(":goal") != std::string::npos || value.find("want") == std::string::npos), name << " " << value);
	}
}

// (Stage 1508) the vessels of VESSELS that wear no label of their own in L
std::vector<std::string> unlabelled(const std::map<std::string, std::string> &l, const std::vector<std::string> &vessels) {
	std::vector<std::string> out;
	for (const std::string &v : vessels) {
		const auto own = l.lower_bound("label:" + v + ":");
		if (own == l.end() || own->first.rfind("label:" + v + ":", 0) != 0) {
			out.push_back(v);
		}
	}
	return out;
}

// (Stage 1921) the vessels of VESSELS whose every label is a goal's, which says what is wanted and not what is there
std::vector<std::string> goal_alone(const std::map<std::string, std::string> &l, const std::vector<std::string> &vessels) {
	std::vector<std::string> out;
	for (const std::string &v : vessels) {
		size_t all = 0, goals = 0;
		for (const auto &label : l) {
			all += label.first.rfind("label:" + v + ":", 0) == 0;
			goals += label.first.rfind("label:" + v + ":goal", 0) == 0;
		}
		if (all > 0 && goals == all) {
			out.push_back(v);
		}
	}
	return out;
}

TEST_CASE("puzzle labels: every puzzle bench opens, and each of its vessels that holds anything wears a label (Stage 1247, Stage 1508)") {
	// (Stage 1508) each vessel its own: a goal's label alone had passed the bench. A vessel that holds nothing (an empty
	// cup, a funnel with paper, a flask) is told by its name (Puzzle, ledger Q-23)
	for (const std::string &bench : benches()) {
		std::vector<std::string> vessels;
		const auto l = labels_of(bench, &vessels);
		CHECK_MESSAGE(!l.empty(), bench);
		CHECK_MESSAGE(!vessels.empty(), bench);
		for (const std::string &v : unlabelled(l, vessels)) {
			FAIL_CHECK(bench << ": " << v << " holds something and wears no label");
		}
		for (const std::string &v : goal_alone(l, vessels)) {
			FAIL_CHECK(bench << ": " << v << " holds something and wears a goal's label alone");
		}
	}
	// it fires: cloud's cloudy water, its labels taken off, is named
	nlohmann::json cloud = nlohmann::json::parse(read("data/puzzles/cloud.json"));
	for (nlohmann::json &item : cloud.at("items")) {
		if (item.value("id", "") == "cloudy") {
			item.erase("label");
			item.erase("labels");
		}
	}
	std::vector<std::string> vessels;
	const auto l = labels_from(cloud.dump(), "cloud", &vessels);
	CHECK(std::find(vessels.begin(), vessels.end(), "cloudy") != vessels.end());
	CHECK(unlabelled(l, vessels) == std::vector<std::string>{ "cloudy" });
	// (Stage 1921) and with a goal asked of it, whose label is then the only one it wears
	cloud.at("goals").at(0)["item"] = "cloudy";
	vessels.clear();
	const auto asked = labels_from(cloud.dump(), "cloud", &vessels);
	CHECK(unlabelled(asked, vessels).empty());
	CHECK(goal_alone(asked, vessels) == std::vector<std::string>{ "cloudy" });
}

// (Stage 1921) Stage 1815's rule of the cut reads a vessel's name alone; this one reads what its `labels` say. (The layout is one
// 1920 x 1080 plane scaled to the window, so what is whole here is whole at 1280 wide)
TEST_CASE("puzzle labels: at the opening view what a vessel is given to say is written whole (Stage 1921)") {
	size_t seen = 0;
	for (const std::string &bench : benches()) {
		const nlohmann::json j = nlohmann::json::parse(read("data/puzzles/" + bench + ".json"));
		std::map<std::string, int> wanted;
		for (const nlohmann::json &item : j.at("items")) {
			for (const nlohmann::json &l : item.value("labels", nlohmann::json::array())) {
				if (l.at("type") == "given") {
					std::string says = l.at("text").get<std::string>();
					std::erase(says, '*'); // (the mark of bold words)
					++wanted[says];
				}
			}
		}
		if (wanted.empty()) {
			continue;
		}
		const auto ui = opened_puzzle(read("data/puzzles/" + bench + ".json"), bench);
		const lab::DrawList &d = ui->draw();
		std::vector<std::string> lines;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				lines.push_back(std::string(&d.text[static_cast<size_t>(c.first)]));
				lines.back().erase(lines.back().find_last_not_of(' ') + 1); // (words before bold ones end in a space)
			}
		}
		std::map<std::string, int> drawn; // each text, and two or three that follow one another: a plate set in lines (Stage 1826)
		for (size_t k = 0; k < lines.size(); ++k) {
			std::string all = lines[k];
			++drawn[all];
			for (size_t more = k + 1; more < std::min(k + 3, lines.size()); ++more) {
				all += " " + lines[more];
				++drawn[all];
			}
		}
		for (const auto &[text, n] : wanted) {
			++seen;
			CHECK_MESSAGE(drawn[text] >= n, bench << ": \"" << text << "\" is written whole " << drawn[text] << " of " << n << " times");
		}
	}
	CHECK(seen > 80);
}

// (Stage 1921) the two things this stage put right, as a player sees them while working: every cup says what is in it, and a long label of the
// shelf keeps its words though labelled cups stand below it
TEST_CASE("puzzle labels: at a person's pace: a cup of Two questions, one answer carried out over the tubes and put down a square further keeps its label under it, and the shelf's long label stays whole all the way (Stage 1921)") {
	const auto ui = opened_puzzle(read("data/puzzles/two_dyes.json"), "two_dyes");
	const std::string dye = "second dye: red in acid, yellow in base", cup = "clear liquid";
	const auto drawn = [&](const std::string &text) {
		int n = 0;
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			n += c.type == lab::DrawCommand::Text && text == &d.text[static_cast<size_t>(c.first)];
		}
		return n;
	};
	const auto held = [&](float x, float y, bool down, int frames) {
		for (int k = 0; k < frames; ++k) {
			ui->pointer(x, y, down);
			ui->frame(1.0 / 60.0);
		}
	};
	const auto box = [&](const std::string &name) {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == name) {
				return e;
			}
		}
		FAIL("no " << name);
		return lab::a11y::Element{};
	};
	held(1000.0f, 130.0f, false, 60); // (over empty bench: a second's look)
	REQUIRE(drawn(cup) == 6);
	REQUIRE(drawn(dye) == 1);
	const lab::a11y::Element from = box("item:c6"), tube = box("item:t12"), fifth = box("item:c5");
	const float x = from.x + from.w / 2, y = from.y + from.h / 2, far = tube.x + tube.w / 2, to = x + (from.x - fifth.x) / 3.0f; // (out over the last tube; then down a square to the right of where it stood, the cups being three apart)
	held(x, y, false, 20);
	held(x, y, true, 6);
	for (const auto &[a, b] : { std::pair{ x, far }, std::pair{ far, to } }) { // (out and back, a second and a half each)
		for (int k = 1; k <= 90; ++k) {
			held(a + (b - a) * static_cast<float>(k) / 90.0f, y, true, 1);
			if (k % 10 == 0) {
				CHECK_MESSAGE(drawn(dye) == 1, "on the way from " << a << " to " << b << ", frame " << k);
			}
		}
	}
	held(to, y, true, 20);
	held(to, y, false, 30);
	held(1000.0f, 130.0f, false, 180); // (the pointer away: a vessel under it says more)
	const lab::a11y::Element now = box("item:c6"), label = box("label:c6:given");
	CHECK_MESSAGE(now.x > from.x + 20.0f, "the cup was not put down where it was carried: it stands at " << now.x << ", and stood at " << from.x);
	CHECK(drawn(cup) == 6);
	CHECK(drawn(dye) == 1);
	CHECK_MESSAGE((label.x < now.x + now.w && label.x + label.w > now.x && label.y + label.h > now.y + now.h), "the carried cup's label stands at " << label.x << "," << label.y << ", its cup at " << now.x << "," << now.y);
}

TEST_CASE("puzzle labels: no declared label on any puzzle bench says what is wanted (Stage 1292)") {
	for (const std::string &bench : benches()) {
		const nlohmann::json j = nlohmann::json::parse(read("data/puzzles/" + bench + ".json"));
		for (const nlohmann::json &item : j.at("items")) {
			for (const nlohmann::json &l : item.value("labels", nlohmann::json::array())) {
				const std::string text = l.at("text").get<std::string>();
				CHECK_MESSAGE(text.find("want") == std::string::npos, bench << ": " << text);
			}
		}
	}
}

TEST_CASE("puzzle labels: the later benches say what their vessels hold, the pink salt why it is pink (Stage 1292)") {
	const auto swap = labels_of("swap");
	CHECK(swap.at("label:salt_in_acid:marker") == "marker: \"A\"");
	CHECK(swap.at("label:salt_in_acid:given") == "given label: \"salt in acid\"");
	CHECK(swap.at("label:flask_b:marker") == "marker: \"B\"");
	const auto pink = labels_of("pink_saved");
	CHECK(pink.at("label:powder:given") == "given label: \"pink rock salt, chalk and saltpetre\"");
	CHECK(pink.at("label:powder:given:2") == "given label: \"pink: salt with a trace of iron oxide\"");
	const auto wait = labels_of("wait_pour");
	CHECK(wait.count("label:empty:given") == 0);
}
