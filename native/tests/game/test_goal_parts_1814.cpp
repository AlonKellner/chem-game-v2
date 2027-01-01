// (Stage 1814, GAME_SPEC §13.5 "A goal of several parts") a goal of two or more terms: its bar the geometric mean of its terms'
// shares, and under its row the part furthest from met, in words; its name opens its card and its page; nothing on a secret bench.
#include "lab/lab.hpp"
#include "lab/names.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {
using J = nlohmann::json;

std::unique_ptr<lab::Ui> opened(const std::string &bench) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}
void frames(lab::Ui &ui, int n) {
	for (int f = 0; f < n; ++f) {
		ui.frame(1.0 / 60.0);
	}
}
void must(lab::Ui &ui, const J &c) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(c.dump(), why), c.dump() << ": " << why);
}
std::string told(lab::Ui &ui, const std::string &goal) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name == "goals:" + goal) {
			return e.value;
		}
	}
	return "no row";
}
// the text the screen draws that is WHOLE, and where; its strength too
struct Drawn {
	float x = 0.0f, y = 0.0f;
	int alpha = 0;
};
std::optional<Drawn> drawn(lab::Ui &ui, const std::string &whole) {
	const lab::DrawList &d = ui.draw();
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && (c.color & 0xffu) != 0 && whole == d.text.c_str() + c.first) {
			return Drawn{ c.x, c.y, static_cast<int>(c.color & 0xffu) };
		}
	}
	return std::nullopt;
}
J pour(const std::string &from, const std::string &to, double ml) { return { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } }; }
const J SECOND = { { "do", "wait" }, { "seconds", 1 } };

// a cup of salt water and a cup of water over an empty dish that is asked for 20 g of water and next to no chloride, and a second goal under it
std::string dish_bench() {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "salt", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"water": {"g": 50}, "sodium_chloride_aq": {"mol": 0.05}}},
		{"id": "pure", "at": [8, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "contents": {"water": {"g": 100}}},
		{"id": "dish", "at": [16, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80}],
	"goals": [
		{"id": "clean", "name": "20 g of clean water", "slot": 1, "item": "dish", "terms": [
			{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 20},
			{"quantity": {"what": "chloride_ion", "measure": "g"}, "compare": "at_most", "value": 0.1}]},
		{"id": "under", "name": "the cup left as it is", "slot": 2, "item": "pure", "terms": [
			{"quantity": {"what": "water", "measure": "g"}, "compare": "at_least", "value": 200}]}]})";
}
lab::Goal goal(lab::Ui &ui, const std::string &id) {
	for (const lab::Goal &g : ui.lab().view().goals) {
		if (g.id == id) {
			return g;
		}
	}
	FAIL("no goal " << id);
	return {};
}
// every shipped puzzle's bench that has goals
std::vector<J> benches() {
	std::vector<J> out;
	const J catalogue = J::parse(pupil::read("data/puzzles.json"));
	for (const J &e : catalogue.at("experiments")) {
		if (e.contains("bench")) {
			J bench = J::parse(pupil::read("data/" + e.at("bench").get<std::string>()));
			if (bench.contains("goals")) {
				out.push_back(std::move(bench));
			}
		}
	}
	return out;
}
} // namespace

TEST_CASE("goal parts: the bar is the geometric mean of the parts' shares, a part at nothing holds it at 0, and it is full only when the goal is met (Stage 1814)") {
	auto ui = opened(dish_bench());
	frames(*ui, 30);
	CHECK(told(*ui, "clean") == "0 %"); // (no water yet; and nothing under the row: the dish is empty)
	must(*ui, pour("salt", "dish", 10));
	must(*ui, SECOND);
	frames(*ui, 60);
	double water = 0.0, chloride = 0.0;
	for (const lab::ItemView &v : ui->lab().view().items) {
		if (v.id == "dish") {
			water = lab::grams(v, "water");
			chloride = lab::grams(v, "chloride_ion");
		}
	}
	REQUIRE(water > 5.0);
	REQUIRE(chloride > 0.2);
	CHECK(goal(*ui, "clean").progress == doctest::Approx(std::sqrt(water / 20.0 * 0.1 / chloride)).epsilon(1e-6));
	CHECK_FALSE(goal(*ui, "clean").met);
	// the water met, the chloride not: under full, and not met
	must(*ui, pour("pure", "dish", 30));
	must(*ui, SECOND);
	CHECK_FALSE(goal(*ui, "clean").met);
	CHECK(goal(*ui, "clean").progress < 1.0);
	CHECK(goal(*ui, "clean").progress == doctest::Approx(std::sqrt(0.1 / chloride)).epsilon(0.02));
}

