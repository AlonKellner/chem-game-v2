// What stands on or in the thing in the hand goes with it, and is never what the hand is over (GAME_SPEC §13; Stage 1782). The user's
// play of 2026-12-31, puzzle "Cooling for a change": the ice bath picked up with the cup in it, and the cup's place pressed with the
// right button: the bath was drawn over the cup's mouth, the cup where the bath was, and so on until the game had no stack left
#include "lab/a11y.hpp"
#include "lab/ui.hpp"
#include "part.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

namespace {

using json = nlohmann::json;

std::unique_ptr<lab::Ui> screen(const std::string &bench) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	for (int k = 0; k < 5; ++k) {
		ui->frame(1.0 / 60.0);
	}
	return ui;
}

void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
		ui.draw(); // (as a host does: what stands where is asked by both)
	}
}

// the thing ITEM stands on or in, "" where nothing holds it
std::string holder(const lab::Lab &lab, const std::string &item) {
	const lab::LabView v = lab.view();
	for (const lab::ItemView &i : v.items) {
		if (i.id == item) {
			return i.place == "on" && i.on >= 0 ? v.items[static_cast<size_t>(i.on)].id : i.place == "in" ? i.stands_in : i.inverted && i.pours_into >= 0 ? v.items[static_cast<size_t>(i.pours_into)].id : "";
		}
	}
	return "";
}

// the name of what is in the hand, as the screen's elements say it; "" with none
std::string in_hand(lab::Ui &ui) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("item:", 0) == 0 && (e.state & lab::a11y::Held) != 0) {
			return e.name;
		}
	}
	return "";
}

// ITEM picked up by a click and carried 90 px aside over 20 frames; false where no place of it is its own to a press. (What is in
// front of it takes a press beside it too: what came is read; not ITEM, put back, and the next place)
bool lift(lab::Ui &ui, const std::string &item, float &x, float &y) {
	const std::string name = "item:" + item;
	for (const char *at : { "@0.03,0.5", "@0.97,0.5", "@0.03,0.95", "@0.97,0.95", "@0.03,0.05", "@0.97,0.05", "@0.5,0.95", "@0.5,0.05", "@0.5,0.5" }) {
		if (!ui.locate(name + at, x, y)) {
			continue;
		}
		ui.pointer(x, y, false);
		ui.pointer(x, y, true);
		ui.pointer(x, y, false);
		for (int k = 0; k < 20; ++k) {
			x += 4.5f;
			ui.pointer(x, y, false);
			frames(ui, 1);
		}
		if (in_hand(ui) == name) {
			return true;
		}
		ui.key(lab::Ui::KeyEscape);
		ui.key(lab::Ui::KeyEscape);
		frames(ui, 60);
	}
	return false;
}

// whether ITEM goes with ON, picked up: it stands on or in it, at any depth
bool goes_with(const lab::Lab &lab, const std::string &item, const std::string &on) {
	std::string at = holder(lab, item);
	for (int k = 0; !at.empty() && at != on && k < 64; ++k) {
		at = holder(lab, at);
	}
	return at == on;
}

bool pours(lab::Ui &ui, const std::string &from, const std::string &to) {
	const lab::LabView v = ui.lab().view();
	return std::any_of(v.items.begin(), v.items.end(), [&](const lab::ItemView &i) { return i.id == from && i.pours_into >= 0 && v.items[static_cast<size_t>(i.pours_into)].id == to; });
}

// with FROM in the hand, the pointer carried to (x, y) over 15 frames, rested there half a second, pressed there for a quarter, and 30
// frames on; whether FROM was held over TO to pour in any of them
bool press_at(lab::Ui &ui, float &px, float &py, float x, float y, int mods, const std::string &from, const std::string &to) {
	const float fx = px, fy = py;
	for (int k = 1; k <= 15; ++k) {
		px = fx + (x - fx) * static_cast<float>(k) / 15.0f;
		py = fy + (y - fy) * static_cast<float>(k) / 15.0f;
		ui.pointer(px, py, false);
		ui.frame(1.0 / 60.0);
	}
	frames(ui, 30);
	ui.pointer(px, py, true, mods);
	bool poured = false;
	for (int k = 0; k < 15; ++k) {
		frames(ui, 1);
		poured = poured || pours(ui, from, to);
	}
	ui.pointer(px, py, false, mods);
	frames(ui, 30);
	return poured || pours(ui, from, to);
}

