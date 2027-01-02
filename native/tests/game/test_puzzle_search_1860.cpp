// The puzzles' list is searched by what stands on each bench (Stage 1860, GAME_SPEC §13.7; the user, 2026-12-27: "make sure that the
// puzzle search finds puzzles with things I search, equipment like pipette or funnel, compounds like saltpetre, instruments like
// spectrophotometer"). Held over every shipped puzzle to its own file: each that has the thing is found, none that has not; what a
// secret bench keeps is never what it is found by.
#include "lab/lab.hpp"
#include "lab/search.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

using nlohmann::json;

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->frame(1.0 / 60.0);
	ui->press("menu:experiments");
	ui->frame(1.0 / 60.0);
	float x = 0.0f, y = 0.0f;
	if (!ui->locate("menu:puzzles:order", x, y)) {
		ui->press("menu:puzzles");
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(ui->locate("menu:puzzles:order", x, y));
	return ui;
}

// the rows a typed query leaves, in the list's order (scrolled through); the field emptied after
std::vector<std::string> found(lab::Ui &ui, const std::string &query) {
	for (const char c : query) {
		ui.key(lab::Ui::KeyText, static_cast<uint32_t>(c));
	}
	std::vector<std::string> out;
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui.locate("experiments:search", x, y));
	ui.pointer(x, y + 300.0f, false);
	for (int k = 0; k < 90; ++k) {
		const size_t had = out.size();
		for (const lab::a11y::Element &e : ui.elements()) {
			if (e.name.rfind("experiment:", 0) == 0 && std::find(out.begin(), out.end(), e.name.substr(11)) == out.end()) {
				out.push_back(e.name.substr(11));
			}
		}
		if (k > 0 && out.size() == had) {
			break;
		}
		ui.pan(0.0f, -84.0f);
	}
	for (size_t k = 0; k < query.size(); ++k) {
		ui.key(lab::Ui::KeyBackspace);
	}
	return out;
}

std::set<std::string> having(const std::function<bool(const json &entry, const json &bench)> &has) {
	std::set<std::string> out;
	const json catalogue = json::parse(pupil::read("data/puzzles.json"));
	for (const json &e : catalogue.at("experiments")) {
		if (has(e, json::parse(pupil::read("data/" + e.at("bench").get<std::string>())))) {
			out.insert(e.at("id").get<std::string>());
		}
	}
	return out;
}

bool any_item(const json &bench, const std::function<bool(const json &)> &is) {
	return std::any_of(bench.at("items").begin(), bench.at("items").end(), is);
}

// an item that is GLASSWARE; a "funnel" is a filter funnel or a separating funnel (Stage 1960: the first bench with one)
bool is_a(const json &item, const std::string &glassware) {
	const std::string has = item.value("glassware", "");
	return has == glassware || (glassware == "filter_funnel" && has == "separating_funnel");
}

// each of MUST is found by QUERY, and nothing that is not in MAY
void holds_to(lab::Ui &ui, const std::string &query, const std::set<std::string> &must, const std::set<std::string> &may) {
	const std::vector<std::string> rows = found(ui, query);
	CAPTURE(query);
	CHECK_FALSE(must.empty());
	for (const std::string &id : must) {
		CHECK_MESSAGE(std::find(rows.begin(), rows.end(), id) != rows.end(), query << " does not find " << id);
	}
	for (const std::string &id : rows) {
		CHECK_MESSAGE(may.count(id) == 1, query << " finds " << id);
	}
}

} // namespace

TEST_CASE("puzzle search: a piece of equipment finds every puzzle that has it and no other (Stage 1860)") {
	std::unique_ptr<lab::Ui> ui = screen();
	for (const auto &[query, glassware] : std::vector<std::pair<std::string, std::string>>{ { "pipette", "pipette" }, { "funnel", "filter_funnel" }, { "measuring cylinder", "measuring_cylinder" }, { "test tube", "test_tube" } }) {
		const std::set<std::string> with = having([&, g = glassware](const json &, const json &b) { return any_item(b, [&](const json &i) { return is_a(i, g); }); });
		holds_to(*ui, query, with, with);
	}
	for (const auto &[query, kind] : std::vector<std::pair<std::string, std::string>>{ { "burner", "burner" }, { "balance", "balance" }, { "balloon", "balloon" } }) {
		const std::set<std::string> with = having([&, k = kind](const json &, const json &b) { return any_item(b, [&](const json &i) { return i.value("kind", "") == k; }); });
		const std::set<std::string> may = having([&, q = query, k = kind](const json &e, const json &b) { // (or its own words say it)
			return e.at("title").get<std::string>().find(q.substr(1)) != std::string::npos || e.value("summary", "").find(q) != std::string::npos || any_item(b, [&](const json &i) { return i.value("kind", "") == k; });
		});
		holds_to(*ui, query, with, may);
	}
}

