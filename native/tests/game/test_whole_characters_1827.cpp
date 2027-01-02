// Every text the screen draws is whole characters (GAME_SPEC §18 TX2; Stage 1827, the user's log of 2027-01-01: 871 times
// "Unicode parsing error: Byte 2e is not a correct continuation byte after c2": a text cut by bytes inside a °, and a "."
// put after it). Swept over every puzzle's and every lesson's bench: opened, each thing hovered, its details asked, chosen,
// held, put in storage, and every panel open.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <filesystem>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

constexpr float HOVER_LAYERS_DX = 60.0f; // (the layers' column: 60 px right of the wide mL column's middle)

struct Sweep {
	std::set<std::string> cut; // what is cut, each once: where it was met and the text
	size_t texts = 0;
	std::string bench;
	std::unique_ptr<lab::Ui> ui;

	void look(const std::string &doing) {
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text) {
				continue;
			}
			const std::string s(&d.text[static_cast<size_t>(c.first)]);
			++texts;
			if (lab::typeset::decode(s).find(U'\uFFFD') != std::u32string::npos) {
				cut.insert(bench + ", " + doing + ": \"" + s + "\"");
			}
		}
	}
	void frames(int n, const std::string &doing) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
		}
		look(doing);
	}
	void rest(float x, float y, const std::string &doing) {
		for (int k = 0; k < 40; ++k) {
			ui->pointer(x, y, false);
			ui->frame(1.0 / 60.0);
			ui->draw(); // (the cards open as they are drawn)
		}
		look(doing);
	}
	void click(float x, float y, int mods) {
		ui->pointer(x, y, false, mods);
		ui->pointer(x, y, true, mods);
		ui->pointer(x, y, false, mods);
	}
	void over(const std::string &name, const std::string &text) {
		bench = name;
		std::string why;
		ui = lab::Ui::open(text, why);
		if (ui == nullptr) { // (a scene of the optics alone is no bench)
			return;
		}
		ui->frame(1.0 / 60.0);
		look("opened");
		ui->whole_view();
		for (const bool facts : { false, true }) {
			ui->set_card_facts(facts);
			for (const lab::ItemView &v : ui->lab().view().items) {
				float x = 0.0f, y = 0.0f;
				if (!ui->locate("item:" + v.id, x, y)) {
					continue;
				}
				ui->pointer(x, y, false);
				frames(20, "hovered " + v.id);
				if (facts) {
					continue;
				}
				click(x, y, lab::Ui::ModRight);
				frames(12, "details of " + v.id);
				ui->key(lab::Ui::KeyEscape);
				ui->pointer(x, y, false);
				ui->pointer(x, y, true); // held
				ui->pointer(x + 30.0f, y - 30.0f, true);
				frames(3, "held " + v.id);
				ui->pointer(x, y, true);
				ui->pointer(x, y, false);
				frames(3, "chosen " + v.id);
				ui->key(lab::Ui::KeyEscape);
				ui->pointer(5.0f, 5.0f, false);
				ui->frame(1.0 / 60.0);
			}
		}
		ui->set_card_facts(false);
		for (const lab::ItemView &v : ui->lab().view().items) { // the two cards of parts, each after the pointer's rest: a title's, a layer's
			float x = 0.0f, y = 0.0f;
			if (ui->locate("vessel-title:" + v.id, x, y)) {
				rest(x, y, "rested on the title of " + v.id);
			}
			if (ui->locate("item:" + v.id, x, y)) {
				rest(x, y, "rested on " + v.id);
			}
			float foot = 0.0f, top = 0.0f;
			if (ui->locate("card-bar:" + v.id + "@0", x, foot) && ui->locate("card-bar:" + v.id + "@1", x, top)) {
				rest(x + HOVER_LAYERS_DX, foot - 0.5f * (foot - top), "rested on the layers of " + v.id);
			}
			rest(5.0f, 5.0f, "left " + v.id);
		}
		std::vector<std::string> panels;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name.rfind("booknote:", 0) == 0 || e.name.rfind("goal", 0) == 0) {
				panels.push_back(e.name);
			}
		}
		for (const std::string &p : panels) {
			if (float x = 0.0f, y = 0.0f; ui->locate(p, x, y)) {
				ui->pointer(x, y, false);
				frames(25, "pointed at " + p);
			}
			ui->press(p);
			frames(25, "pressed " + p);
			ui->press(p);
			ui->frame(1.0 / 60.0);
		}
		for (const lab::ItemView &v : ui->lab().view().items) { // put in storage, as the hand's stow does
			std::string no;
			ui->lab().command(nlohmann::json{ { "do", "stow" }, { "item", v.id } }.dump(), no);
		}
		frames(3, "all in storage");
		for (const std::string &p : panels) {
			if (p.find("storage") != std::string::npos) {
				ui->press(p);
				frames(25, "storage open");
			}
		}
	}
	void told() const {
		for (const std::string &s : cut) {
			CHECK_MESSAGE(false, "cut inside a character: " << s);
		}
		CHECK(texts > 1000);
	}
};

std::vector<std::string> benches(const std::string &folder) {
	std::vector<std::string> out;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/" + folder)) {
		if (f.path().extension() == ".json") {
			out.push_back(folder + "/" + f.path().filename().string());
		}
	}
	std::sort(out.begin(), out.end());
	return out;
}

