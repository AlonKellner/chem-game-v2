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
#include <array>
#include <cstdio>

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

// over a booknote, rested on as a hand rests (Stage 1326: its panel opens then)
void over(lab::Ui &ui, const std::string &name) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(reach::locate(ui, name, x, y), name);
	ui.pointer(x, y, false);
	ui.hand_rests(lab::BOOKNOTE_REST_S);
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
	CHECK(x < 60.0f + 512.0f); // (Stage 779: at the top of the cabinet's card, to its right)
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

// (Stage 1326, GAME_SPEC §13.1; the inbox, 2026-12-25: "a brushed tab should not snap open ... a real person's pointer
// brushes tabs"; main's walks: carbonate_curve, demo, quota, the Supplies opened at a step's start and shut 70 ms after as
// the tutorial's hand crossed its booknote) at a person's pace, frame by frame
TEST_CASE("booknotes: a hand that brushes a booknote on its way, some 70 ms over it, opens no panel at any frame; one that rests there opens it (Stage 1326)") {
	std::unique_ptr<lab::Ui> ui = opened();
	const std::vector<lab::a11y::Element> tree = ui->elements();
	const lab::a11y::Element *note = element(tree, "booknote:supplies");
	REQUIRE(note != nullptr);
	const float x = note->x + note->w / 2.0f;
	const float step = note->h / 4.0f; // (over it four frames of 60 a second: 67 ms)
	int over_frames = 0;
	for (float y = note->y - 3.0f * step; y < note->y + note->h + 3.0f * step; y += step) {
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
		over_frames += y >= note->y && y < note->y + note->h ? 1 : 0;
		INFO("y ", y);
		CHECK_FALSE(seen(*ui, "search:supplies"));
	}
	CHECK(over_frames == 4);
	// rested on: shut until the rest, open from it
	const float y = note->y + note->h / 2.0f;
	ui->pointer(x, y, false);
	double rested = 0.0;
	while (!seen(*ui, "search:supplies") && rested < 1.0) {
		CHECK_FALSE(rested > lab::BOOKNOTE_REST_S + 1.0 / 60.0);
		ui->frame(1.0 / 60.0);
		rested += 1.0 / 60.0;
	}
	CHECK(seen(*ui, "search:supplies"));
	CHECK(rested >= lab::BOOKNOTE_REST_S - 1e-9);
	CHECK(rested <= lab::BOOKNOTE_REST_S + 1.0 / 60.0 + 1e-9);
}

// (Stage 1326, SM1; oxygen_chlorate's steps 4 and 7 on main: the balance covered at once by Storage as the hand went to it)
// what a panel covers of the bench, the pass's own rectangle of it, comes and goes over frames at a person's pace
TEST_CASE("booknotes: a panel opened slides in from its edge over frames, what it covers of the bench with it, and slides back as it shuts (Stage 1326)") {
	std::unique_ptr<lab::Ui> ui = opened();
	const auto right_edge = [&] { // (the seventh of the scene's vectors: Supplies' rectangle on the screen, Stage 61)
		ui->frame(1.0 / 60.0);
		const std::vector<float> &t = ui->optics().table;
		return t[6 * 4 + 2] > 0.0f ? t[6 * 4] + t[6 * 4 + 2] : 0.0f;
	};
	REQUIRE(right_edge() == 0.0f);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("booknote:supplies", x, y));
	ui->pointer(x, y, false);
	std::vector<float> edges;
	for (int k = 0; k < 90 && (edges.size() < 2 || edges.back() != edges[edges.size() - 2] || edges.back() == 0.0f); ++k) {
		edges.push_back(right_edge());
	}
	REQUIRE(seen(*ui, "search:supplies"));
	const float open = edges.back();
	REQUIRE(open > 200.0f);
	size_t moving = 0;
	for (size_t k = 1; k < edges.size(); ++k) {
		INFO("frame ", k, ": ", edges[k - 1], " to ", edges[k]);
		CHECK(edges[k] >= edges[k - 1]);
		CHECK(edges[k] - edges[k - 1] <= 0.2f * open);
		moving += edges[k] > edges[k - 1] ? 1u : 0u;
	}
	CHECK(moving >= 10);
	// shut: the hand gone to the bench, it slides back as it came
	ui->pointer(960.0f, 600.0f, false);
	CHECK_FALSE(seen(*ui, "search:supplies"));
	std::vector<float> back{ open };
	for (int k = 0; k < 90 && back.back() > 0.0f; ++k) {
		back.push_back(right_edge());
	}
	CHECK(back.back() == 0.0f);
	for (size_t k = 1; k < back.size(); ++k) {
		INFO("frame ", k, ": ", back[k - 1], " to ", back[k]);
		CHECK(back[k] <= back[k - 1]);
		CHECK(back[k - 1] - back[k] <= 0.2f * open);
	}
	CHECK(back.size() >= 11);
}

