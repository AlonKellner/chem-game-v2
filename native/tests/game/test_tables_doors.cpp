// Stage 1712 (the user, 2026-12-28T21:39:05Z: "I want the pages to open to the right of the screen as a sidebar, in the place where details are
// today"): every door to a page lands in the tables' panel, each played at a person's pace; and a page opened from a lesson's name, shut, brings
// the lesson back at its step.
#include "reference_hand.hpp"

#include "lab/play.hpp"
#include "lab/tutorial.hpp"

using namespace refbody;

namespace {

bool in_panel(Hand &hand, const std::string &page) {
	bool notebook = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		notebook = notebook || e.name.rfind("notebook:tab:", 0) == 0;
	}
	return hand.ui->compendium_page() == page && !notebook && hand.seen("tables:compounds");
}

} // namespace

TEST_CASE("tables doors: a name in a lesson opens its page in the tables' panel, over the lesson's card; Escape brings the lesson back at its step (Stage 1712)") {
	Hand hand("data/benches/lab.json");
	std::string why;
	lab::Play p;
	REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, {"to": "experiment:fizz", "button": "click"}, {"to": [960, 140], "frames": 120}]})", p, why), why);
	while (p.next(*hand.ui)) {
		hand.frame();
	}
	REQUIRE(hand.ui->tutorial() != nullptr);
	const int step = hand.ui->tutorial()->view().step;
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("booknote:details", bx, by));
	hand.glide(bx, by, 0.6);
	hand.pause(0.2);
	hand.glide(bx - 140.0f, by, 0.3);
	hand.pause(0.5);
	float before_x = 0.0f, before_y = 0.0f;
	REQUIRE(hand.seen("name:malachite", before_x, before_y));
	hand.press("name:malachite");
	hand.pause(0.6);
	CHECK(in_panel(hand, "malachite"));
	CHECK_FALSE(hand.seen("name:malachite")); // (the lesson's card is covered: one panel a side)
	hand.ui->key(lab::Ui::KeyEscape); // (a page open: Escape goes back, as everywhere)
	hand.pause(0.5);
	CHECK(hand.seen("tables:compounds"));
	CHECK(hand.ui->compendium_page() == "");
	hand.ui->key(lab::Ui::KeyEscape); // (and the list shown: the panel shuts)
	hand.pause(0.8);
	CHECK_FALSE(hand.seen("tables:compounds"));
	hand.glide(bx, by, 0.6);
	hand.pause(0.2);
	hand.glide(bx - 140.0f, by, 0.3);
	hand.pause(0.5);
	CHECK(hand.seen("name:malachite")); // (the lesson, where it was)
	CHECK(hand.ui->tutorial()->view().step == step);
	float after_x = 0.0f, after_y = 0.0f;
	REQUIRE(hand.seen("name:malachite", after_x, after_y));
	CHECK(after_x == doctest::Approx(before_x)); // (the card's own scroll: it has none, so its words stand where they stood)
	CHECK(after_y == doctest::Approx(before_y));
}

TEST_CASE("tables doors: a row of a reference table, a slot of the periodic table, the list's row and a page's back all land in the panel (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cl", "Cu" }));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:elements");
	hand.pause(0.4);
	hand.press("ptable:29");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "element:Cu");
	CHECK(hand.seen("tables:compounds"));
	hand.press("page:back");
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "");
	hand.press("tables:densities");
	hand.pause(0.5);
	std::string row;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		row = row.empty() && e.name.rfind("reference:densities:", 0) == 0 && e.role == lab::a11y::Role::Row ? e.name : row;
	}
	REQUIRE_MESSAGE(!row.empty(), "a density row on the screen");
	hand.press(row);
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() != "");
	CHECK(hand.seen("tables:compounds"));
	hand.press("page:back");
	hand.pause(0.4);
	hand.press("tables:compounds");
	hand.pause(0.5);
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	REQUIRE(!rows.empty());
	hand.press("compendium:open:" + rows.front());
	hand.pause(0.5);
	CHECK(in_panel(hand, rows.front()));
}
