// The author mode (Stage 220, GAME_SPEC §13.11; §18 D14; the redesign's T-ED-4, its first part): a bench written as
// items (Lab::bench's items form) opens to the lab it was written from: where the folded commands came first, the same
// digest; always the same items at the same squares, and written as items again the same text.
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

using nlohmann::json;
using Form = lab::Lab::BenchForm;

std::string read(const std::string &path) {
	std::ifstream in(path);
	REQUIRE_MESSAGE(static_cast<bool>(in), path);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

std::unique_ptr<lab::Lab> opened(const std::string &text, const std::string &what) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, what << ": " << why);
	return made;
}

// what stands on the bench: every item's footprint and every part's square
std::vector<std::vector<bool>> taken_squares(const lab::LabView &v) {
	std::vector<std::vector<bool>> used(static_cast<size_t>(v.cols), std::vector<bool>(static_cast<size_t>(v.rows), false));
	const auto mark = [&](int col, int row, int w, int h) {
		for (int c = col; c < col + w; ++c) {
			for (int r = row; r < row + h; ++r) {
				if (c >= 0 && r >= 0 && c < v.cols && r < v.rows) {
					used[static_cast<size_t>(c)][static_cast<size_t>(r)] = true;
				}
			}
		}
	};
	for (const lab::ItemView &x : v.items) {
		if (x.place == "bench") {
			mark(x.col, x.row, x.w, x.h);
		}
	}
	return used;
}

// a free square for a footprint, scanning from the bench's last row up (the front of the bench), or none
bool free_square(const lab::LabView &v, int w, int h, int &col, int &row) {
	const auto used = taken_squares(v);
	for (int r = v.rows - h; r >= 0; --r) {
		for (int c = 0; c + w <= v.cols; ++c) {
			bool clear = true;
			for (int dc = 0; dc < w && clear; ++dc) {
				for (int dr = 0; dr < h && clear; ++dr) {
					clear = !used[static_cast<size_t>(c + dc)][static_cast<size_t>(r + dr)];
				}
			}
			if (clear) {
				col = c;
				row = r;
				return true;
			}
		}
	}
	return false;
}

const lab::ItemView *item_of(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &x : v.items) {
		if (x.id == id) {
			return &x;
		}
	}
	return nullptr;
}

// D14: the lab's items form, opened, holds the same items at the same squares, and writes the same items form again;
// where its setup is the bench's own and that made nothing, the same digest. Returns the form.
json written_as_items(const lab::Lab &l, const std::string &what, bool same_digest) {
	std::string why;
	const std::string text = l.bench(why, Form::items);
	REQUIRE_MESSAGE(!text.empty(), what << ": " << why);
	auto again = opened(text, what);
	CHECK_MESSAGE(again->bench(why, Form::items) == text, what << ": not a fixed point");
	const lab::LabView a = l.view(), b = again->view();
	for (const lab::ItemView &x : a.items) {
		const lab::ItemView *y = item_of(b, x.id);
		REQUIRE_MESSAGE(y != nullptr, what << ": " << x.id << " is not in the bench written as items");
		CHECK_MESSAGE(y->place == x.place, what << ": " << x.id);
		CHECK_MESSAGE((y->col == x.col && y->row == x.row), what << ": " << x.id << " stands elsewhere");
	}
	CHECK_MESSAGE(b.items.size() == a.items.size(), what);
	if (same_digest) {
		CHECK_MESSAGE(again->digest() == l.digest(), what << ": another digest");
	}
	return json::parse(text);
}

// every supply taken onto a free square, then every item on the bench moved a square where one is free
int arrange(lab::Lab &l, int &taken, int &moved) {
	std::string why;
	int commands = 0;
	const lab::LabView start = l.view();
	for (const lab::ItemView &s : start.supplies) {
		int col = 0, row = 0;
		if (!free_square(l.view(), s.w, s.h, col, row)) {
			continue;
		}
		const json c = { { "do", "take" }, { "supply", s.id }, { "at", { col, row } } };
		if (l.command(c.dump(), why)) {
			++taken;
			++commands;
		}
	}
	const lab::LabView now = l.view();
	for (const lab::ItemView &x : now.items) {
		if (x.place != "bench") {
			continue;
		}
		for (const auto &by : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } }) {
			const json c = { { "do", "move" }, { "items", { x.id } }, { "by", { by.first, by.second } } };
			if (l.command(c.dump(), why)) {
				++moved;
				++commands;
				break;
			}
		}
	}
	return commands;
}

} // namespace