// (Stage 1326, Screen's review) a press means what is drawn: while a panel slides in, where it has not come yet is the bench's
TEST_CASE("booknotes: while a panel slides in, a press where it is not yet drawn is the bench's; where it settles, the panel's (Stage 1326)") {
	float sx = 0.0f, sy = 0.0f;
	{
		std::unique_ptr<lab::Ui> settled = opened();
		REQUIRE(reach::locate(*settled, "search:supplies", sx, sy)); // (where it is once open and settled)
	}
	std::unique_ptr<lab::Ui> ui = opened();
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("booknote:supplies", x, y));
	ui->pointer(x, y, false);
	for (int k = 0; k < 60 && !seen(*ui, "search:supplies"); ++k) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(seen(*ui, "search:supplies"));
	for (int k = 0; k < 6; ++k) { // (0.1 s into its slide of PANEL_SLIDE_S)
		ui->frame(1.0 / 60.0);
	}
	CHECK(ui->name_at(sx, sy) != "search:supplies");
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(ui->name_at(sx, sy) == "search:supplies");
}

// (Stage 1326, Screen's review) the keys are no brush: the focus on a booknote opens its panel at once, where it settles
TEST_CASE("booknotes: the keys' focus on a booknote opens its panel within a frame, no rest, drawn where it settles (Stage 1326)") {
	std::unique_ptr<lab::Ui> ui = opened();
	ui->focus("booknote:supplies");
	ui->frame(1.0 / 60.0);
	CHECK(seen(*ui, "search:supplies"));
	const std::vector<float> &t = ui->optics().table;
	const float edge = t[6 * 4 + 2] > 0.0f ? t[6 * 4] + t[6 * 4 + 2] : 0.0f;
	CHECK(edge > 0.0f);
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const std::vector<float> &u = ui->optics().table;
	CHECK(u[6 * 4] + u[6 * 4 + 2] == doctest::Approx(edge)); // (no slide: the keys' panel where it settles from its first frame)
}

// (Stage 1326, the inbox's control test of the look) a press on a booknote, at a person's pace, opens it at once (pinned:
// no rest, no slide)
TEST_CASE("booknotes: a hand that comes to a booknote and presses it at once, at a person's pace, opens its panel within a frame (Stage 1326)") {
	std::unique_ptr<lab::Ui> ui = opened();
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("booknote:storage", x, y));
	for (int k = 0; k <= 10; ++k) { // (in from the bench, a sixth of a second)
		ui->pointer(x + 400.0f * static_cast<float>(10 - k) / 10.0f, y, false);
		ui->frame(1.0 / 60.0);
	}
	CHECK_FALSE(seen(*ui, "search:storage"));
	ui->pointer(x, y, true);
	ui->frame(1.0 / 60.0);
	ui->pointer(x, y, false);
	ui->frame(1.0 / 60.0);
	CHECK(seen(*ui, "search:storage"));
}

// (Stage 1326, Screen's review; Stage 1248's carry) a thing carried by a drag to a booknote and let go there before its rest
// goes where it goes let go there after it
TEST_CASE("booknotes: a beaker dragged onto the Storage booknote and let go at once ends as it does let go there after a rest (Stage 1326)") {
	const auto dropped = [](int frames_on_note) {
		std::unique_ptr<lab::Ui> ui = opened();
		float bx = 0.0f, by = 0.0f, nx = 0.0f, ny = 0.0f;
		REQUIRE(reach::locate(*ui, "item:beaker", bx, by));
		ui->pointer(bx, by, false);
		ui->pointer(bx, by, true);
		ui->frame(1.0 / 60.0);
		REQUIRE(ui->locate("booknote:storage", nx, ny));
		for (int k = 1; k <= 20; ++k) {
			const float f = static_cast<float>(k) / 20.0f;
			ui->pointer(bx + (nx - bx) * f, by + (ny - by) * f, true);
			ui->frame(1.0 / 60.0);
		}
		for (int k = 0; k < frames_on_note; ++k) {
			ui->frame(1.0 / 60.0);
		}
		ui->pointer(nx, ny, false);
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 60.0);
		}
		std::string bench; // (what a copy taken out is named is the lab's: the bench whole)
		for (const lab::ItemView &v : ui->lab().view().items) {
			bench += v.id + " " + v.place + " " + std::to_string(v.col) + "," + std::to_string(v.row) + "\n";
		}
		return bench;
	};
	const std::string quick = dropped(2), rested = dropped(24);
	CHECK(!quick.empty());
	CHECK(quick == rested);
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
	for (int k = 0; k < 20; ++k) { // (Stage 1907: taken from Supplies it grows to its size over 0.15 s, and is set down)
		ui->frame(1.0 / 60.0);
	}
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
	CHECK(seen(*ui, "valve:burner@0")); // (Stage 1028) the right button's details held open while the pointer has not been in them
	ui->pointer(960.0f, 200.0f, true); // a press elsewhere shuts them
	ui->pointer(960.0f, 200.0f, false);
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

