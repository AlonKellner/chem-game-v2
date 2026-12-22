// The lab across the screen and the panels behind their booknotes (GAME_SPEC §13.1, Stage 679; docs/TDD_679_SCREEN_UX.md;
// the user, 2026-12-21: "The lab portion of the screen is tiny right now, I want it to cover almost all of the screen. The
// supply cabinet and outbox should be hidden by default, with a small booknote indication of their positions, when the
// cursor is over the booknotes, they should pop up and be available for interaction. When the cursor leaves them, they
// hide again. Same should be true for all panels on screen.")
#include "lab/a11y.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include <algorithm>

#include <doctest/doctest.h>

#include <fstream>
#include <sstream>
#include <string>

namespace {

std::unique_ptr<lab::Ui> opened() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json");
	REQUIRE(static_cast<bool>(in));
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view(); // (the room whole, at 1x: the layout is the screen)
	return ui;
}

bool seen(lab::Ui &ui, const std::string &name) {
	float x = 0.0f, y = 0.0f;
	return ui.locate(name, x, y);
}

void over(lab::Ui &ui, const std::string &name) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(ui, name, x, y), name);
	ui.pointer(x, y, false);
}

void press(lab::Ui &ui, const std::string &name) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(ui, name, x, y), name);
	ui.pointer(x, y, false);
	ui.pointer(x, y, true);
	ui.pointer(x, y, false);
}

// the room's middle, clear of every panel
void away(lab::Ui &ui) {
	ui.pointer(960.0f, 200.0f, false);
}

bool drawn_past_screen(const lab::DrawList &d) {
	for (const lab::DrawCommand &c : d.commands) {
		const bool past = c.type == lab::DrawCommand::Polygon ? c.count > 0 && d.points[2 * static_cast<size_t>(c.first)] > 1920.0f
															   : c.x > 1920.0f || (c.type == lab::DrawCommand::Line && c.w > 1920.0f);
		if (past) {
			return true;
		}
	}
	return false;
}

const lab::a11y::Element *element(const std::vector<lab::a11y::Element> &tree, const std::string &name) {
	for (const lab::a11y::Element &e : tree) {
		if (e.name == name) {
			return &e;
		}
	}
	return nullptr;
}

size_t in_group(const std::vector<lab::a11y::Element> &tree, const std::string &group) {
	size_t n = 0;
	for (const lab::a11y::Element &e : tree) {
		n += e.group == group ? 1u : 0u;
	}
	return n;
}

} // namespace

TEST_CASE("booknotes: the room is all of the screen under the top bar, and every panel starts shut behind its booknote on the screen's edge (Stage 679)") {
	std::unique_ptr<lab::Ui> ui = opened();
	const lab::ViewRoom room = lab::Ui::view_room();
	CHECK(room.x == doctest::Approx(0.0));
	CHECK(room.y == doctest::Approx(64.0));
	CHECK(room.w == doctest::Approx(1920.0));
	CHECK(room.h == doctest::Approx(1016.0));
	CHECK_FALSE(drawn_past_screen(ui->draw()));
	for (const char *shut : { "search:supplies", "search:storage", "trash", "tab:all", "slot:1" }) {
		CHECK_MESSAGE(!seen(*ui, shut), shut);
	}
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "booknote:supplies", x, y));
	CHECK(x < 112.0f);
	REQUIRE(reach::locate(*ui, "booknote:storage", x, y));
	CHECK(x < 112.0f);
	REQUIRE(reach::locate(*ui, "booknote:details", x, y));
	CHECK(x > 1920.0f - 112.0f);
	CHECK(ui->name_at(x, y) == "booknote:details");
}

TEST_CASE("booknotes: the pointer over a booknote opens its panel beside it; over the panel it stays; gone from both, it shuts; one panel a side (Stage 679)") {
	std::unique_ptr<lab::Ui> ui = opened();
	over(*ui, "booknote:supplies");
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "search:supplies", x, y));
	CHECK(x > 112.0f);
	CHECK(x < 124.0f + 240.0f);
	CHECK(ui->name_at(x, y) == "search:supplies");
	ui->pointer(x, y, false); // over the panel: it stays
	CHECK(seen(*ui, "search:supplies"));
	CHECK(seen(*ui, "trash")); // (at the cabinet's foot)
	away(*ui);
	CHECK_FALSE(seen(*ui, "search:supplies"));
	// Storage from its booknote: Supplies' side shows one at a time
	over(*ui, "booknote:supplies");
	over(*ui, "booknote:storage");
	CHECK(seen(*ui, "search:storage"));
	CHECK_FALSE(seen(*ui, "search:supplies"));
	// the right side's are its own
	over(*ui, "booknote:details");
	CHECK_FALSE(seen(*ui, "search:storage"));
	CHECK_FALSE(drawn_past_screen(ui->draw()));
}

