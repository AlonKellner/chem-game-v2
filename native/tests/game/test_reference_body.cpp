// Stage 1649 (GAME_SPEC §13.27 the list, §13.28 a page, §13.33 the periodic table; §18 RB1; docs/TDD_1649_REFERENCE_BODY_IN_A_RECT.md;
// S5 of the screen-information redesign, q1792): the compendium's body drawn into a rectangle the screen gives (Screen's right-edge
// reference tab), with its presses, its names and its scroll, from one state shared with the notebook's reference page. Played at a
// person's pace: the pointer goes where a hand goes, a frame at a time, and finds a thing only where the screen shows it.
#include "reference_tab.hpp"

#include "lab/compendium.hpp"
#include "lab/periodic_table.hpp"

#include <chrono>
#include <set>
#include <thread>

using namespace refbody;

namespace {

const Box TALL{ 1500.0f, 60.0f, 380.0f, 900.0f }; // a tall narrow one at the right edge
const Box MID{ 1500.0f, 60.0f, 380.0f, 500.0f }; // half as tall: a page scrolls in it
const Box LEAST{ 1500.0f, 60.0f, 320.0f, 312.0f }; // the least that shows at 320 wide: the table's height (516 design px) at that scale, 311.6 px
const Box UNDER_H{ 1500.0f, 60.0f, 320.0f, 311.0f }; // a pixel under it in height (515 design px)
const Box UNDER_W{ 1500.0f, 60.0f, 317.0f, 700.0f }; // and in width (a scale under 60%)
const Box SMALL{ 900.0f, 300.0f, 330.0f, 420.0f }; // a small one: 62% of the body's width, 70% of its height

std::vector<lab::a11y::Element> in_body(Hand &hand) {
	std::vector<lab::a11y::Element> out;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name.rfind("compendium:", 0) == 0 || e.name.rfind("ptable:", 0) == 0 || (e.name.rfind("page:", 0) == 0 && e.name.rfind("page:open:", 0) != 0)) {
			out.push_back(e);
		}
	}
	return out;
}

// the body's own, within its rectangle: what it draws, and what it is found at
void check_within(Hand &hand, const Box &box, const std::string &what) {
	const Extra body = body_of(hand, box);
	CHECK_MESSAGE(body.count > 5, what << ": the body drew " << body.count << " commands");
	CHECK_MESSAGE(check_RB1(body.list, body.first, body.count, box) == "", what << ": " << check_RB1(body.list, body.first, body.count, box));
	CHECK_MESSAGE(check_RB1_names(hand.ui->elements(), box) == "", what << ": " << check_RB1_names(hand.ui->elements(), box));
}

} // namespace

TEST_CASE("reference body: RB1 fires on a body that draws or answers outside its rectangle, and holds for one that does not (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	tab(hand, TALL);
	hand.pause(0.5);
	const Extra body = body_of(hand, TALL);
	REQUIRE(body.count > 5);
	CHECK(check_RB1(body.list, body.first, body.count, TALL) == "");
	// corrupted: a command moved out of its rectangle, one pushed past its right edge, a slot found elsewhere
	for (const size_t which : { body.first + 1, body.first + body.count / 2, body.first + body.count - 1 }) {
		lab::DrawList bad = body.list;
		bad.commands[which].x += 500.0f;
		if (bad.commands[which].type == lab::DrawCommand::Line) {
			bad.commands[which].w += 500.0f;
		}
		if (bad.commands[which].type == lab::DrawCommand::Polygon) {
			continue;
		}
		CHECK_MESSAGE(check_RB1(bad, body.first, body.count, TALL) != "", "command " << which << " moved out of the rectangle is not found");
	}
	lab::DrawList wide = body.list; // (a text run past the right edge)
	for (size_t k = body.first; k < body.first + body.count; ++k) {
		if (wide.commands[k].type == lab::DrawCommand::Text) {
			wide.commands[k].h *= 8.0f;
			break;
		}
	}
	CHECK(check_RB1(wide, body.first, body.count, TALL) != "");
	// (Stage 1944) a word turned a quarter to read upward: within, where it would stick out at the right were it read level; out past the top
	lab::DrawList up;
	up.text = std::string("alkaline earth metals") + '\0';
	lab::DrawCommand turned;
	turned.type = lab::DrawCommand::Text;
	turned.width = 3.0f;
	turned.h = 12.0f;
	turned.x = TALL.x + TALL.w - 10.0f;
	turned.y = TALL.y + 300.0f;
	up.commands = { turned };
	CHECK(check_RB1(up, 0, 1, TALL) == "");
	up.commands[0].y = TALL.y + 40.0f;
	CHECK(check_RB1(up, 0, 1, TALL) != "");
	std::vector<lab::a11y::Element> tree = hand.ui->elements();
	CHECK(check_RB1_names(tree, TALL) == "");
	for (lab::a11y::Element &e : tree) {
		if (e.name == "compendium:search") {
			e.x += 700.0f;
		}
	}
	CHECK(check_RB1_names(tree, TALL) != "");
}

TEST_CASE("reference body: the list in a tall narrow rectangle at the right edge: the search, the door, the chips and the rows are found there and draw nothing outside it (RB1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	CHECK_FALSE(hand.seen("compendium:search")); // (the notebook shut, the tab not given)
	tab(hand, TALL);
	hand.pause(0.5);
	REQUIRE(hand.seen("compendium:search"));
	CHECK(hand.seen("compendium:ptable"));
	CHECK(hand.seen("compendium:filter:all"));
	CHECK(hand.seen("compendium:filter:ions"));
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	REQUIRE(rows.size() > 10);
	int found = 0;
	for (const std::string &r : rows) {
		found += hand.seen("compendium:" + r) && hand.seen("compendium:open:" + r) ? 1 : 0;
	}
	CHECK_MESSAGE(found >= 8, found << " rows in sight");
	const std::vector<lab::a11y::Element> tree = in_body(hand);
	for (const lab::a11y::Element &e : tree) {
		CHECK_MESSAGE((e.x >= TALL.x - 0.75f && e.x + e.w <= TALL.x + TALL.w + 0.75f && e.y >= TALL.y - 0.75f && e.y + e.h <= TALL.y + TALL.h + 0.75f), e.name << " is outside the tab");
	}
	check_within(hand, TALL, "the list in the tall one");
	tab(hand, SMALL);
	hand.pause(0.5);
	CHECK(hand.seen("compendium:search"));
	check_within(hand, SMALL, "the list in the small one");
	// the body's own text is smaller in the narrower one: its scale is the width's
	tab(hand, TALL);
	hand.pause(0.3);
	float title = 0.0f;
	{
		const lab::DrawList &list = hand.ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && std::string(list.text.c_str() + c.first).rfind("Compounds you have met", 0) == 0) {
				title = c.h;
			}
		}
	}
	CHECK(title == doctest::Approx(17.0f * 380.0f / 530.0f).epsilon(0.01));
}

