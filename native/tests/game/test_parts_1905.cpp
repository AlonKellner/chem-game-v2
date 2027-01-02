// (Stage 1905, GAME_SPEC §13.3; the user, 2026-12-31: "I want parts to occupy a 2x2 square on the grid, and I want them to be more
// similar to other instruments") a part's footprint, a save from when it was one square laid out anew, a circuit's inside doubled.
#include "lab/lab.hpp"
#include "lab/signals.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> bench() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/demo.json");
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	auto made = lab::Lab::open(text.str(), why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

std::string refused(lab::Lab &l, const std::string &command) {
	std::string why;
	CHECK_MESSAGE(!l.command(command, why), command);
	return why;
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return {};
}

std::unique_ptr<lab::Lab> loaded(const std::string &save) {
	std::string why;
	auto l = lab::Lab::load(save, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

// every part's place set in a save, as an older game wrote it
json &part_of(json &save, const std::string &id) {
	json *found = nullptr;
	for (json &p : save.at("bench").at("signals").at("parts")) {
		found = p.at("id") == id ? &p : found;
	}
	REQUIRE(found != nullptr);
	return *found;
}

bool apart(const lab::ItemView &a, const lab::ItemView &b) { return a.col + a.w <= b.col || b.col + b.w <= a.col || a.row + a.h <= b.row || b.row + b.h <= a.row; }

// nothing on the bench stands over a part, and every part is on the bench
void check_apart(const lab::Lab &l) {
	const lab::LabView v = l.view();
	for (size_t i = 0; i < v.items.size(); ++i) {
		const lab::ItemView &a = v.items[i];
		if (a.part.id.empty() || a.place != "bench") {
			continue;
		}
		CHECK(a.col >= 0);
		CHECK(a.row >= 0);
		CHECK(a.col + a.w <= v.cols);
		CHECK(a.row + a.h <= v.rows);
		for (size_t j = 0; j < v.items.size(); ++j) {
			if (j != i && v.items[j].place == "bench" && v.items[j].col >= 0 && v.items[j].kind != "mark") {
				CHECK_MESSAGE(apart(a, v.items[j]), a.id << " and " << v.items[j].id);
			}
		}
	}
}

} // namespace

TEST_CASE("parts: a part stands on two squares by two, and no other stands on any of them (Stage 1905)") {
	auto l = bench();
	must(*l, R"({"do": "part", "kind": "timer", "at": [3, 1]})");
	CHECK(item(*l, "timer1").w == 2);
	CHECK(item(*l, "timer1").h == 2);
	for (const char *at : { "[4, 1]", "[3, 2]", "[4, 2]", "[2, 0]", "[3, 1]" }) {
		CHECK(refused(*l, std::string(R"({"do": "part", "kind": "alarm", "at": )") + at + "}").find("\"timer1\" stands there") != std::string::npos);
	}
	must(*l, R"({"do": "part", "kind": "alarm", "at": [5, 1]})"); // beside it, touching
	const int cols = l->view().cols;
	CHECK(refused(*l, R"({"do": "part", "kind": "alarm", "at": [)" + std::to_string(cols - 1) + ", 1]}").find("off the bench") != std::string::npos);
	must(*l, R"({"do": "part", "kind": "alarm", "at": [)" + std::to_string(cols - 2) + ", 1]}");
	CHECK(refused(*l, R"({"do": "move", "items": ["timer1"], "by": [1, 0]})").find("stands where") != std::string::npos);
	check_apart(*l);
}

TEST_CASE("parts: a save from when a part was one square opens, its parts on free squares near where they stood, its wires kept; saved again it moves nothing (Stage 1905)") {
	auto l = bench();
	must(*l, R"({"do": "part", "kind": "timer", "at": [3, 1]})");
	must(*l, R"({"do": "part", "kind": "monitor", "at": [6, 1]})");
	must(*l, R"({"do": "part", "kind": "alarm", "at": [9, 1]})");
	must(*l, R"({"do": "part", "kind": "alarm", "at": [12, 1]})");
	must(*l, R"({"do": "wire", "from": "timer1", "to": "alarm1"})");
	const std::string was = l->digest();
	json save = json::parse(l->save());
	part_of(save, "timer1").at("at") = { 3, 1 };
	part_of(save, "monitor1").at("at") = { 4, 1 }; // as close as they could stand
	part_of(save, "alarm1").at("at") = { 4, 2 };
	part_of(save, "alarm2").at("at") = { l->view().cols - 1, 5 }; // in the last column
	auto old = loaded(save.dump());
	CHECK(old->digest() == was); // (where a part stands is not the world)
	check_apart(*old);
	REQUIRE(old->view().wires.size() == 1);
	CHECK(old->view().wires.front().from == "timer1");
	CHECK(old->view().wires.front().to == "alarm1");
	CHECK(item(*old, "alarm2").col == l->view().cols - 2); // a square in, no farther
	CHECK(item(*old, "alarm2").row == 5);
	for (const char *id : { "timer1", "monitor1", "alarm1" }) {
		CHECK(std::abs(item(*old, id).col - 4) <= 4);
		CHECK(std::abs(item(*old, id).row - 1) <= 4);
	}
	const std::vector<lab::Notice> said = old->view().notices;
	CHECK(std::count_if(said.begin(), said.end(), [](const lab::Notice &n) { return n.says.find("parts are larger") != std::string::npos; }) == 1);
	for (const char *id : { "timer1", "monitor1", "alarm1", "alarm2" }) { // (the notice names each that moved, and no other)
		const int was_col = id == std::string("timer1") ? 3 : id == std::string("alarm2") ? l->view().cols - 1 : 4, was_row = id == std::string("alarm1") ? 2 : id == std::string("alarm2") ? 5 : 1;
		const bool moved = item(*old, id).col != was_col || item(*old, id).row != was_row;
		CHECK_MESSAGE(std::any_of(said.begin(), said.end(), [&](const lab::Notice &n) { return n.says.find("parts are larger") != std::string::npos && n.says.find(id) != std::string::npos; }) == moved, id);
	}
	auto again = loaded(old->save());
	for (const char *id : { "timer1", "monitor1", "alarm1", "alarm2" }) {
		CHECK(item(*again, id).col == item(*old, id).col);
		CHECK(item(*again, id).row == item(*old, id).row);
	}
	CHECK(again->view().notices.size() == said.size());
}

TEST_CASE("parts: a circuit from when a part was one square opens with its places doubled; one made now is left as it is (Stage 1905)") {
	auto l = bench();
	must(*l, R"({"do": "part", "kind": "timer", "at": [3, 1]})");
	must(*l, R"({"do": "part", "kind": "monitor", "at": [5, 3]})");
	must(*l, R"({"do": "circuit", "parts": ["timer1", "monitor1"]})");
	CHECK(item(*l, "circuit1").w == 2);
	auto same = loaded(l->save());
	CHECK(item(*same, "circuit1").part.inner_w == item(*l, "circuit1").part.inner_w);
	CHECK(item(*same, "monitor1").col == item(*l, "monitor1").col);
	json save = json::parse(l->save());
	part_of(save, "circuit1").at("inner") = { 6, 4 };
	part_of(save, "monitor1").at("at") = { 1, 0 };
	auto old = loaded(save.dump());
	CHECK(item(*old, "circuit1").part.inner_w == 12);
	CHECK(item(*old, "circuit1").part.inner_h == 8);
	CHECK(item(*old, "timer1").col == 0);
	CHECK(item(*old, "monitor1").col == 2);
	CHECK(item(*old, "monitor1").row == 0);
	must(*old, R"({"do": "uncircuit", "circuit": "circuit1"})");
	check_apart(*old);
	// one thrown away in such a save comes back so too
	must(*l, R"({"do": "trash", "item": "circuit1"})");
	save = json::parse(l->save());
	for (json &p : save.at("bench").at("trash").at("parts")) {
		if (p.at("id") == "circuit1") {
			p.at("inner") = { 6, 4 };
		} else if (p.at("id") == "monitor1") {
			p.at("at") = { 1, 0 };
		}
	}
	old = loaded(save.dump());
	must(*old, R"({"do": "restore", "item": "circuit1"})");
	CHECK(item(*old, "circuit1").part.inner_w == 12);
	CHECK(item(*old, "monitor1").col == 2);
	check_apart(*old);
}

TEST_CASE("parts: where an old save's bench has no room for them all, one goes to the trash with its wires, is told of, and put back is joined as it was (Stage 1905)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [6, 2], "room": {"celsius": 20}, "items": []})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	must(*l, R"({"do": "part", "kind": "timer", "at": [0, 0]})");
	must(*l, R"({"do": "part", "kind": "monitor", "at": [2, 0]})");
	must(*l, R"({"do": "part", "kind": "alarm", "at": [4, 0]})");
	must(*l, R"({"do": "wire", "from": "timer1", "to": "monitor1"})");
	must(*l, R"({"do": "wire", "from": "monitor1", "to": "alarm1"})");
	json save = json::parse(l->save());
	save.at("bench").at("grid") = { 4, 2 };
	part_of(save, "monitor1").at("at") = { 1, 0 };
	part_of(save, "alarm1").at("at") = { 2, 0 };
	auto old = loaded(save.dump());
	check_apart(*old);
	const lab::LabView v = old->view();
	REQUIRE(v.trash.size() == 1);
	const std::string id = v.items[static_cast<size_t>(v.trash.front())].id;
	CHECK(std::count_if(v.notices.begin(), v.notices.end(), [&](const lab::Notice &n) { return n.says.find("no room on the bench for " + id + ":") != std::string::npos; }) == 1);
	// room made, and it is put back: both wires again
	const std::string away = id == "alarm1" ? "timer1" : "alarm1";
	const lab::ItemView was = item(*old, away);
	must(*old, R"({"do": "scrap", "part": ")" + away + "\"}");
	must(*old, R"({"do": "place", "item": ")" + id + R"(", "at": [)" + std::to_string(was.col) + ", " + std::to_string(was.row) + "]}");
	CHECK(item(*old, id).place == "bench");
	const std::vector<lab::Wire> wires = old->view().wires;
	CHECK(std::any_of(wires.begin(), wires.end(), [&](const lab::Wire &w) { return w.from == id || w.to == id; }));
	check_apart(*old);
}