// (Stage 779, the mockup; inbox q335 b) a supply vessel in an open Supplies is a tile the screen paints, not glass the pass
// draws: no body of it in the scene, with no picture made (Stage 679's glass drawn by the pass there replaced)
TEST_CASE("booknotes: a supply vessel in an open Supplies is a painted tile, no body in the optics' scene (Stage 779)") {
	std::unique_ptr<lab::Ui> ui = opened();
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "booknote:supplies", x, y));
	ui->pointer(x, y, false);
	REQUIRE(reach::locate(*ui, "item:flask", x, y));
	ui->pointer(x, y, false); // (over it: Supplies stays open)
	ui->frame(1.0 / 60.0);
	const lab::OpticsScene &scene = ui->optics();
	CHECK(lab::optics_body(scene, "supply:flask") < 0);
	CHECK(lab::optics_body(scene, "supply:acid") < 0);
}

// (Stage 779, the mockup; inbox q335 b) Supplies' tiles are light cards with simple icons: a vessel a tube, its contents
// in their own colour as the optics give them (not a hand-picked colour), an empty one the tube alone; no picture of it
TEST_CASE("booknotes: a supply vessel's tile is a light card with a tube in its contents' own colour as the optics give it, an empty one's the tube alone (Stage 779)") {
	std::unique_ptr<lab::Ui> ui = opened();
	float x = 0.0f, y = 0.0f; // (no picture made: a vessel's tile needs none)
	REQUIRE(reach::locate(*ui, "booknote:supplies", x, y));
	ui->pointer(x, y, false);
	ui->frame(1.0 / 60.0);
	// the fills painted in a tile about where the name is, and whether a picture is
	const auto tile = [&](const std::string &name, std::vector<uint32_t> &fills, bool &picture) {
		fills.clear();
		picture = false;
		if (!reach::locate(*ui, name, x, y)) {
			lab::scroll_to(*ui, name); // (lower in Supplies: scrolled to)
			ui->frame(1.0 / 60.0);
		}
		REQUIRE_MESSAGE(reach::locate(*ui, name, x, y), name);
		const lab::DrawList &d = ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			const bool in = x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h;
			picture = picture || (c.type == lab::DrawCommand::Image && in);
			if (c.type == lab::DrawCommand::Rect && c.w < 40.0f && c.x >= x - 60.0f && c.x + c.w <= x + 60.0f && c.y >= y - 60.0f && c.y + c.h <= y + 60.0f) {
				fills.push_back(c.color); // (the tube's contents: a card narrower than the tile, within it)
			}
		}
	};
	const auto rgb = [](uint32_t c) { return std::array<int, 3>{ static_cast<int>(c >> 24), static_cast<int>((c >> 16) & 0xffu), static_cast<int>((c >> 8) & 0xffu) }; };
	std::vector<uint32_t> fills;
	bool picture = true;
	tile("item:flask", fills, picture);
	CHECK_FALSE(picture);
	CHECK(fills.empty()); // (empty: the tube alone)
	tile("item:bromothymol", fills, picture);
	CHECK_FALSE(picture);
	REQUIRE(fills.size() == 1u);
	const auto dyed = rgb(fills[0]);
	CHECK(std::max({ dyed[0], dyed[1], dyed[2] }) - std::min({ dyed[0], dyed[1], dyed[2] }) > 60); // (an indicator: coloured, as the optics give it)
	tile("item:jar", fills, picture);
	REQUIRE(fills.size() == 1u);
	const auto green = rgb(fills[0]);
	CHECK(green[1] > green[0]); // (malachite, green)
	CHECK(green[1] > green[2]);
	tile("item:acid", fills, picture);
	REQUIRE(fills.size() == 1u);
	const auto clear = rgb(fills[0]);
	CHECK(clear[0] + clear[1] + clear[2] > 3 * 200); // (a colourless acid: as light as water)
}