TEST_CASE("reference body: a rectangle too small for the body says so, finds nothing and answers no press (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	const Box narrow{ 1500.0f, 60.0f, 300.0f, 900.0f }, low{ 1000.0f, 60.0f, 530.0f, 300.0f };
	for (const Box &box : { narrow, low }) {
		tab(hand, box);
		hand.pause(0.5);
		CHECK_FALSE(hand.seen("compendium:search"));
		CHECK_FALSE(hand.seen("compendium:ptable"));
		CHECK(hand.ui->compendium_rows().size() > 10);
		const Extra body = body_of(hand, box);
		CHECK(check_RB1(body.list, body.first, body.count, box) == "");
		CHECK(body.count <= 2); // (a note, at most)
		const std::string before = hand.ui->compendium_view();
		hand.x = box.x + 100.0f;
		hand.y = box.y + 100.0f;
		hand.click();
		CHECK(hand.ui->compendium_view() == before);
		CHECK(hand.ui->compendium_page().empty());
	}
	// the least that shows (every body of it: the next test): 60% of the width (320 px of 530) and the table's height (LEAST.h)
	tab(hand, LEAST);
	hand.pause(0.3);
	CHECK(hand.seen("compendium:search"));
	check_within(hand, LEAST, "the least");
	// and a pixel under it, in either way: too small
	for (const Box &box : { UNDER_H, UNDER_W }) {
		tab(hand, box);
		hand.pause(0.3);
		CHECK_FALSE(hand.seen("compendium:search"));
		CHECK_FALSE(hand.seen("compendium:ptable"));
		const Extra body = body_of(hand, box);
		CHECK(check_RB1(body.list, body.first, body.count, box) == "");
		CHECK(body.count <= 2);
	}
}

TEST_CASE("reference body: a search, a chip, a row's page, back, the door to the table, a slot's page, and back to the list, all pressed in the tab at a person's pace: the notebook is left shut (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O", "Fe", "C" }));
	tab(hand, TALL);
	hand.pause(0.5);
	const size_t all = hand.ui->compendium_rows().size();
	// the list's own chips: solids only, then all again
	hand.press("compendium:filter:solids");
	hand.pause(1.0);
	const size_t solids = hand.ui->compendium_rows().size();
	CHECK(solids > 0);
	CHECK(solids < all);
	hand.press("compendium:filter:all");
	hand.pause(1.0);
	CHECK(hand.ui->compendium_rows().size() == all);
	// a search typed in its field
	hand.press("compendium:search");
	hand.type("wat");
	hand.pause(1.0);
	const size_t found = hand.ui->compendium_rows().size();
	CHECK(found >= 1);
	CHECK(found < all);
	// a row's "›": its page, in the tab; the notebook stays shut
	hand.press("compendium:open:water");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "water");
	CHECK_FALSE(hand.seen("notebook:close")); // (the notebook did not open)
	CHECK(hand.seen("page:back"));
	CHECK(hand.count_text("PROPERTIES") == 1);
	check_within(hand, TALL, "water's page in the tall one");
	hand.press("page:back");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(hand.ui->compendium_rows().size() == found); // (the list as it was left)
	// the door: the table, eased
	hand.press("compendium:ptable");
	hand.pause(1.0);
	CHECK(hand.ui->compendium_view() == "periodic table");
	REQUIRE(hand.seen("ptable:29"));
	CHECK(hand.seen("ptable:compounds"));
	CHECK_FALSE(hand.seen("compendium:search"));
	check_within(hand, TALL, "the table in the tall one");
	// a slot: its element's page, back to the table, then the way back to the list
	hand.press("ptable:29");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "element:Cu");
	check_within(hand, TALL, "copper's page in the tall one");
	hand.press("page:back");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(hand.ui->compendium_page().empty());
	hand.press("ptable:compounds");
	hand.pause(1.0);
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(hand.seen("compendium:search"));
	CHECK_FALSE(hand.seen("notebook:close"));
}

TEST_CASE("reference body: the table fits the rectangle: its 118 slots and its two f-block rows lie within it, scaled by the width, the smallest rectangle too (RB1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O", "Fe", "C", "Na" }));
	tab(hand, TALL);
	hand.pause(0.3);
	hand.press("compendium:ptable");
	hand.pause(1.0);
	REQUIRE(hand.ui->compendium_view() == "periodic table");
	for (const Box &box : { TALL, SMALL }) {
		tab(hand, box);
		hand.pause(0.5);
		float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;
		REQUIRE(hand.seen("ptable:1", x0, y0));
		REQUIRE(hand.seen("ptable:2", x1, y1));
		const float s = box.w / 530.0f;
		CHECK(y0 == doctest::Approx(y1).epsilon(1e-6)); // (hydrogen and helium on a row, 17 columns apart)
		CHECK(x1 - x0 == doctest::Approx(17.0f * 27.0f * s).epsilon(0.002));
		for (int z = 1; z <= lab::ptable::SLOTS; ++z) {
			CHECK_MESSAGE(hand.seen("ptable:" + std::to_string(z)), "slot " << z << " not found");
		}
		CHECK(hand.seen("ptable:lanthanides"));
		CHECK(hand.seen("ptable:actinides"));
		check_within(hand, box, "the table");
	}
	// a slot's cell is the notebook's 25 x 40 at the scale
	tab(hand, TALL);
	hand.pause(0.3);
	bool matched = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == "ptable:29") {
			CHECK(e.w == doctest::Approx(25.0f * 380.0f / 530.0f).epsilon(0.002));
			CHECK(e.h == doctest::Approx(40.0f * 380.0f / 530.0f).epsilon(0.002));
			matched = true;
		}
	}
	CHECK(matched);
}

TEST_CASE("reference body: one state in two hosts: a page opened in the tab is the page the notebook shows, the search and the door the same (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O" }));
	hand.open_compendium();
	hand.press("notebook:close");
	hand.pause(0.5);
	tab(hand, TALL); // (800..1330 the notebook's, 1500..1880 the tab's: side by side)
	hand.pause(0.5);
	CHECK(hand.count_prefix("Compounds you have met") == 1);
	// a page opened in the tab: the notebook, opened after it, shows the page
	hand.press("compendium:search");
	hand.type("wat");
	hand.pause(0.8);
	hand.press("compendium:open:water");
	hand.pause(0.5);
	CHECK(hand.ui->compendium_page() == "water");
	CHECK(hand.count_text("PROPERTIES") == 1);
	hand.press("notebook");
	hand.pause(0.8);
	CHECK(hand.ui->compendium_page() == "water");
	CHECK(hand.count_text("PROPERTIES") == 2);
	// back, pressed where it is found first (the notebook's): both show the list, one query
	hand.press("page:back");
	hand.pause(0.8);
	CHECK(hand.ui->compendium_page().empty());
	CHECK(hand.count_prefix("Compounds you have met") == 2);
	hand.press("compendium:search");
	hand.type("e");
	hand.pause(0.8);
	CHECK_MESSAGE(hand.count_text("wate_") == 2, "the query shown " << hand.count_text("wate_") << " times");
	hand.ui->key(lab::Ui::KeyEscape);
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.8);
	// the door, pressed in the notebook: both show the table; the tab's own way back
	hand.press("compendium:ptable");
	hand.pause(1.0);
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(hand.count_text("Compendium: periodic table") == 2);
	hand.press("ptable:compounds"); // (the notebook has the strip: found in the tab)
	hand.pause(1.0);
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(hand.count_prefix("Compounds you have met") == 2);
}

TEST_CASE("reference body: the wheel scrolls the list under the pointer in the tab, a row a notch, and a page's view (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	tab(hand, MID);
	hand.pause(0.5);
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	REQUIRE(rows.size() > 12);
	float x = 0.0f, y0 = 0.0f, y1 = 0.0f;
	REQUIRE(hand.seen("compendium:" + rows[2], x, y0));
	hand.glide(x, y0, 0.4);
	hand.pause(0.1);
	for (int k = 0; k < 3; ++k) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.15);
	}
	hand.pause(0.6);
	CHECK(hand.seen("compendium:" + rows[2], x, y1));
	// (a row a notch: three notches, three rows of 44 design px, at the tab's scale; the list is far longer than that)
	CHECK_MESSAGE(y0 - y1 == doctest::Approx(3.0f * 44.0f * 380.0f / 530.0f).epsilon(0.02), "the row went from " << y0 << " to " << y1);
	check_within(hand, MID, "the list scrolled");
	// a page: the wheel scrolls it, its parts stay within the tab's rectangle as they pass its edges
	hand.press("compendium:open:" + rows[4]);
	hand.pause(0.5);
	REQUIRE_FALSE(hand.ui->compendium_page().empty());
	float bx = 0.0f, by0 = 0.0f;
	REQUIRE(hand.seen("page:back", bx, by0));
	hand.glide(MID.x + 190.0f, MID.y + 450.0f, 0.4);
	for (int k = 0; k < 4; ++k) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.15);
	}
	hand.pause(0.8);
	check_within(hand, MID, "a page scrolled");
}

