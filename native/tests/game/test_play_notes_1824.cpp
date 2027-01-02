// (Stage 1824, docs/TDD_1824_PLAY_NOTES.md; the user, 2027-01-01) By the mouse, at a person's pace: a funnel with sand on its paper goes back
// onto a flask's mouth and is poured through again; a lump comes out of the density jar into its own cup, and the jar reads the next one.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <vector>

namespace {

using J = nlohmann::json;

std::unique_ptr<lab::Ui> open_ui(const std::string &id) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/" + id + ".json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	return ui;
}
void must(lab::Ui &ui, const J &c) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(c.dump(), why), c.dump() << ": " << why);
	ui.frame(1.0 / 60.0);
}
lab::ItemView item(lab::Ui &ui, const std::string &id) {
	const lab::LabView v = ui.lab().view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}
std::string on_what(lab::Ui &ui, const std::string &id) {
	const lab::LabView v = ui.lab().view();
	const int on = item(ui, id).on;
	return on < 0 ? "" : v.items[static_cast<size_t>(on)].id;
}

// a hand over the screen: to a name in half a second, every frame made
struct Cursor {
	lab::Ui &ui;
	float x = 960.0f, y = 540.0f;
	bool down = false;

	void frames(int n) {
		for (int f = 0; f < n; ++f) {
			ui.frame(1.0 / 60.0);
		}
	}
	void glide(const std::string &what) {
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(ui, what, x, y, down, way), "not on the screen: " << what);
		for (const std::array<float, 2> &to : way) {
			const float fx = x, fy = y;
			for (int f = 1; f <= 30; ++f) {
				const float s = static_cast<float>(f) / 30.0f;
				x = fx + (to[0] - fx) * s;
				y = fy + (to[1] - fy) * s;
				ui.pointer(x, y, down);
				frames(1);
			}
		}
	}
	void button(bool to) {
		down = to;
		ui.pointer(x, y, down);
		frames(10);
	}
	void carry(const std::string &what, const std::string &over) {
		glide("item:" + what);
		button(true);
		glide("item:" + over);
		button(false);
	}
	void press(const std::string &what) {
		glide(what);
		button(true);
		button(false);
		frames(60);
	}
};

} // namespace

TEST_CASE("play notes: a funnel with sand on its paper, off its flask by the mouse, goes back on by its chip, onto the same flask or another, and is poured through again (Stage 1824)") {
	auto ui = open_ui("red_out_of_black"); // (two flasks and a burner)
	must(*ui, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	must(*ui, { { "do", "pour" }, { "from", "acid" }, { "to", "funnel" }, { "ml", 20 } });
	must(*ui, { { "do", "tip" }, { "from", "iron" }, { "to", "funnel" }, { "species", "iron" }, { "all", true } });
	must(*ui, { { "do", "wait" }, { "seconds", 60 } });
	REQUIRE(lab::grams(item(*ui, "funnel"), "iron") > 0.3);
	Cursor hand{ *ui };
	hand.carry("funnel", "flask_2");
	CHECK(on_what(*ui, "funnel").empty());
	hand.press("panel:attach");
	CHECK(on_what(*ui, "funnel") == "flask_2");
	hand.carry("funnel", "flask");
	hand.press("panel:attach");
	CHECK(on_what(*ui, "funnel") == "flask");
	const double before = item(*ui, "flask").liquid_ml, solid = lab::grams(item(*ui, "funnel"), "iron");
	must(*ui, { { "do", "pour" }, { "from", "acid" }, { "to", "funnel" }, { "ml", 20 } });
	must(*ui, { { "do", "wait" }, { "seconds", 60 } });
	CHECK(item(*ui, "flask").liquid_ml > before + 15.0);
	CHECK(solid > 0.3); // (the paper held what was on it all the way)
	must(*ui, { { "do", "detach" }, { "item", "funnel" } }); // (and off again, what is on its paper with it)
	CHECK(lab::grams(item(*ui, "funnel"), "iron") > 0.2);
}

TEST_CASE("play notes: a funnel with iron on its paper is offered no way onto a flask whose mouth another funnel has, and is once that one is off (Stage 1893)") {
	J bench = J::parse(pupil::read("data/puzzles/red_out_of_black.json"));
	J second;
	for (const J &i : bench.at("items")) {
		second = i.at("id") == "funnel" ? i : second;
	}
	second["id"] = "funnel_b";
	second["at"] = { 34, 15 };
	bench["items"].push_back(second);
	std::string why;
	auto ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	must(*ui, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	must(*ui, { { "do", "pour" }, { "from", "acid" }, { "to", "funnel" }, { "ml", 20 } });
	must(*ui, { { "do", "tip" }, { "from", "iron" }, { "to", "funnel" }, { "species", "iron" }, { "all", true } });
	must(*ui, { { "do", "wait" }, { "seconds", 60 } });
	must(*ui, { { "do", "attach" }, { "item", "funnel_b" }, { "to", "flask_2" } });
	REQUIRE(lab::grams(item(*ui, "funnel"), "iron") > 0.3);
	for (const bool taken : { true, false }) {
		CAPTURE(taken);
		if (!taken) {
			must(*ui, { { "do", "detach" }, { "item", "funnel_b" } });
			must(*ui, { { "do", "wait" }, { "seconds", 1 } });
		}
		Cursor hand{ *ui };
		hand.carry("funnel", "flask_2");
		hand.frames(30);
		float x = 0.0f, y = 0.0f;
		CHECK(ui->locate("panel:attach", x, y) == !taken);
		CHECK(on_what(*ui, "funnel").empty());
		ui->key(lab::Ui::KeyEscape); // (the panel shut, the funnel back where it was let go)
		hand.frames(60);
	}
}

TEST_CASE("play notes: a lump goes into the density jar and out again into its own cup by the mouse, the jar's water kept to 1 mL, and the next one is read (Stage 1824)") {
	for (const char *bench : { "same_room", "same_weight", "heavier_for_size" }) {
		CAPTURE(bench);
		auto ui = open_ui(bench);
		Cursor hand{ *ui };
		const auto solid = [&](const char *id) { return item(*ui, id).solid_ml; };
		const double water = item(*ui, "cylinder").liquid_ml, first = solid("lump_1"), second = solid("lump_2");
		REQUIRE(first > 0.5);
		hand.carry("lump_1", "cylinder");
		hand.press("panel:tip:solid");
		CHECK(solid("cylinder") == doctest::Approx(first).epsilon(1e-6));
		hand.carry("cylinder", "lump_1");
		hand.press("panel:tip:solid");
		CHECK(solid("cylinder") < 1e-6);
		CHECK(solid("lump_1") == doctest::Approx(first).epsilon(1e-6));
		CHECK(item(*ui, "cylinder").liquid_ml > water - 1.0);
		if (item(*ui, "scale").under < 0) { // (the jar goes back on its scale: it stood there)
			hand.carry("cylinder", "scale");
		}
		hand.carry("lump_2", "cylinder");
		hand.press("panel:tip:solid");
		CHECK(solid("cylinder") == doctest::Approx(second).epsilon(1e-6));
		const lab::ItemView scale = item(*ui, "scale");
		REQUIRE(scale.display_g.has_value());
		REQUIRE(scale.tare_ml.has_value()); // (its rise is told again)
		CHECK(*scale.display_g > 1.0);
		// and the first hint says how
		const J catalogue = J::parse(pupil::read("data/puzzles.json"));
		for (const auto &e : catalogue.at("experiments")) {
			if (e.at("id") == bench) {
				CHECK(e.at("hints").at(0).get<std::string>().find("take a lump out") != std::string::npos);
			}
		}
	}
}
