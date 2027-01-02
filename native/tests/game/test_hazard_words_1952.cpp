// (Stage 1952, GAME_SPEC §13.24; the user, 2027-01-02: "I want the same with anything which could cause a health bar to deteriorate,
// including the caution bar. Then we can remove the "dangerous" word from the acid beaker") what carrying a thing would take from a bar
// is said in red before it is lifted, by what the bars take and by no list of vessels; gone once the gear is worn; a secret is not told.
#include "lab/text_metrics.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

const char *const HOT = "hot: it burns bare hands";
const char *const CORROSIVE = "corrosive: it burns skin and eyes";

json file(const std::string &path) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/" + path);
	REQUIRE(in.good());
	return json::parse(in);
}

struct Box {
	float x, y, w, h;
};

int shown(lab::Ui &ui, const std::string &words, float *y = nullptr) {
	const lab::DrawList &d = ui.draw();
	int most = 0;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == words) {
			most = std::max(most, static_cast<int>(c.color & 0xffu));
			if (y != nullptr) {
				*y = c.y;
			}
		}
	}
	return most;
}

std::unique_ptr<lab::Ui> opened(const json &bench) {
	std::string why;
	auto ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	return ui;
}

// the most either line's strength changes from one frame to the next, the pointer resting on `item` for a second and a half
int rest_on(lab::Ui &ui, const std::string &item) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui.locate("item:" + item, x, y), item);
	ui.pointer(x, y, false);
	int jump = 0, was[2] = { shown(ui, HOT), shown(ui, CORROSIVE) };
	for (int f = 0; f < 90; ++f) {
		ui.frame(1.0 / 60.0);
		const int is[2] = { shown(ui, HOT), shown(ui, CORROSIVE) };
		jump = std::max({ jump, std::abs(is[0] - was[0]), std::abs(is[1] - was[1]) });
		was[0] = is[0];
		was[1] = is[1];
	}
	return jump;
}

// how strongly a red outline is drawn about a thing: the spans of its own red beside the thing's box
int red_about(lab::Ui &ui, const std::string &item) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui.locate("item:" + item, x, y), item);
	int most = 0;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && (c.color & 0xffffff00u) == 0xd0202800u && std::fabs(c.x - x) < 120.0f && c.y < y + 10.0f && c.y + c.h > y - 10.0f) {
			most = std::max(most, static_cast<int>(c.color & 0xffu));
		}
	}
	return most;
}

// the pointer on nothing for a second and a half; the most either line's strength changes from one frame to the next
int away(lab::Ui &ui) {
	ui.pointer(5.0f, 5.0f, false);
	int jump = 0, was[2] = { shown(ui, HOT), shown(ui, CORROSIVE) };
	for (int f = 0; f < 90; ++f) {
		ui.frame(1.0 / 60.0);
		const int is[2] = { shown(ui, HOT), shown(ui, CORROSIVE) };
		jump = std::max({ jump, std::abs(is[0] - was[0]), std::abs(is[1] - was[1]) });
		was[0] = is[0];
		was[1] = is[1];
	}
	return jump;
}

void wear(lab::Ui &ui, const std::string &piece, bool on = true) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(json{ { "do", on ? "wear" : "take_off" }, { "gear", piece } }.dump(), why), why);
}

lab::ItemView of(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &i) { return i.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}

} // namespace

TEST_CASE("hazard words: with no gear on, the acid says it is corrosive and the hot beaker that it is hot with no pointer near, and each has a red outline; the empty one has neither, and no label calls one dangerous (Stage 1952)") {
	const json bench = file("carry_safely.json");
	CHECK(bench.dump().find("dangerous") == std::string::npos);
	auto ui = opened(bench);
	away(*ui);
	CHECK(shown(*ui, CORROSIVE) > 240);
	CHECK(shown(*ui, HOT) > 240);
	CHECK(red_about(*ui, "acid") > 240);
	CHECK(red_about(*ui, "hot") > 240);
	CHECK(red_about(*ui, "empty") == 0);
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(ui->locate("warning:empty", x, y));
	CHECK_FALSE(ui->locate("warning:empty:corrosive", x, y));
	CHECK(rest_on(*ui, "acid") < 40); // (SM1)
	CHECK(shown(*ui, CORROSIVE) > 240); // (and pointed at: the white ring inside the red one)
	CHECK(red_about(*ui, "acid") > 240);
}