namespace {

// (Stage 679) the white of the focus outline the screen draws: each rectangle of it, and its opacity
struct Whites {
	std::vector<std::array<float, 4>> rects;
	int alpha = 0;
	bool covers(float x, float y) const {
		return std::any_of(rects.begin(), rects.end(), [&](const auto &r) { return x >= r[0] && x < r[0] + r[2] && y >= r[1] && y < r[1] + r[3]; });
	}
};

Whites whites_of(lab::Ui &ui) {
	Whites out;
	// (Stage 779, inbox request 587) a card's bar is the pour's, its marks and lines white: not the outline's (where the
	// draw just made put it)
	const lab::DrawList &d = ui.draw();
	std::vector<std::array<float, 4>> bars, lines;
	for (const lab::ItemView &v : ui.lab().view().items) {
		float bx = 0.0f, foot = 0.0f, top = 0.0f;
		if (ui.locate("card-bar:" + v.id + "@0", bx, foot) && ui.locate("card-bar:" + v.id + "@1", bx, top)) {
			bars.push_back({ bx - 22.0f, top - 6.0f, 44.0f, foot - top + 12.0f });
			lines.push_back({ bx + 23.0f, top - 6.0f, 26.0f, foot - top + 12.0f }); // (Stage 1665: the layers' column's own lines, 26 px wide, 36 px on; each is 1 px tall, see below)
		}
	}
	// (Stage 1875) a booknote's tab is white in look B: what lies wholly in one is the tab's own, not the outline's
	for (const lab::a11y::Element &e : ui.elements()) {
		if (e.name.rfind("booknote:", 0) == 0) {
			bars.push_back({ e.x - 0.5f, e.y - 0.5f, e.w + 1.0f, e.h + 1.0f });
		}
	}
	bars.push_back({ 1060.0f, 0.0f, 850.0f, 66.0f }); // (Stage 1918) and the cards of the air's and the person's bars, over the bench's top
	for (size_t k = static_cast<size_t>(d.above); k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		const bool on_bar = std::any_of(bars.begin(), bars.end(), [&](const auto &b) { return c.x >= b[0] && c.x + c.w <= b[0] + b[2] && c.y >= b[1] && c.y + c.h <= b[1] + b[3]; });
		const bool on_line = c.h <= 1.01f && std::any_of(lines.begin(), lines.end(), [&](const auto &b) { return std::fabs(c.x - b[0]) < 0.01f && std::fabs(c.w - b[2]) < 0.01f && c.y >= b[1] && c.y + c.h <= b[1] + b[3]; });
		if (c.type == lab::DrawCommand::Rect && (c.color >> 8) == 0xffffffu && c.w <= 1920.0f && !on_bar && !on_line) {
			out.rects.push_back({ c.x, c.y, c.w, c.h });
			out.alpha = std::max(out.alpha, static_cast<int>(c.color & 0xffu));
		}
	}
	return out;
}

} // namespace