TEST_CASE("reference body: a name in the tab opens its card beside the tab, on the screen, not over it (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	tab(hand, TALL);
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("wat");
	hand.pause(1.0);
	float nx = 0.0f, ny = 0.0f;
	REQUIRE(hand.seen("name:water", nx, ny));
	CHECK(TALL.has(nx, ny)); // (the name is where the tab shows it)
	hand.glide(nx, ny, 0.5);
	hand.pause(0.8);
	const lab::Ui::NameCardView *card = hand.card("name:water");
	REQUIRE(card != nullptr);
	CHECK(card->x >= 0.0f);
	CHECK(card->y >= 0.0f);
	CHECK(card->x + card->w <= 1920.0f);
	CHECK(card->y + card->h <= 1080.0f);
	CHECK_MESSAGE((card->x + card->w <= TALL.x + 0.5f || card->x >= TALL.x + TALL.w - 0.5f), "the card (" << card->x << ", " << card->w << ") is over the tab");
	// (Stage 1699) the name's press opens the page in the tab (its card has no "open the page" line)
	float ox = 0.0f, oy = 0.0f;
	CHECK_FALSE(hand.seen("page:open:water", ox, oy));
	REQUIRE(hand.seen("name:water", ox, oy));
	hand.glide(ox, oy, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "name:water");
	hand.click();
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "water");
	CHECK_FALSE(hand.seen("notebook:close"));
	CHECK(hand.seen("page:back"));
}

TEST_CASE("reference body: at a person's pace, the door to the table in the tab eases: the list and the button fade out as the table fades in, no frame's jump (SM1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O" }));
	tab(hand, TALL);
	hand.pause(0.5);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("compendium:ptable", bx, by));
	hand.glide(bx, by, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "compendium:ptable");
	std::vector<int> button{ hand.alpha_of("periodic table") };
	std::vector<int> title{ hand.alpha_of("Compendium: periodic table") };
	for (int k = 0; k < 40; ++k) {
		hand.held = k == 0;
		hand.frame();
		button.push_back(hand.alpha_of("periodic table"));
		title.push_back(hand.alpha_of("Compendium: periodic table"));
	}
	CHECK(hand.ui->compendium_view() == "periodic table");
	CHECK(button.front() == 255);
	CHECK(button.back() <= 0);
	CHECK(title.back() == 255);
	const int step = static_cast<int>(std::ceil(255.0 * (1.0 / 60.0) / 0.15)) + 3;
	for (size_t k = 1; k < button.size(); ++k) {
		CHECK_MESSAGE(std::abs(std::max(button[k], 0) - std::max(button[k - 1], 0)) <= step, "the button, frame " << k << ": " << button[k - 1] << " to " << button[k]);
		CHECK_MESSAGE(std::abs(std::max(title[k], 0) - std::max(title[k - 1], 0)) <= step, "the table's title, frame " << k << ": " << title[k - 1] << " to " << title[k]);
	}
	// and back to the list by the table's own button, eased the same way
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("ptable:compounds", cx, cy));
	hand.glide(cx, cy, 0.4);
	hand.pause(0.1);
	std::vector<int> back{ hand.alpha_of("compounds") };
	std::vector<int> head{ hand.alpha_of("Compounds you have met (30)") };
	for (int k = 0; k < 40; ++k) {
		hand.held = k == 0;
		hand.frame();
		back.push_back(hand.alpha_of("compounds"));
		head.push_back(std::max(hand.alpha_of("Compounds you have met (30)"), hand.alpha_of("Compounds you have met (29)")));
	}
	CHECK(hand.ui->compendium_view() == "substances");
	CHECK(back.back() <= 0);
	for (size_t k = 1; k < back.size(); ++k) {
		CHECK_MESSAGE(std::abs(std::max(back[k], 0) - std::max(back[k - 1], 0)) <= step, "the table's button, frame " << k << ": " << back[k - 1] << " to " << back[k]);
		CHECK_MESSAGE(std::abs(std::max(head[k], 0) - std::max(head[k - 1], 0)) <= step, "the list's title, frame " << k << ": " << head[k - 1] << " to " << head[k]);
	}
}

TEST_CASE("reference body: a tab given and shut draws nothing and finds nothing, and the notebook alone shows the body as it did (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	tab(hand, TALL, false);
	hand.pause(0.3);
	CHECK_FALSE(hand.seen("compendium:search"));
	hand.open_compendium();
	hand.pause(0.5);
	float sx = 0.0f, sy = 0.0f;
	REQUIRE(hand.seen("compendium:search", sx, sy));
	CHECK_FALSE(TALL.has(sx, sy));
	tab(hand, TALL, true);
	hand.pause(0.3);
	float tx = 0.0f, ty = 0.0f;
	REQUIRE(hand.seen("compendium:search", tx, ty));
	CHECK(tx == doctest::Approx(sx)); // (the notebook's first, where both show it)
	CHECK(ty == doctest::Approx(sy));
	hand.press("notebook:close");
	hand.pause(0.5);
	REQUIRE(hand.seen("compendium:search", tx, ty)); // (the tab's now)
	CHECK(TALL.has(tx, ty));
}

namespace {

std::optional<lab::a11y::Element> element_of(Hand &hand, const std::string &name) {
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == name) {
			return e;
		}
	}
	return std::nullopt;
}

// the wheel, a person's, over the tab, until a part of the page is seen within the tab, BELOW px down it and no further than ABOVE px
bool wheel_to(Hand &hand, const Box &box, const std::string &what, float below, float above) {
	hand.glide(box.x + box.w * 0.5f, box.y + box.h * 0.5f, 0.3);
	float px = 0.0f, py = 0.0f;
	for (int notch = 0; notch < 120; ++notch) {
		if (hand.seen(what, px, py) && box.has(px, py) && py >= box.y + below && py <= box.y + above) {
			hand.pause(0.4);
			return hand.seen(what, px, py) && box.has(px, py);
		}
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.45); // (the scroll's ease is done: what is seen is where it stands)
	}
	return false;
}

// the answer, waited for as it comes (the job's time is the wall's) and brought into the tab's view by the wheel, as a person reads on
bool wait_answer(Hand &hand, const Box &box) {
	const auto t0 = std::chrono::steady_clock::now();
	int frames = 0;
	while (!hand.seen("page:predict:result") && std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < 20.0) {
		hand.frame();
		if (++frames % 40 == 0 && hand.ui->take_spoken().empty()) { // (a person reads on: the page a notch down while it works)
			hand.ui->zoom(box.x + box.w * 0.5f, box.y + box.h * 0.5f, 1.0f / 1.1f);
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(16));
	}
	hand.pause(1.0);
	return hand.seen("page:predict:result");
}

