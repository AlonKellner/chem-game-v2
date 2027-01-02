// (Stage 1840, GAME_SPEC §13.5 "A spoilt bench") ten puzzles say when a mistake has lost them for good: each mistake played brings its card, the
// puzzle's own solution never does, nor does a bench that a further move can still win.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> bench(const std::string &puzzle) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/" + puzzle + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, puzzle << ": " << why);
	return l;
}
void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
json pour(const char *from, const char *to) { return { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } }; }
json pour_ml(const char *from, const char *to, double ml) { return { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } }; }
json tip(const char *from, const char *to, const char *what) { return { { "do", "tip" }, { "from", from }, { "to", to }, { "species", what }, { "all", true } }; }
json stir(const char *v, bool on = true) { return { { "do", "stir" }, { "vessel", v }, { "on", on } }; }
json wait(double s) { return { { "do", "wait" }, { "seconds", s } }; }

// the spoils of a bench that have been met, by id
std::vector<std::string> spoilt(const lab::Lab &l) {
	std::vector<std::string> out;
	for (const lab::Goal &s : l.view().spoils) {
		if (s.spoilt) {
			out.push_back(s.id);
		}
	}
	return out;
}
bool all_met(const lab::Lab &l) {
	const lab::LabView v = l.view();
	return !v.goals.empty() && std::all_of(v.goals.begin(), v.goals.end(), [](const lab::Goal &g) { return g.met; });
}
std::vector<std::string> after(const std::string &puzzle, const std::vector<json> &moves) {
	auto l = bench(puzzle);
	CHECK_MESSAGE(spoilt(*l).empty(), puzzle << ": spoilt as it opens");
	for (const json &m : moves) {
		must(*l, m);
	}
	return spoilt(*l);
}
using Ids = std::vector<std::string>;

} // namespace

TEST_CASE("mistake hints: the mistake each puzzle's own explanation tells first, or the one that loses it, played on its bench, is said (Stage 1840)") {
	CHECK(after("pour_apart", { pour("acid", "layers"), wait(2) }) == Ids{ "mixed" });
	CHECK(after("pour_apart", { pour("acid", "cup_a"), pour("layers", "cup_a"), wait(2) }) == Ids{ "mixed" });
	CHECK(after("no_room", { pour("acid", "cup_a"), wait(2) }) == Ids{ "mixed" });
	CHECK(after("no_room", { pour("acid", "cup_b"), pour_ml("cup_a", "cup_b", 30), wait(2) }) == Ids{ "mixed" });
	CHECK(after("wrong_kept", { pour_ml("water", "jar_1", 25), pour("water", "jar_2"), stir("jar_1"), stir("jar_2"), wait(60) }) == Ids{ "salt_gone" });
	CHECK(after("pink_washed", { pour("water", "powder"), stir("powder"), wait(900) }) == Ids{ "pink_gone" });
	CHECK(after("pink_saved", { pour("acid", "powder"), stir("powder"), wait(900) }) == Ids{ "pink_gone" });
	CHECK(after("chalk_with_acid", { pour("acid", "pile"), stir("pile"), wait(120) }) == Ids{ "chalk_gone" });
	CHECK(after("spend_the_acid", { pour_ml("acid", "pile_2", 15), pour("acid", "pile_1"), stir("pile_2"), wait(600) }) == Ids{ "chalk_gone" });
	CHECK(after("balloon_full", { pour("acid", "flask"), tip("chalk", "flask", "calcium_carbonate"), wait(120) }) == Ids{ "gas_gone" });
	CHECK(after("rust_clean", { pour("acid", "powder"), stir("powder"), wait(900) }) == Ids{ "rust_gone" });
	CHECK(after("salt_from_two", { pour("acid", "dish"), { { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } }, { { "do", "valve" }, { "burner", "burner" }, { "to", 0.2 } }, wait(900) }) == Ids{ "acid_gone" });
}

TEST_CASE("mistake hints: no puzzle's own solution brings its card, of every puzzle that declares a mistake (Stage 1840)") {
	const json all = json::parse(pupil::read("native/tests/data/puzzle_solutions.json")).at("solutions");
	int declared = 0;
	for (const auto &[id, moves] : all.items()) {
		const json file = json::parse(pupil::read("data/puzzles/" + id + ".json"));
		if (!file.contains("spoils")) {
			continue;
		}
		++declared;
		CAPTURE(id);
		auto l = bench(id);
		for (const json &m : moves) {
			must(*l, m);
			REQUIRE_MESSAGE(spoilt(*l).empty(), id << ": spoilt by its own solution at " << m.dump());
		}
		CHECK(all_met(*l));
	}
	CHECK(declared >= 14);
}