TEST_CASE("booknotes: what is chosen is outlined in white by its own shape, not its box, with what is on it; the outline fades in and out (Stage 679)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	CHECK(whites_of(*ui).rects.empty());
	const lab::OpticsScene &scene = ui->optics();
	const int body = lab::optics_body(scene, "flask");
	REQUIRE(body >= 0);
	namespace L = lab::optics_layout;
	const float *fr = &scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::RECT) * 4];
	const float fx = fr[0], fy = fr[1], fw = fr[2], fh = fr[3];
	float x = 0, y = 0;
	REQUIRE(reach::locate(*ui, "item:flask", x, y));
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(x, y, true, lab::Ui::ModShift); // (added to the choice, not taken up: Stage 27)
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(1450.0f, 32.0f, false);
	ui->frame(1.0 / 60.0); // (its first frame: none yet)
	ui->frame(1.0 / 60.0);
	const Whites first = whites_of(*ui);
	REQUIRE(!first.rects.empty());
	CHECK(first.alpha < 255); // (it comes over a few frames, not in one)
	for (int k = 0; k < 20; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const Whites full = whites_of(*ui);
	CHECK(full.alpha == 255);
	// a conical flask is widest at its foot and narrow at its neck: beside its foot the outline, near its box's sides; at
	// its box's top corners, beside its neck, none (a box's outline would pass there)
	const auto beside = [&](float from, float step, float y) { // (white within 24 px of a side, going in)
		for (int k = 0; k < 24; ++k) {
			if (full.covers(from + step * static_cast<float>(k), y)) {
				return true;
			}
		}
		return false;
	};
	CHECK(beside(fx - 8.0f, 1.0f, fy + 0.85f * fh));
	CHECK(beside(fx + fw + 8.0f, -1.0f, fy + 0.85f * fh));
	CHECK(!full.covers(fx - 4.0f, fy + 2.0f));
	CHECK(!full.covers(fx + fw + 4.0f, fy + 2.0f));
	CHECK(!full.covers(fx + 0.5f * fw, fy + 0.5f * fh)); // (nothing over the glass itself)
	CHECK(full.covers(fx + 0.5f * fw, fy - 4.0f)); // (over its mouth)
	// taken out of the choice: it fades out as it faded in
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(x, y, true, lab::Ui::ModShift);
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(1450.0f, 32.0f, false);
	ui->frame(1.0 / 60.0);
	ui->frame(1.0 / 60.0);
	const Whites going = whites_of(*ui);
	MESSAGE("the outline: " << full.rects.size() << " rectangles; let go, " << going.rects.size() << " at " << going.alpha);
	CHECK(!going.rects.empty());
	CHECK(going.alpha < 255);
	for (int k = 0; k < 20; ++k) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(whites_of(*ui).rects.empty());
	// the balloon put on its mouth (the tutorial's second step, by hand): chosen, the flask's outline goes round it too
	std::string missed;
	REQUIRE_MESSAGE(lab::drag(*ui, "item:balloon", "item:flask", missed), missed);
	for (int k = 0; k < 30; ++k) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE(reach::locate(*ui, "item:flask", x, y));
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(x, y, true, lab::Ui::ModShift);
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(1450.0f, 32.0f, false);
	for (int k = 0; k < 20; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const lab::OpticsScene &with = ui->optics();
	const int balloon = lab::optics_body(with, "balloon");
	REQUIRE(balloon >= 0);
	const float *br = &with.table[static_cast<size_t>(L::HEADER_VECS + balloon * L::BODY_VECS + L::RECT) * 4];
	const Whites both = whites_of(*ui);
	CHECK(both.covers(br[0] + 0.5f * br[2], br[1] - 4.0f)); // (over the balloon's top)
	CHECK(!both.covers(br[0] + 0.5f * br[2], br[1] + 0.5f * br[3])); // (not across it)
}

// (Stage 779, inbox request 583) the focus card tells its own vessel: the demo's beaker with the acid poured into it reads
// the acid's pH, so its card names what makes it acid (its ions), not only the water and the air over it: a card too short
// for every line puts the liquid's and the solids' before the gases' and says how many more the details hold
TEST_CASE("booknotes: the focus card's readings are its own vessel's, told at its level; the pointer on its liquid tells what is in it, never the air over it (Stage 779)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	ui->whole_view();
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "acid", "to": "beaker", "ml": 150})", why), why);
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 60.0);
	}
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(x, y, true, lab::Ui::ModShift);
	ui->pointer(x, y, false, lab::Ui::ModShift);
	ui->pointer(x, y, false); // (the card is the hovered vessel's: the pointer rests on it, Stage 1749)
	for (int k = 0; k < 33; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const auto card_now = [&]() {
		const lab::DrawList &d = ui->draw();
		std::string all;
		bool in = false;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text) {
				continue;
			}
			const std::string t(&d.text[static_cast<size_t>(c.first)]);
			in = in || t == "beaker"; // (the card's first line: its vessel's name)
			if (in) {
				all += t + " | ";
			}
		}
		return all;
	};
	const std::string all = card_now();
	REQUIRE(!all.empty());
	MESSAGE(all);
	// its readings: the beaker's own (the acid's pH, which pure water's 7 is not)
	const lab::LabView view = ui->lab().view();
	const lab::ItemView *beaker = nullptr;
	for (const lab::ItemView &v : view.items) {
		beaker = v.id == "beaker" ? &v : beaker;
	}
	REQUIRE(beaker != nullptr);
	REQUIRE(beaker->ph.has_value());
	CHECK(*beaker->ph < 2.0);
	char ph[32];
	std::snprintf(ph, sizeof ph, "pH %.2f", *beaker->ph);
	CHECK(all.find(ph) != std::string::npos);
	// (the user: "details by level") at its own level: its liquid whole and its mass, no species
	CHECK(all.find("liquid 15") != std::string::npos);
	CHECK(all.find("mass ") != std::string::npos);
	CHECK(all.find("(aq)") == std::string::npos);
	// the pointer on its liquid (low in it): what is in that liquid, the acid's ions with it, and nothing of the air's
	ui->pointer(x, y + 30.0f, false);
	for (int k = 0; k < 15; ++k) { // (a quarter second's rest: a card follows the pointer once it rests, Stage 779's hover intent)
		ui->frame(1.0 / 60.0);
	}
	const std::string liquid = card_now();
	MESSAGE(liquid);
	CHECK(liquid.find("its liquid") != std::string::npos);
	CHECK(liquid.find("(aq)") != std::string::npos);
	CHECK(liquid.find("(g)  ") == std::string::npos);
	// over the beaker's top, over the liquid: its level again
	{ // (Stage 1749: the card is the hovered vessel's: out of the glass first, so the card goes, then back on the glass above the liquid)
		float top = y;
		for (const lab::a11y::Element &e : ui->elements()) {
			top = e.name == "item:beaker" ? e.y + 4.0f : top;
		}
		ui->pointer(960.0f, 200.0f, false);
		for (int k = 0; k < 40; ++k) {
			ui->frame(1.0 / 60.0);
		}
		REQUIRE(card_now().empty());
		ui->pointer(x, top, false);
		for (int k = 0; k < 33; ++k) {
			ui->frame(1.0 / 60.0);
		}
	}
	REQUIRE(!card_now().empty()); // (a card is drawn, over the liquid: it is the level's)
	CHECK(card_now().find("liquid 15") != std::string::npos);
	CHECK(card_now().find("(aq)") == std::string::npos);
}