// an answer shown in the tab: its box's ground is painted (a box taller than the view too), and everything the tab drew is within it (RB1)
void check_answer_painted(Hand &hand, const Box &box, const std::string &what) {
	// the page read back up, a notch at a time: nothing drawn is outside the tab at any of them, and the answer's box (a ground as wide as the
	// page) is painted where it is in view
	hand.glide(box.x + box.w * 0.5f, box.y + box.h * 0.5f, 0.3);
	const float s = std::min(1.0f, box.w / 530.0f);
	bool ground = false;
	for (int notch = 0; notch < 40; ++notch) {
		const Extra body = body_of(hand, box);
		CHECK_MESSAGE(check_RB1(body.list, body.first, body.count, box) == "", what << ", notch " << notch << ": " << check_RB1(body.list, body.first, body.count, box));
		for (size_t k = body.first; k < body.first + body.count; ++k) {
			const lab::DrawCommand &c = body.list.commands[k];
			ground = ground || (c.type == lab::DrawCommand::Rect && c.w >= 0.9f * 490.0f * s && c.h >= 100.0f * s);
		}
		hand.ui->zoom(hand.x, hand.y, 1.1f);
		hand.pause(0.45);
	}
	CHECK_MESSAGE(ground, what << ": no ground of the answer's box is painted at any notch");
}

// silver nitrate's page, in the tab, the notebook shut
void open_silver(Hand &hand, bool many_met = false) {
	std::vector<std::string> met{ "silver_nitrate_aq", "sodium_chloride_aq" };
	if (many_met) { // (the search offers eight: a list that grows and shrinks as the typing goes)
		met = many();
		met.push_back("silver_nitrate_aq");
	}
	hand.remember(progress_of(met, {}));
	tab(hand, MID);
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("agno");
	hand.pause(1.0);
	hand.press("compendium:open:silver_nitrate_aq");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "silver_nitrate_aq");
}

} // namespace

TEST_CASE("reference body: a page's calculator in the tab: its fields typed into, its \"with\" search with the button low in the tab, its choices named and pressed only within the tab (RB1) (Stage 1649)") {
	Hand hand;
	open_silver(hand);
	// the button low in the tab: the search hangs under it, and must not leave the tab
	REQUIRE(wheel_to(hand, MID, "page:predict:with", 0.8f * MID.h, 0.9f * MID.h));
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(1.0);
	check_within(hand, MID, "the search open, its button low");
	// every choice is found only within the tab, and a press on it is the tab's
	bool any = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name.rfind("page:predict:pick:", 0) == 0) {
			any = true;
			CHECK_MESSAGE(MID.has(e.x + 0.5f * e.w, e.y + 0.5f * e.h), e.name << " is at " << e.x << ", " << e.y << " outside the tab");
			float px = 0.0f, py = 0.0f;
			if (hand.ui->locate(e.name, px, py)) {
				CHECK_MESSAGE(MID.has(px, py), e.name << " is located at " << px << ", " << py << " outside the tab");
			}
		}
	}
	CHECK(any);
	// the pointer over the choice: its row lights, where the pointer is
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("page:predict:pick:sodium_chloride_aq", cx, cy));
	REQUIRE(MID.has(cx, cy));
	hand.glide(MID.x + 20.0f, MID.y + 20.0f, 0.3);
	hand.pause(0.3);
	const lab::DrawList away = hand.ui->draw();
	hand.glide(cx, cy, 0.4);
	hand.pause(0.4);
	const lab::DrawList over = hand.ui->draw();
	bool lit = false;
	for (const lab::DrawCommand &c : over.commands) {
		if (c.type == lab::DrawCommand::Rect && c.x <= cx && cx < c.x + c.w && c.y <= cy && cy < c.y + c.h) {
			const bool before = std::any_of(away.commands.begin(), away.commands.end(), [&](const lab::DrawCommand &o) { return std::memcmp(&o, &c, sizeof o) == 0; });
			lit = lit || !before;
		}
	}
	CHECK_MESSAGE(lit, "the row under the pointer at " << cx << ", " << cy << " is not lit");
	hand.press("page:predict:pick:sodium_chloride_aq");
	hand.pause(0.5);
	REQUIRE(element_of(hand, "page:predict:with"));
	CHECK(element_of(hand, "page:predict:with")->value != "");
	CHECK_FALSE(hand.seen("page:predict:pick:sodium_chloride_aq"));
	check_within(hand, MID, "the second chosen");
}

TEST_CASE("reference body: a calculator's answer in the tab: a grey name not yet met is pressed and opens its page; a source's box opens within the tab (RB1) (Stage 1649)") {
	Hand hand;
	open_silver(hand);
	REQUIRE(wheel_to(hand, MID, "page:predict:with", 0.0f, 0.4f * MID.h));
	// the conditions' fields: pressed and typed into, at a person's pace
	hand.press("page:calc:minutes");
	hand.type("5");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.1);
	REQUIRE(element_of(hand, "page:calc:minutes"));
	CHECK(element_of(hand, "page:calc:minutes")->value == "5");
	hand.press("page:calc:celsius");
	hand.type("30");
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.1);
	CHECK(element_of(hand, "page:calc:celsius")->value == "30");
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(0.5);
	hand.press("page:predict:pick:sodium_chloride_aq");
	hand.press("page:predict:run");
	REQUIRE(wait_answer(hand, MID));
	hand.pause(0.8);
	const std::vector<std::string> before = hand.ui->met_substances();
	CHECK(std::find(before.begin(), before.end(), "silver_chloride") == before.end());
	REQUIRE(wheel_to(hand, MID, "page:predict:unmet:silver_chloride", 0.0f, 0.9f * MID.h));
	check_within(hand, MID, "the answer shown");
	float ux = 0.0f, uy = 0.0f;
	REQUIRE(hand.seen("page:predict:unmet:silver_chloride", ux, uy));
	hand.glide(ux, uy, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "page:predict:unmet:silver_chloride");
	// a source's box: pressed, open, within the tab
	REQUIRE(wheel_to(hand, MID, "page:source:predict:share:0", 0.0f, 0.9f * MID.h));
	hand.press("page:source:predict:share:0");
	hand.pause(0.6);
	check_within(hand, MID, "a source's box open");
	// the press (Stage 1699: a click on a compound name opens its page, always; it opened a pinned card beside the tab before, whose first
	// frames were held level with the name and beside the tab): the page opens at the second frame, the name is met
	hand.ui->key(lab::Ui::KeyEscape); // (the source's box shut, as a person does before the next press)
	hand.pause(0.6);
	REQUIRE(wheel_to(hand, MID, "page:predict:unmet:silver_chloride", 0.0f, 0.9f * MID.h));
	hand.press("page:predict:unmet:silver_chloride");
	hand.pause(0.4);
	CHECK(hand.ui->compendium_page() == "silver_chloride");
	const std::vector<std::string> after = hand.ui->met_substances();
	CHECK(std::find(after.begin(), after.end(), "silver_chloride") != after.end());
	// back: the calculator as it was (its answer kept), the product a met name where it stood (main kept its card open at the word; this is what stands for it)
	hand.press("page:back");
	hand.pause(0.8);
	CHECK(hand.ui->compendium_page() == "silver_nitrate_aq");
	REQUIRE(wheel_to(hand, MID, "page:predict:note", 0.0f, 0.9f * MID.h)); // (the page from its top: the answer is read on)
	REQUIRE(element_of(hand, "page:predict:result"));
	CHECK(element_of(hand, "page:predict:result")->value.find("They react") != std::string::npos);
	CHECK_FALSE(hand.seen("page:predict:unmet:silver_chloride"));
}

