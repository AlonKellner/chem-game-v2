// (Stage 1957, docs/TDD_1957_GEAR_ALWAYS.md; the user, 2027-01-02: "I heated a beaker and wanted to put on safety gear, but I couldn't.
// Putting on safety gear should always be available. Hovering or clicking the danger warning should point toward the safety gear.")
// Every piece can be worn on every bench; what a bench asks stands as it was. Rules set before the code was run.
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;
const std::vector<std::string> PIECES{ "goggles", "lab_coat", "gloves", "gas_mask" };

// a beaker of water at 90 C on a bench that puts out no gear
std::string hot_bench() {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "label": "the cup", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "celsius": 90,
		"contents": {"water": {"g": 100}}}]})";
}
std::unique_ptr<lab::Ui> opened(const std::string &file) {
	std::string why;
	auto ui = lab::Ui::open(file, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}
bool worn(const lab::Lab &l, const std::string &piece) {
	const std::vector<std::string> w = l.view().worn;
	return std::find(w.begin(), w.end(), piece) != w.end();
}
std::string told(lab::Ui &ui, const std::string &name) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == name) {
			return e.value;
		}
	}
	return "(none)";
}
// the red line to the gear as drawn now: how strongly, 0 to 255, and where its far end is
struct Way {
	int strength = 0;
	float x = 0.0f, y = 0.0f;
};
// the pointer at a person's pace, a frame at a time; the most the line's strength changed between two of them
struct Hand {
	explicit Hand(lab::Ui &of) : ui(of) {}
	lab::Ui &ui;
	float x = 960.0f, y = 900.0f;
	int jump = 0, was = 0;
	Way way;
	void frame() {
		ui.frame(1.0 / 60.0);
		const lab::DrawList &d = ui.draw();
		way = Way{};
		float gx = 0.0f, gy = 0.0f;
		REQUIRE(ui.locate("gear:gloves", gx, gy));
		for (const lab::DrawCommand &c : d.commands) {
			// (its last stretch lies over the pill: a card drawn after it over where it ends hides it, as the pill's own did)
			if (c.type == lab::DrawCommand::Rect && (c.color & 0xffu) > 200 && c.w > 100.0f && c.x < way.x && way.x < c.x + c.w && c.y < way.y && way.y < c.y + c.h) {
				way = Way{};
			}
			if (c.type == lab::DrawCommand::Line && (c.color & 0xffu) > 0 && std::fabs(c.w - (gx - 14.0f)) < 1.0f && std::fabs(c.h - gy) < 1.0f) {
				way = Way{ std::max(way.strength, static_cast<int>(c.color & 0xffu)), c.w, c.h };
			}
		}
		jump = std::max(jump, std::abs(way.strength - was));
		was = way.strength;
	}
	void rest(double seconds) {
		for (int f = 0; f < static_cast<int>(60.0 * seconds); ++f) {
			frame();
		}
	}
	void reach(const std::string &name) {
		float tx = 0.0f, ty = 0.0f;
		REQUIRE_MESSAGE(ui.locate(name, tx, ty), name);
		const float x0 = x, y0 = y;
		for (int f = 1; f <= 24; ++f) {
			const float t = static_cast<float>(f) / 24.0f;
			ui.pointer(x = x0 + (tx - x0) * t, y = y0 + (ty - y0) * t, false, 0);
			frame();
		}
	}
	void press() {
		ui.pointer(x, y, true, 0);
		rest(0.1);
		ui.pointer(x, y, false, 0);
		rest(0.1);
	}
};

} // namespace

TEST_CASE("gear always: on every bench of the game all four pieces are put on and taken off, and what the bench asks stands (Stage 1957)") {
	int benches = 0;
	for (const char *dir : { "/data/puzzles", "/data/benches" }) {
		for (const auto &entry : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + dir)) {
			if (entry.path().extension() != ".json") {
				continue;
			}
			const std::string name = std::string(dir).substr(1) + "/" + entry.path().filename().string();
			const std::string text = pupil::read(name);
			if (text.find("\"chem-bench/") == std::string::npos) {
				continue;
			}
			INFO(name);
			std::string why;
			auto l = lab::Lab::open(text, why);
			REQUIRE_MESSAGE(l != nullptr, why);
			const std::vector<std::string> asked = l->view().gear;
			for (const std::string &piece : PIECES) {
				if (worn(*l, piece)) { // (a bench that opens with it on)
					continue;
				}
				CHECK_MESSAGE(l->command(json{ { "do", "wear" }, { "gear", piece } }.dump(), why), why);
			}
			CHECK(l->view().worn.size() == 4);
			for (const std::string &piece : PIECES) {
				CHECK_MESSAGE(l->command(json{ { "do", "take_off" }, { "gear", piece } }.dump(), why), why);
			}
			CHECK(l->view().worn.empty());
			CHECK(l->view().gear == asked);
			++benches;
		}
	}
	MESSAGE(benches << " benches");
	CHECK(benches > 150);
}