// (Stage 779, inbox request 587, the user: "I can't control burners at all") a burner chosen: its card's knobs are pressed
// and turned as a person turns them, the pointer carried round the knob's centre, its value following the pointer's angle
TEST_CASE("booknotes: a burner chosen is turned by its card's knobs: pressed, the pointer carried round the knob's centre, gas and air follow it (Stage 779)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	{ // (chosen, not taken up: Stage 27)
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "item:burner", x, y));
		ui->pointer(x, y, false, lab::Ui::ModShift);
		ui->pointer(x, y, true, lab::Ui::ModShift);
		ui->pointer(x, y, false, lab::Ui::ModShift);
		ui->pointer(x, y, false); // (the card's knobs are the hovered vessel's: the pointer rests on it, Stage 1749)
	}
	for (int k = 0; k < 33; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const auto burner = [&]() {
		const lab::LabView view = ui->lab().view();
		for (const lab::ItemView &v : view.items) {
			if (v.id == "burner") {
				return v;
			}
		}
		FAIL("no burner");
		return lab::ItemView{};
	};
	const auto turn = [&](const std::string &knob, double to) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(ui->locate(knob + "@0", x, y), knob);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
		ui->pointer(x, y, true);
		ui->frame(1.0 / 60.0);
		// round the ring a little a frame, as a hand goes, to its share
		for (int k = 1; k <= 30; ++k) {
			REQUIRE(ui->locate(knob + "@" + std::to_string(to * k / 30.0), x, y));
			ui->pointer(x, y, true);
			ui->frame(1.0 / 60.0);
		}
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	};
	CHECK(burner().valve == doctest::Approx(0.0));
	turn("knob:gas:burner", 0.75);
	CHECK(burner().valve == doctest::Approx(0.75).epsilon(0.02));
	if (burner().gas) {
		turn("knob:air:burner", 0.4);
		CHECK(burner().air == doctest::Approx(0.4).epsilon(0.03));
	}
	// pressed a little past its centre's other side (in the gap under it, nearer none): shut
	turn("knob:gas:burner", 0.0);
	CHECK(burner().valve == doctest::Approx(0.0).epsilon(0.02));
}

// (Stage 1749, review of e8519e662) a burner's card brought up by the keys: a knob on it, pressed at once, is found though the pointer
// has not rested 0.2 s there
TEST_CASE("booknotes: a burner's card brought up by the keys has its knob pressed at once, before the hover's wait (Stage 1749)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	ui->focus("item:burner");
	for (int k = 0; k < 20; ++k) {
		ui->frame(1.0 / 60.0);
	}
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("knob:gas:burner@0", x, y));
	ui->pointer(x, y, false);
	ui->pointer(x, y, true); // (no frame between: a person's press as the pointer arrives)
	for (int k = 1; k <= 30; ++k) {
		REQUIRE(ui->locate("knob:gas:burner@" + std::to_string(0.75 * k / 30.0), x, y));
		ui->pointer(x, y, true);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(x, y, false);
	ui->frame(1.0 / 60.0);
	double valve = 0.0;
	for (const lab::ItemView &v : ui->lab().view().items) {
		if (v.id == "burner") {
			valve = v.valve;
		}
	}
	CHECK_MESSAGE(valve > 0.5, "the knob on a card the keys brought up was not turned (valve " << valve << ")");
}