TEST_CASE("reference body: a page's door to another page in the tab (page:goto) and its source's box on a property row (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu" }));
	tab(hand, TALL);
	hand.pause(0.5);
	hand.press("compendium:ptable");
	hand.pause(1.0);
	hand.press("ptable:29");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "element:Cu");
	REQUIRE(wheel_to(hand, TALL, "page:goto:copper", 0.0f, 0.9f * TALL.h));
	hand.press("page:goto:copper");
	hand.pause(0.6);
	CHECK(hand.ui->compendium_page() == "copper");
	CHECK_FALSE(hand.seen("notebook:close"));
	REQUIRE(wheel_to(hand, TALL, "page:source:molar_mass", 0.0f, 0.9f * TALL.h));
	hand.press("page:source:molar_mass");
	hand.pause(0.6);
	check_within(hand, TALL, "a property's source open");
}

TEST_CASE("reference body: the tab covers the room: a burner card's knob and the tree's items under it are not the room's (Stage 1649)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:burner", x, y));
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(x, y, true, lab::Ui::ModShift);
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(x, y, false); // (the card's knobs are the hovered vessel's, Stage 1749)
	for (int k = 0; k < 33; ++k) {
		ui->frame(1.0 / 60.0);
	}
	float kx = 0.0f, ky = 0.0f;
	REQUIRE(ui->locate("knob:gas:burner@0", kx, ky));
	REQUIRE(ui->locate("item:burner", x, y));
	CHECK(ui->covered("item:burner").empty());
	const auto valve = [&]() {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "burner") {
				return v.valve;
			}
		}
		return -1.0;
	};
	// the tab over the knob and the burner
	const float bx = std::clamp(std::min(kx, x) - 100.0f, 0.0f, 1500.0f), by = std::clamp(std::min(ky, y) - 100.0f, 0.0f, 800.0f);
	ui->set_reference_tab(bx, by, 380.0f, 500.0f, true);
	for (int k = 0; k < 20; ++k) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(Box{ bx, by, 380.0f, 500.0f }.has(kx, ky));
	CHECK_MESSAGE(ui->covered("item:burner") == "reference tab", "covered by: " << ui->covered("item:burner"));
	ui->pointer(kx, ky, false);
	ui->frame(1.0 / 60.0);
	ui->pointer(kx, ky, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(kx + 40.0f, ky + 40.0f, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(kx + 40.0f, ky + 40.0f, false);
	ui->frame(1.0 / 60.0);
	CHECK_MESSAGE(valve() == doctest::Approx(0.0), "the knob under the tab took the press: valve " << valve());
}

TEST_CASE("reference body: at the least rectangle every body lies within it: the list, the table, an element's page, a substance's page, the calculator's search open, a source's box; a pixel under it says 'too small' and answers nothing (RB1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O", "Fe", "C", "Na" }));
	tab(hand, LEAST);
	hand.pause(0.5);
	check_within(hand, LEAST, "the list at the least");
	hand.press("compendium:ptable");
	hand.pause(1.0);
	REQUIRE(hand.ui->compendium_view() == "periodic table");
	check_within(hand, LEAST, "the table at the least");
	// the table's last slot (lawrencium) is found within it
	float lx = 0.0f, ly = 0.0f;
	REQUIRE(hand.seen("ptable:103", lx, ly));
	CHECK_MESSAGE(LEAST.has(lx, ly + 0.5f * 40.0f * LEAST.w / 530.0f), "the last row at " << lx << ", " << ly);
	hand.press("ptable:29");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "element:Cu");
	check_within(hand, LEAST, "an element's page at the least");
	hand.press("page:back");
	hand.pause(0.5);
	hand.press("ptable:compounds");
	hand.pause(1.0);
	hand.press("compendium:search");
	hand.type("wat");
	hand.pause(1.0);
	hand.press("compendium:open:water");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "water");
	check_within(hand, LEAST, "a substance's page at the least");
	// a pixel under: nothing found, nothing answered
	for (const Box &box : { UNDER_H, UNDER_W }) {
		tab(hand, box);
		hand.pause(0.3);
		CHECK_FALSE(hand.seen("page:back"));
		const std::string page = hand.ui->compendium_page();
		hand.x = box.x + 100.0f;
		hand.y = box.y + 100.0f;
		hand.click();
		CHECK(hand.ui->compendium_page() == page);
	}
}

TEST_CASE("reference body: at the least rectangle a calculator's search open and a source's box open, and an answer's box painted whole of what is in view (RB1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of({ "silver_nitrate_aq", "sodium_chloride_aq" }, {}));
	tab(hand, LEAST);
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("agno");
	hand.pause(1.0);
	hand.press("compendium:open:silver_nitrate_aq");
	hand.pause(0.5);
	REQUIRE(wheel_to(hand, LEAST, "page:predict:with", 0.0f, 0.5f * LEAST.h));
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(1.0);
	check_within(hand, LEAST, "the search open at the least");
	hand.press("page:predict:pick:sodium_chloride_aq");
	REQUIRE(wheel_to(hand, LEAST, "page:predict:run", 0.0f, 0.9f * LEAST.h));
	hand.press("page:predict:run");
	REQUIRE(wait_answer(hand, LEAST));
	hand.pause(1.0);
	check_answer_painted(hand, LEAST, "the silver chloride answer at the least");
	REQUIRE(wheel_to(hand, LEAST, "page:source:predict:share:0", 0.0f, 0.9f * LEAST.h));
	hand.press("page:source:predict:share:0");
	hand.pause(0.6);
	check_within(hand, LEAST, "a source's box open at the least");
}

TEST_CASE("reference body: a long source in the least rectangle: its box is held within the tab, above or below its marker (RB1) (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of({ "sodium_chloride", "potassium_nitrate_aq" }, {}));
	tab(hand, LEAST);
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("nacl");
	hand.pause(1.0);
	hand.press("compendium:open:sodium_chloride");
	hand.pause(0.5);
	REQUIRE(wheel_to(hand, LEAST, "page:predict:with", 0.0f, 0.5f * LEAST.h));
	hand.press("page:predict:with");
	hand.type("potassium");
	hand.pause(0.5);
	hand.press("page:predict:pick:potassium_nitrate_aq");
	REQUIRE(wheel_to(hand, LEAST, "page:predict:run", 0.0f, 0.9f * LEAST.h));
	hand.press("page:predict:run");
	REQUIRE(wait_answer(hand, LEAST));
	hand.pause(1.0);
	check_answer_painted(hand, LEAST, "the K against Q answer at the least");
	// the K source's marker brought down the tab from below, at three heights of it (the lowest first): its box, a long one, within the tab
	int opened = 0;
	for (const float at : { 0.7f, 0.45f, 0.2f }) {
		if (!wheel_to(hand, LEAST, "page:source:predict:k", at * LEAST.h, (at + 0.12f) * LEAST.h)) {
			continue;
		}
		hand.press("page:source:predict:k");
		hand.pause(0.6);
		++opened;
		check_within(hand, LEAST, "the K source open at " + std::to_string(at));
		hand.press("page:source:predict:k"); // (shut again)
		hand.pause(0.4);
	}
	CHECK_MESSAGE(opened >= 1, "the K source reached at " << opened << " of three heights");
}