TEST_CASE("gear always: in a lab saved on a bench that puts out none, the gloves go on, and stay on when it is saved and loaded again (Stage 1957)") {
	auto ui = opened(hot_bench());
	const std::string saved = ui->lab().save();
	CHECK(saved.find("\"gear\"") == std::string::npos); // (as every save made before)
	std::string why;
	auto l = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "wear", "gear": "gloves"})", why), why);
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(worn(*again, "gloves"));
	CHECK(again->command(R"({"do": "take_off", "gear": "gloves"})", why));
}

TEST_CASE("gear always: where a bench asks no gear, a hot thing lifted in gloves is not said to burn bare hands, burns none, and asks nothing; bare it does (Stage 1957)") {
	for (const bool gloves : { true, false }) {
		INFO(gloves);
		std::string why;
		auto l = lab::Lab::open(hot_bench(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		if (gloves) {
			REQUIRE_MESSAGE(l->command(R"({"do": "wear", "gear": "gloves"})", why), why);
		}
		REQUIRE_MESSAGE(l->command(R"({"do": "lift", "item": "cup"})", why), why);
		REQUIRE_MESSAGE(l->advance(180, why), why);
		CHECK((l->view().hands == 1.0) == gloves);
		CHECK(l->view().caution == 1.0);
		CHECK((l->view().person_said.find("burns your bare hands") == std::string::npos) == gloves);
	}
}

TEST_CASE("gear always: pointed at, the red warning rings the gloves and points a line at them, a little each frame; away it goes; nothing is put on (Stage 1957)") {
	auto ui = opened(hot_bench());
	Hand hand(*ui);
	hand.rest(0.3);
	hand.reach("item:cup");
	hand.rest(1.0);
	CHECK(hand.way.strength == 0); // (the beaker pointed at: the warning is said, and points at nothing yet)
	CHECK(told(*ui, "gear:gloves") == "not worn");
	hand.reach("warning:cup");
	hand.rest(1.0);
	CHECK(hand.way.strength > 240);
	CHECK(told(*ui, "gear:gloves") == "not worn, it stops what the warning says");
	CHECK(told(*ui, "gear:goggles") == "not worn"); // (the gloves alone stop heat)
	float gx = 0.0f, gy = 0.0f;
	REQUIRE(ui->locate("gear:gloves", gx, gy));
	CHECK(gx - hand.way.x < 20.0f); // (it ends beside the gloves themselves, not under the column they share with the mask)
	CHECK(std::fabs(hand.way.y - gy) < 2.0f);
	hand.rest(3.0);
	CHECK(hand.way.strength > 240); // (it stands while the pointer is there)
	hand.reach("safety:room");
	hand.rest(2.0);
	CHECK(hand.way.strength == 0);
	CHECK(hand.jump < 40); // (0.4 s at 60 frames, smoothed: 16 a frame at most)
	CHECK(ui->lab().view().worn.empty());
}

TEST_CASE("gear always: a click on the warning keeps it and its line four seconds with the pointer gone, puts nothing on and lifts nothing (Stage 1957)") {
	auto ui = opened(hot_bench());
	Hand hand(*ui);
	hand.rest(0.3);
	hand.reach("item:cup");
	hand.rest(1.0);
	hand.reach("warning:cup");
	hand.press();
	CHECK(ui->lab().view().worn.empty());
	CHECK_FALSE(ui->lab().view().items.front().in_hand);
	hand.reach("safety:room");
	hand.rest(2.0);
	CHECK(hand.way.strength > 240);
	float x = 0.0f, y = 0.0f;
	CHECK(ui->locate("warning:cup", x, y)); // (and what it starts from stands)
	hand.rest(4.0);
	CHECK(hand.way.strength == 0);
	CHECK(hand.jump < 40);
}

TEST_CASE("gear always: in a zoomed view the mouse outline's settings is pressed where it is drawn, as the warning is (Stage 1957)") {
	auto ui = opened(pupil::read("data/benches/lab.json"));
	std::string why;
	const auto of = [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); };
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, of), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::puzzles_from_one(), why, of), why);
	ui->frame(1.0 / 60.0);
	REQUIRE_MESSAGE(ui->choose("white_and_white", why), why); // (a puzzle opens fitted to its bench)
	Hand hand(*ui);
	hand.rest(1.0);
	hand.reach("item:cup");
	hand.rest(1.5);
	hand.reach("hand:settings");
	hand.press();
	hand.rest(0.5);
	for (const lab::ItemView &v : ui->lab().view().items) {
		CHECK_FALSE(v.in_hand); // (missed, the press goes through to what stands behind it)
	}
	float x = 0.0f, y = 0.0f;
	CHECK(ui->locate("readout:rows", x, y));
}

