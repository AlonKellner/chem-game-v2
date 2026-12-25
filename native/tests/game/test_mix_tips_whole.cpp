// A mix tipped whole (Stage 1511, GAME_SPEC §13.3 "What the pair can do"; Playtest's finding, 2026-12-25): a hand cannot
// pick one solid out of a mixed heap. From a vessel holding more than one solid (walls aside) every player's route offers
// one tip, "the solid", all of its solids together in proportion; from one holding a single solid its chip names it. And a
// dish boiled dry says no water is left, never that nothing is.
#include "lab/actions.hpp"
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/text_player.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

// the screen with the experiments and the puzzles, as the game opens
std::unique_ptr<lab::Ui> screen() {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, data_file), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, data_file), why);
	ui->frame(1.0 / 60.0);
	return ui;
}

// a bench of the test's own: no puzzle, no secret, a hand's
std::unique_ptr<lab::Ui> free_bench(const std::string &bench) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	return ui;
}

// a beaker holding `contents`, a flask beside it; nothing else
std::string beaker_and_flask(const nlohmann::json &contents) {
	nlohmann::json b = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 } } } };
	b["items"] = nlohmann::json::array({
			{ { "id", "mix" }, { "kind", "vessel" }, { "glassware", "beaker" }, { "volume_ml", 50 }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { 10, 22 } }, { "contents", contents } },
			{ { "id", "flask" }, { "kind", "vessel" }, { "glassware", "conical_flask" }, { "volume_ml", 250 }, { "wall", "glass" }, { "wall_g", 80 }, { "at", { 28, 22 } } },
	});
	return b.dump();
}

const nlohmann::json SALT_AND_SAND = { { "sodium_chloride", { { "g", 3 }, { "particles", 100000 } } }, { "quartz", { { "g", 2 }, { "particles", 100000 } } } };
const nlohmann::json SALT_ALONE = { { "sodium_chloride", { { "g", 3 }, { "particles", 100000 } } } };

void frames(lab::Ui &ui, int n) {
	for (int f = 0; f < n; ++f) {
		ui.frame(1.0 / 60.0);
	}
}

// the tip chips the screen shows now, by their names in the element tree ("panel:tip:solid")
std::vector<std::string> tips(lab::Ui &ui) {
	std::vector<std::string> out;
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("panel:tip:", 0) == 0) {
			out.push_back(e.name);
		}
	}
	return out;
}

// a hand at a person's pace: it glides to a name over half a second, every frame drawn, and presses there
struct Hand {
	lab::Ui &ui;
	explicit Hand(lab::Ui &on) : ui(on) {}
	float x = 960.0f, y = 540.0f;
	std::vector<std::string> seen; // every tip chip the screen showed on any frame of a glide

	void glide(const std::string &what) {
		float tx = 0.0f, ty = 0.0f;
		REQUIRE_MESSAGE(reach::locate(ui, what, tx, ty), "not on the screen: " << what);
		ui.pointer(x, y, false);
		for (int f = 1; f <= 30; ++f) {
			const float s = static_cast<float>(f) / 30.0f;
			ui.pointer(x + (tx - x) * s, y + (ty - y) * s, false);
			frames(ui, 1);
			for (const std::string &t : tips(ui)) {
				seen.push_back(t);
			}
		}
		x = tx;
		y = ty;
	}
	void press(const std::string &what, bool right = false) {
		glide(what);
		const int mods = right ? lab::Ui::ModRight : 0;
		ui.pointer(x, y, false, mods);
		ui.pointer(x, y, true, mods);
		frames(ui, 1);
		ui.pointer(x, y, false, mods);
		frames(ui, 10);
	}
	// the one picked up, carried over the other and the right button pressed on it: the pour panel
	void over(const std::string &carried, const std::string &placed) {
		press("item:" + carried);
		press("item:" + placed, true);
	}
};

lab::ItemView item(lab::Ui &ui, const std::string &id) {
	const lab::LabView v = ui.lab().view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE_MESSAGE(it != v.items.end(), id);
	return *it;
}

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

} // namespace

TEST_CASE("mix tips whole: puzzle 13's pink salt with saltpetre over the funnel, at a person's pace: the pour panel offers \"the solid\" alone, and it tips both in proportion (Stage 1511)") {
	std::unique_ptr<lab::Ui> ui = screen();
	ui->press("menu:experiments");
	frames(*ui, 1);
	float x = 0.0f, y = 0.0f;
	if (!ui->locate("experiment:pink_washed", x, y)) {
		REQUIRE(ui->press("menu:puzzles"));
		frames(*ui, 1);
	}
	REQUIRE(ui->press("experiment:pink_washed"));
	frames(*ui, 10);
	REQUIRE(ui->experiment() == "pink_washed");
	REQUIRE(lab::grams(item(*ui, "powder"), "pink_rock_salt") > 5.9);
	REQUIRE(lab::grams(item(*ui, "powder"), "potassium_nitrate") > 0.9);

	Hand hand(*ui);
	hand.over("powder", "funnel");
	CHECK(tips(*ui) == std::vector<std::string>{ "panel:tip:solid" });
	for (const std::string &t : hand.seen) {
		CHECK_MESSAGE(t == "panel:tip:solid", "a chip naming one solid of the mix, on the way: " << t);
	}
	hand.press("panel:tip:solid");
	CHECK(lab::grams(item(*ui, "powder"), "pink_rock_salt") < 1e-6);
	CHECK(lab::grams(item(*ui, "powder"), "potassium_nitrate") < 1e-6);
	CHECK(lab::grams(item(*ui, "funnel"), "pink_rock_salt") == doctest::Approx(6.0).epsilon(1e-6));
	CHECK(lab::grams(item(*ui, "funnel"), "potassium_nitrate") == doctest::Approx(1.0).epsilon(1e-6));
}

