// The author mode (Stage 220, GAME_SPEC §13.11; §18 D14; the redesign's T-ED-4, its first part): a bench written as
// items (Lab::bench's items form) opens to the lab it was written from: where the folded commands came first, the same
// digest; always the same items at the same squares, and written as items again the same text.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/palette.hpp"
#include "lab/tables.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <fstream>
#include <memory>
#include <sstream>
#include <set>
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

// each item's holdings as the report gives them: its temperature and every species' moles, by its id
std::map<std::string, std::map<std::string, double>> holdings(const lab::Lab &l) {
	std::map<std::string, std::map<std::string, double>> out;
	// (the report kept while its items are read: a range-for over a member of json::parse's temporary reads freed
	// memory in C++20, Stage 232)
	const json report = json::parse(l.report());
	for (const json &item : report.at("items")) {
		auto &h = out[item.at("id").get<std::string>()];
		h["celsius"] = item.value("celsius", 0.0);
		for (const json &c : item.value("contents", json::array())) {
			h[c.at("species").get<std::string>()] += c.at("mol").get<double>();
		}
	}
	return out;
}

bool near(double a, double b, double relative) {
	return std::fabs(a - b) <= relative * std::fmax(std::fabs(a), std::fabs(b)) + 1e-15;
}

using Holdings = std::map<std::string, std::map<std::string, double>>;

// what `now` does not hold as `was` does, a line each: every species either side holds, one the other lacks as none,
// within the margin, or within two of the amounts' units (1e-12 mol), what the fast equilibrium rounds differently where
// a copy is made at the opening rather than taken (Stage 232: a limewater taken on lab.json, made again, holds one unit
// of ammonia, a unit of nitrogen less and of oxygen and water more). `but`: the items left out, none for none
std::vector<std::string> unlike(const Holdings &was, const Holdings &now, const std::set<std::string> &but) {
	std::vector<std::string> out;
	for (const auto &[id, h] : was) {
		if (but.contains(id)) {
			continue;
		}
		const auto at = now.find(id);
		if (at == now.end()) {
			out.push_back(id + " is not there");
			continue;
		}
		std::map<std::string, double> both = h;
		both.insert(at->second.begin(), at->second.end());
		for (const auto &[k, ignored] : both) {
			const auto mine = h.find(k), other = at->second.find(k);
			const double v = mine == h.end() ? 0.0 : mine->second, w = other == at->second.end() ? 0.0 : other->second;
			if (!near(w, v, 1e-9) && !(std::fabs(w - v) <= 2e-12)) {
				char row[200];
				std::snprintf(row, sizeof row, "%s %s %.12g now %.12g", id.c_str(), k.c_str(), v, w);
				out.push_back(row);
			}
		}
	}
	return out;
}

// (Stage 1364) the lab's items as the bench's own source states them, each set where it stands in the lab: like the
// items form, but nothing of it the writer's. Opened, it draws its air as the written bench does
json stated(const json &source, const lab::Lab &l) {
	std::map<std::string, json> of;
	for (const char *list : { "items", "supplies" }) {
		for (const json &i : source.value(list, json::array())) {
			of[i.at("id").get<std::string>()] = i;
		}
	}
	json items = json::array();
	for (const lab::ItemView &x : l.view().items) {
		std::string id = x.id; // (a copy's: its supply's and a number)
		while (!id.empty() && of.count(id) == 0) {
			id.pop_back();
		}
		if (id.empty()) {
			continue; // (the bench's tray, which it makes itself)
		}
		json i = of.at(id);
		i["id"] = x.id;
		if (x.place == "bench") {
			i["at"] = { x.col, x.row };
		}
		items.push_back(i);
	}
	json out = source;
	out["items"] = items;
	return out;
}