TEST_CASE("booknotes: a press on a booknote pins its panel open whatever the pointer does; a press again lets it go (Stage 679)") {
	std::unique_ptr<lab::Ui> ui = opened();
	press(*ui, "booknote:storage");
	away(*ui);
	CHECK(seen(*ui, "search:storage"));
	over(*ui, "booknote:supplies"); // the side's other, while the pointer is there
	CHECK(seen(*ui, "search:supplies"));
	CHECK_FALSE(seen(*ui, "search:storage"));
	away(*ui); // and the pinned one again
	CHECK(seen(*ui, "search:storage"));
	press(*ui, "booknote:storage");
	away(*ui);
	CHECK_FALSE(seen(*ui, "search:storage"));
}

TEST_CASE("booknotes: what a hand takes out of a panel shuts it, so the bench it covered is where it goes; a play reaches a name behind a booknote as a hand does (Stage 679)") {
	std::unique_ptr<lab::Ui> ui = opened();
	std::string missed;
	REQUIRE_MESSAGE(lab::drag(*ui, "item:flask", "square:10,27", missed), missed);
	CHECK(ui->lab().view().items.size() > 0);
	bool placed = false;
	for (const lab::ItemView &v : ui->lab().view().items) {
		if (v.id == "flask") {
			INFO("the flask: " << v.place << " at " << v.col << "," << v.row);
			placed = v.place == "bench";
			CHECK(placed);
		}
	}
	CHECK(placed);
	CHECK_FALSE(seen(*ui, "search:supplies"));
	// handed to Storage: carried over its booknote, then into a slot
	REQUIRE_MESSAGE(lab::drag(*ui, "item:flask", "slot:2", missed), missed);
	bool stored = false;
	for (const lab::ItemView &v : ui->lab().view().items) {
		stored = stored || (v.id == "flask" && v.place == "outbox");
	}
	CHECK(stored);
}

TEST_CASE("booknotes: an open panel hides what of the bench it covers, in the pass's truth too: the bench's bodies under it are not seen (Stage 679)") {
	std::unique_ptr<lab::Ui> ui = opened();
	std::string missed;
	REQUIRE_MESSAGE(lab::drag(*ui, "item:beaker", "square:10,27", missed), missed);
	away(*ui);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	const auto truth = [&](float px, float py, double rgb[3]) { lab::optics_truth(ui->optics(), static_cast<int>(px), static_cast<int>(py), rgb); };
	double shut[3] = {}, shut_beside[3] = {};
	truth(x, y, shut);
	truth(x + 60.0f, y, shut_beside);
	CHECK((shut[0] != shut_beside[0] || shut[1] != shut_beside[1] || shut[2] != shut_beside[2])); // (the beaker's pixel is the beaker's)
	press(*ui, "booknote:storage"); // pinned open over it
	away(*ui);
	CHECK_FALSE(ui->locate("item:beaker", x, y)); // under the panel: not on the screen
	// a pixel of the beaker's place, and one of Storage's beside it where nothing stands: the same
	double at[3] = {}, beside[3] = {};
	truth(x, y, at);
	truth(x + 60.0f, y, beside);
	for (int c = 0; c < 3; ++c) {
		CHECK(at[c] == doctest::Approx(beside[c]));
	}
}

TEST_CASE("booknotes: the element tree has each booknote as a tab of its own group, a panel's elements only while it is open, on the screen where it is; the keys' focus opens a panel (Stage 679)") {
	std::unique_ptr<lab::Ui> ui = opened();
	std::vector<lab::a11y::Element> tree = ui->elements();
	const lab::a11y::Element *note = element(tree, "booknote:supplies");
	REQUIRE(note != nullptr);
	CHECK(note->role == lab::a11y::Role::Tab);
	CHECK(note->group == "booknotes");
	CHECK((note->state & lab::a11y::On) == 0u);
	CHECK(in_group(tree, "cabinet") == 0);
	over(*ui, "booknote:supplies");
	tree = ui->elements();
	note = element(tree, "booknote:supplies");
	REQUIRE(note != nullptr);
	CHECK((note->state & lab::a11y::On) != 0u);
	CHECK(in_group(tree, "cabinet") > 0);
	for (const lab::a11y::Element &e : tree) {
		CHECK_MESSAGE(e.x + e.w <= 1920.0f + 1.0f, e.name);
	}
	away(*ui);
	CHECK(in_group(ui->elements(), "cabinet") == 0);
	// the keys: the focus on a name of Storage opens it, as the pointer over its booknote does
	ui->focus("search:storage");
	CHECK(seen(*ui, "search:storage"));
	ui->focus("booknote:supplies");
	CHECK(seen(*ui, "search:supplies"));
	CHECK_FALSE(seen(*ui, "search:storage"));
}