TEST_CASE("puzzle search: a substance by its everyday name, its scientific name or its formula finds every puzzle that shows it (Stage 1860)") {
	std::unique_ptr<lab::Ui> ui = screen();
	const std::set<std::string> with = having([](const json &, const json &b) {
		return !b.value("limits", json::object()).contains("secret") &&
				any_item(b, [](const json &i) { return i.value("contents", json::object()).contains("potassium_nitrate") || i.value("contents", json::object()).contains("potassium_nitrate_aq"); });
	});
	REQUIRE(with.size() >= 5);
	for (const std::string query : { "saltpetre", "potassium nitrate", "KNO3" }) {
		const std::vector<std::string> rows = found(*ui, query);
		for (const std::string &id : with) {
			CHECK_MESSAGE(std::find(rows.begin(), rows.end(), id) != rows.end(), query << " does not find " << id);
		}
		CHECK(rows.size() < 40);
	}
	// both together, one on the bench and one in the same bench's glass
	const std::set<std::string> both = having([&](const json &e, const json &b) { return with.count(e.at("id").get<std::string>()) == 1 && any_item(b, [](const json &i) { return is_a(i, "filter_funnel"); }); });
	const std::vector<std::string> rows = found(*ui, "saltpetre funnel");
	for (const std::string &id : both) {
		CHECK_MESSAGE(std::find(rows.begin(), rows.end(), id) != rows.end(), id);
	}
	CHECK(rows.size() < with.size() + 5);
}

TEST_CASE("puzzle search: what a secret bench keeps is never among the words it is found by; its labels are (Stage 1860)") {
	int secret = 0;
	const json catalogue = json::parse(pupil::read("data/puzzles.json"));
	for (const json &e : catalogue.at("experiments")) {
		const json bench = json::parse(pupil::read("data/" + e.at("bench").get<std::string>()));
		if (!bench.value("limits", json::object()).contains("secret")) {
			continue;
		}
		++secret;
		std::string why;
		const std::unique_ptr<lab::Lab> lab = lab::Lab::open(bench.dump(), why);
		REQUIRE_MESSAGE(lab != nullptr, why);
		const chem::SpeciesTable &table = lab::table_of(lab->view().table);
		const std::vector<std::string> words = lab::search::bench_words(bench, lab->view().limits, table);
		// the same bench with nothing in any vessel whose contents it keeps, and no ids: the same words, so none of them tells
		json blank = bench;
		for (json &i : blank["items"]) {
			if (lab->view().limits.hides(i.value("id", ""), "contents")) {
				i.erase("contents");
			}
			for (json &l : i["labels"]) {
				if (l.value("type", "") == "mystery") {
					l["text"] = "asked";
					l.erase("right");
				}
			}
			i["id"] = "thing";
		}
		blank["goals"] = json::array();
		lab::Limits none;
		CHECK_MESSAGE(lab::search::bench_words(blank, none, table) == words, e.at("id").get<std::string>());
	}
	CHECK(secret >= 10);

	std::unique_ptr<lab::Ui> ui = screen();
	const std::vector<std::string> rows = found(*ui, "pipette");
	CHECK(std::find(rows.begin(), rows.end(), "hold_salt") != rows.end()); // (a secret bench's own pipette, told by its label)
}

TEST_CASE("puzzle search: as near, the puzzle whose title says it goes before one that has it on its bench; typed at a person's pace (Stage 1860)") {
	std::unique_ptr<lab::Ui> ui = screen();
	float x = 0.0f, y = 0.0f;
	for (const char c : std::string("burner")) { // eight letters a second
		ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		for (int f = 0; f < 8; ++f) {
			ui->frame(1.0 / 60.0);
		}
	}
	REQUIRE(ui->locate("experiment:one_burner", x, y));
	float other = 0.0f, oy = 0.0f;
	REQUIRE(ui->locate("experiment:water_three_ways", other, oy)); // the 16th, with a burner on its bench
	CHECK(y < oy); // the 18th, whose title says "burner", over it
	for (int f = 1; f <= 30; ++f) { // the row, by a hand that glides half a second
		ui->pointer(960.0f + (x - 960.0f) * static_cast<float>(f) / 30.0f, 1000.0f + (y - 1000.0f) * static_cast<float>(f) / 30.0f, false);
		ui->frame(1.0 / 60.0);
	}
	for (int f = 0; f < 12; ++f) {
		ui->pointer(x, y, f < 6);
		ui->frame(1.0 / 60.0);
	}
	CHECK(ui->experiment() == "one_burner");
}

TEST_CASE("puzzle search: two words by the keys alone, their focus on a tab as the typing begins: the space is a letter; on a row it opens it (Stage 1860)") {
	std::unique_ptr<lab::Ui> ui = screen();
	const auto type = [&](const std::string &words) {
		for (const char c : words) {
			ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
			for (int f = 0; f < 8; ++f) {
				ui->frame(1.0 / 60.0);
			}
		}
	};
	const auto rows = [&]() {
		std::set<std::string> out;
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name.rfind("experiment:", 0) == 0) {
				out.insert(e.name.substr(11));
			}
		}
		return out;
	};
	ui->focus("menu:packs");
	type("measuring cylinder");
	CHECK(ui->focused() == "experiments:search");
	const std::set<std::string> with = having([](const json &, const json &b) { return any_item(b, [](const json &i) { return i.value("glassware", "") == "measuring_cylinder"; }); });
	CHECK(rows() == with);
	REQUIRE(with.count("bead_hangs") == 1);
	ui->focus("experiment:bead_hangs");
	ui->key(lab::Ui::KeyText, static_cast<uint32_t>(' '));
	ui->frame(1.0 / 60.0);
	CHECK(ui->experiment() == "bead_hangs");
}