// D14: the lab's items form, opened, holds the same items at the same squares, and writes the same items form again;
// where its setup is the bench's own and that made nothing, the same digest. Returns the form.
// (Stage 1364) `but`: an item not held to the lab's, whose opening draws in what others on the bench give off
json written_as_items(const lab::Lab &l, const std::string &what, bool same_digest, const std::set<std::string> &but = {}) {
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
	// each holding the same: its temperature, and every species it holds (a copy taken was made at the room's as the
	// bench makes it, its air settled the same)
	for (const std::string &row : unlike(holdings(l), holdings(*again), but)) {
		FAIL_CHECK(what << ": " << row);
	}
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
	int taken = 0, moved = 0, whole = 0, digests = 0, alike = 0;
	for (const std::string &path : paths) {
		const json source = json::parse(read(path));
		auto l = opened(source.dump(), path);
		const int before = taken, commands = arrange(*l, taken, moved);
		std::string why;
		const json commands_form = json::parse(l->bench(why));
		const size_t own = source.contains("setup") ? source.at("setup").size() : 0;
		REQUIRE(commands_form.value("setup", json::array()).size() == own + static_cast<size_t>(commands));
		// the fold whole where nothing but takes and moves of the bench's items arranged it, which is all this does
		// the same digest where only moves were folded: a copy is made after the bench's own (its tray), and is in the
		// ledger of what came out of supplies; a bench makes its items before its tray and supplies none
		const bool own_setup = own > 0;
		// (Stage 1364; question 1452, the user's) lab.json's limewater alone is not held to the lab's: opened on the bench it draws in air
		// with the strong acid's vapour (107 units of chloride), which a copy taken, made by itself, does not. It is held below.
		// (Stage 1345, from 773; question 1623, the user's, 2026-12-26) its ice bath likewise: 14 units of the acid's vapour
		// in its meltwater as it opens on the bench, none in a copy made alone
		const bool fumes = std::filesystem::path(path).filename() == "lab.json";
		const json items = written_as_items(*l, path, !own_setup && l->view().supplies.empty(), fumes ? std::set<std::string>{ "limewater", "bath" } : std::set<std::string>{});
		// (Stage 1364) where copies were taken, the written bench against the source's own items opened where they stand: like with
		// like, each having drawn its air as it opened
		if (taken > before) {
			++alike;
			for (const std::string &row : unlike(holdings(*opened(stated(source, *l).dump(), path)), holdings(*opened(items.dump(), path)), {})) {
				FAIL_CHECK(path << ", opened from its source: " << row);
			}
		}
		const size_t left = items.value("setup", json::array()).size();
		whole += left == own ? 1 : 0;
		digests += !own_setup && l->view().supplies.empty() ? 1 : 0;
		CHECK_MESSAGE(left <= own + static_cast<size_t>(commands), path);
	}
	MESSAGE("taken " << taken << ", moved " << moved << ", folded whole " << whole << " of " << paths.size() << ", digests compared " << digests);
	CHECK(taken > 50);
	CHECK(moved > 100);
	CHECK(whole == static_cast<int>(paths.size()));
	CHECK(alike > 30);
}

TEST_CASE("author: the comparison of holdings fires: an amount three units off, a species more, an item missing; two units off is alike (Stage 1364)") {
	const Holdings was = { { "limewater", { { "celsius", 20.0 } } }, { "salt", { { "sodium_chloride", 0.3 } } } };
	CHECK(unlike(was, was, {}).empty());
	Holdings off = was;
	off["limewater"]["chloride_ion"] = 2e-12;
	CHECK(unlike(was, off, {}).empty());
	off["limewater"]["chloride_ion"] = 3e-12;
	CHECK(unlike(was, off, {}).size() == 1);
	CHECK(unlike(was, off, { "limewater" }).empty());
	off = was;
	off["salt"]["ammonia"] = 3e-12;
	CHECK(unlike(was, off, { "limewater" }).size() == 1);
	off.erase("salt");
	CHECK(unlike(was, off, {}).size() == 1);
}