TEST_CASE("hazard words: once all it asks is worn its outline goes and its words wait for the pointer; any piece off, both are back; neither comes or goes at once (Stage 1952)") {
	auto ui = opened(file("carry_safely.json"));
	for (const char *piece : { "gloves", "goggles", "lab_coat" }) {
		away(*ui);
		CHECK(shown(*ui, CORROSIVE) > 240); // (not yet all)
		CHECK(red_about(*ui, "acid") > 240);
		wear(*ui, piece);
	}
	CHECK(away(*ui) < 60);
	CHECK(shown(*ui, CORROSIVE) == 0);
	CHECK(shown(*ui, HOT) == 0);
	CHECK(red_about(*ui, "acid") == 0);
	CHECK(red_about(*ui, "hot") == 0);
	rest_on(*ui, "acid"); // (on focus alone)
	CHECK(shown(*ui, CORROSIVE) > 240);
	CHECK(red_about(*ui, "acid") == 0);
	rest_on(*ui, "hot");
	CHECK(shown(*ui, HOT) > 240);
	CHECK(shown(*ui, CORROSIVE) == 0);
	for (const char *piece : { "gloves", "goggles", "lab_coat" }) {
		INFO(piece);
		wear(*ui, piece, false);
		CHECK(away(*ui) < 60);
		CHECK(shown(*ui, CORROSIVE) > 240);
		CHECK(red_about(*ui, "acid") > 240);
		wear(*ui, piece);
		away(*ui);
	}
}

TEST_CASE("hazard words: on every puzzle's bench as it opens, with no gear on, no warning covers a vessel's title, a label, a goal or another warning (Stage 1952)") {
	int benches = 0, warned = 0, most = 0, titles = 0;
	std::string most_on;
	for (const auto &entry : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		const std::string name = entry.path().filename().string();
		if (entry.path().extension() != ".json") {
			continue;
		}
		const json bench = file(name);
		if (!bench.is_object() || !bench.contains("items")) {
			continue;
		}
		INFO(name);
		std::string why;
		const auto lab = lab::Lab::open(bench.dump(), why);
		REQUIRE_MESSAGE(lab != nullptr, why);
		const lab::LabView v = lab->view();
		if (std::none_of(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.burns_bare || i.corrodes_bare; })) {
			continue;
		}
		++benches;
		auto ui = opened(bench);
		away(*ui);
		std::vector<std::pair<std::string, Box>> lines, others;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name.rfind("warning:", 0) == 0) {
				lines.emplace_back(e.name, Box{ e.x, e.y, e.w, e.h });
			} else if (e.name.rfind("label:", 0) == 0 || e.name.rfind("goal:", 0) == 0) {
				others.emplace_back(e.name, Box{ e.x, e.y, e.w, e.h });
			}
		}
		const lab::DrawList &d = ui->draw();
		for (const lab::ItemView &i : v.items) { // (a title's words as written, about its middle)
			float x = 0.0f, y = 0.0f;
			if (!ui->locate("vessel-title:" + i.id, x, y)) {
				continue;
			}
			for (const lab::DrawCommand &c : d.commands) {
				if (c.type != lab::DrawCommand::Text || (c.color & 0xffu) < 128u || std::fabs(c.y - 5.0f - y) > 9.0f) {
					continue;
				}
				const float w = static_cast<float>(lab::typeset::width(d.text.c_str() + c.first, c.h, lab::typeset::Face::Bold));
				if (c.x <= x && x <= c.x + w) {
					others.emplace_back("vessel-title:" + i.id, Box{ c.x, c.y - 0.75f * c.h, w, 0.9f * c.h });
					++titles;
				}
			}
		}
		warned += static_cast<int>(lines.size());
		if (static_cast<int>(lines.size()) > most) {
			most = static_cast<int>(lines.size());
			most_on = name;
		}
		const auto meet = [](const Box &a, const Box &b) { return a.x + 1.0f < b.x + b.w && b.x + 1.0f < a.x + a.w && a.y + 1.0f < b.y + b.h && b.y + 1.0f < a.y + a.h; };
		for (size_t a = 0; a < lines.size(); ++a) {
			for (size_t b = a + 1; b < lines.size(); ++b) {
				CHECK_MESSAGE(!meet(lines[a].second, lines[b].second), lines[a].first << " over " << lines[b].first);
			}
			for (const auto &o : others) {
				CHECK_MESSAGE(!meet(lines[a].second, o.second), lines[a].first << " over " << o.first);
			}
		}
	}
	MESSAGE(benches << " benches open with a thing that harms, " << warned << " warnings; the most, " << most << ", on " << most_on);
	CHECK(benches > 0);
	CHECK(titles > 0);
}

TEST_CASE("hazard words: they are the bars' own: a thing that says one costs a bar when it is carried three seconds, and one that says none costs none (Stage 1952)") {
	for (const char *id : { "acid", "hot", "empty" }) {
		INFO(id);
		auto ui = opened(file("carry_safely.json"));
		const lab::ItemView v = of(ui->lab(), id);
		std::string why;
		REQUIRE_MESSAGE(ui->lab().command(json{ { "do", "lift" }, { "item", id } }.dump(), why), why);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 3})", why), why);
		const lab::LabView l = ui->lab().view();
		const double least = std::min({ l.hands, l.caution, l.eyes, l.body, l.lungs });
		MESSAGE(id << ": hot " << v.burns_bare << ", corrosive " << v.corrodes_bare << "; the lowest bar " << least);
		CHECK((v.burns_bare || v.corrodes_bare) == (least <= 0.99));
	}
}