TEST_CASE("mistake hints: a bench that can still be won says nothing: the acid on the pile to keep, while the other pile is dry and its chalk can be tipped over; one jar of two wetted; one try of each (Stage 1840)") {
	auto l = bench("spend_the_acid");
	for (const json &m : { pour("acid", "pile_2"), stir("pile_2"), wait(300), stir("pile_2", false) }) {
		must(*l, m);
	}
	CHECK(spoilt(*l).empty());
	for (const json &m : { tip("pile_1", "pile_2", "calcium_carbonate"), stir("pile_2"), wait(300), stir("pile_2", false), wait(1800), pour_ml("pile_2", "cup_2", 29), wait(60) }) {
		must(*l, m);
	}
	CHECK(spoilt(*l).empty());
	CHECK(all_met(*l)); // (the way back, to its end)
	CHECK(after("wrong_kept", { pour("water", "jar_1"), stir("jar_1"), wait(60) }).empty());
	CHECK(after("salt_from_two", { pour_ml("acid", "dish", 2), { { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } }, { { "do", "valve" }, { "burner", "burner" }, { "to", 0.2 } }, wait(300) }).empty()); // the first hint's "a little"
	CHECK(after("pour_apart", { pour("layers", "cup_c"), wait(2) }).empty()); // too much into C is poured back
	CHECK(after("no_room", { stir("cup_a"), wait(60) }).empty());
	CHECK(after("balloon_full", { { { "do", "attach" }, { "item", "balloon" }, { "to", "flask" } }, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "flask" } }, { { "do", "valve" }, { "burner", "burner" }, { "to", 0.1 } }, wait(120) }).empty());
}

TEST_CASE("mistake hints: what is put in Storage is not lost, what is thrown away is; and a saved bench keeps its mistakes as they were declared (Stage 1840)") {
	for (const auto &[puzzle, vessel] : { std::pair<const char *, const char *>{ "pink_washed", "powder" }, { "chalk_with_acid", "pile" }, { "wrong_kept", "jar_1" }, { "rust_clean", "powder" } }) {
		CAPTURE(puzzle);
		auto l = bench(puzzle);
		must(*l, { { "do", "stow" }, { "item", vessel } });
		must(*l, wait(120));
		CHECK(spoilt(*l).empty());
	}
	auto thrown = bench("pink_washed");
	must(*thrown, { { "do", "trash" }, { "item", "powder" } });
	must(*thrown, wait(60));
	CHECK(spoilt(*thrown) == Ids{ "pink_gone" });
	auto l = bench("spend_the_acid");
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->view().spoils == l->view().spoils);
	CHECK(again->view().spoils.at(0).terms.at(0).quantity.item == "pile_2");
	for (const json &m : { pour_ml("acid", "pile_2", 15), pour("acid", "pile_1"), stir("pile_2"), wait(600) }) {
		must(*again, m);
	}
	CHECK(spoilt(*again) == Ids{ "chalk_gone" });
}

TEST_CASE("mistake hints: only a spoil's term names its own thing, and that thing is on the bench (Stage 1840)") {
	json b = json::parse(pupil::read("data/puzzles/spend_the_acid.json"));
	std::string why;
	b["spoils"][0]["terms"][0]["quantity"]["item"] = "pile_9";
	CHECK(lab::Lab::open(b.dump(), why) == nullptr);
	CHECK(why.find("chalk_gone") != std::string::npos);
	b = json::parse(pupil::read("data/puzzles/spend_the_acid.json"));
	b["goals"][0]["terms"][0]["quantity"]["item"] = "pile_2";
	CHECK(lab::Lab::open(b.dump(), why) == nullptr);
	CHECK(why.find("only a spoil") != std::string::npos);
}

TEST_CASE("mistake hints at a person's pace: the acid on the chalk, and the card says what was lost and asks the next question; the hand goes to \"start again\" and the pile is whole (Stage 1840)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/chalk_with_acid.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	frames(30);
	float x = 0.0f, y = 0.0f;
	must(ui->lab(), pour("acid", "pile"));
	must(ui->lab(), stir("pile"));
	frames(60);
	CHECK_FALSE(ui->locate("spoilt:card", x, y)); // (not at once: it is lost for half a minute first)
	must(ui->lab(), wait(60));
	frames(40);
	std::string card;
	for (const lab::a11y::Element &e : ui->elements()) {
		card += e.name == "spoilt:card" ? e.label + " " + e.value : "";
	}
	CHECK(card.find("the acid took the chalk") != std::string::npos);
	CHECK(card.find("what could the acid meet before it meets the pile?") != std::string::npos);
	REQUIRE(ui->locate("spoilt:again", x, y));
	for (int f = 1; f <= 30; ++f) {
		const float s = static_cast<float>(f) / 30.0f;
		ui->pointer(960.0f + (x - 960.0f) * s, 300.0f + (y - 300.0f) * s, false);
		frames(1);
	}
	ui->pointer(x, y, true);
	frames(3);
	ui->pointer(x, y, false);
	frames(40);
	CHECK_FALSE(ui->locate("spoilt:card", x, y));
	CHECK(spoilt(ui->lab()).empty());
}