TEST_CASE("booknotes: the debug view keeps the details open, its panel beside them (Stage 679)") {
	std::unique_ptr<lab::Ui> ui = opened();
	std::string missed;
	REQUIRE_MESSAGE(lab::drag(*ui, "item:burner", "square:20,27", missed), missed);
	REQUIRE_MESSAGE(lab::tap(*ui, "item:burner", missed), missed);
	away(*ui);
	CHECK_FALSE(seen(*ui, "valve:burner@0"));
	press(*ui, "debug");
	away(*ui);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "valve:burner@0", x, y));
	CHECK(x > 1920.0f - 112.0f - 12.0f - 520.0f);
	CHECK(x < 1920.0f - 112.0f);
}

TEST_CASE("booknotes: with the details shut, the tutorial's card and checks stay in the tree at their booknote, nothing to press, and the booknote says the step (Stage 679)") {
	pupil::Pupil p;
	REQUIRE(p.tutorial().steps > 0);
	away(*p.ui);
	const std::vector<lab::a11y::Element> tree = p.ui->elements();
	const auto card = std::find_if(tree.begin(), tree.end(), [](const lab::a11y::Element &e) { return e.name == "tutorial:card"; });
	REQUIRE(card != tree.end());
	CHECK(card->x >= 1920.0f - 112.0f);
	CHECK(card->actions.empty());
	CHECK(std::any_of(tree.begin(), tree.end(), [](const lab::a11y::Element &e) { return e.name.starts_with("tutorial:check:"); }));
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(p.ui->locate("tutorial:card", x, y));
	const auto note = std::find_if(tree.begin(), tree.end(), [](const lab::a11y::Element &e) { return e.name == "booknote:details"; });
	REQUIRE(note != tree.end());
	CHECK(note->label == "step 1/" + std::to_string(p.tutorial().steps));
	// the focus on the card opens the details, as the pointer over their booknote does
	p.ui->focus("tutorial:card");
	CHECK(reach::locate(*p.ui, "tutorial:card", x, y));
}

TEST_CASE("booknotes: a supply's glass in an open Supplies is seen through as the cabinet's wall, as it was beside the bench (Stage 679)") {
	std::unique_ptr<lab::Ui> ui = opened();
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "booknote:supplies", x, y));
	ui->pointer(x, y, false);
	REQUIRE(reach::locate(*ui, "item:flask", x, y));
	ui->pointer(x, y, false); // (over it: Supplies stays open)
	const auto truth = [&](float px, float py, double rgb[3]) { lab::optics_truth(ui->optics(), static_cast<int>(px), static_cast<int>(py), rgb); };
	double at[3] = {}, wall[3] = {};
	truth(x, y + 20.0f, at); // (low in the flask: through its glass)
	truth(x, 1060.0f, wall); // (the cabinet's foot, where nothing stands)
	CHECK(at[0] + at[1] + at[2] < wall[0] + wall[1] + wall[2]); // (its glass is drawn by the pass, at 1x too: it was not)
	CHECK(at[0] + at[1] + at[2] > 0.6 * (wall[0] + wall[1] + wall[2])); // (and seen through: not dark)
}

TEST_CASE("booknotes: a supply's picture is made where Supplies opens: its glass seen through, as light as the wall beside it, not dark (Stage 679)") {
	std::unique_ptr<lab::Ui> ui = opened();
	ui->capture_pictures();
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "booknote:supplies", x, y));
	ui->pointer(x, y, false);
	ui->frame(1.0 / 60.0);
	REQUIRE(reach::locate(*ui, "item:flask", x, y));
	const lab::DrawList &d = ui->draw();
	const lab::DrawCommand *pic = nullptr;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Image && x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h) {
			pic = &c;
		}
	}
	REQUIRE(pic != nullptr);
	const lab::DrawImage &im = d.images[static_cast<size_t>(pic->first)];
	const auto light = [&](int px, int py) {
		const size_t at = (static_cast<size_t>(py) * static_cast<size_t>(im.w) + static_cast<size_t>(px)) * 3;
		return static_cast<int>(im.rgb[at]) + im.rgb[at + 1] + im.rgb[at + 2];
	};
	const int corner = light(1, im.h - 2); // (the wall, where nothing stands)
	int least = 765;
	for (int py = im.h / 2; py < im.h * 3 / 4; ++py) {
		least = std::min(least, light(im.w / 2, py)); // (down the flask's middle, through its glass)
	}
	int darkest = 765;
	for (int py = 0; py < im.h; ++py) {
		for (int px = 0; px < im.w; ++px) {
			darkest = std::min(darkest, light(px, py));
		}
	}
	CHECK(corner > 400);
	CHECK(darkest < corner - 60); // (the flask is in it: its glass's edges)
	CHECK(least > corner * 6 / 10); // (and seen through, not dark)
}