TEST_CASE("author: every bench of the game, its supplies taken out and its items moved, written as items opens to the same items at the same squares (Stage 220)") {
	std::vector<std::string> paths;
	for (const auto &entry : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		if (entry.path().extension() == ".json") {
			paths.push_back(entry.path().string());
		}
	}
	std::sort(paths.begin(), paths.end());
	REQUIRE(paths.size() > 50);
	int taken = 0, moved = 0, whole = 0, digests = 0;
	for (const std::string &path : paths) {
		const json source = json::parse(read(path));
		auto l = opened(source.dump(), path);
		const int commands = arrange(*l, taken, moved);
		std::string why;
		const json commands_form = json::parse(l->bench(why));
		const size_t own = source.contains("setup") ? source.at("setup").size() : 0;
		REQUIRE(commands_form.value("setup", json::array()).size() == own + static_cast<size_t>(commands));
		// the fold whole where nothing but takes and moves of the bench's items arranged it, which is all this does
		const bool own_setup = own > 0;
		const json items = written_as_items(*l, path, !own_setup);
		const size_t left = items.value("setup", json::array()).size();
		whole += left == own ? 1 : 0;
		digests += own_setup ? 0 : 1;
		CHECK_MESSAGE(left <= own + static_cast<size_t>(commands), path);
	}
	MESSAGE("taken " << taken << ", moved " << moved << ", folded whole " << whole << " of " << paths.size() << ", digests compared " << digests);
	CHECK(taken > 100);
	CHECK(moved > 100);
	CHECK(whole == static_cast<int>(paths.size()));
}

TEST_CASE("author: the fold stops at the first command with no item's square; it and every one after it stay in the setup (Stage 220)") {
	auto l = opened(read(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json"), "lab");
	std::string why;
	for (const char *c : { R"({"do": "take", "supply": "beaker", "at": [24, 19]})", R"({"do": "take", "supply": "burner", "at": [30, 19]})",
				 R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", R"({"do": "move", "items": ["beaker"], "by": [0, -2]})" }) {
		REQUIRE_MESSAGE(l->command(c, why), c << ": " << why);
	}
	const json items = written_as_items(*l, "lab: take, take, heat, move", true);
	const json setup = items.at("setup");
	REQUIRE(setup.size() == 2);
	CHECK(setup.at(0).at("do") == "heat");
	CHECK(setup.at(1).at("do") == "move");
	// the two copies are the bench's items, by the copies' ids, where they were taken to
	const auto find = [&](const std::string &id) {
		for (const json &j : items.at("items")) {
			if (j.value("id", "") == id && j.contains("at")) {
				return j;
			}
		}
		return json();
	};
	CHECK(find("beaker").at("at") == json::array({ 24, 19 }));
	CHECK(find("burner").at("at") == json::array({ 30, 19 }));
	// the commands' form is as it was (Stage 198)
	CHECK(json::parse(l->bench(why)).at("setup").size() == 4);
}

TEST_CASE("author: a second copy is numbered, a place of a bench item and a supply taken by a place are folded too (Stage 220)") {
	auto l = opened(read(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json"), "lab");
	std::string why;
	for (const char *c : { R"({"do": "take", "supply": "beaker", "at": [24, 19]})", R"({"do": "take", "supply": "beaker", "at": [30, 19]})",
				 R"({"do": "place", "item": "beaker", "at": [10, 19]})", R"({"do": "place", "item": "flask", "at": [36, 19]})" }) {
		REQUIRE_MESSAGE(l->command(c, why), c << ": " << why);
	}
	const json items = written_as_items(*l, "lab: copies and places", true);
	CHECK_FALSE(items.contains("setup"));
	std::vector<std::string> ids;
	for (const json &j : items.at("items")) {
		if (j.contains("at")) {
			ids.push_back(j.at("id").get<std::string>() + "@" + j.at("at").dump());
		}
	}
	CHECK(ids == std::vector<std::string>{ "beaker@[10,19]", "beaker2@[30,19]", "flask@[36,19]" });
}

TEST_CASE("author: D14's self-test: a fold that drops a move writes another text and opens to an item on another square (Stage 220)") {
	auto l = opened(read(std::string(CHEM_REPO_ROOT) + "/data/benches/demo.json"), "demo");
	std::string why;
	const lab::ItemView *flask = item_of(l->view(), "flask");
	REQUIRE(flask != nullptr);
	const int col = flask->col;
	REQUIRE_MESSAGE(l->command(R"({"do": "move", "items": ["flask"], "by": [1, 0]})", why), why);
	json items = written_as_items(*l, "demo moved", true);
	// the move dropped: the flask where it stood before
	for (json &j : items.at("items")) {
		if (j.value("id", "") == "flask") {
			CHECK(j.at("at").at(0).get<int>() == col + 1);
			j["at"][0] = col;
		}
	}
	auto dropped = opened(items.dump(), "demo, the move dropped");
	CHECK(dropped->bench(why, Form::items) != l->bench(why, Form::items));
	CHECK(item_of(dropped->view(), "flask")->col != item_of(l->view(), "flask")->col);
}

TEST_CASE("author: the items form is refused as the commands' form is: after a step, and for a lab loaded from a save (Stage 220)") {
	auto l = opened(read(std::string(CHEM_REPO_ROOT) + "/data/benches/demo.json"), "demo");
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	CHECK(loaded->bench(why, Form::items).empty());
	CHECK(why.find("loaded from a save") != std::string::npos);
	REQUIRE(l->advance(1, why));
	why.clear();
	CHECK(l->bench(why, Form::items).empty());
	CHECK(why.find("time has passed") != std::string::npos);
}
