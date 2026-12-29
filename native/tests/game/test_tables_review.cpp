// Stage 1712, the review's mends (GAME_SPEC §13.33): what the first pass of the tables' tab got wrong, each played at a person's pace.
#include "reference_hand.hpp"

#include "lab/play.hpp"
#include "lab/tutorial.hpp"

using namespace refbody;

TEST_CASE("tables review: the Escape that shuts the panel is in the journal (a replay's panel shuts with it) (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.ui->record("test");
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.6);
	REQUIRE(hand.seen("tables:elements"));
	(void)hand.ui->take_journal();
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.8);
	CHECK_FALSE(hand.seen("tables:elements"));
	const std::string journal = hand.ui->take_journal();
	CHECK_MESSAGE(journal.find("\"k\"") != std::string::npos, "the Escape is no line of the journal: " << journal);
}

TEST_CASE("tables review: Escape first goes to what is open in the panel: a source box, the search, a page's back; the panel shuts on the last (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.6);
	hand.press("tables:compounds");
	hand.pause(0.4);
	// the search focused: Escape leaves it, the panel stays
	hand.press("compendium:search");
	hand.pause(0.3);
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.3);
	CHECK(hand.seen("tables:elements"));
	// a page open: Escape goes back, the panel stays
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	REQUIRE(!rows.empty());
	hand.press("compendium:open:" + rows.front());
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == rows.front());
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "");
	CHECK(hand.seen("tables:elements"));
	// a table's source box: Escape shuts it first
	hand.press("tables:densities");
	hand.pause(0.6);
	std::string cite;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		cite = cite.empty() && e.name.rfind("reference:densities:cite:", 0) == 0 ? e.name : cite;
	}
	if (!cite.empty()) {
		hand.press(cite);
		hand.pause(0.5);
		hand.ui->key(lab::Ui::KeyEscape);
		hand.pause(0.5);
		CHECK(hand.seen("tables:elements")); // (the box shut, the panel not)
	}
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.8);
	CHECK_FALSE(hand.seen("tables:elements"));
}

TEST_CASE("tables review: the experiments' list open over a pinned panel takes Escape first (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.6);
	REQUIRE(hand.seen("tables:elements"));
	{
		lab::Play p; // (the list opened as a play's hand opens it: through the clock's menu)
		std::string why;
		REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}]})", p, why), why);
		while (p.next(*hand.ui)) {
			hand.frame();
		}
	}
	hand.pause(0.6);
	hand.glide(900.0f, 600.0f, 0.4); // (the hand to the bench: the clock's menu, held by its rest, lets the pinned panel show again)
	hand.pause(0.8);
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.5);
	CHECK(hand.seen("tables:elements")); // (the list took the Escape: the panel, hidden under it, is still pinned)
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.8);
	CHECK_FALSE(hand.seen("tables:elements")); // (then the panel)
}

TEST_CASE("tables review: with the debug view open the panel's buttons are the panel's, not the details' under it (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:clock");
	hand.press("debug"); // (its details kept open under the place the panel will have)
	hand.pause(0.5);
	REQUIRE(hand.seen("booknote:tables"));
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:compounds");
	hand.pause(0.5);
	CHECK(hand.seen("compendium:search"));
	hand.press("tables:densities");
	hand.pause(0.6);
	bool row = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		row = row || e.name.rfind("reference:densities:", 0) == 0;
	}
	CHECK(row);
}

TEST_CASE("tables review: a page change in the panel is eased frame by frame, the list and the table each by its share, no frame's jump (SM1) (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:compounds");
	hand.pause(0.8);
	const auto alpha_of_list = [&](const std::string &word) { return hand.alpha_of(word); };
	const int full = alpha_of_list("Compounds you have met (17)") > 0 ? alpha_of_list("Compounds you have met (17)") : 255;
	hand.press("tables:densities");
	// frame by frame from the press: no frame moves the list's heading by more than a fifth of its strength
	hand.pause(0.0);
	std::vector<int> a;
	for (int k = 0; k < 40; ++k) {
		hand.frame();
		a.push_back(hand.count_prefix("Compounds you have met") > 0 ? hand.alpha_of(std::string("Compounds you have met (17)")) : 0);
	}
	for (size_t k = 1; k < a.size(); ++k) {
		INFO("frame ", k, ": ", a[k - 1], " to ", a[k]);
		CHECK(std::abs(a[k] - a[k - 1]) <= std::max(1, full / 5 + 1));
	}
	CHECK(a.back() <= 0);
}

TEST_CASE("tables review: sliding shut, the panel takes no press and covers nothing of the bench (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	float hx = 0.0f, hy = 0.0f;
	REQUIRE(hand.seen("booknote:tables", hx, hy));
	hand.glide(hx, hy, 0.4);
	hand.pause(0.6);
	REQUIRE(hand.seen("tables:elements"));
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("tables:elements", bx, by));
	// the hand leaves: the panel starts to slide shut; a press on where its button was, a few frames in, is the bench's
	hand.glide(900.0f, 700.0f, 0.2);
	for (int k = 0; k < 6; ++k) {
		hand.frame();
	}
	hand.x = bx;
	hand.y = by;
	hand.held = true;
	hand.frame();
	hand.held = false;
	hand.frame();
	hand.pause(1.0);
	CHECK(hand.ui->compendium_page() == "");
	// (a press that the sliding panel took would have opened elements: the table shown in a panel the pointer is on, held open)
	CHECK_FALSE(hand.seen("ptable:1"));
}

TEST_CASE("tables review: a screen placed while the panel is open starts it where it stood, not sliding in again from nothing (Stage 1712)") {
	Hand a;
	a.remember(progress_of(many(), {}));
	a.pause(0.5);
	a.press("booknote:tables");
	a.pause(1.0);
	REQUIRE(a.seen("tables:elements"));
	const lab::Ui::Booknotes state = a.ui->booknotes_state();
	CHECK(state.drawn[2] == doctest::Approx(1.0));
	Hand b;
	b.remember(progress_of(many(), {}));
	b.pause(0.5);
	b.ui->set_booknotes_state(state);
	b.ui->frame(1.0 / 60.0);
	b.ui->draw();
	CHECK(b.seen("tables:elements")); // (at its place from the first frame)
}