// (Stage 779, inbox request 587, the user: "hovering an element opens its HUD even when it is not in focus") the pointer
// over a vessel, nothing chosen: its card is drawn; carried onto the card it stays; away from both, it goes. A burner
// hovered shows its knobs' card, and they turn from there with nothing chosen
TEST_CASE("booknotes: the pointer over a thing shows its card with nothing chosen, kept while over the card, gone away from both; a hovered burner's knobs turn (Stage 779)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/demo.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	ui->whole_view();
	const auto texts = [&]() {
		const lab::DrawList &d = ui->draw();
		std::vector<std::string> out;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				out.emplace_back(&d.text[static_cast<size_t>(c.first)]);
			}
		}
		return out;
	};
	const auto card_of = [&](const std::string &name) { // (its card's name line, then a reading in degrees)
		const std::vector<std::string> t = texts();
		for (size_t k = 0; k + 1 < t.size(); ++k) {
			if (t[k] == name && t[k + 1].find(" C") != std::string::npos) {
				return true;
			}
		}
		return false;
	};
	away(*ui);
	for (int k = 0; k < 3; ++k) {
		ui->frame(1.0 / 60.0);
	}
	CHECK_FALSE(card_of("beaker"));
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	for (int k = 0; k <= 20; ++k) { // (the pointer brought over it, as a hand does: no press)
		ui->pointer(960.0f + (x - 960.0f) * static_cast<float>(k) / 20.0f, 200.0f + (y - 200.0f) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	for (int k = 0; k < 33; ++k) { // (a rest past the card's half second: a card follows the pointer once it rests, Stage 779's hover intent)
		ui->frame(1.0 / 60.0);
	}
	CHECK(card_of("beaker"));
	{ // (the user: the card's bar is the pour's, its features too: its print's capacity noted on it, as a pour's bar notes it)
		const std::vector<std::string> t = texts();
		CHECK(std::find(t.begin(), t.end(), "max 250 mL") != t.end());
	}
	away(*ui);
	for (int k = 0; k < 15; ++k) { // (a quarter second's rest: a card follows the pointer once it rests, Stage 779's hover intent)
		ui->frame(1.0 / 60.0);
	}
	CHECK_FALSE(card_of("beaker"));
	// a burner hovered, nothing chosen: its knobs' card, and its gas turned from it
	REQUIRE(reach::locate(*ui, "item:burner", x, y));
	ui->pointer(x, y, false);
	for (int k = 0; k < 33; ++k) { // (a rest past the card's half second: a card follows the pointer once it rests, Stage 779's hover intent)
		ui->frame(1.0 / 60.0);
	}
	float kx = 0.0f, ky = 0.0f;
	REQUIRE_MESSAGE(ui->locate("knob:gas:burner@0", kx, ky), "the hovered burner's card");
	for (int k = 0; k <= 12; ++k) { // (across to the knob: the card stays while the pointer goes over to it)
		ui->pointer(x + (kx - x) * static_cast<float>(k) / 12.0f, y + (ky - y) * static_cast<float>(k) / 12.0f, false);
		ui->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(ui->locate("knob:gas:burner@0", kx, ky), "kept while the pointer is on its card");
	ui->pointer(kx, ky, true);
	ui->frame(1.0 / 60.0);
	for (int k = 1; k <= 20; ++k) {
		REQUIRE(ui->locate("knob:gas:burner@" + std::to_string(0.5 * k / 20.0), kx, ky));
		ui->pointer(kx, ky, true);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(kx, ky, false);
	ui->frame(1.0 / 60.0);
	const lab::LabView view = ui->lab().view();
	for (const lab::ItemView &v : view.items) {
		if (v.id == "burner") {
			CHECK(v.valve == doctest::Approx(0.5).epsilon(0.03));
		}
	}
}

// (Stage 779, inbox request 587, the user: "details by level") oil over water, the beaker chosen: its card tells the two
// layers whole; the pointer carried down its card's bar, a person's pace, tells the top layer's own (the oil's), then the
// bottom's (the water's), each its own species and no other's
TEST_CASE("booknotes: the pointer down a card's bar tells each layer's own, top then bottom, and the card at its level off them (Stage 779)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/oil_and_water.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_card_facts(true); // (Stage 1773: the older card's rows, which this reads; the player's default is the bar alone)
	ui->whole_view();
	REQUIRE_MESSAGE(ui->lab().command(R"({"do":"pour","from":"oil","to":"blue","ml":30})", why), why);
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const lab::LabView view = ui->lab().view();
	const lab::ItemView *blue = nullptr;
	for (const lab::ItemView &v : view.items) {
		blue = v.id == "blue" ? &v : blue;
	}
	REQUIRE(blue != nullptr);
	REQUIRE(blue->layers.size() == 2);
	{ // (chosen, not taken up: Stage 27)
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "item:blue", x, y));
		ui->pointer(x, y, false, lab::Ui::ModShift);
		ui->pointer(x, y, true, lab::Ui::ModShift);
		ui->pointer(x, y, false, lab::Ui::ModShift);
		ui->pointer(x, y, false); // (the card is the hovered vessel's, Stage 1749)
	}
	for (int k = 0; k < 33; ++k) { // (a rest past the card's half second: a card follows the pointer once it rests, Stage 779's hover intent)
		ui->frame(1.0 / 60.0);
	}
	const auto card_now = [&]() {
		const lab::DrawList &d = ui->draw();
		std::string all;
		bool in = false;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text) {
				const std::string t(&d.text[static_cast<size_t>(c.first)]);
				in = in || t == "blue";
				all += in ? t + " | " : std::string();
			}
		}
		return all;
	};
	const std::string whole = card_now();
	MESSAGE(whole);
	CHECK(whole.find("in 2 layers") != std::string::npos);
	std::vector<std::string> said;
	for (int k = 0; k <= 30; ++k) { // (down the card's bar from its top to its foot, a person's pace)
		float x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate("card-bar:blue@" + std::to_string(1.0 - k / 30.0), x, y));
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
		said.push_back(card_now());
	}
	const auto any = [&](const std::string &what) {
		return std::any_of(said.begin(), said.end(), [&](const std::string &s) { return s.find(what) != std::string::npos; });
	};
	CHECK(any("layer 1 of 2, the top"));
	CHECK(any("layer 2 of 2, the bottom"));
	for (const std::string &s : said) {
		// each layer's own, by mass: the bottom's first the water, the top's the oil (a trace of water dissolved in it after)
		const size_t water = s.find("H2O(l)"), oil = s.find("C12H26(l)");
		if (s.find("layer 2 of 2") != std::string::npos) {
			CHECK_MESSAGE((water != std::string::npos && (oil == std::string::npos || water < oil)), s);
		}
		if (s.find("layer 1 of 2") != std::string::npos) {
			CHECK_MESSAGE((oil != std::string::npos && (water == std::string::npos || oil < water)), s);
		}
	}
	{ // (the card is the hovered vessel's: the pointer back on it, Stage 1749)
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "item:blue", x, y));
		for (const lab::a11y::Element &e : ui->elements()) {
			y = e.name == "item:blue" ? e.y + 4.0f : y; // (the glass above the liquid)
		}
		away(*ui); // (the pointer leaves: the card goes, and with it the layer last pointed at)
		for (int k = 0; k < 40; ++k) {
			ui->frame(1.0 / 60.0);
		}
		REQUIRE(card_now().empty());
		ui->pointer(x, y, false); // (the card is the hovered vessel's, back at its whole level, Stage 1749)
	}
	for (int k = 0; k < 33; ++k) { // (a rest past the card's half second: a card follows the pointer once it rests, Stage 779's hover intent)
		ui->frame(1.0 / 60.0);
	}
	CHECK(card_now().find("in 2 layers") != std::string::npos);
}

