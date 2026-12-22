// What a hand could pour into, wherever it stands, and the button a card names (GAME_SPEC §13.2 and §13.3, Stage 691;
// docs/TDD_691_THE_BUTTON_THE_CARD_NAMES.md): one rule for both buttons and for the players that test the tutorials.
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

using nlohmann::json;

namespace {

json vessel(const std::string &id, const std::string &glassware, double ml, int col, int row, double water_g = 0.0) {
	json v = { { "id", id }, { "kind", "vessel" }, { "glassware", glassware }, { "volume_ml", ml }, { "wall", "glass" }, { "wall_g", 40 }, { "at", { col, row } } };
	if (water_g > 0.0) {
		v["contents"] = { { "water", { { "g", water_g } } } };
	}
	return v;
}

json bench_of(const json &items) {
	return { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", items } };
}

json drag(const std::string &what, const std::string &to) {
	return { { "drag", { what, to } } };
}

json click(const std::string &what) {
	return { { "click", what } };
}

// a tutorial of one step that never passes: its text, and what its hand does
std::unique_ptr<lab::Pupil> open(const json &items, const std::string &text, const json &play, bool strict) {
	const json never = { { { "text", "never" }, { "when", { { "item", items.at(0).at("id") }, { "submitted", true } } } } };
	const json step = { { "title", "A step" }, { "text", text }, { "checks", never }, { "play", play } };
	std::string why;
	std::unique_ptr<lab::Pupil> p = lab::Pupil::open(bench_of(items).dump(), json{ { "format", "chem-tutorial/1" }, { "steps", { step } } }.dump(), strict, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	return p;
}

void carry(lab::Pupil &p, const std::string &what, const std::string &to, lab::TutorialGesture::Button button) {
	std::string why;
	REQUIRE_MESSAGE(p.drag(what, to, why, button), why);
}

bool menu_open(lab::Pupil &p) {
	float x = 0, y = 0;
	return p.ui->locate("panel:pour", x, y);
}

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &x : v.items) {
		if (x.id == id) {
			return x;
		}
	}
	FAIL(id);
	return v.items.front();
}

struct Stand {
	std::string name;
	json items; // what `into` stands on or in
	std::vector<json> before; // and the hand that puts it there
	std::string place; // where it then is
};

std::vector<Stand> stands() {
	return {
		{ "a crucible in a flask's neck", { vessel("into", "filter_crucible", 30, 28, 10), vessel("flask", "conical_flask", 250, 28, 20) }, { drag("item:into", "item:flask") }, "on" },
		{ "a funnel in a flask's neck", { vessel("into", "filter_funnel", 100, 28, 10), vessel("flask", "conical_flask", 250, 28, 20) }, { drag("item:into", "item:flask") }, "on" },
		{ "a beaker on a balance", { vessel("into", "beaker", 250, 28, 10), { { "id", "scale" }, { "kind", "balance" }, { "model", "analytical" }, { "at", { 28, 26 } } } }, { drag("item:into", "item:scale") }, "bench" }, // (its pan's: the balance is under it)
		{ "a tube in a bath", { vessel("into", "test_tube", 18, 28, 10), vessel("bath", "beaker", 1000, 28, 16, 200) }, { drag("item:into", "item:bath"), click("panel:stand") }, "in" },
		{ "a beaker on the bench", { vessel("into", "beaker", 250, 28, 20) }, {}, "bench" },
	};
}

} // namespace

TEST_CASE("the pour menu: the right button opens it over whatever the hand could pour into, wherever that stands, in a step and out of one (Stage 691)") {
	for (const bool strict : { false, true }) {
		for (const Stand &s : stands()) {
			CAPTURE(s.name);
			CAPTURE(strict);
			json items = s.items;
			items.push_back(vessel("held", "beaker", 250, 10, 20, 40));
			const std::unique_ptr<lab::Pupil> p = open(items, "The step's text.", json::array({ drag("item:held", "item:into"), click("panel:pour") }), false);
			for (const json &g : s.before) {
				std::string why;
				REQUIRE_MESSAGE((g.contains("drag") ? p->drag(g["drag"][0], g["drag"][1], why) : p->click(g["click"], why)), why);
			}
			REQUIRE(p->ui->message().empty());
			const lab::LabView stood = p->ui->lab().view();
			REQUIRE(item(stood, "into").place == s.place);
			CHECK(lab::pours_into(item(stood, "held"), item(stood, "into")));
			p->ui->set_strict(strict);
			carry(*p, "item:held", "item:into", lab::TutorialGesture::Right);
			CHECK(menu_open(*p));
			std::string why;
			REQUIRE_MESSAGE(p->click("panel:pour", why), why);
			CHECK(item(p->ui->lab().view(), "held").liquid_ml < 1.0);
		}
	}
}