TEST_CASE("author: the fold stops at the first command with no item's square; it and every one after it stay in the setup (Stage 220)") {
	auto l = opened(read(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json"), "lab");
	std::string why;
	for (const char *c : { R"({"do": "take", "supply": "beaker", "at": [24, 19]})", R"({"do": "take", "supply": "burner", "at": [30, 19]})",
				 R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", R"({"do": "take", "supply": "soda", "at": [40, 19]})" }) {
		REQUIRE_MESSAGE(l->command(c, why), c << ": " << why);
	}
	const json items = written_as_items(*l, "lab: take, take, heat, move", false);
	const json setup = items.at("setup");
	REQUIRE(setup.size() == 2);
	CHECK(setup.at(0).at("do") == "heat");
	CHECK(setup.at(1).at("do") == "take"); // after the stop: in the setup, though it could have been folded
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
	const json items = written_as_items(*l, "lab: copies and places", false);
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
	std::string moved;
	int col = -1;
	for (const lab::ItemView &x : l->view().items) {
		if (x.place != "bench" || !moved.empty()) {
			continue;
		}
		for (const auto &by : { std::pair{ 1, 0 }, std::pair{ -1, 0 }, std::pair{ 0, 1 }, std::pair{ 0, -1 } }) {
			const json c = { { "do", "move" }, { "items", { x.id } }, { "by", { by.first, by.second } } };
			if (l->command(c.dump(), why)) {
				moved = x.id;
				col = x.col;
				break;
			}
		}
	}
	REQUIRE_MESSAGE(!moved.empty(), "nothing on the demo's bench moves a square");
	json items = written_as_items(*l, "demo moved", true);
	// the move dropped: the item where it stood before
	bool found = false;
	for (json &j : items.at("items")) {
		if (j.value("id", "") == moved && j.contains("at")) {
			j["at"][0] = col;
			j["at"][1] = item_of(opened(read(std::string(CHEM_REPO_ROOT) + "/data/benches/demo.json"), "demo")->view(), moved)->row;
			found = true;
		}
	}
	REQUIRE(found);
	auto dropped = opened(items.dump(), "demo, the move dropped");
	CHECK(dropped->bench(why, Form::items) != l->bench(why, Form::items));
	const lab::LabView va = dropped->view(), vb = l->view();
	const lab::ItemView *a = item_of(va, moved), *b = item_of(vb, moved);
	REQUIRE((a != nullptr && b != nullptr));
	CHECK((a->col != b->col || a->row != b->row));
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

TEST_CASE("author: a copy taken into the hand and put on a square is folded as one taken there; one never put down ends the fold before its take (Stage 220)") {
	auto l = opened(read(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json"), "lab");
	std::string why;
	for (const char *c : { R"({"do": "take", "supply": "beaker"})", R"({"do": "move", "items": [], "by": [0, 0]})" }) {
		(void)l->command(c, why); // (the second refused: nothing to move)
	}
	REQUIRE_MESSAGE(l->command(R"({"do": "place", "item": "beaker", "at": [24, 19]})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "take", "supply": "flask"})", why), why);
	const json items = written_as_items(*l, "lab: taken into the hand", false);
	REQUIRE(items.contains("setup"));
	CHECK(items.at("setup").size() == 1); // the flask's take: in Storage, never put down
	CHECK(items.at("setup").at(0).at("supply") == "flask");
	bool beaker = false;
	for (const json &j : items.at("items")) {
		beaker = beaker || (j.value("id", "") == "beaker" && j.value("at", json()) == json::array({ 24, 19 }));
	}
	CHECK(beaker);
}

TEST_CASE("author: the palette holds every kind of item, every glassware size offered and a jar of every species a jar can hold, and opens as a bench's supplies (Stage 220)") {
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	const std::vector<json> entries = lab::palette(table);
	std::vector<std::string> ids, kinds, sizes;
	for (const json &e : entries) {
		CHECK_FALSE(e.contains("at"));
		ids.push_back(e.at("id").get<std::string>());
		kinds.push_back(e.at("kind").get<std::string>());
		if (e.contains("glassware") && !e.contains("contents")) {
			sizes.push_back(e.at("glassware").get<std::string>() + "@" + std::to_string(e.at("volume_ml").get<double>()));
		}
	}
	for (const char *kind : { "vessel", "balloon", "stopper", "burner", "spirit_burner", "oven", "lamp", "viewer", "thermal", "balance", "spectrophotometer", "electrode", "multimeter",
				 "supply", "led", "resistor" }) {
		CHECK_MESSAGE(std::find(kinds.begin(), kinds.end(), kind) != kinds.end(), kind);
	}
	for (const lab::glass::Offer &o : lab::glass::offered()) {
		for (double ml : o.ml) {
			CHECK_MESSAGE(std::find(sizes.begin(), sizes.end(), o.kind + "@" + std::to_string(ml)) != sizes.end(), o.kind << " " << ml);
		}
	}
	int jars = 0;
	for (const chem::SpeciesDef &sp : table.all_species()) {
		const bool can = !sp.wall && !sp.retired && sp.charge == 0 && sp.has_thermo;
		const bool has = std::find(ids.begin(), ids.end(), std::string(sp.id)) != ids.end();
		CHECK_MESSAGE(can == has, sp.id);
		jars += has ? 1 : 0;
	}
	MESSAGE(entries.size() << " entries, " << jars << " jars");
	CHECK(jars > 50);
	std::sort(ids.begin(), ids.end());
	CHECK(std::adjacent_find(ids.begin(), ids.end()) == ids.end());
	// the whole palette as a new bench's supplies: it opens, and every entry is a supply
	std::vector<std::string> added;
	const json bench = lab::with_palette(lab::empty_bench(), entries, added);
	auto l = opened(bench.dump(), "the palette");
	CHECK(l->view().supplies.size() == entries.size());
	CHECK(added.size() == entries.size());
}

TEST_CASE("author: the palette's entries are renamed past the file's ids, and left out of the file again but for what was taken (Stage 220)") {
	const std::vector<json> entries = lab::palette(*lab::builtin_tables().species);
	json file = lab::empty_bench();
	file["items"].push_back({ { "id", "burner" }, { "kind", "burner" }, { "celsius", 1927 }, { "conductance", 0.25 }, { "at", { 2, 2 } } });
	file["limits"] = { { "debug", false } };
	std::vector<std::string> added;
	const json bench = lab::with_palette(file, entries, added);
	CHECK(std::find(added.begin(), added.end(), "burner2") != added.end());
	CHECK(std::find(added.begin(), added.end(), "burner") == added.end());
	json taken = bench;
	taken.erase("limits");
	auto l = opened(taken.dump(), "the palette past a burner");
	std::string why;
	REQUIRE_MESSAGE(l->command(R"({"do": "take", "supply": "burner2", "at": [10, 10]})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "take", "supply": "beaker_250ml", "at": [20, 10]})", why), why);
	const json again = lab::without_palette(json::parse(l->bench(why, Form::items)), added, file.at("limits"));
	std::vector<std::string> kept;
	for (const json &j : again.at("items")) {
		kept.push_back(j.at("id").get<std::string>() + (j.contains("at") ? "@" + j.at("at").dump() : std::string()));
	}
	CHECK(kept == std::vector<std::string>{ "burner@[2,2]", "burner2@[10,10]", "beaker_250ml@[20,10]" });
	CHECK(again.at("limits") == file.at("limits"));
	CHECK_FALSE(again.contains("setup"));
}

// ---- the screen (Stage 220, GAME_SPEC §13.11) ---------------------------------------------------------------------

#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

namespace {

// the demo's bench, and the same with limits of its own, as a catalogue
std::string demo_catalogue() {
	const json bench = json::parse(pupil::read("data/benches/demo.json"));
	json limited = bench;
	limited["limits"] = { { "debug", false } };
	return json{ { "format", "chem-experiments/1" },
		{ "experiments", { { { "id", "demo" }, { "title", "The demo's bench" }, { "bench", bench } }, { { "id", "limited" }, { "title", "The demo's, limited" }, { "bench", limited } } } } }
			.dump();
}

bool on_screen(lab::Ui &ui, const std::string &what) {
	float x = 0.0f, y = 0.0f;
	return reach::locate(ui, what, x, y); // (Stage 679: as a hand finds it, in a shut panel by its booknote)
}

const json *item_in(const json &file, const std::string &id) {
	for (const json &j : file.at("items")) {
		if (j.value("id", "") == id) {
			return &j;
		}
	}
	return nullptr;
}

// D14 on the screen: the lab it shows is its file opened (the palette's entries its supplies), the same items at the same
// squares holding the same, and its file written from it again is itself
void screen_is_file(lab::Ui &ui, const std::string &what) {
	const json file = json::parse(ui.authored_bench());
	json playing = file;
	playing.erase("limits");
	std::vector<std::string> added;
	auto from_file = opened(lab::with_palette(playing, lab::palette(*lab::builtin_tables().species), added).dump(), what);
	CHECK_MESSAGE(from_file->digest() == ui.lab().digest(), what << ": the screen's lab is not its file opened");
	std::string why;
	const std::string text = ui.lab().bench(why, Form::items);
	REQUIRE_MESSAGE(!text.empty(), what << ": " << why);
	CHECK_MESSAGE(lab::without_palette(json::parse(text), added, file.contains("limits") ? file.at("limits") : json()) == file, what << ": not its file written back");
}

} // namespace

TEST_CASE("author: a new bench from the list, palette entries dropped on squares, moved, sent away and kept under a name; listed under Yours, played and authored again (Stage 220)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(demo_catalogue(), why), why);
	p.click("menu:experiments");
	p.frames(10);
	p.click("menu:author:new");
	p.frames(3);
	REQUIRE(p.ui->authoring());
	CHECK(p.ui->paused());
	CHECK(!on_screen(*p.ui, "pause"));
	CHECK(on_screen(*p.ui, "author:keep"));
	CHECK(json::parse(p.ui->authored_bench()).at("items").empty());
	screen_is_file(*p.ui, "new");

	// a beaker and a jar of salt from the palette, onto squares; the clock stays held
	p.drag("item:beaker_250ml", "square:20,18");
	p.frames(3);
	REQUIRE(p.supplied("sodium_chloride"));
	p.click("search:supplies"); // (the cabinet's search, as a person finds a jar among the palette's)
	for (const char c : std::string("sodium chlor")) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		p.frames(2);
	}
	p.drag("item:sodium_chloride", "square:30,18");
	p.frames(3);
	json file = json::parse(p.ui->authored_bench());
	REQUIRE(item_in(file, "beaker_250ml") != nullptr);
	REQUIRE(item_in(file, "sodium_chloride") != nullptr);
	CHECK(item_in(file, "beaker_250ml")->contains("at"));
	CHECK(!file.contains("setup"));
	CHECK(p.ui->lab().view().ticks == 0);
	screen_is_file(*p.ui, "two dropped");
	// the palette's next beaker is the next name
	CHECK(p.supplied("beaker_250ml2"));

	// moved along the bench: its square in the file
	const json was = item_in(file, "beaker_250ml")->at("at");
	p.drag("item:beaker_250ml", "square:10,18");
	p.frames(3);
	file = json::parse(p.ui->authored_bench());
	CHECK(item_in(file, "beaker_250ml")->at("at") != was);
	screen_is_file(*p.ui, "moved");

	// the salt to the outbox: out of the file
	p.drag("item:sodium_chloride", "outbox");
	p.frames(3);
	file = json::parse(p.ui->authored_bench());
	CHECK(item_in(file, "sodium_chloride") == nullptr);
	CHECK(!p.item("beaker_250ml").id.empty());
	screen_is_file(*p.ui, "sent away");

	// kept: its name typed at a person's pace, the two files for the host
	p.click("author:keep");
	p.frames(6);
	for (const char c : std::string("my_bench")) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		p.frames(4);
	}
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(3);
	const std::vector<lab::exports::File> files = p.ui->take_authored();
	REQUIRE(files.size() == 2);
	CHECK(files[0].name == "experiments.json");
	CHECK(files[1].name == "my_bench/bench.json");
	CHECK(json::parse(files[1].text) == json::parse(p.ui->authored_bench()));
	const json catalogue = json::parse(files[0].text);
	CHECK(catalogue.at("experiments").size() == 1);
	CHECK(catalogue.at("experiments").at(0).at("bench") == "my_bench/bench.json");
	CHECK(p.ui->take_authored().empty()); // (once)
	CHECK(p.drawn("authoring my_bench"));

	// left (kept: at once), the list open; Yours: played, then authored again
	p.click("author:leave");
	p.frames(3);
	CHECK(!p.ui->authoring());
	REQUIRE_MESSAGE(p.ui->choose("my_bench", why), why);
	CHECK(p.item("beaker_250ml").place == "bench");
	CHECK(!p.supplied("sodium_chloride")); // (the palette is the author's)
	p.click("menu:experiments");
	p.frames(10);
	CHECK(p.drawn("yours"));
	p.click("menu:author:my_bench");
	p.frames(3);
	REQUIRE(p.ui->authoring());
	CHECK(p.drawn("authoring my_bench"));
	CHECK(json::parse(p.ui->authored_bench()) == json::parse(files[1].text));

	// a host's next run: the catalogue read again, the bench beside it
	pupil::Pupil next;
	REQUIRE_MESSAGE(next.ui->experiments(demo_catalogue(), why), why);
	REQUIRE_MESSAGE(next.ui->authored(files[0].text, why, [&](const std::string &path) -> std::optional<std::string> {
		return path == "my_bench/bench.json" ? std::optional<std::string>(files[1].text) : std::nullopt;
	}),
			why);
	REQUIRE_MESSAGE(next.ui->choose("my_bench", why), why);
	CHECK(next.ui->lab().digest() == opened(files[1].text, "kept")->digest());
}

TEST_CASE("author: an experiment's bench authored with its limits kept, not applied; a refused gesture undone and said; leaving unkept asks once (Stage 220)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(demo_catalogue(), why), why);
	REQUIRE_MESSAGE(p.ui->choose("limited", why), why);
	CHECK(!on_screen(*p.ui, "debug"));
	REQUIRE_MESSAGE(p.ui->author("limited", why), why);
	CHECK(on_screen(*p.ui, "debug")); // (not applied while authoring)
	CHECK(json::parse(p.ui->authored_bench()).at("limits") == json{ { "debug", false } });
	screen_is_file(*p.ui, "limited");

	// a command that passes time: undone, said, the file as it was
	const std::string before = p.ui->authored_bench();
	const json tip = { { "do", "tip" }, { "species", "malachite" }, { "from", "jar" }, { "to", "flask" }, { "all", true } };
	REQUIRE_MESSAGE(p.ui->lab().command(tip.dump(), why), why);
	p.frames(2);
	json file = json::parse(p.ui->authored_bench());
	REQUIRE(file.contains("setup")); // (a tip: kept in the setup, no time passed)
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do": "attach", "item": "balloon", "to": "flask"})", why), why);
	p.frames(2);
	CHECK(p.ui->message().find("arranging passes no time") != std::string::npos);
	CHECK(json::parse(p.ui->authored_bench()) == file);
	CHECK(p.ui->lab().view().ticks == 0);
	screen_is_file(*p.ui, "refused");

	// leaving with what was not kept: asked once, then left; played as the file says (its limits applied)
	p.click("author:leave");
	p.frames(2);
	CHECK(p.ui->authoring());
	CHECK(p.drawn("leave?"));
	p.click("author:leave");
	p.frames(2);
	CHECK(!p.ui->authoring());
	CHECK(!on_screen(*p.ui, "debug"));
	CHECK(json::parse(before) != file);
}

TEST_CASE("author: a name the game's catalogue holds, or one of other characters, is not kept; any other lab opened ends the authoring (Stage 220)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(demo_catalogue(), why), why);
	REQUIRE_MESSAGE(p.ui->author("", why), why);
	p.click("author:keep");
	for (const char c : std::string("demo")) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
	}
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
	CHECK(p.ui->take_authored().empty());
	CHECK(p.ui->message().find("one of the game's experiments") != std::string::npos);
	for (int k = 0; k < 4; ++k) {
		p.ui->key(lab::Ui::KeyBackspace);
	}
	p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(' ')); // (not a name's: not typed)
	p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>('x'));
	p.ui->key(lab::Ui::KeyEnter);
	CHECK(p.ui->take_authored().size() == 2);
	REQUIRE_MESSAGE(p.ui->choose("demo", why), why);
	CHECK(!p.ui->authoring());
	CHECK(on_screen(*p.ui, "pause"));
	CHECK(!p.ui->author("nothing_such", why));
}