TEST_CASE("mix tips whole: the text player cannot tip one named solid out of a mix; it is told why, and tips the solid (Stage 1511)") {
	std::unique_ptr<lab::Ui> ui = free_bench(pupil::read("data/puzzles/pink_washed.json"));
	lab::TextPlayer t(std::move(ui), {}, "test");
	const auto took = [&](const std::string &line) {
		const int before = t.actions();
		const std::string out = t.act(line);
		REQUIRE_MESSAGE(t.actions() == before + 1, line << ": " << out);
		return out;
	};
	took("click item:powder");
	const std::string menu = took("right item:funnel");
	CHECK(has(menu, "panel:tip:solid"));
	const std::string look = t.look();
	CHECK_FALSE(has(look, "panel:tip:pink_rock_salt"));
	CHECK_FALSE(has(look, "panel:tip:potassium_nitrate"));
	const int before = t.actions();
	const std::string refused = t.act("click panel:tip:pink_rock_salt");
	CHECK(t.actions() == before); // nothing done
	CHECK_MESSAGE(has(refused, "a hand cannot pick one solid out of a mix: tip the solid"), refused);
	CHECK(lab::grams(item(t.ui(), "powder"), "pink_rock_salt") > 5.9);
	took("click panel:tip:solid");
	CHECK(lab::grams(item(t.ui(), "funnel"), "pink_rock_salt") == doctest::Approx(6.0).epsilon(1e-6));
	CHECK(lab::grams(item(t.ui(), "funnel"), "potassium_nitrate") == doctest::Approx(1.0).epsilon(1e-6));
}

TEST_CASE("mix tips whole: a vessel holding one solid still names it on its chip, by the screen and by the pair's own rule (Stage 1511)") {
	std::unique_ptr<lab::Ui> ui = free_bench(beaker_and_flask(SALT_ALONE));
	const lab::ItemView mix = item(*ui, "mix"), flask = item(*ui, "flask");
	std::vector<std::string> named;
	for (const lab::PairAction &a : lab::actions(mix, flask, false)) {
		if (a.name.rfind("tip:", 0) == 0) {
			named.push_back(a.name);
		}
	}
	CHECK(named == std::vector<std::string>{ "tip:sodium_chloride" });
	Hand hand(*ui);
	hand.over("mix", "flask");
	CHECK(tips(*ui) == std::vector<std::string>{ "panel:tip:sodium_chloride" });
	hand.press("panel:tip:sodium_chloride");
	CHECK(lab::grams(item(*ui, "flask"), "sodium_chloride") == doctest::Approx(3.0).epsilon(1e-6));
}

TEST_CASE("mix tips whole: on a free bench too, salt and sand offer \"the solid\" alone, by the screen and by the pair's own rule (Stage 1511)") {
	std::unique_ptr<lab::Ui> ui = free_bench(beaker_and_flask(SALT_AND_SAND));
	const lab::ItemView mix = item(*ui, "mix"), flask = item(*ui, "flask");
	REQUIRE_FALSE(ui->lab().view().secret);
	std::vector<std::string> named;
	for (const lab::PairAction &a : lab::actions(mix, flask, false)) {
		if (a.name.rfind("tip:", 0) == 0) {
			named.push_back(a.name);
		}
	}
	CHECK(named == std::vector<std::string>{ "tip:solid" });
	Hand hand(*ui);
	hand.over("mix", "flask");
	CHECK(tips(*ui) == std::vector<std::string>{ "panel:tip:solid" });
	for (const std::string &t : hand.seen) {
		CHECK_MESSAGE(t == "panel:tip:solid", "a chip naming one solid of the mix, on the way: " << t);
	}
	CHECK_FALSE(ui->press("panel:tip:quartz"));
	hand.press("panel:tip:solid");
	CHECK(lab::grams(item(*ui, "flask"), "sodium_chloride") == doctest::Approx(3.0).epsilon(1e-6));
	CHECK(lab::grams(item(*ui, "flask"), "quartz") == doctest::Approx(2.0).epsilon(1e-6));
}

TEST_CASE("mix tips whole: puzzle 27's salt water boiled dry in the dish: the notice says no water is left, never that nothing is (Stage 1511)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/hold_salt.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	const auto must = [&](const nlohmann::json &c) { REQUIRE_MESSAGE(l->command(c.dump(), why), c.dump() << ": " << why); };
	must({ { "do", "pour" }, { "from", "cup_3" }, { "to", "dish" }, { "ml", 2 } });
	must({ { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } });
	must({ { "do", "valve" }, { "burner", "burner" }, { "to", 0.1 } });
	must({ { "do", "wait_until" }, { "item", "dish" }, { "species", "water" }, { "below_g", 0.01 }, { "timeout", 3000 } });
	must({ { "do", "wait" }, { "seconds", 10 } });
	bool dry = false;
	for (const lab::Notice &n : l->view().notices) {
		CAPTURE(n.says);
		CHECK_FALSE(has(n.says, "nothing is left"));
		dry = dry || has(n.says, "dish boiled dry: no water is left");
	}
	CHECK(dry);
	const lab::LabView v = l->view();
	const auto dish = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &x) { return x.id == "dish"; });
	REQUIRE(dish != v.items.end());
	CHECK(lab::grams(*dish, "sodium_chloride") > 0.05); // and the salt is there: what the words must not deny
}
