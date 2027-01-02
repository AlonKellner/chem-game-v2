// What is in the way (GAME_SPEC §13.2, Stage 689; docs/TDD_689_IN_THE_WAY.md): in a guided step a hand may always
// clear what the lab itself names as in the way of what the step asks, and nothing else.
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

using nlohmann::json;
using pupil::Pupil;

namespace {

std::unique_ptr<lab::Pupil> open(const json &bench, const json &tutorial) {
	std::string why;
	std::unique_ptr<lab::Pupil> p = lab::Pupil::open(bench.dump(), tutorial.dump(), true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	return p;
}

lab::TutorialGesture gesture(const json &g) {
	lab::TutorialGesture out;
	if (g.contains("drag")) {
		out.drag = true;
		out.what = g.at("drag").at(0).get<std::string>();
		out.to = g.at("drag").at(1).get<std::string>();
	} else if (g.contains("type")) {
		out.type = g.at("type").get<std::string>();
	} else {
		out.what = g.at("click").get<std::string>();
	}
	return out;
}

// a gesture, and what the screen says after it ("" nothing new)
std::string says(lab::Pupil &p, const json &g) {
	std::string why;
	const std::string before = p.ui->message();
	REQUIRE_MESSAGE(p.play(gesture(g), why), why);
	return p.ui->message() == before ? std::string() : p.ui->message();
}

bool not_now(const std::string &message) {
	return message.starts_with("Not now");
}

json vessel(const std::string &id, const std::string &glassware, double ml, int col, int row, double water_g = 0.0) {
	json v = { { "id", id }, { "kind", "vessel" }, { "glassware", glassware }, { "volume_ml", ml }, { "wall", "glass" }, { "wall_g", 60 }, { "at", { col, row } } };
	if (water_g > 0.0) {
		v["contents"] = { { "water", { { "g", water_g } } } };
	}
	return v;
}

struct Case {
	std::string name;
	json items;
	std::vector<json> before; // as the player left it, in the free mode
	std::vector<json> asked; // the step's gestures: the last refused by the lab while the thing is in the way
	json clears; // what clears it, which the step does not ask for
	std::string on; // the item whose controls it is on, chosen first ("": none)
	std::string refused; // a word of the lab's refusal
};

} // namespace

TEST_CASE("in the way: a guided step takes the gesture that clears the lab's own refusal, then goes on; before the refusal, and for anything else, it does not (Stage 689)") {
	const json pour = json::array({ { { "drag", { "item:flask", "item:beaker" } } }, { { "type", "3" } }, { { "click", "panel:pour" } } });
	const std::vector<json> pours(pour.begin(), pour.end());
	const json flask = vessel("flask", "conical_flask", 250, 10, 18, 100), beaker = vessel("beaker", "beaker", 250, 24, 18), other = vessel("other", "beaker", 250, 40, 18);
	const std::vector<Case> cases = {
		{ "a pipette standing on the flask to pour from", { flask, beaker, other, vessel("pipette", "pipette", 25, 2, 14, 10) }, { { { "drag", { "item:pipette", "item:flask" } } } }, pours,
				{ { "drag", { "item:pipette", "square:34,14" } } }, "", "take it away first" },
		{ "a stopper in the flask to pour from", { flask, beaker, other, { { "id", "bung" }, { "kind", "stopper" }, { "wall", "latex" }, { "wall_g", 8 }, { "hold_n", 30 }, { "loss", 0.1 }, { "at", { 34, 20 } } } },
				{ { { "drag", { "item:bung", "item:flask" } } } }, pours, { { "drag", { "item:bung", "square:34,20" } } }, "", "" },
		// (Stage 1803) a tube standing in a bath was the fourth case here, its pour refused "take it out first" until the
		// player dragged it out. That refusal is the one the user had taken away (2026-12-31: "when holding a vessel
		// inside another one and lifting it ... pouring should be possible"): the hand lifts it out of the bath and
		// pours, so nothing is in the way any more and the row had nothing left to test. What it held of Stage 689 --
		// a refusal, then the gesture that clears it -- the three rows below still hold. The pour from the hand itself
		// is held by test_in_hand.cpp ("pour from the hand is the pour from the bench, to the digit").
		{ "a centrifuge's lid, shut", { { { "id", "spinner" }, { "kind", "centrifuge" }, { "at", { 4, 14 } } }, vessel("tube", "centrifuge_tube", 15, 24, 20, 5), other }, { { { "click", "item:spinner" } }, { { "click", "lid:spinner" } } },
				{ { { "drag", { "item:tube", "item:spinner" } } } }, { { "click", "lid:spinner" } }, "spinner", "lid is shut" },
	};
	for (const Case &c : cases) {
		CAPTURE(c.name);
		const json bench = { { "format", "chem-bench/2" }, { "grid", { 56, 30 } }, { "room", { { "celsius", 20 }, { "air_mol", 1000 } } }, { "items", c.items } };
		const json never = { { { "text", "never" }, { "when", { { "item", "other" }, { "submitted", true } } } } };
		const json step = { { "title", "A step" }, { "text", "The step's text." }, { "checks", never }, { "play", c.asked } };
		const json tutorial = { { "format", "chem-tutorial/1" }, { "steps", { step } } };
		const std::unique_ptr<lab::Pupil> p = open(bench, tutorial);
		p->ui->set_strict(false);
		for (const json &g : c.before) {
			const std::string said = says(*p, g);
			REQUIRE_MESSAGE(said.empty(), said);
		}
		p->ui->set_strict(true);
		const auto chosen = [&] {
			if (!c.on.empty()) {
				says(*p, { { "click", "item:" + c.on } });
			}
		};
		// nothing refused by the lab yet: held to the step
		chosen();
		CHECK(not_now(says(*p, c.clears)));
		const std::string stood = p->ui->lab().digest();
		std::string said;
		for (const json &g : c.asked) {
			said = says(*p, g);
		}
		REQUIRE_FALSE(said.empty());
		REQUIRE_FALSE(not_now(said));
		CHECK_MESSAGE(said.find(c.refused) != std::string::npos, said);
		CHECK(p->ui->lab().digest() == stood);
		for (int i = 0; i < 2; ++i) {
			p->ui->key(lab::Ui::KeyEscape, 0);
			p->frame(1.0 / 60.0);
		}
		// what is not in the way stays the step's to ask for
		CHECK(not_now(says(*p, { { "drag", { "item:other", "square:46,24" } } })));
		CHECK(p->ui->lab().digest() == stood);
		chosen();
		// what is, is taken, and the step said again
		said = says(*p, c.clears);
		CHECK_MESSAGE(said == "Out of the way, as the lab asked. The tutorial asks: The step's text.", said);
		CHECK(p->ui->lab().digest() != stood);
		const std::string cleared = p->ui->lab().digest();
		for (const json &g : c.asked) {
			said = says(*p, g);
			CHECK_MESSAGE(said.empty(), said);
		}
		CHECK(p->ui->lab().digest() != cleared);
		// done, nothing is in the way any more
		CHECK(not_now(says(*p, { { "drag", { "item:other", "square:46,24" } } })));
	}
}

TEST_CASE("in the way: buffer with its pipette left on the flask is freed at step 9 and ends (Stage 689)") {
	// its step 6 as it was before the stage: it did not ask that the pipette be set aside
	json tutorial = json::parse(pupil::read("data/tutorials/buffer.json"));
	json &checks = tutorial.at("steps").at(5).at("checks");
	std::erase_if(checks.get_ref<json::array_t &>(), [](const json &c) { return c.dump().find("pipette") != std::string::npos; });
	REQUIRE(checks.size() == 2);
	const std::unique_ptr<lab::Pupil> p = open(json::parse(pupil::read("data/benches/buffer.json")), tutorial);
	std::string why;
	const auto to_step = [&](int last) {
		p->last_step = last;
		REQUIRE_MESSAGE(lab::follow_through(*p, 21600.0, why), why);
	};
	to_step(4);
	std::vector<lab::TutorialGesture> made = p->ui->tutorial()->gestures();
	REQUIRE(made.front().what == "item:pipette");
	for (size_t i = 1; i < made.size(); ++i) {
		REQUIRE_MESSAGE(p->play(made[i], why), why);
	}
	REQUIRE_MESSAGE(p->watch([&] { return p->tutorial().step >= 6; }, 3600.0, 1.0 / 3.0, why), why); // it passes all the same
	to_step(7);
	made = p->ui->tutorial()->gestures();
	for (size_t i = 0; i < 3; ++i) {
		REQUIRE_MESSAGE(p->play(made[i], why), why);
	}
	CHECK(p->ui->message() == "\"buffer\" has \"pipette\" on it or under it: take it away first");
	for (int i = 0; i < 2; ++i) {
		p->ui->key(lab::Ui::KeyEscape, 0);
		p->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(p->drag("item:pipette", "square:15,15", why), why);
	CHECK(p->item("pipette")->place == "bench");
	CHECK(p->ui->message().starts_with("Out of the way"));
	for (const lab::TutorialGesture &g : made) {
		REQUIRE_MESSAGE(p->play(g, why), why);
	}
	REQUIRE(p->watch([&] { return p->tutorial().step >= 9; }, 3600.0, 1.0 / 3.0, why));
	to_step(-1);
	CHECK(p->tutorial().state == lab::TutorialView::Complete);
}