TEST_CASE("author: played at a person's pace (data/plays/author.json): a new bench, a beaker and a jar found by the search and set down, moved, sent away, kept by a name typed, played from the list (Stage 220)") {
	pupil::Pupil p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(demo_catalogue(), why), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(pupil::read("data/plays/author.json"), play, why), why);
	std::map<std::string, std::string> files_at; // the file at each mark's last frame
	std::vector<lab::exports::File> kept;
	for (int i = 0; i < 4000 && play.next(*p.ui); ++i) {
		p.ui->frame(1.0 / 60.0);
		if (!play.mark().empty() && p.ui->authoring()) {
			files_at[play.mark()] = p.ui->authored_bench();
			CHECK_MESSAGE(p.ui->lab().view().ticks == 0, play.mark() << ": time passed while authoring");
		}
		for (lab::exports::File &f : p.ui->take_authored()) {
			kept.push_back(std::move(f));
		}
	}
	CHECK(play.over());
	CHECK_MESSAGE(play.missed().empty(), "not on the screen when its step came: " << play.missed());
	CHECK_MESSAGE(play.refused().empty(), play.refused());
	REQUIRE(files_at.count("salt") == 1);
	CHECK(item_in(json::parse(files_at["beaker"]), "beaker_250ml") != nullptr);
	CHECK(item_in(json::parse(files_at["salt"]), "sodium_chloride") != nullptr);
	CHECK(item_in(json::parse(files_at["moved"]), "beaker_250ml")->at("at") != item_in(json::parse(files_at["salt"]), "beaker_250ml")->at("at"));
	CHECK(item_in(json::parse(files_at["away"]), "sodium_chloride") == nullptr);
	REQUIRE(kept.size() == 2);
	CHECK(kept[1].name == "salt_bench/bench.json");
	CHECK(json::parse(kept[1].text) == json::parse(files_at["away"]));
	CHECK(!p.ui->authoring());
	CHECK(p.ui->experiment() == "salt_bench");
	CHECK(p.item("beaker_250ml").place == "bench");
}