TEST_CASE("reference body: with the search open a page scrolled under it moves the list as the button moves: no frame jumps it (SM1) (Stage 1649)") {
	Hand hand;
	open_silver(hand);
	REQUIRE(wheel_to(hand, MID, "page:predict:with", 0.2f * MID.h, 0.45f * MID.h)); // (the list opens under the button)
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(1.0);
	float lx = 0.0f, ly = 0.0f, bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("page:predict:pick:sodium_chloride_aq", lx, ly));
	REQUIRE(hand.seen("page:predict:with", bx, by));
	CHECK(ly > by);
	// the page scrolled back up (the button goes down the tab, past where the list would no longer fit under it), a frame at a time
	hand.glide(MID.x + MID.w * 0.5f, MID.y + MID.h * 0.5f, 0.3);
	float worst = 0.0f, last = ly;
	for (int notch = 0; notch < 14; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.1f);
		for (int k = 0; k < 20; ++k) {
			hand.frame();
			float nx = 0.0f, ny = 0.0f;
			if (hand.seen("page:predict:pick:sodium_chloride_aq", nx, ny)) {
				worst = std::max(worst, std::fabs(ny - last));
				last = ny;
			}
		}
	}
	CHECK_MESSAGE(worst <= 8.0f, "the list moved " << worst << " px in a frame");
}

TEST_CASE("reference body: the least rectangle is computed from the layout, not chosen: the table's last row and its foot line stand within it, tight to it; the API says where it is (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), { "Cu", "H", "O", "Fe", "C", "Na" }));
	// (Stage 1944) in a tab a little over the floor: a tall one has the table's heads over its rows, which the floor does not pay for
	float fw = 0.0f, fh = 0.0f;
	lab::Ui::reference_least(TALL.w, fw, fh);
	const Box low{ TALL.x, TALL.y, TALL.w, fh + 10.0f };
	tab(hand, low);
	hand.pause(0.3);
	hand.press("compendium:ptable");
	hand.pause(1.0);
	REQUIRE(hand.ui->compendium_view() == "periodic table");
	// where the table's last row ends in the body's own px (lawrencium: the actinides' row), from the tab it is drawn in
	const float s_tall = low.w / 530.0f;
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("ptable:103", cx, cy));
	const float last_bottom = (cy + 20.0f * s_tall - low.y) / s_tall;
	float lw = 0.0f, lh = 0.0f;
	lab::Ui::reference_least(320.0f, lw, lh);
	CHECK(lw == doctest::Approx(320.0f));
	const float body = lh / (lw / 530.0f); // the body's design px at the least
	// the foot line (12 px) stands under the last row, and the floor is no taller than that and its room (a table made taller than the floor
	// moves this, or the floor)
	CHECK_MESSAGE(body >= last_bottom + 12.0f, "the floor " << body << " design px; the last row ends at " << last_bottom);
	CHECK_MESSAGE(body <= last_bottom + 36.0f, "the floor " << body << " design px; the last row ends at " << last_bottom << ": the floor is not tight");
	// the floor's own rectangle shows the body, a pixel under it does not, and the width's floor is the same by scale
	const Box at{ 1500.0f, 60.0f, lw, lh + 0.5f }, under{ 1500.0f, 60.0f, lw, lh - 1.0f };
	tab(hand, at);
	hand.pause(0.3);
	CHECK(hand.seen("ptable:103"));
	check_within(hand, at, "the table at the floor the API gives");
	tab(hand, under);
	hand.pause(0.3);
	CHECK_FALSE(hand.seen("ptable:103"));
	// the list and a page need no more than the table: the list's window holds rows, a page's view its title and fields (RB1 at the floor)
	lab::Ui::reference_least(530.0f, lw, lh);
	CHECK(lw == doctest::Approx(530.0f));
	CHECK(lh == doctest::Approx(body)); // (at the body's own width the design is the px)
	lab::Ui::reference_least(100.0f, lw, lh);
	CHECK(lw == doctest::Approx(318.0f).epsilon(0.001)); // (a narrower one is raised to 60%)
}

TEST_CASE("reference body: the least rectangle at any width shows the body: the width's own floor, as the API returns it, without a pixel added (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	int refused = 0, tried = 0;
	float first_refused = 0.0f;
	hand.frame();
	// every width a hundredth of a px apart (a float's rounding in the last bit refuses one in 21 000 of them: 529.26 was one), asked of the tree
	for (int k = 31800; k < 70000; ++k) {
		const float w = static_cast<float>(k) / 100.0f;
		float lw = 0.0f, lh = 0.0f;
		lab::Ui::reference_least(w, lw, lh);
		tab(hand, Box{ 1200.0f, 40.0f, lw, lh });
		float px = 0.0f, py = 0.0f;
		++tried;
		if (!hand.ui->locate("compendium:search", px, py)) {
			first_refused = refused == 0 ? w : first_refused;
			++refused;
		}
	}
	CHECK_MESSAGE(refused == 0, refused << " of " << tried << " widths' least rectangles are refused, the first at " << first_refused);
}

namespace {

// the "with" choice picked by the pointer, as main does it: its button pressed, "nacl" typed, the choice found where the screen shows it and
// pressed; the list shuts and the button says the choice (Stage 1649: main's behaviour, in every host the body is shown in)
void pick_with_choice(Hand &hand) {
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(1.0);
	REQUIRE_MESSAGE(hand.seen("page:predict:pick:sodium_chloride_aq"), "the search offers no sodium chloride");
	hand.press("page:predict:pick:sodium_chloride_aq");
	hand.pause(0.5);
	const std::optional<lab::a11y::Element> with = element_of(hand, "page:predict:with");
	REQUIRE(with.has_value());
	CHECK_MESSAGE(with->value != "", "the \"with\" choice was not taken: its button says nothing");
	CHECK_FALSE(hand.seen("page:predict:pick:sodium_chloride_aq"));
}

} // namespace

TEST_CASE("reference body: the \"with\" choice is picked by the pointer in the notebook, as on main (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of({ "silver_nitrate_aq", "sodium_chloride_aq" }, {}));
	hand.open_compendium();
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("agno");
	hand.pause(1.0);
	hand.press("compendium:open:silver_nitrate_aq");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "silver_nitrate_aq");
	pick_with_choice(hand);
}

TEST_CASE("reference body: the \"with\" choice is picked by the pointer in the tab, as on main in the notebook (Stage 1649)") {
	Hand hand;
	open_silver(hand);
	REQUIRE(wheel_to(hand, MID, "page:predict:with", 0.3f * MID.h, 0.6f * MID.h)); // (the page read to its calculator, as a person does)
	pick_with_choice(hand);
	check_within(hand, MID, "the second chosen");
}

TEST_CASE("reference body: the \"with\" choice is picked by the pointer in the notebook of a pair side by side, as on main: a press is a half's point, not the window's (Stage 1649)") {
	Hand hand("data/benches/combustion_ideal.json");
	REQUIRE_MESSAGE(nlohmann::json::parse(hand.ui->screen_work()).value("sides_shown", false), "the bench opened no pair side by side");
	hand.remember(progress_of({ "silver_nitrate_aq", "sodium_chloride_aq" }, {}));
	hand.open_compendium();
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("agno");
	hand.pause(1.0);
	hand.press("compendium:open:silver_nitrate_aq");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "silver_nitrate_aq");
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen("page:predict:with", bx, by));
	// (the notebook is in the real lab's half: its window points are left of 960, outside the notebook's rectangle of the screen's own pixels)
	CHECK_MESSAGE(bx < 960.0f, "the notebook's button is at the window's " << bx << ", not in the real lab's half");
	pick_with_choice(hand);
}

namespace {

// copper's page in the tab (its properties have source markers), the notebook shut: by the table's Cu and the element page's door
void open_copper(Hand &hand, const Box &box) {
	hand.remember(progress_of(many(), { "Cu" }));
	tab(hand, box);
	hand.pause(0.5);
	hand.press("compendium:ptable");
	hand.pause(1.0);
	hand.press("ptable:29");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "element:Cu");
	REQUIRE(wheel_to(hand, box, "page:goto:copper", 0.0f, 0.9f * box.h));
	hand.press("page:goto:copper");
	hand.pause(0.6);
	REQUIRE(hand.ui->compendium_page() == "copper");
}

