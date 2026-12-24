// A clamped vessel (GAME_SPEC §13.10, Stage 1199): a puzzle's fixed cup, never lifted or moved; poured from and into,
// heated and stirred where it stands
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <string>

using nlohmann::json;

namespace {

// a clamped cup of water, a free one, a burner and a balance
std::string clamped_bench() {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "salt_cup", "at": [0, 0], "kind": "vessel", "glassware": "beaker", "label": "salt", "clamped": true, "volume_ml": 50, "wall": "glass", "wall_g": 30, "contents": {"water": {"g": 20}}},
		{"id": "jug", "at": [4, 0], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30, "contents": {"water": {"g": 10}}},
		{"id": "burner", "at": [8, 0], "kind": "burner", "celsius": 1927, "conductance": 0.25},
		{"id": "scale", "at": [12, 0], "kind": "balance"}]})";
}

std::unique_ptr<lab::Lab> open_bench(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const json &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command.dump(), why), command.dump() << ": " << why);
}

std::string refused(lab::Lab &l, const json &command) {
	std::string why;
	const std::string before = l.digest();
	CHECK_FALSE_MESSAGE(l.command(command.dump(), why), command.dump());
	CHECK(l.digest() == before);
	return why;
}

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &x : v.items) {
		if (x.id == id) {
			return x;
		}
	}
	FAIL("no item " << id);
	return v.items.front();
}

} // namespace

TEST_CASE("clamped: a clamped cup is never lifted or moved, and is poured from and into, heated and stirred where it stands (Stage 1199)") {
	auto l = open_bench(clamped_bench());
	CHECK(item(l->view(), "salt_cup").clamped);
	CHECK_FALSE(item(l->view(), "jug").clamped);

	// every command that lifts or moves it is refused, with the reason, and changes nothing
	for (const json &c : { json{ { "do", "move" }, { "items", { "salt_cup" } }, { "by", { 1, 0 } } }, json{ { "do", "place" }, { "item", "salt_cup" }, { "at", { 20, 0 } } },
		     json{ { "do", "stow" }, { "item", "salt_cup" } }, json{ { "do", "trash" }, { "item", "salt_cup" } },
		     json{ { "do", "weigh" }, { "balance", "scale" }, { "vessel", "salt_cup" } }, json{ { "do", "shake" }, { "vessel", "salt_cup" }, { "on", true } },
		     json{ { "do", "invert" }, { "item", "salt_cup" }, { "over", "jug" } } }) {
		const std::string why = refused(*l, c);
		CHECK_MESSAGE(why.find("\"salt_cup\" is clamped to the bench") != std::string::npos, c.dump() << ": " << why);
	}
	// a group with it in moves nothing either
	CHECK(refused(*l, json{ { "do", "move" }, { "items", { "jug", "salt_cup" } }, { "by", { 0, 2 } } }).find("clamped") != std::string::npos);
	// and the free cup still goes where it is taken
	must(*l, json{ { "do", "move" }, { "items", { "jug" } }, { "by", { 0, 0 } } });

	// poured into, and from
	must(*l, json{ { "do", "pour" }, { "from", "jug" }, { "to", "salt_cup" }, { "all", true } });
	must(*l, json{ { "do", "wait" }, { "seconds", 20 } });
	CHECK(item(l->view(), "salt_cup").liquid_ml > 28.0);
	must(*l, json{ { "do", "pour" }, { "from", "salt_cup" }, { "to", "jug" }, { "ml", 5 } });
	must(*l, json{ { "do", "wait" }, { "seconds", 20 } });
	CHECK(item(l->view(), "jug").liquid_ml > 3.0);
	CHECK(item(l->view(), "salt_cup").place == "bench");

	// stirred, and heated where it stands: the burner goes under it
	must(*l, json{ { "do", "stir" }, { "vessel", "salt_cup" }, { "on", true } });
	must(*l, json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", "salt_cup" } });
	must(*l, json{ { "do", "valve" }, { "burner", "burner" }, { "to", 1 } });
	const double before = item(l->view(), "salt_cup").celsius;
	must(*l, json{ { "do", "wait" }, { "seconds", 60 } });
	CHECK_MESSAGE(item(l->view(), "salt_cup").celsius > before + 5.0, before << " C, then " << item(l->view(), "salt_cup").celsius << " C; the burner " << item(l->view(), "burner").place);
	CHECK(item(l->view(), "salt_cup").place == "bench");

	// kept by a save, and refused again after it
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(item(again->view(), "salt_cup").clamped);
	CHECK(refused(*again, json{ { "do", "stow" }, { "item", "salt_cup" } }).find("clamped") != std::string::npos);

	// a bench's clamp is true or false, and only of a thing on the bench
	json bad = json::parse(clamped_bench());
	bad["items"][0]["clamped"] = "yes";
	CHECK(lab::Lab::open(bad.dump(), why) == nullptr);
}

TEST_CASE("clamped: the screen chooses a clamped cup and never picks it up, at a person's pace (Stage 1199)") {
	std::string why;
	lab::Pupil p;
	p.ui = lab::Ui::open(clamped_bench(), why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	p.frames(2);
	const auto click = [&](const std::string &name, float &x, float &y) {
		REQUIRE_MESSAGE(p.ui->locate(name, x, y), name);
		p.move(x - 200, y - 100, x, y, false); // the hand to it
		p.ui->pointer(x, y, true);
		p.frames(1);
		p.ui->pointer(x, y, false);
		p.frames(10);
	};
	float cx = 0, cy = 0;
	click("item:salt_cup", cx, cy);
	CHECK_FALSE(p.ui->hand_busy()); // chosen, not in hand
	// a click elsewhere on the bench moves nothing
	p.move(cx, cy, cx + 300, cy + 120, false);
	p.ui->pointer(cx + 300, cy + 120, true);
	p.frames(1);
	p.ui->pointer(cx + 300, cy + 120, false);
	p.frames(30);
	CHECK(p.item("salt_cup")->col == 0);
	CHECK(p.item("salt_cup")->row == 0);
	CHECK(p.item("salt_cup")->place == "bench");
	// the free cup is picked up as ever
	float jx = 0, jy = 0;
	click("item:jug", jx, jy);
	CHECK(p.ui->hand_busy());
}