// whether the pair's menu is up for the two: its header, "bath into cup" (a burner's "lamp and cup")
bool asks_about(lab::Ui &ui, const std::string &from, const std::string &to) {
	const lab::DrawList &d = ui.draw();
	return std::any_of(d.commands.begin(), d.commands.end(), [&](const lab::DrawCommand &c) {
		if (c.type != lab::DrawCommand::Text) {
			return false;
		}
		const std::string said = &d.text[static_cast<size_t>(c.first)];
		return said == from + " into " + to || said == from + " and " + to;
	});
}

// ON in the hand, its passenger's place pressed: where it stood, and where the hand has it now; in how many of the two the menu is up for them
int press_passenger(const std::string &bench, const std::vector<std::string> &commands, const std::string &on, const std::string &passenger, int mods, bool lifts = true, bool must_go = false) {
	int asked = 0;
	for (const bool where_drawn : { false, true }) {
		CAPTURE(where_drawn);
		std::unique_ptr<lab::Ui> ui = screen(bench);
		for (const std::string &c : commands) {
			std::string why;
			REQUIRE_MESSAGE(ui->lab().command(c, why), c << ": " << why);
		}
		frames(*ui, 60);
		float x = 0.0f, y = 0.0f, px = 0.0f, py = 0.0f;
		REQUIRE(ui->locate("item:" + passenger, x, y));
		const bool up = lift(*ui, on, px, py);
		if (lifts) {
			REQUIRE_MESSAGE(up, on << " is not picked up");
		} else if (!up) {
			return asked;
		}
		if (where_drawn) { // (over the thing held itself: the passenger is drawn about there, wherever the hand is)
			x = px;
			y = py;
		}
		const bool goes = goes_with(ui->lab(), passenger, on);
		CHECK((goes || !lifts || !must_go));
		const bool poured = press_at(*ui, px, py, x, y, mods, on, passenger);
		asked += asks_about(*ui, on, passenger) ? 1 : 0;
		if (goes) { // (what stays on the bench, a funnel over the flask lifted, may be asked about: the screen only goes on)
			CHECK_MESSAGE(!asks_about(*ui, on, passenger), "a panel asks what " << on << " in the hand does to " << passenger << ", which goes with it");
			CHECK_MESSAGE(!poured, on << " pours into " << passenger << ", which goes with it");
			if (mods != 0 && !where_drawn && must_go) {
				CHECK_MESSAGE(ui->message().find("is in the hand with") != std::string::npos, "said: " << ui->message());
			}
		}
	}
	return asked;
}

// the other way about: the passenger in the hand, its holder pressed (what it asks then is its own affair: it only goes on)
void press_holder(const std::string &bench, const std::vector<std::string> &commands, const std::string &on, const std::string &passenger, int mods) {
	std::unique_ptr<lab::Ui> ui = screen(bench);
	for (const std::string &c : commands) {
		std::string why;
		REQUIRE_MESSAGE(ui->lab().command(c, why), c << ": " << why);
	}
	frames(*ui, 60);
	float x = 0.0f, y = 0.0f, px = 0.0f, py = 0.0f;
	if (ui->locate("item:" + on, x, y) && lift(*ui, passenger, px, py)) {
		press_at(*ui, px, py, x, y, mods, passenger, on);
	}
}

std::string cold_back() {
	json b = json::parse(pupil::read("data/puzzles/cold_back.json"));
	b.erase("goals");
	return b.dump();
}

const std::string LAMP_BENCH = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [30, 22], "contents": {"water": {"g": 100}}},
	{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [44, 22]}]})";

} // namespace

TEST_CASE("held target: puzzle 22's ice bath in the hand with the cup in it, the cup pressed with the right button at a person's pace: the screen goes on, and says why nothing is asked (Stage 1782)") {
	press_passenger(cold_back(), { R"({"do": "stand", "item": "cup", "in": "bath"})" }, "bath", "cup", lab::Ui::ModRight, true, true);
}

TEST_CASE("held target: the ice bath in the hand with the cup in it, the cup pressed: nothing is poured into what goes with the hand (Stage 1782)") {
	press_passenger(cold_back(), { R"({"do": "stand", "item": "cup", "in": "bath"})" }, "bath", "cup", 0, true, true);
}

TEST_CASE("held target: puzzle 22's flask in the hand, the funnel that stood over it pressed with either button: the screen goes on (Stage 1782)") {
	for (const int mods : { 0, static_cast<int>(lab::Ui::ModRight) }) {
		CAPTURE(mods);
		const int asked = press_passenger(cold_back(), {}, "flask", "funnel", mods);
		CHECK((asked > 0) == (mods != 0)); // (it stays on the bench: what the flask does to it is asked, as before)
	}
}