std::string cite_name(Hand &hand) {
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name.rfind("page:cite:", 0) == 0) {
			return e.name;
		}
	}
	return {};
}

} // namespace

namespace {

// the texts the open source's box draws, and nothing under it: those in its element's rectangle that are not drawn with the box shut (the page's
// own rows lie under it). The box is shut by its marker and opened again.
std::set<std::string> box_texts(Hand &hand, const std::string &cite, const std::string &marker) {
	std::set<std::string> within;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name != cite) {
			continue;
		}
		const lab::DrawList &list = hand.ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && c.x >= e.x && c.x <= e.x + e.w && c.y >= e.y && c.y <= e.y + e.h) {
				within.insert(list.text.c_str() + c.first);
			}
		}
	}
	hand.press(marker); // (shut)
	hand.pause(0.8);
	{
		const lab::DrawList &list = hand.ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text) {
				within.erase(list.text.c_str() + c.first);
			}
		}
	}
	hand.press(marker); // (open again)
	hand.pause(0.8);
	return within;
}

// how strongly the box's texts are drawn now (the greatest alpha of any of them, 0 where none is drawn)
int box_alpha(Hand &hand, const std::set<std::string> &texts) {
	int a = 0;
	const lab::DrawList &list = hand.ui->draw();
	for (const lab::DrawCommand &c : list.commands) {
		if (c.type == lab::DrawCommand::Text && texts.count(list.text.c_str() + c.first) != 0) {
			a = std::max(a, static_cast<int>(c.color & 0xffu));
		}
	}
	return a;
}

} // namespace

TEST_CASE("reference body: in the tab a source's box shows only while its marker is in the view: no text of it is drawn once the marker is out, it fades as the marker passes the view's edge, and it comes back with the marker (SM1) (Stage 1649)") {
	Hand hand;
	open_copper(hand, MID);
	REQUIRE(wheel_to(hand, MID, "page:source:molar_mass", 0.2f * MID.h, 0.5f * MID.h));
	hand.press("page:source:molar_mass");
	hand.pause(0.6);
	const std::string cite = cite_name(hand);
	REQUIRE_MESSAGE(cite != "", "the source's box is not in the tree with its marker in view");
	float cx = 0.0f, cy = 0.0f;
	CHECK(hand.seen(cite, cx, cy));
	check_within(hand, MID, "the box and its marker in view");
	const std::set<std::string> texts = box_texts(hand, cite, "page:source:molar_mass");
	REQUIRE_MESSAGE(!texts.empty(), "no text is drawn in the box's rectangle");
	CHECK(box_alpha(hand, texts) >= 250);
	// the page read on, a notch at a time and a frame at a time, until the marker is out of the view. The box's alpha follows the fade of a part
	// passing the view's edge: 1 - out / COMP_FADE_PX, out in design px; the page moves by at most the greatest step the marker made in view,
	// so the alpha moves by at most 255 * step / (scale * 14) a frame (and a step under the fade's width keeps it a fade)
	hand.glide(MID.x + MID.w * 0.5f, MID.y + MID.h * 0.5f, 0.3);
	const float scale = MID.w / 530.0f;
	float step = 0.0f, last_y = -1.0f;
	int last_a = box_alpha(hand, texts), worst = 0, frames_left = 0;
	bool gone = false;
	for (int notch = 0; notch < 60 && !gone; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		for (int k = 0; k < 30; ++k) {
			hand.frame();
			float my = 0.0f, mx = 0.0f;
			if (hand.seen("page:source:molar_mass", mx, my)) {
				step = last_y >= 0.0f ? std::max(step, std::fabs(my - last_y)) : step;
				last_y = my;
			} else {
				last_y = -1.0f;
				++frames_left;
			}
			const int a = box_alpha(hand, texts);
			worst = std::max(worst, std::abs(a - last_a));
			last_a = a;
		}
		gone = !hand.seen("page:source:molar_mass");
	}
	REQUIRE_MESSAGE(gone, "the marker never left the view");
	CHECK_MESSAGE(frames_left > 0, "the marker was never out of view in a frame");
	const float design_step = step / scale;
	const bool fine = design_step > 0.0f && design_step < 14.0f;
	REQUIRE_MESSAGE(fine, "the page moved " << design_step << " design px a frame: not a step under the fade's width (14)");
	const int bound = static_cast<int>(std::ceil(255.0f * design_step / 14.0f)) + 2;
	CHECK_MESSAGE(worst <= bound, "the box's alpha moved " << worst << " in a frame as its marker left, a step of " << design_step << " design px allows " << bound);
	for (int k = 0; k < 40; ++k) { // (the page read to its end: the marker, near its top, wholly out of the view, not at its edge)
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.45);
	}
	CHECK_MESSAGE(cite_name(hand) == "", "the box is still in the tree after its marker left the view: " << cite_name(hand));
	CHECK_FALSE(hand.seen(cite));
	CHECK_MESSAGE(box_alpha(hand, texts) == 0, "the box's text is still drawn (alpha " << box_alpha(hand, texts) << ") with its marker out of the view");
	check_within(hand, MID, "the marker out of view");
	// read back: the marker returns, and the box open with it
	bool back = false;
	for (int notch = 0; notch < 80 && !back; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.1f);
		hand.pause(0.45);
		back = hand.seen("page:source:molar_mass");
	}
	REQUIRE(back);
	hand.pause(0.6);
	CHECK_MESSAGE(cite_name(hand) == cite, "the box did not come back with its marker");
	CHECK(box_alpha(hand, texts) >= 250);
	check_within(hand, MID, "the marker back in view");
}

TEST_CASE("reference body: a press on a source's box that is half faded, its marker at the view's edge, is not taken by the box: it goes to what lies under it (Stage 1649)") {
	Hand hand;
	open_copper(hand, MID);
	REQUIRE(wheel_to(hand, MID, "page:source:molar_mass", 0.2f * MID.h, 0.5f * MID.h));
	hand.press("page:source:molar_mass");
	hand.pause(0.6);
	const std::string cite = cite_name(hand);
	REQUIRE(cite != "");
	const std::set<std::string> texts = box_texts(hand, cite, "page:source:molar_mass");
	REQUIRE(!texts.empty());
	float bx = 0.0f, by = 0.0f;
	REQUIRE(hand.seen(cite, bx, by));
	// the page moved a pixel at a time (the pointer over the tab), until the box is half faded
	hand.glide(MID.x + MID.w * 0.5f, MID.y + MID.h * 0.5f, 0.3);
	bool half = false;
	for (int px = 0; px < 600 && !half; ++px) {
		hand.ui->pan(0.0f, -1.0f);
		hand.pause(0.5);
		const int a = box_alpha(hand, texts);
		half = a >= 70 && a <= 185;
	}
	REQUIRE_MESSAGE(half, "the box was never half faded at rest");
	// its place: where its text is drawn, as the screen shows it
	float tx = 0.0f, ty = 0.0f;
	{
		const lab::DrawList &list = hand.ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text && texts.count(list.text.c_str() + c.first) != 0) {
				tx = c.x + 12.0f;
				ty = c.y - 4.0f;
				break;
			}
		}
	}
	REQUIRE(MID.has(tx, ty));
	hand.glide(tx, ty, 0.4);
	hand.pause(0.1);
	hand.click();
	hand.pause(0.6);
	// the press went to what lies under the box: the box is shut and fades out (a box that took the press is open, half faded, still)
	const int after = box_alpha(hand, texts);
	CHECK_MESSAGE(after == 0, "the half-faded box took the press: its text is still drawn at alpha " << after);
}