TEST_CASE("gear always: White, and white: the cup heated, its warning pointed at, the gloves put on, the cup lifted, and the hands' bar stands (Stage 1957; the user, 2027-01-02)") {
	auto ui = opened(pupil::read("data/puzzles/white_and_white.json"));
	std::string why;
	for (const char *c : { R"({"do": "heat", "burner": "burner", "vessel": "cloudy"})", R"({"do": "valve", "burner": "burner", "to": 0.3})",
				 R"({"do": "wait_until", "item": "cloudy", "above_c": 85, "timeout": 900})", R"({"do": "valve", "burner": "burner", "to": 0})", R"({"do": "unheat", "burner": "burner"})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), c << ": " << why);
	}
	Hand hand(*ui);
	hand.rest(1.0);
	hand.reach("item:cloudy");
	hand.rest(1.0);
	hand.reach("warning:cloudy");
	hand.rest(0.8);
	CHECK(hand.way.strength > 240);
	hand.reach("gear:gloves");
	hand.press();
	REQUIRE(worn(ui->lab(), "gloves"));
	hand.rest(2.0);
	CHECK(hand.way.strength == 0);
	hand.reach("item:cloudy");
	hand.rest(1.0);
	float x = 0.0f, y = 0.0f;
	CHECK(ui->locate("warning:cloudy", x, y)); // (Stage 1952; the user, 2027-01-02: with the gloves on it is said "only ... on focus", and points at nothing)
	CHECK(hand.way.strength == 0);
	hand.reach("item:cup");
	hand.rest(1.0);
	CHECK_FALSE(ui->locate("warning:cloudy", x, y));
	hand.reach("item:cloudy");
	hand.rest(1.0);
	hand.press();
	hand.rest(3.0);
	bool held = false;
	for (const lab::ItemView &v : ui->lab().view().items) {
		held = held || (v.id == "cloudy" && v.in_hand);
	}
	CHECK(held);
	CHECK(ui->lab().view().hands == 1.0);
}

TEST_CASE("gear always: the red warning stays under the pointer that came to it, though its beaker settles back, and is clicked there; left, it goes back a little each frame (Stage 1957)") {
	auto ui = opened(pupil::read("data/puzzles/carry_safely.json"));
	Hand hand(*ui);
	hand.reach("item:hot");
	hand.rest(1.0);
	hand.reach("warning:hot");
	const float at = hand.y;
	float x = 0.0f, y = 0.0f, last = 0.0f;
	REQUIRE(ui->locate("warning:hot", x, last));
	for (int k = 0; k < 15; ++k) {
		hand.rest(0.1);
		REQUIRE(ui->locate("warning:hot", x, y));
		CHECK(std::fabs(y - at) < 10.0f); // (it is 22 high)
		CHECK(std::fabs(y - last) < 1.5f); // (held: it does not creep)
		last = y;
	}
	CHECK(ui->name_at(hand.x, hand.y) == "warning:hot"); // (what a press there is, by its name)
	hand.press();
	CHECK(told(*ui, "gear:gloves") == "not worn, it stops what the warning says");
	CHECK(ui->lab().view().worn.empty());
	hand.reach("safety:room"); // (the click keeps it a while)
	for (int k = 0; k < 30; ++k) {
		hand.rest(1.0 / 60.0);
		REQUIRE(ui->locate("warning:hot", x, y));
		CHECK(std::fabs(y - last) < 5.0f);
		last = y;
	}
}