// (Stage 1345, found by Stage 773's yield) a text player's steps, nothing painted between them: a burner's card painted
// once and gone since, lying over the balance, took the hover of a vessel carried there, and the burner's card, shown
// again at the drop, took the click on the balance at its gas knob
TEST_CASE("booknotes: a card gone since the last paint takes no hover: a dish carried onto the balance where a burner's card was painted is set down, and the click there is the balance's (Stage 1345)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/yield.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
		}
	};
	float px = 960.0f, py = 200.0f;
	const auto move = [&](float x, float y) { // (a person's pace: a third of a second across, no press)
		for (int k = 1; k <= 20; ++k) {
			const float f = static_cast<float>(k) / 20.0f;
			ui->pointer(px + (x - px) * f, py + (y - py) * f, false);
			frames(1);
		}
		px = x;
		py = y;
	};
	const auto click = [&]() {
		ui->pointer(px, py, true);
		frames(1);
		ui->pointer(px, py, false);
		frames(1);
	};
	const auto at = [&](const std::string &name) {
		float x = 0.0f, y = 0.0f;
		REQUIRE_MESSAGE(ui->locate(name, x, y), name);
		move(x, y);
	};
	// the beaker where the lesson heats it, the burner under it
	at("item:beaker");
	click();
	at("square:23,27");
	click();
	REQUIRE_MESSAGE(ui->lab().command(R"({"do":"heat","burner":"burner","vessel":"beaker"})", why), why);
	frames(30);
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:scale", bx, by));
	// the burner hovered and its card painted, the only paint; then left for the room's top
	at("item:burner");
	frames(30);
	ui->draw();
	{
		bool over = false;
		for (const lab::a11y::Element &e : ui->elements()) {
			over = over || (e.name == "card:burner" && bx >= e.x && bx <= e.x + e.w && by >= e.y && by <= e.y + e.h);
		}
		REQUIRE_MESSAGE(over, "the scene: the burner's card lies over the balance");
	}
	move(960.0f, 200.0f);
	frames(30);
	// the dish carried to the balance, and held there
	at("item:dish");
	click();
	move(bx, by);
	frames(30);
	CHECK(ui->name_at(bx, by, "item:dish") == "item:scale"); // (held over it, what is there is the balance's)
	click(); // set down
	frames(90);
	float kx = 0.0f, ky = 0.0f;
	CHECK_FALSE(ui->locate("knob:gas:burner@0", kx, ky)); // (the burner is not what the pointer is with)
	const auto burner_valve = [&]() {
		double valve = -1.0;
		for (const lab::ItemView &v : ui->lab().view().items) {
			valve = v.id == "burner" ? v.valve : valve;
		}
		return valve;
	};
	click(); // the balance, clicked: taken in hand, as any item
	CHECK(ui->locate("held:scale", kx, ky));
	CHECK(burner_valve() == 0.0);
}