TEST_CASE("hazard words: a hot acid says both, one under the other (Stage 1952)") {
	json bench = file("carry_safely.json");
	for (json &i : bench["items"]) {
		if (i["id"] == "acid") {
			i["celsius"] = 85;
		}
	}
	auto ui = opened(bench);
	rest_on(*ui, "acid");
	float hot_y = 0.0f, corrosive_y = 0.0f;
	CHECK(shown(*ui, HOT, &hot_y) > 240);
	CHECK(shown(*ui, CORROSIVE, &corrosive_y) > 240);
	CHECK(corrosive_y >= hot_y + 20.0f);
}

TEST_CASE("hazard words: no secret puzzle's vessel is told to be corrosive, whatever gear its bench put out, and a solved one's is (Stage 1952)") {
	int benches = 0, vessels = 0, would = 0;
	for (const auto &entry : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/puzzles")) {
		const std::string name = entry.path().filename().string();
		if (entry.path().extension() != ".json") {
			continue;
		}
		json bench = file(name);
		if (!bench.is_object() || !bench.contains("items") || !bench.contains("limits") || !bench["limits"].contains("secret")) {
			continue;
		}
		INFO(name);
		bench["gear"] = { "goggles", "lab_coat", "gloves", "gas_mask" };
		std::string why;
		auto secret = lab::Lab::open(bench.dump(), why);
		REQUIRE_MESSAGE(secret != nullptr, why);
		bench["limits"].erase("secret");
		auto open = lab::Lab::open(bench.dump(), why);
		REQUIRE_MESSAGE(open != nullptr, why);
		++benches;
		const lab::LabView s = secret->view(), o = open->view();
		REQUIRE(s.items.size() == o.items.size());
		for (size_t k = 0; k < s.items.size(); ++k) {
			INFO(s.items[k].id);
			++vessels;
			would += o.items[k].corrodes_bare ? 1 : 0; // (told, were it no secret)
			if (s.limits.hides(s.items[k].id, "contents") || s.limits.hides(s.items[k].id, "ph")) {
				CHECK_FALSE(s.items[k].corrodes_bare);
			}
		}
	}
	MESSAGE(benches << " secret benches, " << vessels << " things; " << would << " would be told corrosive were they no secret");
	CHECK(benches > 3);
	CHECK(would > 0); // (the check has something to keep)
}

TEST_CASE("hazard words: the lines stand clear of the bars beside them, their own beaker's or a neighbour's; pointed at, the corrosive one rings the gloves, the coat and the goggles; the hot one the gloves alone (Stage 1952)") {
	auto ui = opened(file("carry_safely.json"));
	rest_on(*ui, "acid");
	for (const auto &[words, name] : { std::pair<const char *, const char *>{ CORROSIVE, "warning:acid:corrosive" }, { HOT, "warning:hot" } }) { // (and the hot beaker beside it, over which the acid's bars stand)
		INFO(words);
		const lab::DrawList &d = ui->draw();
		float left = 0.0f, right = 0.0f;
		size_t at = 0;
		for (size_t k = 0; k < d.commands.size(); ++k) {
			const lab::DrawCommand &c = d.commands[k];
			if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == words) {
				left = c.x;
				right = c.x + static_cast<float>(lab::typeset::width(words, c.h, lab::typeset::Face::Bold));
				at = k;
			}
		}
		REQUIRE(right > left);
		float x = 0.0f, y = 0.0f, ix = 0.0f, iy = 0.0f;
		REQUIRE(ui->locate(words == std::string(HOT) ? "item:hot" : "item:acid", ix, iy));
		CHECK(left < ix + 50.0f); // (and still over its own)
		CHECK(right > ix - 50.0f);
		REQUIRE(ui->locate(name, x, y));
		for (size_t k = at + 1; k < d.commands.size(); ++k) { // (nothing filled is painted over its words)
			const lab::DrawCommand &c = d.commands[k];
			if (c.type == lab::DrawCommand::Rect && (c.color & 0xffu) > 60) {
				CHECK_FALSE((c.x < right && c.x + c.w > left && c.y < y && c.y + c.h > y));
			}
		}
	}
	const auto told = [&](const std::string &name) {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == name) {
				return e.value;
			}
		}
		return std::string("no " + name);
	};
	const auto point = [&](const std::string &name) {
		float tx = 0.0f, ty = 0.0f;
		REQUIRE_MESSAGE(ui->locate(name, tx, ty), name);
		ui->pointer(tx, ty, false);
		for (int f = 0; f < 60; ++f) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	point("warning:acid:corrosive");
	for (const char *piece : { "gear:gloves", "gear:lab_coat", "gear:goggles" }) {
		CHECK_MESSAGE(told(piece) == "not worn, it stops what the warning says", piece);
	}
	CHECK(told("gear:gas_mask") == "not worn");
	rest_on(*ui, "hot");
	point("warning:hot");
	CHECK(told("gear:gloves") == "not worn, it stops what the warning says");
	CHECK(told("gear:lab_coat") != "not worn, it stops what the warning says");
}