// every `of`th bench of a folder from `part` on: the parts run beside each other
void sweep(const std::string &folder, size_t part, size_t of) {
	Sweep s;
	const std::vector<std::string> all = benches(folder);
	for (size_t k = part; k < all.size(); k += of) {
		s.over(all[k], pupil::read(all[k]));
	}
	s.told();
}

} // namespace

TEST_CASE("whole characters: the clock's menu left open while a puzzle whose goal's name is not all ASCII is played by its solution: the newest notice at its foot is never cut inside a character (Stage 1827, TX2)") {
	const nlohmann::json all = nlohmann::json::parse(pupil::read("native/tests/data/puzzle_solutions.json")).at("solutions");
	const auto file = [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); };
	size_t played = 0, met = 0;
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		const std::string id = e.at("id").get<std::string>();
		const nlohmann::json bench = nlohmann::json::parse(pupil::read("data/" + e.at("bench").get<std::string>()));
		const nlohmann::json goals = bench.value("goals", nlohmann::json::array());
		if (!all.contains(id) || std::none_of(goals.begin(), goals.end(), [](const nlohmann::json &g) {
				const std::string n = g.value("name", "");
				return std::any_of(n.begin(), n.end(), [](char c) { return static_cast<unsigned char>(c) >= 0x80; });
			})) {
			continue;
		}
		Sweep s;
		s.bench = id;
		std::string why;
		s.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(s.ui != nullptr, why);
		REQUIRE_MESSAGE(s.ui->puzzles(pupil::read("data/puzzles.json"), why, file), why);
		REQUIRE_MESSAGE(s.ui->choose(id, why), why);
		s.ui->frame(1.0 / 60.0);
		s.ui->press("booknote:clock");
		const nlohmann::json steps = all.at(id).is_object() ? all.at(id).at("ways").begin().value() : all.at(id);
		for (nlohmann::json step : steps) {
			if (!step.contains("do")) {
				continue;
			}
			step.erase("optional");
			std::string no;
			s.ui->lab().command(step.dump(), no);
			for (int k = 0; k < 25; ++k) {
				s.frames(1, "played with the clock's menu open");
			}
		}
		++played;
		for (const lab::Goal &g : s.ui->lab().view().goals) {
			met += g.met ? 1 : 0;
		}
		s.told();
	}
	CHECK(played >= 2); // (2027-01-01: water_three_ways, where the user met it, and cold_without_ice)
	CHECK(met >= 3);
}

TEST_CASE("whole characters: a replay's next step and what it differs by are cut at a character, wherever a degree sign falls at the cut (Stage 1882, TX2)") {
	Sweep s;
	s.bench = "a replay's bar";
	std::string why;
	s.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(s.ui != nullptr, why);
	s.ui->set_replaying(true); // (its bar is drawn only then)
	const auto drawn = [&](const std::string &start) {
		const lab::DrawList &d = s.ui->draw();
		return std::any_of(d.commands.begin(), d.commands.end(), [&](const lab::DrawCommand &c) { return c.type == lab::DrawCommand::Text && std::string(&d.text[static_cast<size_t>(c.first)]).rfind(start, 0) == 0; });
	};
	for (const size_t before : { 38, 39, 40, 88, 89, 90 }) {
		const std::string words = std::string(before, 'a') + "\u00b0C, and on";
		lab::Ui::ReplayBar b;
		b.frames = 100;
		b.title = "a play";
		b.next = words;
		s.ui->set_replay_bar(b);
		s.frames(1, "the next step's words, " + std::to_string(before));
		CHECK(drawn("next: aaa"));
		b.difference = words;
		s.ui->set_replay_bar(b);
		s.frames(1, "what it differs by, " + std::to_string(before));
		CHECK(drawn("the replay stopped: it differs from its record (aaa"));
	}
	CHECK(s.texts > 12);
	for (const std::string &c : s.cut) {
		CHECK_MESSAGE(false, "cut inside a character: " << c);
	}
}

TEST_CASE("whole characters: no text of any puzzle's bench is cut inside a character: opened, hovered, asked, held, stored, its panels open, part 1 of 4 (Stage 1827, TX2)") { sweep("data/puzzles", 0, 4); }
TEST_CASE("whole characters: no text of any puzzle's bench is cut inside a character: opened, hovered, asked, held, stored, its panels open, part 2 of 4 (Stage 1827, TX2)") { sweep("data/puzzles", 1, 4); }
TEST_CASE("whole characters: no text of any puzzle's bench is cut inside a character: opened, hovered, asked, held, stored, its panels open, part 3 of 4 (Stage 1827, TX2)") { sweep("data/puzzles", 2, 4); }
TEST_CASE("whole characters: no text of any puzzle's bench is cut inside a character: opened, hovered, asked, held, stored, its panels open, part 4 of 4 (Stage 1827, TX2)") { sweep("data/puzzles", 3, 4); }
TEST_CASE("whole characters: no text of any lesson's bench is cut inside a character, part 1 of 4 (Stage 1827, TX2)") { sweep("data/benches", 0, 4); }
TEST_CASE("whole characters: no text of any lesson's bench is cut inside a character, part 2 of 4 (Stage 1827, TX2)") { sweep("data/benches", 1, 4); }
TEST_CASE("whole characters: no text of any lesson's bench is cut inside a character, part 3 of 4 (Stage 1827, TX2)") { sweep("data/benches", 2, 4); }
TEST_CASE("whole characters: no text of any lesson's bench is cut inside a character, part 4 of 4 (Stage 1827, TX2)") { sweep("data/benches", 3, 4); }