TEST_CASE("goal parts: at a person's pace: the part furthest from met comes in under its row by frames and the row below makes room by frames; a rest on its name opens its card, a press its page, which begins with what it is in plain words (Stage 1814)") {
	auto ui = opened(dish_bench());
	frames(*ui, 40);
	CHECK_FALSE(drawn(*ui, "chloride ion"));
	float x = 0.0f, y0 = 0.0f, y1 = 0.0f;
	REQUIRE(ui->locate("goals:under", x, y0));
	must(*ui, pour("salt", "dish", 15));
	float last_y = y0, most_step = 0.0f;
	int last_a = 0, most_a = 0;
	for (int f = 0; f < 120; ++f) {
		ui->frame(1.0 / 60.0);
		float y = 0.0f;
		REQUIRE(ui->locate("goals:under", x, y));
		most_step = std::max(most_step, std::fabs(y - last_y));
		last_y = y;
		const auto d = drawn(*ui, "chloride ion");
		most_a = std::max(most_a, std::abs((d ? d->alpha : 0) - last_a));
		last_a = d ? d->alpha : 0;
	}
	y1 = last_y;
	CHECK(y1 - y0 > 10.0f);
	CHECK_MESSAGE(most_step < 3.0f, "the row under it moved " << most_step << " px in a frame");
	CHECK_MESSAGE(most_a < 90, "its words' strength jumped " << most_a << " of 255 in a frame");
	CHECK(told(*ui, "clean").find("furthest from met: chloride ion: ") != std::string::npos);
	CHECK(told(*ui, "clean").find("at most 0.100 g") != std::string::npos);
	const auto name = drawn(*ui, "chloride ion");
	REQUIRE(name);
	// the pointer rests on the name: its card, with the plain words; a press: its page, with them too
	ui->pointer(name->x + 20.0f, name->y - 4.0f, false);
	frames(*ui, 60);
	const lab::SubstanceName *n = lab::name_of("chloride_ion");
	REQUIRE(n != nullptr);
	const std::string begins = n->plain.substr(0, 20);
	const auto says = [&] {
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && (c.color & 0xffu) > 200 && std::string(d.text.c_str() + c.first).starts_with(begins)) {
				return true;
			}
		}
		return false;
	};
	CHECK(says());
	CHECK(ui->compendium_page().empty());
	{ // the card stands under the line: the row, the name and its figures stay readable
		const auto cards = ui->name_cards();
		REQUIRE(cards.size() == 1);
		CHECK(cards.front().y > name->y);
		CHECK(cards.front().y < name->y + 40.0f);
	}
	ui->pointer(name->x + 20.0f, name->y - 4.0f, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(name->x + 20.0f, name->y - 4.0f, false);
	frames(*ui, 60);
	CHECK(ui->compendium_page() == "chloride_ion");
	ui->pointer(960.0f, 1000.0f, false);
	frames(*ui, 60);
	CHECK(says());
}

TEST_CASE("goal parts: two parts about as far from met do not take turns: the part told stays until it is met or another is clearly further off (Stage 1814)") {
	auto ui = opened(dish_bench());
	frames(*ui, 30);
	must(*ui, pour("salt", "dish", 6)); // (water 6 of 20: 0.3; chloride 0.21 over 0.1: 0.47: the water is told)
	must(*ui, SECOND);
	frames(*ui, 60);
	REQUIRE(told(*ui, "clean").find("furthest from met: water") != std::string::npos);
	int turns = 0;
	std::string last = "water";
	for (int k = 0; k < 20; ++k) { // (a drop or so at a time past where the two cross)
		must(*ui, pour("salt", "dish", 0.5));
		must(*ui, SECOND);
		frames(*ui, 20);
		const std::string now = told(*ui, "clean").find("met: water") != std::string::npos ? "water" : "chloride";
		turns += now != last ? 1 : 0;
		last = now;
	}
	CHECK(turns == 1);
	CHECK(last == "chloride"); // (by then clearly further off)
}

TEST_CASE("goal parts: no shipped puzzle opens with the line standing (Stage 1814)") {
	int several = 0;
	for (const J &bench : benches()) {
		auto ui = opened(bench.dump());
		frames(*ui, 3); // (what is told is not eased)
		for (const lab::Goal &g : ui->lab().view().goals) {
			several += g.terms.size() > 1 ? 1 : 0;
			CHECK_MESSAGE(told(*ui, g.id).find("furthest") == std::string::npos, g.id);
		}
	}
	CHECK(several > 80);
}

TEST_CASE("goal parts: a secret puzzle never has the line, whatever is poured into its goals' vessels (Stage 1814)") {
	int secret = 0, poured = 0;
	for (const J &bench : benches()) {
		if (!bench.contains("limits") || !bench.at("limits").contains("secret")) {
			continue;
		}
		++secret;
		auto ui = opened(bench.dump());
		frames(*ui, 3);
		REQUIRE(ui->lab().view().secret);
		// every cup a little into every goal's vessel
		for (const J &g : bench.at("goals")) {
			const std::string item = g.value("item", std::string());
			for (const J &i : bench.at("items")) {
				std::string why;
				if (!item.empty() && i.contains("contents") && i.at("id") != item) { // (a lump or a full cup pours nothing: refused)
					poured += ui->lab().command(pour(i.at("id").get<std::string>(), item, 2).dump(), why) ? 1 : 0;
				}
			}
		}
		must(*ui, SECOND);
		frames(*ui, 30);
		for (const J &g : bench.at("goals")) {
			const std::string id = g.at("id").get<std::string>();
			CHECK_MESSAGE(told(*ui, id).find("furthest") == std::string::npos, id);
			CHECK_MESSAGE(told(*ui, id).find('%') == std::string::npos, id << ": " << told(*ui, id)); // (the bar would tell the same by its jump)
		}
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			// (a row's lower edge, 4 px high, filled in its open blue: none of it)
			CHECK_FALSE((c.type == lab::DrawCommand::Rect && c.h == 4.0f && c.w > 0.0f && c.x < 420.0f && c.y < 300.0f && (c.color >> 8) == 0x1f6ba5u));
			if (c.type == lab::DrawCommand::Text && c.x < 420.0f && c.y < 300.0f) {
				CHECK(std::string(d.text.c_str() + c.first).find(" now, ") == std::string::npos);
				CHECK(std::string(d.text.c_str() + c.first).find(" %") == std::string::npos);
			}
		}
	}
	CHECK(secret >= 12);
	CHECK(poured > 20);
}