TEST_CASE("reference body: a source open inside a calculator's answer, the answer worked out again: no card is painted outside the tab as the marker goes (RB1) (Stage 1649)") {
	Hand hand;
	open_silver(hand);
	REQUIRE(wheel_to(hand, MID, "page:predict:with", 0.0f, 0.4f * MID.h));
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(0.5);
	hand.press("page:predict:pick:sodium_chloride_aq");
	REQUIRE(wheel_to(hand, MID, "page:predict:run", 0.0f, 0.9f * MID.h));
	hand.press("page:predict:run");
	REQUIRE(wait_answer(hand, MID));
	hand.pause(0.8);
	REQUIRE(wheel_to(hand, MID, "page:source:predict:share:0", 0.0f, 0.9f * MID.h));
	hand.press("page:source:predict:share:0");
	hand.pause(0.6);
	// the page read back up, a notch at a time, until "work it out" is in view with the marker's box still open and clear of the button
	float rx = 0.0f, ry = 0.0f;
	hand.glide(MID.x + MID.w * 0.5f, MID.y + MID.h * 0.5f, 0.3);
	for (int notch = 0; notch < 60 && !hand.seen("page:predict:run", rx, ry); ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.1f);
		hand.pause(0.45);
	}
	REQUIRE_MESSAGE(hand.seen("page:predict:run", rx, ry), "work it out is never in view");
	const std::string cite = cite_name(hand);
	REQUIRE_MESSAGE(cite != "", "the source's box is not open as work it out comes into view");
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		if (e.name == cite) {
			const bool clear = rx < e.x || rx > e.x + e.w || ry < e.y || ry > e.y + e.h;
			REQUIRE_MESSAGE(clear, "the open box covers work it out");
		}
	}
	// the answer asked again with the box open (the press is the button's: no field was pressed first to shut the box): its parts go at once
	// while the box fades as it goes
	hand.glide(rx, ry, 0.4);
	hand.pause(0.1);
	hand.held = true;
	const auto t0 = std::chrono::steady_clock::now();
	int frames = 0;
	bool answered = false;
	// (the box fades for about 0.15 s, the first nine frames: it is in those that a card without its marker would be painted; the loop reads every frame till the answer is back)
	while (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < 20.0) {
		hand.frame();
		hand.held = false;
		if (frames == 0) { // (the press was taken: a second run is started, its old answer and its parts gone in the first frame)
			CHECK_FALSE(hand.seen("page:predict:result"));
			CHECK_FALSE(hand.seen("page:source:predict:share:0"));
		}
		const Extra body = body_of(hand, MID);
		const std::string bad = check_RB1(body.list, body.first, body.count, MID);
		CHECK_MESSAGE(bad == "", "frame " << frames << " after the press: " << bad);
		++frames;
		if (frames > 30 && hand.seen("page:predict:result")) {
			answered = true;
			break;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(16));
	}
	CHECK(answered);
}

TEST_CASE("reference body: a tab at the notebook's own corner and size is a tab: the table has its button back to the list, and the search list is held within it (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of({ "silver_nitrate_aq", "sodium_chloride_aq" }, {}));
	hand.press("notebook");
	hand.press("notebook:tab:reference");
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("notebook:close", cx, cy));
	const Box corner{ cx - 504.0f, cy - 27.0f + 100.0f, 530.0f, 910.0f }; // (the notebook's body: its corner, its width, its height)
	hand.press("notebook:close");
	tab(hand, corner);
	hand.pause(0.5);
	hand.press("compendium:ptable");
	hand.pause(1.0);
	CHECK_MESSAGE(hand.seen("ptable:compounds"), "a tab at the notebook's corner has no way back from the table");
	hand.press("ptable:compounds");
	hand.pause(1.0);
	hand.press("compendium:search");
	hand.type("agno");
	hand.pause(1.0);
	hand.press("compendium:open:silver_nitrate_aq");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "silver_nitrate_aq");
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(1.0);
	check_within(hand, corner, "the search open, its button low in a tab at the notebook's corner");
	hand.ui->key(lab::Ui::KeyEscape); // (the search shut: it stands over its button here)
	hand.pause(0.6);
	hand.press("page:back");
	hand.pause(0.6);
	check_within(hand, corner, "the list again, in a tab at the notebook's corner");
}

TEST_CASE("reference body: with the notebook and the tab both showing the page, a grey name pressed in the notebook opens its page (Stage 1649)") {
	Hand hand;
	hand.remember(progress_of({ "silver_nitrate_aq", "sodium_chloride_aq" }, {}));
	hand.open_compendium(); // (the notebook's list, then the tab given: the page opened from the notebook is shown in both)
	tab(hand, MID);
	hand.pause(0.5);
	hand.press("compendium:search");
	hand.type("agno");
	hand.pause(1.0);
	hand.press("compendium:open:silver_nitrate_aq");
	hand.pause(0.5);
	REQUIRE(hand.ui->compendium_page() == "silver_nitrate_aq");
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.seen("notebook:close", cx, cy));
	const Box nb{ cx - 504.0f, cy - 27.0f, 530.0f, 1010.0f };
	hand.press("page:predict:with");
	hand.type("nacl");
	hand.pause(0.5);
	hand.press("page:predict:pick:sodium_chloride_aq");
	hand.glide(MID.x + MID.w * 0.5f, MID.y + MID.h * 0.5f, 0.3);
	for (int notch = 0; notch < 40 && !hand.seen("page:predict:run"); ++notch) { // (the run button is below the notebook's view too: read on by the tab's wheel)
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.45);
	}
	hand.press("page:predict:run");
	REQUIRE(wait_answer(hand, MID));
	hand.pause(0.8);
	// the page read to its end by the tab's wheel (the tab's view is the shorter: its end is the later, the notebook clamps to its own)
	hand.glide(MID.x + MID.w * 0.5f, MID.y + MID.h * 0.5f, 0.3);
	for (int notch = 0; notch < 40; ++notch) {
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.3);
	}
	float ux = 0.0f, uy = 0.0f;
	REQUIRE_MESSAGE(hand.seen("page:predict:unmet:silver_chloride", ux, uy), "the grey name is not on the screen");
	CHECK_MESSAGE(nb.has(ux, uy), "the name is found at " << ux << ", " << uy << ", not in the notebook (the notebook's first)");
	hand.glide(ux, uy, 0.4);
	hand.pause(0.1);
	REQUIRE(hand.ui->name_at(hand.x, hand.y) == "page:predict:unmet:silver_chloride");
	hand.held = true;
	hand.frame();
	hand.held = false;
	hand.pause(0.3);
	CHECK(hand.ui->compendium_page() == "silver_chloride"); // (Stage 1699: its page opens; its card, level with the name, opened before)
	hand.press("page:back"); // (back: the calculator as it was, in the notebook where it was read)
	hand.pause(0.8);
	CHECK(hand.ui->compendium_page() == "silver_nitrate_aq");
	hand.glide(MID.x + MID.w * 0.5f, MID.y + MID.h * 0.5f, 0.3);
	for (int notch = 0; notch < 40; ++notch) { // (the page from its top again, read to its end by the wheel)
		hand.ui->zoom(hand.x, hand.y, 1.0f / 1.1f);
		hand.pause(0.3);
	}
	REQUIRE(element_of(hand, "page:predict:result"));
	CHECK_FALSE(hand.seen("page:predict:unmet:silver_chloride"));
}