TEST_CASE("held target: a spirit burner in the hand, the beaker that was over it pressed with either button: the screen goes on (Stage 1782)") {
	const std::vector<std::string> heat = { R"({"do": "heat", "burner": "lamp", "vessel": "cup"})" };
	for (const int mods : { 0, static_cast<int>(lab::Ui::ModRight) }) {
		CAPTURE(mods);
		press_passenger(LAMP_BENCH, heat, "lamp", "cup", mods);
	}
}

// (every part looks over every bench; what is dealt among the parts is the makes, each played once, on the first bench that has it)
// ctest: parts 10
TEST_CASE("held target: over every shipped bench, each thing that holds others in the hand and each of them pressed, and the other way about, with either button (Stage 1782)") {
	const Part share = part();
	std::vector<std::string> files;
	for (const char *dir : { "/data/benches", "/data/puzzles" }) {
		for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + dir)) {
			if (f.path().extension() == ".json") {
				files.push_back(f.path().string());
			}
		}
	}
	std::sort(files.begin(), files.end());
	REQUIRE(files.size() >= 200); // (Stage 1782: 120 benches and 80 puzzles)
	const auto made_of = [](const lab::ItemView &v) { return v.kind + "/" + v.glassware + "/" + std::to_string(static_cast<int>(v.nominal_ml)); };
	int benches = 0, pairs = 0;
	std::set<std::string> kinds;
	for (size_t f = 0; f < files.size(); ++f) {
		json b = json::parse(pupil::read(files[f].substr(std::string(CHEM_REPO_ROOT).size() + 1)));
		b.erase("goals");
		const std::string bench = b.dump(), name = std::filesystem::path(files[f]).stem().string();
		CAPTURE(name);
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
		CHECK_MESSAGE(ui != nullptr, why);
		if (ui == nullptr) {
			continue;
		}
		++benches;
		struct Pair {
			std::string on, passenger;
			std::vector<std::string> commands;
		};
		std::vector<Pair> all;
		const auto add = [&](const lab::LabView &v, size_t p, const std::string &on, const std::vector<std::string> &commands) {
			std::string as;
			for (const lab::ItemView &i : v.items) {
				as += i.id == on ? made_of(i) : "";
			}
			if (kinds.insert(as + " with " + made_of(v.items[p]) + (commands.empty() ? " as shipped" : "")).second && share.mine(kinds.size() - 1)) { // (one of a make is each of its make)
				all.push_back({ on, v.items[p].id, commands });
			}
		};
		const lab::LabView v = ui->lab().view();
		for (size_t p = 0; p < v.items.size(); ++p) {
			if (const std::string on = holder(ui->lab(), v.items[p].id); !on.empty()) {
				add(v, p, on, {});
			}
		}
		// what can be stood in, set over, attached to or loaded into another
		for (size_t p = 0; p < v.items.size(); ++p) {
			for (size_t h = 0; h < v.items.size(); ++h) {
				if (p == h || v.items[p].place != "bench" || v.items[h].place != "bench") {
					continue;
				}
				const std::string &pi = v.items[p].id, &hi = v.items[h].id;
				for (const json &c : { json{ { "do", "stand" }, { "item", pi }, { "in", hi } }, json{ { "do", "heat" }, { "burner", hi }, { "vessel", pi } }, json{ { "do", "attach" }, { "item", pi }, { "to", hi } },
							 json{ { "do", "weigh" }, { "balance", hi }, { "vessel", pi } }, json{ { "do", "load" }, { v.items[h].kind, hi }, { "item", pi } }, json{ { "do", "invert" }, { "item", pi }, { "over", hi } } }) {
					const std::string command = c.dump();
					std::unique_ptr<lab::Lab> tried = ui->lab().copy();
					if (tried->command(command, why) && holder(*tried, pi) == hi) {
						add(v, p, hi, { command });
					}
				}
			}
		}
		for (const Pair &a : all) {
			CAPTURE(a.on);
			CAPTURE(a.passenger);
			++pairs;
			for (const int mods : { 0, static_cast<int>(lab::Ui::ModRight) }) {
				CAPTURE(mods);
				press_passenger(bench, a.commands, a.on, a.passenger, mods, false);
				press_holder(bench, a.commands, a.on, a.passenger, mods);
			}
		}
	}
	MESSAGE(benches << " benches, " << kinds.size() << " makes of a thing with another on or in it, " << pairs << " of them played here: each both ways about, each button");
	CHECK(benches == static_cast<int>(files.size()));
	CHECK(kinds.size() >= 250);
	CHECK(pairs >= (share.count == 1 ? 250 : 1));
}