TEST_CASE("the pour menu: the left button pours by hand over the same vessels, and in a step says that the step asks for the other (Stage 691)") {
	for (const Stand &s : stands()) {
		CAPTURE(s.name);
		json items = s.items;
		items.push_back(vessel("held", "beaker", 250, 10, 20, 40));
		for (const bool strict : { false, true }) {
			CAPTURE(strict);
			const std::unique_ptr<lab::Pupil> p = open(items, "The step's text.", json::array({ drag("item:held", "item:into") }), false);
			for (const json &g : s.before) {
				std::string why;
				REQUIRE_MESSAGE((g.contains("drag") ? p->drag(g["drag"][0], g["drag"][1], why) : p->click(g["click"], why)), why);
			}
			p->ui->set_strict(strict);
			if (strict) {
				carry(*p, "item:held", "item:into", lab::TutorialGesture::Left);
				CHECK_MESSAGE(p->ui->message().starts_with("Not now"), p->ui->message());
				CHECK_FALSE(menu_open(*p));
				continue;
			}
			float x = 0, y = 0;
			REQUIRE(p->ui->locate("item:held", x, y));
			p->ui->pointer(x, y, false);
			p->ui->pointer(x, y, true);
			p->ui->pointer(x, y, false);
			REQUIRE(p->ui->locate("item:into", x, y));
			p->ui->pointer(x, y, false);
			p->ui->pointer(x, y, true);
			for (int k = 0; k < 180; ++k) { // three seconds held
				p->ui->frame(1.0 / 60.0);
			}
			p->ui->pointer(x, y, false);
			CHECK_MESSAGE(p->ui->message().empty(), p->ui->message());
			CHECK_FALSE(menu_open(*p));
			CHECK(item(p->ui->lab().view(), "held").liquid_ml < 35.0); // it ran
		}
	}
}

TEST_CASE("a card's button: read from its text for each thing carried onto another, and left unnamed where it names none (Stage 691)") {
	using B = lab::TutorialGesture::Button;
	constexpr B none = lab::TutorialGesture::Unnamed, left = lab::TutorialGesture::Left, right = lab::TutorialGesture::Right;
	struct Card {
		std::string text;
		json play;
		std::vector<B> buttons; // its drags', in order
	};
	const json items = { vessel("acid", "bottle", 500, 2, 18, 100), vessel("flask", "conical_flask", 250, 12, 18), vessel("beaker", "beaker", 250, 22, 18), vessel("pipette", "pipette", 25, 32, 12),
		{ { "id", "scale" }, { "kind", "balance" }, { "model", "analytical" }, { "at", { 40, 26 } } } };
	const std::vector<Card> cards = {
		{ "Pick up the acid, right-click the flask, type 20 and click \"pour\".", { drag("item:acid", "item:flask"), click("panel:pour") }, { right } },
		{ "Pick up the beaker and click the balance: it stands on the pan. Right-click the balance and click \"+ mass\".", { drag("item:beaker", "item:scale"), click("item:scale") }, { left } },
		{ "Pick up the pipette, click the acid (it draws to its mark), then click the flask.", { drag("item:pipette", "item:acid"), drag("item:pipette", "item:flask") }, { left, left } },
		{ "Pick up the flask and click a free square. Pick up the acid and right-click the beaker.", { drag("item:flask", "square:12,8"), drag("item:acid", "item:beaker") }, { none, right } },
		{ "Click 10x on the clock. Pick up the acid, right-click the flask and click \"pour\". Pick it up again and right-click the beaker.", { drag("item:acid", "item:flask"), drag("item:acid", "item:beaker") }, { right, right } },
		{ "Pour the acid into the flask.", json::array({ drag("item:acid", "item:flask") }), { none } },
		{ "Drag the beaker to the balance. Pick up the acid and right-click the beaker.", { drag("item:beaker", "item:scale"), drag("item:acid", "item:beaker") }, { none, right } },
	};
	for (const Card &c : cards) {
		CAPTURE(c.text);
		const std::unique_ptr<lab::Pupil> p = open(items, c.text, c.play, true);
		std::vector<B> read;
		for (const lab::TutorialGesture &g : p->ui->tutorial()->gestures()) {
			if (g.drag) {
				read.push_back(g.button);
			}
		}
		CHECK(read == c.buttons);
	}
}

TEST_CASE("a card's button: a card that names the wrong one stops the pupil that plays it, as it stops a player (Stage 691)") {
	const json items = { vessel("acid", "bottle", 500, 2, 18, 100), vessel("flask", "conical_flask", 250, 12, 18) };
	const json play = { drag("item:acid", "item:flask"), click("panel:pour") };
	const auto pours = [&](const std::string &text, bool person) {
		const std::unique_ptr<lab::Pupil> p = open(items, text, play, true);
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p->ui->tutorial()->gestures())) {
			std::string why;
			if (!(person ? p->person(g, why) : p->play(g, why))) {
				return false;
			}
		}
		return p->ui->message().empty();
	};
	for (const bool person : { false, true }) {
		CAPTURE(person);
		CHECK(pours("Pick up the acid, right-click the flask and click \"pour\".", person));
		CHECK_FALSE(pours("Pick up the acid, click the flask and click \"pour\".", person));
	}
}
