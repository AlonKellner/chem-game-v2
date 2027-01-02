// The screen (GAME_SPEC §13): a pointer in, lab commands and a draw list out.
// The demo is played here with nothing but the pointer.
#include "lab/contents.hpp"
#include "lab/glassware.hpp"
#include "lab/conditions.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "pupil.hpp"
#include "lab/ui.hpp"
#include "lab/bar_monotone.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using lab::ItemView;
using lab::LabView;

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

struct Player {
	std::unique_ptr<lab::Ui> ui;

	Player() {
		std::string why;
		ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
	}
	explicit Player(const std::string &bench) { // (Stage 1170) a bench of the test's own
		std::string why;
		ui = lab::Ui::open(bench, why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->whole_view();
	}

	void at(const std::string &what, float &x, float &y) {
		if (!ui->locate(what, x, y)) {
			lab::scroll_to(*ui, what); // (Stage 241) the cabinet's, in another tab or scrolled away: found as a hand finds it
		}
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), "not on the screen: " << what);
	}
	// (Stage 679) whether it is on the screen as a hand finds it: behind a booknote, or under an open panel, reached
	bool seen(const std::string &what, float &x, float &y) {
		if (!ui->locate(what, x, y)) {
			lab::scroll_to(*ui, what);
		}
		return ui->locate(what, x, y);
	}
	void click(const std::string &what) {
		float x = 0, y = 0;
		if ((what.rfind("valve:", 0) == 0 || what.rfind("stir:", 0) == 0) && !ui->locate(what, x, y)) {
			// an item's controls are shown for the item chosen (Stage 22): it is chosen first
			const std::string item = what.substr(what.find(':') + 1);
			click("item:" + item.substr(0, item.find('@')));
		}
		at(what, x, y);
		const int mods = what.rfind("item:", 0) == 0 ? lab::Ui::ModRight : 0; // an item is chosen by the right button (Stage 27)
		ui->pointer(x, y, false, mods);
		ui->pointer(x, y, true, mods);
		ui->pointer(x, y, false, mods);
	}
	// a supply none of whose copies is out (Stage 61: what the cabinet held, until a copy is taken out of Supplies)
	bool supplied(const std::string &id) {
		const LabView view = ui->lab().view();
		bool found = false;
		for (const ItemView &s : view.supplies) {
			found = found || s.id == id;
		}
		for (const ItemView &v : view.items) {
			found = found && !(v.id == id && v.place != "retired");
		}
		return found;
	}
	// what a drag names: an item is carried, a click to pick it up and a click to put it down (Stage 27), a vessel
	// onto a vessel with the right button (the menu: what to pour or tip); from a port, the drawer or a slider, a drag
	void drag(const std::string &what, const std::string &to) {
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		at(what, x0, y0);
		if (what.rfind("item:", 0) == 0) {
			ui->pointer(x0, y0, false);
			ui->pointer(x0, y0, true);
			ui->pointer(x0, y0, false);
			at(to, x1, y1);
			const int mods = carried_onto_vessel(what.substr(5), to) ? lab::Ui::ModRight : 0;
			ui->pointer(x1, y1, false, mods);
			ui->pointer(x1, y1, true, mods);
			ui->pointer(x1, y1, false, mods);
			return;
		}
		at(to, x1, y1);
		ui->pointer(x0, y0, false);
		ui->pointer(x0, y0, true);
		bool by_note = false; // (Stage 679) where it goes, behind a booknote: over the booknote with it, then there
		for (const char *note : { "booknote:supplies", "booknote:storage", "booknote:details" }) {
			if (float bx = 0, by = 0; !ui->locate(to, x1, y1) && ui->locate(note, bx, by)) {
				ui->pointer(bx, by, true);
				by_note = true;
			}
		}
		REQUIRE_MESSAGE(reach::locate(*ui, to, x1, y1), "not on the screen: " << to);
		if (!by_note) {
			ui->pointer((x0 + x1) / 2, (y0 + y1) / 2, true);
		}
		ui->pointer(x1, y1, true);
		ui->pointer(x1, y1, false);
	}
	bool carried_onto_vessel(const std::string &id, const std::string &to) {
		if (to.rfind("item:", 0) != 0) {
			return false;
		}
		const lab::LabView v = ui->lab().view();
		const lab::ItemView *a = nullptr, *b = nullptr;
		for (const lab::ItemView &x : v.supplies) { // (Stage 61: a supply carried is a copy of it)
			a = x.id == id ? &x : a;
		}
		for (const lab::ItemView &x : v.items) {
			a = x.id == id ? &x : a;
			b = x.id == to.substr(5) ? &x : b;
		}
		return a != nullptr && b != nullptr && lab::pours_into(*a, *b); // (Stage 691: the screen's own rule)
	}
	// a click with keys held (lab::Ui::Mod)
	void click_with(const std::string &what, int mods) {
		float x = 0, y = 0;
		at(what, x, y);
		ui->pointer(x, y, false, mods);
		ui->pointer(x, y, true, mods);
		ui->pointer(x, y, false, mods);
	}
	// the pointer pressed at one point and moved to another as a hand does, a frame at a time
	void sweep(float x0, float y0, float x1, float y1) {
		ui->pointer(x0, y0, false);
		ui->pointer(x0, y0, true);
		for (int i = 1; i <= 20; ++i) {
			const float t = static_cast<float>(i) / 20.0f;
			ui->pointer(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, true);
			ui->frame(1.0 / 60.0);
		}
		ui->pointer(x1, y1, false);
	}
	ItemView item(const std::string &id) {
		const LabView view = ui->lab().view();
		for (const ItemView &v : view.items) {
			if (v.id == id) {
				return v;
			}
		}
		FAIL("no item " << id);
		return ItemView{};
	}
	double grams(const std::string &id, const std::string &species) {
		return lab::grams(item(id), species); // (Stage 63: a retired salt as its ions make it)
	}
	// frames of 1/60 s at the speed chosen, until `done` (a player watching)
	template <typename Done>
	void watch(Done done, double timeout_seconds) {
		const double frames = timeout_seconds * 60.0 / ui->speed();
		for (int frame = 0; !done(); ++frame) {
			REQUIRE_MESSAGE(frame < frames, "the player waited too long");
			ui->frame(1.0 / 60.0);
			REQUIRE_MESSAGE(!ui->lab().failed(), ui->message());
		}
	}
	void wait(double seconds) {
		const int frames = static_cast<int>(seconds * 60.0 / ui->speed() + 0.5);
		for (int frame = 0; frame < frames; ++frame) {
			ui->frame(1.0 / 60.0);
		}
		REQUIRE_MESSAGE(!ui->lab().failed(), ui->message());
	}
};

// every index of the draw list is inside it
void well_formed(const lab::DrawList &list) {
	REQUIRE(list.commands.size() > 20);
	for (const lab::DrawCommand &c : list.commands) {
		REQUIRE(c.type >= lab::DrawCommand::Rect);
		REQUIRE(c.type <= lab::DrawCommand::Text);
		if (c.type == lab::DrawCommand::Polygon) {
			REQUIRE(c.first >= 0);
			REQUIRE(c.count >= 3);
			REQUIRE(static_cast<size_t>(2 * (c.first + c.count)) <= list.points.size());
		}
		if (c.type == lab::DrawCommand::Text) {
			REQUIRE(c.first >= 0);
			REQUIRE(static_cast<size_t>(c.first + c.count) < list.text.size());
			REQUIRE(list.text[static_cast<size_t>(c.first + c.count)] == '\0');
		}
	}
}

} // namespace

TEST_CASE("ui: equipment is dragged from the cabinet onto the bench, along it, and back (Stage 9)") {
	Player p;
	CHECK(p.supplied("flask")); // (Stage 61: the cabinet is Supplies; dropped, a copy of it lands)
	p.drag("item:flask", "square:25,27"); // its body lands under the pointer: a 3 x 7 footprint
	CHECK(p.item("flask").place == "bench");
	CHECK(p.item("flask").col == 24);
	CHECK(p.item("flask").row == 23);
	CHECK(p.item("flask").w == 3);
	CHECK(p.item("flask").h == 7);
	p.drag("item:flask", "square:33,19"); // held by its body's square, (1, 3) of its footprint (Stage 265: (1, 4) before the floor's plate raised it by 3 px)
	CHECK(p.item("flask").col == 32);
	CHECK(p.item("flask").row == 16);
	p.drag("item:beaker", "square:31,16"); // a footprint over the flask's
	CHECK(p.supplied("beaker")); // (Stage 61: refused, no copy is taken out)
	CHECK(p.ui->message().find("stands there") != std::string::npos);
	p.drag("item:beaker", "item:flask"); // onto the flask itself, the right button: the menu, with nothing to pour
	CHECK_FALSE(p.supplied("beaker")); // (Stage 61: a supply pressed is its copy in hand, over the flask; Escape takes it back)
	p.click("panel:cancel");
	float x = 0, y = 0;
	CHECK_FALSE(p.ui->locate("panel:cancel", x, y)); // closed; the beaker still in hand
	p.ui->key(lab::Ui::KeyEscape); // put back where it was (Stage 27)
	CHECK(p.supplied("beaker")); // (Stage 61: back in Supplies, nothing taken)
	p.drag("item:beaker", "square:37,19");
	CHECK(p.item("beaker").place == "bench");
	p.drag("item:beaker", "cabinet");
	CHECK(p.item("beaker").place == "outbox"); // (Stage 61: carried to Supplies, it goes to storage: nothing goes back to Supplies)
	CHECK(p.ui->message().empty());
	// a click without a drag moves nothing
	p.click("item:flask");
	CHECK(p.item("flask").col == 32);
	well_formed(p.ui->draw());
}

TEST_CASE("ui: an item carried by a person is the hand's layer, and what stands behind it is seen through it (Stage 21)") {
	// A person picks the jar up and carries it slowly over the flask, a few pixels a frame, and holds it there:
	// while it is in hand it is a layer nearer the eye, the pixels it covers are among those the pass over what
	// bends runs on, and the flask's liquid is seen through it. Set down, it stands again.
	namespace L = lab::optics_layout;
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:acid", "square:19,27");
	std::string why;
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do": "pour", "from": "acid", "to": "flask", "ml": 120})", why), why);
	p.drag("item:jar", "square:30,27");
	const auto body_of = [&](const lab::OpticsScene &scene, float layer_wanted) {
		// the scene's bodies carry no names: the jar is the narrowest rectangle that refracts on its layer
		int found = -1;
		for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
			const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
			const float *refract = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::REFRACT) * 4];
			if (refract[3] > 0.5f && refract[1] == layer_wanted && (found < 0 || rect[2] < scene.table[static_cast<size_t>(L::HEADER_VECS + found * L::BODY_VECS + L::RECT) * 4 + 2])) {
				found = b;
			}
		}
		return found;
	};
	const auto lands = [&] { // (what is let go is the hand's layer's until it stands in its place: Stage 557)
		for (int k = 0; k < 12; ++k) {
			p.ui->frame(1.0 / 60.0);
		}
	};
	lands();
	// everything stands: one layer
	CHECK(p.ui->optics().table[3 * 4 + 1] == 0.0f);
	float jx = 0, jy = 0, fx = 0, fy = 0;
	p.at("item:jar", jx, jy);
	p.at("item:flask", fx, fy);
	// pressed, not yet let go: it still stands
	p.ui->pointer(jx, jy, false);
	p.ui->pointer(jx, jy, true);
	p.ui->frame(1.0 / 60.0);
	CHECK(p.ui->optics().table[3 * 4 + 1] == 0.0f);
	p.ui->pointer(jx, jy, false); // let go over it: picked up (Stage 27)
	// carried, a person's pace: about four pixels a frame, toward the flask, no button held
	// (Stage 557) it rises on the bench's layer first, as far as the hand has gone, until it is clear of where it stood:
	// then it is the hand's, all the way
	const int frames = 50;
	int first = -1;
	for (int k = 1; k <= frames; ++k) {
		p.ui->pointer(jx + (fx - jx) * static_cast<float>(k) / frames, jy + (fy - jy) * static_cast<float>(k) / frames, false);
		p.ui->frame(1.0 / 60.0);
		const bool held = p.ui->optics().table[3 * 4 + 1] == 1.0f;
		REQUIRE((first < 0 || held)); // never back on the bench's layer once in hand
		first = first < 0 && held ? k : first;
	}
	MESSAGE("in hand from the carry's frame " << first << " of " << frames);
	CHECK(first > 1);
	CHECK(first < frames / 2);
	// held still over the flask
	for (int k = 0; k < 10; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	const lab::OpticsScene held = p.ui->optics();
	REQUIRE(lab::check_O1(held) == "");
	const int jar = body_of(held, 1.0f);
	REQUIRE(jar >= 0);
	int last = static_cast<int>(held.table[0]) - 1;
	while (last > jar && held.table[static_cast<size_t>(L::HEADER_VECS + last * L::BODY_VECS + L::FORM) * 4 + 3] < -0.5f) {
		--last; // (Stage 345: its print, in front of it on its layer)
	}
	CHECK(jar == last); // painted over everything that stands
	// its rectangle is within one of those the pass over what bends runs on
	const float *rect = &held.table[static_cast<size_t>(L::HEADER_VECS + jar * L::BODY_VECS + L::RECT) * 4];
	bool within = false;
	for (size_t k = 0; k + 3 < held.rectangles.size(); k += 4) {
		within = within || (held.rectangles[k] <= rect[0] && held.rectangles[k + 1] <= rect[1] && held.rectangles[k + 2] >= rect[0] + rect[2] && held.rectangles[k + 3] >= rect[1] + rect[3]);
	}
	CHECK(within);
	// through the jar's glass, low in it, the flask's blue liquid behind: less of the red than beside the flask
	const int px = static_cast<int>(rect[0] + rect[2] / 2), py = static_cast<int>(rect[1] + rect[3]) - 12;
	const double through_both = lab::optics_through(held, px, py, 650.0);
	CHECK(lab::optics_through(held, px, py, 650.0) == doctest::Approx(lab::optics_area_through(held, px, py, 650.0, 8)).epsilon(0.05));
	// put back (Escape, Stage 27): it stands again, on the bench's layer (Stage 738: rested over the flask, the pair's chips
	// are about it, and the first Escape closes them)
	if (float cx = 0.0f, cy = 0.0f; p.ui->locate("panel:cancel", cx, cy)) {
		p.ui->key(lab::Ui::KeyEscape);
		p.ui->frame(1.0 / 60.0);
	}
	p.ui->key(lab::Ui::KeyEscape);
	p.ui->frame(1.0 / 60.0);
	CHECK(p.ui->optics().table[3 * 4 + 1] == 1.0f); // (on its way)
	lands();
	CHECK(p.ui->optics().table[3 * 4 + 1] == 0.0f);
	MESSAGE("carried over the flask: through the jar and the flask's liquid at 650 nm, " << through_both << " of the room's light");
	well_formed(p.ui->draw());
}

TEST_CASE("ui: everything on the bench that takes space is a body of the optical pass: a burner and its flame, parts, their lamps and ports, wires, rigs (Stage 22)") {
	namespace L = lab::optics_layout;
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:burner", "item:flask");
	std::string why;
	for (const char *c : { R"({"do": "valve", "burner": "burner", "to": 0.7})", R"({"do": "part", "kind": "monitor", "at": [15, 16]})", R"({"do": "part", "kind": "alarm", "at": [18, 16]})",
				 R"({"do": "wire", "from": "monitor1", "to": "alarm1"})", R"({"do": "rig", "from": "monitor1", "item": "burner", "control": "valve", "on": 0})" }) {
		REQUIRE_MESSAGE(p.ui->lab().command(c, why), why);
	}
	for (int k = 0; k < 20; ++k) {
		p.ui->frame(1.0 / 60.0); // (Stage 588: the flame comes to its valve over a quarter of a second)
	}
	const lab::OpticsScene &scene = p.ui->optics();
	REQUIRE(lab::check_O1(scene) == "");
	int slabs = 0, bars = 0, cones = 0, parts = 0, vessels = 0, prints = 0;
	for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
		const float kind = scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4];
		const bool print = scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4 + 3] < -0.5f; // (Stage 345: a bar of many strokes)
		slabs += kind == 3.0f ? 1 : 0;
		bars += kind == 4.0f && !print ? 1 : 0;
		prints += kind == 4.0f && print ? 1 : 0;
		cones += kind == 5.0f ? 1 : 0;
		parts += kind == 5.0f ? static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FLAME_CYCLE) * 4 + 2]) : 0;
		vessels += kind == 0.0f ? 1 : 0;
	}
	CHECK(vessels == 1); // the flask (Stage 779, the mockup: the cabinet's vessels, its box of the flask's too, tiles the screen paints, no bodies)
	CHECK(cones == 1); // (Stage 648: one body, its soot and inner cone its parts)
	CHECK(parts == 2); // the burner's flame: (Stage 313) its mantle and, at 0.7 open, its inner cone; (Stage 535) and its soot, still some there as solved (its brightest two thirds of its mantle's under a flask)
	CHECK(slabs == 1 + 1 + 2 * 2 + 1 + 1 + 1 + 1 + 1 + 3 + 2 + 3 + 1); // (Stage 265: the first, the floor's plate) (Stage 61: the last, the burner's own box in Supplies, which never runs out) the burner; two faces and two lamps; the monitor's port and sensing port; the rig's knob; the gauze (Stage 27); the stopper, in the cabinet (Stage 28); the spectral viewer's case, screen and holder, in the cabinet (Stage 42); the thermal camera's case and its dark screen, in the cabinet (Stage 48); the balance's case, pan and dark display, in the cabinet (Stage 50)
	CHECK(prints == 1); // (Stage 345) the graduated vessels' prints: the flask's (Stage 779: the cabinet's are tiles)
	CHECK(bars == 3 + 2 + 6 + 6); // the wire and the rig; (Stage 779: the condenser's outlet, in the cabinet, a tile now); the tripod's two legs (Stage 27); the viewer's probe in its holder: its ring, its handle, its cable (Stage 42)
	// the flame's light is the burner's valve's: half way to blue at 0.7, between the sooty and the blue
	MESSAGE("bodies: " << vessels << " vessel, " << slabs << " slabs, " << bars << " bars, " << cones << " cone");
	// and none of it is drawn over the pass: no polygon (a flame) anywhere, no circle (a lamp, a port, a knob) on
	// a part or the burner
	float mx = 0, my = 0, ax = 0, ay = 0, bx = 0, by = 0;
	p.at("item:monitor1", mx, my);
	p.at("item:alarm1", ax, ay);
	p.at("item:burner", bx, by);
	const lab::DrawList &list = p.ui->draw();
	for (size_t k = static_cast<size_t>(list.above); k < list.commands.size(); ++k) {
		const lab::DrawCommand &c = list.commands[k];
		CHECK((c.type != lab::DrawCommand::Polygon || list.points[2 * static_cast<size_t>(c.first) + 1] < 92.0f)); // (Stage 779: but the clock pill's play mark, over the room)
		if (c.type == lab::DrawCommand::Circle) {
			for (const auto &[x, y] : { std::pair{ mx, my }, std::pair{ ax, ay }, std::pair{ bx, by } }) {
				CHECK((std::fabs(c.x - x) > 45.0f || std::fabs(c.y - y) > 45.0f));
			}
		}
	}
}

TEST_CASE("ui: nothing of the lab is drawn over the optical pass: on the bench only names, outlines and highlights cross what stands there (Stage 22)") {
	// A busy bench: a lit burner under the flask, a condenser on it and a beaker under its outlet, a monitor rigged
	// to the burner and wired to an alarm. Nothing chosen. What the screen draws over the pass that falls on what
	// stands on the bench is text, an outline or a line (a highlight), never a fill, a polygon or a circle.
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:burner", "item:flask");
	p.drag("item:condenser", "item:flask");
	p.drag("item:beaker", "square:30,27");
	std::string why;
	for (const char *c : { R"({"do": "valve", "burner": "burner", "to": 0.5})", R"({"do": "part", "kind": "monitor", "at": [15, 16]})", R"({"do": "part", "kind": "alarm", "at": [18, 16]})",
				 R"({"do": "wire", "from": "monitor1", "to": "alarm1"})", R"({"do": "rig", "from": "monitor1", "item": "burner", "control": "valve", "on": 0})" }) {
		REQUIRE_MESSAGE(p.ui->lab().command(c, why), why);
	}
	p.ui->key(lab::Ui::KeyEscape); // nothing chosen
	p.ui->pointer(2.0f, 2.0f, false); // (the pointer off the bench: a vessel under it is outlined at once, Stage 1764)
	for (int k = 0; k < 20; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	p.at("square:0,0", x0, y0);
	p.at("square:1,0", x1, y1);
	const float square = x1 - x0, left = x0 - square / 2, top = y0 - square / 2;
	std::vector<lab::ItemView> standing;
	for (const lab::ItemView &v : p.ui->lab().view().items) {
		if (v.place == "bench" || v.place == "under" || v.place == "on") {
			standing.push_back(v);
		}
	}
	REQUIRE(standing.size() >= 6);
	const auto crossings = [&](const char *own) { // (what is drawn over the pass on what stands: counted, each one a failure)
		const lab::DrawList &list = p.ui->draw();
		int crossing = 0;
		for (size_t k = static_cast<size_t>(list.above); k < list.commands.size(); ++k) {
			const lab::DrawCommand &c = list.commands[k];
			if (c.type == lab::DrawCommand::Outline || c.type == lab::DrawCommand::Line) {
				continue; // a highlight
			}
			// nothing is written on the bench while nothing is chosen (a text's box: its baseline, its size above it)
			const bool text = c.type == lab::DrawCommand::Text;
			const float cx0 = c.type == lab::DrawCommand::Circle ? c.x - c.w : c.x, cy0 = c.type == lab::DrawCommand::Circle ? c.y - c.w : text ? c.y - c.h : c.y;
			const float cx1 = c.type == lab::DrawCommand::Circle ? c.x + c.w : text ? c.x + 4.0f : c.x + c.w, cy1 = c.type == lab::DrawCommand::Circle ? c.y + c.w : text ? c.y : c.y + c.h;
			for (const lab::ItemView &v : standing) {
				if (v.col < 0 || v.id == own) { // (the hovered vessel's own ring is drawn on it)
					continue;
				}
				const float fx = left + static_cast<float>(v.col) * square, fy = top + static_cast<float>(v.row) * square;
				if (cx0 < fx + static_cast<float>(v.w) * square && cx1 > fx && cy0 < fy + static_cast<float>(v.h) * square && cy1 > fy) {
					CAPTURE(v.id);
					CAPTURE(c.type);
					CAPTURE(c.x);
					CAPTURE(c.y);
					CHECK(false);
					++crossing;
				}
			}
		}
		return crossing;
	};
	CHECK(crossings("") == 0);
	{ // (Stage 1764: the pointer left on a standing vessel: its outline is drawn at once, its ring is on it, and no other thing is crossed before its card's rest)
		float bx = 0, by = 0;
		p.at("item:beaker", bx, by);
		p.ui->pointer(bx, by, false);
		for (int k = 0; k < 6; ++k) {
			p.ui->frame(1.0 / 60.0);
		}
		CHECK(crossings("beaker") == 0); // (its ring on it, nothing on the others)
	}
	// chosen, a part says its name and what it is set to, above it; and each kind of part is its own colour
	p.click("item:monitor1");
	p.ui->frame(1.0 / 60.0);
	const lab::DrawList &chosen = p.ui->draw();
	bool named = false;
	for (size_t k = static_cast<size_t>(chosen.above); k < chosen.commands.size(); ++k) {
		const lab::DrawCommand &c = chosen.commands[k];
		named = named || (c.type == lab::DrawCommand::Text && std::string(&chosen.text[static_cast<size_t>(c.first)]).rfind("monitor1", 0) == 0);
	}
	CHECK(named);
	namespace L = lab::optics_layout;
	const lab::OpticsScene &scene = p.ui->optics();
	std::vector<float> faces; // the sets of the faces of a monitor and an alarm
	for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
		const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
		if (scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4] == 3.0f && rect[2] > 10.0f && rect[2] < 20.0f && rect[3] > 10.0f && rect[3] < 20.0f) { // (a part's square: 14 px at the bench's scale, Stage 134)
			faces.push_back(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::SET) * 4]);
		}
	}
	REQUIRE(faces.size() == 2);
	CHECK(faces[0] != faces[1]);
}

TEST_CASE("ui: a timer's time left is a strip of light on it that shrinks as it counts down (Stage 22)") {
	namespace L = lab::optics_layout;
	Player p;
	std::string why;
	for (const char *c : { R"({"do": "part", "kind": "timer", "at": [15, 16]})", R"({"do": "set", "part": "timer1", "seconds": 10})" }) {
		REQUIRE_MESSAGE(p.ui->lab().command(c, why), why);
	}
	const auto lit = [&] {
		p.ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = p.ui->optics();
		float widest = 0.0f;
		for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
			const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
			const int set = static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::SET) * 4]);
			const float glow = scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::GLOW_ROW) * L::ROW + 150)]; // 530 nm
			if (rect[3] == 2.0f && glow > 0.5f) { // (Stage 134: 4 px at the old scale)
				widest = std::max(widest, rect[2]);
			}
		}
		return widest;
	};
	const float full = lit();
	CHECK(full > 8.0f); // (the part's width less its margins: 9 px at the bench's scale)
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do": "wait", "seconds": 5})", why), why);
	CHECK(lit() == doctest::Approx(full / 2.0f).epsilon(0.05));
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do": "wait", "seconds": 6})", why), why);
	CHECK(lit() == 0.0f);
}

TEST_CASE("ui: an item's controls are in the column on the right, for the item chosen; a person opens the valve and stirs at their pace (Stage 22)") {
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:burner", "item:flask");
	std::string why;
	REQUIRE_MESSAGE(p.ui->lab().command(R"({"do": "pour", "from": "acid", "to": "flask", "ml": 60})", why), why);
	float x = 0, y = 0;
	// nothing chosen: no control is on the screen
	p.ui->key(lab::Ui::KeyEscape);
	CHECK_FALSE(p.ui->locate("valve:burner@0.5", x, y));
	CHECK_FALSE(p.ui->locate("stir:flask", x, y));
	// the burner chosen: its valve, in the readout's column, not on the bench
	p.click("item:burner");
	p.at("valve:burner@0", x, y); // (Stage 679: in the details, behind their booknote)
	float bx = 0, by = 0;
	p.at("square:41,15", bx, by);
	CHECK(x > bx + 20.0f);
	CHECK_FALSE(p.ui->locate("stir:flask", x, y));
	// a person drags it open, a few pixels a frame
	float sx = 0, sy = 0, ex = 0, ey = 0;
	p.at("valve:burner@0", sx, sy);
	p.at("valve:burner@0.8", ex, ey);
	p.ui->pointer(sx, sy, false);
	p.ui->pointer(sx, sy, true);
	for (int k = 1; k <= 40; ++k) {
		p.ui->pointer(sx + (ex - sx) * static_cast<float>(k) / 40.0f, sy, true);
		p.ui->frame(1.0 / 60.0);
	}
	p.ui->pointer(ex, ey, false);
	CHECK(p.item("burner").valve == doctest::Approx(0.8).epsilon(0.02));
	// the flask chosen: its stirring, and no valve
	p.click("item:flask");
	CHECK_FALSE(p.ui->locate("valve:burner@0.5", x, y));
	p.at("stir:flask", x, y); // (Stage 679: in the details, behind their booknote)
	p.click("stir:flask");
	CHECK(p.item("flask").stirred);
	p.ui->frame(1.0 / 60.0);
	p.click("stir:flask");
	CHECK_FALSE(p.item("flask").stirred);
	well_formed(p.ui->draw());
}

TEST_CASE("ui: a refusal is shown, and nothing changes (Stage 9)") {
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:balloon", "item:flask");
	CHECK(p.item("balloon").place == "on");
	const std::string before = p.ui->lab().digest();
	p.drag("item:condenser", "item:flask"); // the mouth is taken
	CHECK(p.ui->message().find("taken") != std::string::npos);
	CHECK(p.supplied("condenser")); // (Stage 61: refused, no copy is taken out of Supplies)
	p.drag("item:flask", "outbox"); // still joined
	CHECK(p.ui->message().find("joined") != std::string::npos);
	CHECK(p.item("flask").place == "bench");
	CHECK(p.ui->lab().digest() == before);
	p.drag("item:balloon", "square:17,19"); // off again, set down where it was dropped, held by its body
	CHECK(p.item("balloon").place == "bench");
	CHECK(p.item("balloon").col == 15);
	CHECK(p.ui->message().empty());
}

TEST_CASE("ui: the clock: pause, speeds, and one checked step in every frame (Stage 9; Stage 117: guided steps)") {
	Player p;
	const int64_t T = lab::STEP_TICKS;
	CHECK(p.ui->speed() == 1.0);
	p.ui->frame(0.5);
	CHECK(p.ui->lab().ticks() == 30 * T);
	CHECK(p.ui->lab().step() >= 30); // at 1x no step is longer than 1/60 s
	p.click("pause");
	CHECK(p.ui->paused());
	p.ui->frame(0.5);
	CHECK(p.ui->lab().ticks() == 30 * T);
	p.click("speed:600"); // choosing a speed also resumes
	CHECK_FALSE(p.ui->paused());
	p.ui->frame(1.0 / 60.0); // ten seconds of the clock, in whole steps of at most ten seconds
	CHECK(p.ui->lab().ticks() >= 630 * T);
	CHECK(p.ui->lab().ticks() < 1230 * T);
	const int64_t steps = p.ui->lab().step();
	p.ui->frame(10.0); // a long frame is capped at 1200 steps (and owes no more than a frame's worth)
	CHECK(p.ui->lab().step() - steps <= 1200);
	p.click("check");
	const int64_t ticks = p.ui->lab().ticks();
	p.ui->frame(1.0 / 60.0); // every step checked
	CHECK(p.ui->lab().ticks() > ticks);
	CHECK_FALSE(p.ui->lab().failed());
	p.click("reset");
	CHECK(p.ui->lab().step() == 0);
	CHECK(p.supplied("flask")); // (Stage 61: the cabinet is Supplies, no copy out)
}

TEST_CASE("ui: the three stages of the demo, played with the pointer alone (Stage 9)") {
	Player p;
	// ---- stage 1: gas from malachite
	p.drag("item:flask", "square:25,27");
	p.drag("item:burner", "item:flask");
	CHECK(p.item("burner").place == "under");
	p.drag("item:jar", "square:18,28");
	p.drag("item:jar", "item:flask");
	p.click("panel:tip:malachite");
	CHECK(p.grams("flask", "malachite") == doctest::Approx(5.0).epsilon(1e-9));
	p.drag("item:balloon", "item:flask");
	p.click("valve:burner@1");
	CHECK(p.item("burner").valve == doctest::Approx(1.0).epsilon(0.02));
	p.click("speed:600");
	p.watch([&] { return p.grams("flask", "malachite") < 0.005; }, 1800);
	p.drag("item:balloon", "outbox"); // off the flask, sealed, and handed in
	CHECK(p.item("balloon").submitted);
	CHECK(p.item("flask").holds == -1);
	p.click("valve:burner@0");
	p.watch([&] { return p.item("flask").celsius < 30.0; }, 1800);

	// ---- stage 2: copper sulfate solution
	p.drag("item:acid", "square:21,27");
	p.drag("item:acid", "item:flask");
	p.click("panel:pour"); // the panel opens at 50 mL
	CHECK(p.item("flask").liquid_ml == doctest::Approx(50.0).epsilon(0.01));
	p.click("stir:flask");
	CHECK(p.item("flask").stirred);
	p.click("valve:burner@0.2");
	p.click("collar:burner@1"); // (Stage 538: its air open: a blue flame, no soot on the flask)
	p.watch([&] { return p.item("flask").celsius > 95.0; }, 3600);
	p.click("valve:burner@0"); // (Stage 514: near boiling, its flame put out, as the tutorial: left on, it boils the water away)
	p.watch([&] { return p.grams("flask", "copper_oxide") < 0.1; }, 3600); // (Stage 441: the last of it goes as the flask boils again, below: no oxide in its crystals)
	p.click("stir:flask");
	CHECK_FALSE(p.item("flask").stirred);
	CHECK(p.grams("flask", "copper_sulfate_aq") > 7.0); // blue

	// ---- stage 3: water and crystals
	p.drag("item:condenser", "item:flask");
	p.drag("item:beaker", "square:33,27");
	// (Stage 34) a vessel carried onto the condenser is not led under its outlet: the line is drawn from the outlet
	p.drag("item:beaker", "item:condenser");
	CHECK(p.item("condenser").drains_to < 0);
	CHECK(p.ui->message().find("outlet") != std::string::npos);
	p.drag("outlet:condenser", "item:beaker");
	CHECK(p.item("condenser").drains_to >= 0);
	// (Stage 773) the wash water chilled in an ice bath while the solution boils down and the crystals grow
	p.drag("item:bath", "square:45,27");
	p.drag("item:wash", "square:50,27");
	p.drag("item:wash", "item:bath");
	p.click("panel:stand");
	CHECK(p.item("wash").place == "in");
	p.click("valve:burner@1");
	p.watch([&] { return p.grams("flask", "water") < 12.0; }, 1800); // (Stage 1345; question 1623, the user's, 2026-12-26: as the lesson, "boil it down, not dry": under 12 g)
	p.click("valve:burner@0");
	// (Stage 53: its glass cools by its own outside; Stage 441: its walls' dew, given back slowly, hydrates its copper
	// sulfate, whose heat holds it some 1 K over the room for hours)
	p.watch([&] { return p.item("flask").celsius < 21.5; }, 7200);
	p.wait(7200); // the crystals grow for two hours (Stage 23: measured nucleation and transport)
	p.drag("item:condenser", "square:37,18");
	// (Stage 773) the crop filtered on a suction flask's filter crucible: the pump draws the liquor through and leaves the
	// cake only its irreducible share of its pores (cake_saturation); washed three times with 3 mL of the ice-cold water,
	// then dried by the room's air the pump draws through it
	p.drag("item:suction", "square:37,27");
	p.drag("item:crucible", "item:suction");
	p.drag("item:flask", "item:crucible");
	p.click("panel:slider@1");
	p.click("panel:pour");
	p.drag("item:flask", "item:crucible");
	// (Stage 1345) boiled down as the lesson, not on toward dryness, the flask holds the pentahydrate alone (Stage 1511's
	// "the solid" is for a mixed heap), as the lesson's own play tips it
	MESSAGE("the flask holds " << p.grams("flask", "copper_sulfate_pentahydrate") << " g of the pentahydrate, " << p.grams("flask", "copper_sulfate_trihydrate") << " g of the trihydrate, " << p.grams("flask", "copper_sulfate_monohydrate") << " g of the monohydrate");
	p.click("panel:tip:copper_sulfate_pentahydrate");
	const auto drained = [&] { return p.item("crucible").liquid_ml < p.item("crucible").pores_ml + 0.6 + 0.1; }; // (its frit's own 0.6 mL)
	p.watch(drained, 600);
	MESSAGE("the cake keeps " << p.item("crucible").liquid_ml << " mL, its pores " << p.item("crucible").pores_ml << " mL, under " << p.item("crucible").solid_ml << " mL of crystals");
	CHECK(p.item("crucible").pores_ml < 0.5 * p.item("crucible").solid_ml); // (sucked: far less than its pores' whole)
	MESSAGE("the wash water at " << p.item("wash").celsius << " C");
	CHECK(p.item("wash").celsius < 2.0);
	p.drag("item:wash", "square:50,27"); // (out of its ice to be poured from: it stays cold the few minutes of the washing)
	for (int wash = 0; wash < 3; ++wash) {
		p.drag("item:wash", "item:crucible");
		for (const char c : std::string("3")) {
			p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		}
		p.click("panel:pour");
		p.watch(drained, 600);
	}
	CHECK(p.grams("wash", "water") < 32.0);
	MESSAGE("the wash water at " << p.item("wash").celsius << " C after the washing");
	CHECK(p.item("wash").celsius < 5.0);
	MESSAGE("the crucible keeps " << p.grams("crucible", "water") * 1000.0 << " mg of water before its drying");
	p.watch([&] { return p.grams("crucible", "water") < 0.005; }, 6 * 3600.0); // (some 4 hours: its pump's air at the cake's wet bulb)
	p.drag("item:beaker", "outbox");
	p.drag("item:crucible", "outbox");
	CHECK(p.ui->message().empty());

	// ---- GAME_SPEC §17: done when
	const LabView view = p.ui->lab().view();
	CHECK(view.conserved);
	CHECK(view.events.empty());
	CHECK(p.item("balloon").submitted);
	CHECK(p.item("beaker").submitted);
	CHECK(p.item("crucible").submitted);
	// (Stage 591, the user 2026-12-20: the demo's balloon over 0.75 g, as test_demo_record's and the tutorial's: the wall's
	// profile reads the flask's neck colder, more of the malachite's steam lies there and more CO2 stays in the flask; 0.788 g)
	CHECK(p.grams("balloon", "carbon_dioxide") > 0.75);
	// (Stage 63: the oxide's dissolving slows at its end, the sulfate made holding the last of the acid as bisulfate, so
	// more of the water is gone before the distilling)
	CHECK(p.grams("beaker", "water") > 28.0);
	for (const lab::SubstanceView &s : p.item("beaker").contents) {
		// (Stage 50: with a trace of the carbon dioxide the room's air took up, as the open beaker's gas exchanges with it;
		// Stage 63: and water's own ions; Stage 64: and that carbon dioxide dissolved, by Henry's law, a weak acid)
		INFO(s.species << " " << s.g << " g");
		CHECK((s.species == "water" || s.species == "steam" || s.species == "nitrogen" || s.species == "oxygen" || s.species == "glass" ||
				s.species == "hydrogen_ion" || s.species == "hydroxide_ion" || s.species == "oxygen_aq" ||
				((s.species == "carbon_dioxide" || s.species == "carbon_dioxide_aq" || s.species == "bicarbonate_ion" || s.species == "carbonate_ion") && s.g < 1e-3)));
	}
	const double crystals = p.grams("crucible", "copper_sulfate_pentahydrate");
	// (Stage 256) the copper sulfate in every hydrate, as the pentahydrate: this play heats the flask on toward dryness,
	// where its last solution, dried out hot (GAME_SPEC §8, A solution dried out), leaves the monohydrate (2.1 g of it
	// beside 7.4 g of the pentahydrate), and a lower hydrate takes no water back from the room's air (TDD 256, Open)
	const double as_pentahydrate = crystals + p.grams("crucible", "copper_sulfate_trihydrate") * (249.685 / 213.654) +
								   p.grams("crucible", "copper_sulfate_monohydrate") * (249.685 / 177.623) + p.grams("crucible", "copper_sulfate") * (249.685 / 159.609);
	CHECK(as_pentahydrate > 8.0);
	CHECK(crystals > 0.5 * as_pentahydrate);
	CHECK(p.grams("crucible", "copper_sulfate") == 0.0);
	MESSAGE("the acid the washed crystals keep: " << p.grams("crucible", "sulfuric_acid_aq") << " g");
	CHECK(p.grams("crucible", "sulfuric_acid_aq") < 0.5); // (Stage 773: washed off all but a trace)
	CHECK(crystals / (crystals + p.grams("crucible", "malachite") + p.grams("crucible", "copper_oxide")) > 0.999);
	well_formed(p.ui->draw());
	MESSAGE("played with the pointer: " << p.grams("balloon", "carbon_dioxide") << " g of CO2, " << p.grams("beaker", "water") << " g of water, " << crystals
										<< " g of crystals, in " << view.step / 60 << " s");
}

TEST_CASE("ui: the pour slider's end is all of it, and a play's slider@1 lands on the track (Stage 572)") {
	// (Stage 572) one past the track's last pixel was off it: a play's "all of it" from more than the panel's 50 mL poured
	// 50 mL by hand, and the track's last pixel a pixel's share short of all
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:acid", "square:21,27");
	const double whole = p.item("acid").liquid_ml;
	REQUIRE(whole > 60.0);
	p.drag("item:acid", "item:flask");
	p.click("panel:slider@1");
	p.click("panel:pour");
	CHECK(p.item("acid").liquid_ml == 0.0);
	CHECK(p.item("flask").liquid_ml == doctest::Approx(whole).epsilon(0.01));
}

TEST_CASE("ui: the pour slider walked to its end by the keys is all of it (Stage 572)") {
	// (Stage 572) the keys' last stop pressed one past the track's last pixel: "all of it" by the keys poured 50 mL by hand
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:acid", "square:21,27");
	const double whole = p.item("acid").liquid_ml;
	REQUIRE(whole > 60.0);
	p.drag("item:acid", "item:flask");
	std::string slider;
	for (const lab::a11y::Element &e : p.ui->elements()) {
		slider = e.name.rfind("panel:slider@", 0) == 0 ? e.name : slider;
	}
	REQUIRE_FALSE(slider.empty());
	p.ui->focus(slider);
	for (int k = 0; k < 400; ++k) {
		p.ui->key(lab::Ui::KeyRight);
	}
	p.click("panel:pour");
	CHECK(p.item("acid").liquid_ml == 0.0);
	CHECK(p.item("flask").liquid_ml == doctest::Approx(whole).epsilon(0.01));
}

TEST_CASE("ui: items are chosen by a click, a click with a key held, or a rectangle, and the chosen move together (Stage 13)") {
	Player p;
	p.click("pause");
	p.drag("item:flask", "square:25,27"); // [10, 8]
	p.drag("item:beaker", "square:33,27"); // [18, 8]
	p.drag("item:jar", "square:18,28"); // [3, 9]
	using V = std::vector<std::string>;
	p.click("item:flask");
	CHECK(p.ui->selection() == V{ "flask" });
	p.click_with("item:beaker", lab::Ui::ModShift);
	CHECK(p.ui->selection() == V{ "flask", "beaker" });
	CHECK(p.ui->selected() == "beaker");
	p.click_with("item:flask", lab::Ui::ModCtrl); // taken away again
	CHECK(p.ui->selection() == V{ "beaker" });
	p.click_with("item:jar", lab::Ui::ModMeta);
	CHECK(p.ui->selection() == V{ "beaker", "jar" });
	p.ui->key(lab::Ui::KeyEscape);
	CHECK(p.ui->selection().empty());
	// a rectangle from an empty square, across the flask's footprint and the beaker's, not the jar's
	float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
	p.at("square:23,16", x0, y0);
	p.at("square:33,24", x1, y1);
	p.sweep(x0, y0, x1, y1);
	CHECK(p.ui->selection() == V{ "flask", "beaker" });
	p.click("square:15,16"); // a click on nothing lets go
	CHECK(p.ui->selection().empty());
	p.sweep(x0, y0, x1, y1);
	// carried together, a frame at a time: three squares up (picked up by a click on one of them, put down by
	// another: Stage 27)
	float bx = 0, by = 0, sq0 = 0, sq1 = 0, sqy = 0;
	p.at("square:0,0", sq0, sqy);
	p.at("square:1,0", sq1, sqy);
	const float sq = sq1 - sq0; // (Stage 134: a square's pixels at the bench's scale)
	p.at("item:beaker", bx, by);
	const auto carry = [&](float dx, float dy) {
		p.ui->pointer(bx, by, true);
		p.ui->pointer(bx, by, false);
		for (int i = 1; i <= 20; ++i) {
			p.ui->pointer(bx + dx * static_cast<float>(i) / 20.0f, by + dy * static_cast<float>(i) / 20.0f, false);
			p.ui->frame(1.0 / 60.0);
		}
		p.ui->pointer(bx + dx, by + dy, true);
		p.ui->pointer(bx + dx, by + dy, false);
	};
	carry(0, -3 * sq);
	CHECK(p.item("beaker").col == 32);
	CHECK(p.item("beaker").row == 20);
	CHECK(p.item("flask").col == 24);
	CHECK(p.item("flask").row == 20);
	CHECK(p.ui->message().empty());
	// the flask would land on the jar: neither moves, and the reason is shown
	p.at("item:beaker", bx, by);
	carry(-7 * sq, 3 * sq);
	CHECK(p.item("beaker").col == 32);
	CHECK(p.item("flask").col == 24);
	CHECK(p.ui->message().find("stands where \"flask\" would go") != std::string::npos);
	CHECK(p.ui->selection() == V{ "flask", "beaker" }); // still chosen
	// back to the cabinet together (Stage 61: carried to Supplies, into storage, the outbox)
	p.drag("item:flask", "cabinet");
	CHECK(p.item("flask").place == "outbox");
	CHECK(p.item("beaker").place == "outbox");
	CHECK(p.item("jar").place == "bench");
	well_formed(p.ui->draw());
}

TEST_CASE("ui: the trash's box has a button that empties it, while something is in it (Stage 38)") {
	Player p;
	p.click("pause");
	float x = 0, y = 0;
	CHECK_FALSE(p.ui->locate("trash:empty", x, y));
	p.drag("item:beaker", "square:33,27"); // (Stage 61: a copy out of Supplies first; a supply dropped in the trash takes nothing)
	p.drag("item:flask", "square:25,27");
	p.drag("item:beaker", "trash");
	p.drag("item:flask", "trash");
	REQUIRE(p.ui->lab().view().trash.size() == 2);
	REQUIRE(reach::locate(*p.ui, "trash:empty", x, y));
	well_formed(p.ui->draw());
	// the box says how many things are in it (it once said 0: an integer read as a double)
	const lab::DrawList &list = p.ui->draw();
	bool counted = false;
	for (const lab::DrawCommand &c : list.commands) {
		counted = counted || (c.type == lab::DrawCommand::Text && std::string(&list.text[static_cast<size_t>(c.first)]) == "trash (2)");
	}
	CHECK(counted);
	p.click("trash:empty");
	CHECK(p.ui->lab().view().trash.empty());
	CHECK(p.item("beaker").place == "retired"); // (Stage 61: emptied out of the world, not to the cabinet)
	CHECK(p.item("flask").place == "retired");
	CHECK(p.ui->lab().view().conserved);
	CHECK_FALSE(p.ui->locate("trash:empty", x, y));
}

TEST_CASE("ui: what is not wanted goes in the trash, carried there or by Backspace; the last put there stands in it and is taken up again, and the undo key brings it back where it stood (Stage 34)") {
	Player p;
	p.click("pause");
	p.drag("item:flask", "square:25,27");
	p.drag("item:beaker", "square:33,27");
	const auto in_trash = [&] { return p.ui->lab().view().trash.size(); };
	float tx = 0, ty = 0, x = 0, y = 0;
	p.at("trash", tx, ty);
	// carried to the trash and put down there
	p.drag("item:beaker", "trash");
	CHECK(p.item("beaker").place == "trash");
	CHECK(in_trash() == 1);
	REQUIRE(reach::locate(*p.ui, "item:beaker", x, y)); // it stands in the trash's box
	CHECK(std::fabs(x - tx) < 110.0f);
	CHECK(y > ty - 30.0f);
	well_formed(p.ui->draw());
	p.ui->optics();
	// chosen (a click with Shift held) and Backspace: the flask too; only the last put there is on the screen
	const int flask_col = p.item("flask").col, flask_row = p.item("flask").row;
	p.click_with("item:flask", lab::Ui::ModShift);
	REQUIRE(p.ui->selection() == std::vector<std::string>{ "flask" });
	p.ui->key(lab::Ui::KeyBackspace);
	CHECK(p.item("flask").place == "trash");
	CHECK(in_trash() == 2);
	CHECK(p.ui->selection().empty());
	CHECK(p.seen("item:flask", x, y));
	CHECK_FALSE(p.seen("item:beaker", x, y));
	// the undo key: the flask stands where it stood, chosen; the beaker is the trash's again
	p.ui->key(lab::Ui::KeyUndo);
	CHECK(p.item("flask").place == "bench");
	CHECK(p.item("flask").col == flask_col);
	CHECK(p.item("flask").row == flask_row);
	CHECK(p.ui->selected() == "flask");
	CHECK(in_trash() == 1);
	CHECK(p.seen("item:beaker", x, y));
	// taken up out of the trash as out of the cabinet, and put down on a free square
	p.ui->key(lab::Ui::KeyEscape);
	p.drag("item:beaker", "square:30,27");
	CHECK(p.item("beaker").place == "bench");
	CHECK(in_trash() == 0);
	// in hand, and Backspace: what is carried goes
	p.at("item:beaker", x, y);
	p.ui->pointer(x, y, true);
	p.ui->pointer(x, y, false);
	p.ui->pointer(x + 40.0f, y - 30.0f, false);
	p.ui->key(lab::Ui::KeyBackspace);
	CHECK(p.item("beaker").place == "trash");
	// out of the trash into the cabinet (Stage 61: carried to Supplies, into storage, the outbox)
	p.drag("item:beaker", "cabinet");
	CHECK(p.item("beaker").place == "outbox");
	// a part: made, its editor closed, chosen, and Backspace: in the trash with its settings; the undo key brings it back
	p.drag("drawer:timer", "square:16,17");
	p.ui->key(lab::Ui::KeyBackspace); // (its editor is open: this is typed into it, and trashes nothing)
	CHECK(p.item("timer1").place == "bench");
	p.ui->key(lab::Ui::KeyEscape);
	p.click_with("item:timer1", lab::Ui::ModShift);
	if (p.ui->selection().empty()) {
		p.click_with("item:timer1", lab::Ui::ModShift); // (chosen already when made: the click took it out)
	}
	REQUIRE(p.ui->selection() == std::vector<std::string>{ "timer1" });
	p.ui->key(lab::Ui::KeyBackspace);
	CHECK(p.item("timer1").place == "trash");
	CHECK(p.seen("item:timer1", x, y));
	well_formed(p.ui->draw());
	p.ui->optics();
	p.ui->key(lab::Ui::KeyUndo);
	CHECK(p.item("timer1").place == "bench");
	CHECK(p.item("timer1").col == 16);
	// nothing in the trash: the undo key says so
	p.ui->key(lab::Ui::KeyUndo);
	CHECK(p.ui->message().find("trash is empty") != std::string::npos);
}

TEST_CASE("ui: a condenser's outlet is led to a vessel by a line drawn from it, to another by another, and let go on nothing the line comes off (Stage 34)") {
	Player p;
	p.click("pause");
	p.drag("item:flask", "square:25,27");
	p.drag("item:condenser", "item:flask");
	p.drag("item:beaker", "square:33,27");
	p.drag("item:acid", "square:30,27");
	REQUIRE(p.item("condenser").on >= 0);
	float ox = 0, oy = 0, bx = 0, by = 0;
	p.at("outlet:condenser", ox, oy);
	p.at("item:beaker", bx, by);
	// taken by its outlet and drawn to the beaker: a line follows the pointer, and the outlet runs into the beaker
	p.ui->pointer(ox, oy, true);
	p.ui->pointer(0.5f * (ox + bx), 0.5f * (oy + by), true);
	well_formed(p.ui->draw());
	p.ui->pointer(bx, by, true);
	p.ui->pointer(bx, by, false);
	const auto into = [&] {
		const int to = p.item("condenser").drains_to;
		return to >= 0 ? p.ui->lab().view().items[static_cast<size_t>(to)].id : std::string();
	};
	CHECK(into() == "beaker");
	CHECK(p.item("beaker").place == "bench"); // (the beaker stays where it stands)
	// drawn again to the bottle: taken from the beaker, led to the bottle
	p.drag("outlet:condenser", "item:acid");
	CHECK(into() == "acid");
	// to a thing that is no vessel: said, and as it was
	p.drag("item:burner", "square:18,27");
	p.drag("outlet:condenser", "item:burner");
	CHECK(into() == "acid");
	CHECK(p.ui->message().find("vessel") != std::string::npos);
	// let go on nothing: the line comes off
	p.drag("outlet:condenser", "square:16,18");
	CHECK(into().empty());
	// a session's command takes it off too, and says when there is nothing to take
	p.drag("outlet:condenser", "item:beaker");
	std::string why;
	CHECK(p.ui->lab().command(R"({"do": "undrain", "of": "condenser"})", why));
	CHECK(into().empty());
	CHECK_FALSE(p.ui->lab().command(R"({"do": "undrain", "of": "condenser"})", why));
	CHECK(why.find("nothing under its outlet") != std::string::npos);
}

TEST_CASE("ui: a part is taken from the drawer with a press and put down with another, as an item from the cabinet is; Escape puts it back (Stage 34)") {
	Player p;
	p.click("pause");
	const auto parts = [&] {
		int n = 0;
		for (const ItemView &v : p.ui->lab().view().items) {
			n += v.kind == "timer" || v.kind == "alarm" ? 1 : 0;
		}
		return n;
	};
	float dx = 0, dy = 0, sx = 0, sy = 0;
	p.at("drawer:timer", dx, dy);
	p.at("square:16,17", sx, sy);
	// a press and its release on the drawer: nothing is made yet, the part is in hand and follows the pointer
	p.ui->pointer(dx, dy, true);
	p.ui->pointer(dx, dy, false);
	CHECK(parts() == 0);
	p.ui->pointer(0.5f * (dx + sx), 0.5f * (dy + sy), false);
	p.ui->pointer(sx, sy, false);
	CHECK(parts() == 0);
	// the next press and release, on a square: there it is, chosen, its editor open
	p.ui->pointer(sx, sy, true);
	CHECK(parts() == 0);
	p.ui->pointer(sx, sy, false);
	CHECK(parts() == 1);
	CHECK(p.ui->selected() == "timer1");
	p.ui->key(lab::Ui::KeyEscape);
	// another, and Escape with it in hand: back in the drawer, and the next press makes nothing
	p.at("drawer:alarm", dx, dy);
	p.ui->pointer(dx, dy, true);
	p.ui->pointer(dx, dy, false);
	p.ui->key(lab::Ui::KeyEscape);
	p.at("square:19,17", sx, sy);
	p.ui->pointer(sx, sy, true);
	p.ui->pointer(sx, sy, false);
	CHECK(parts() == 1);
	// in hand, and put down off the bench: it goes back in the drawer
	p.ui->pointer(dx, dy, true);
	p.ui->pointer(dx, dy, false);
	p.ui->pointer(dx, dy, true);
	p.ui->pointer(dx, dy, false);
	CHECK(parts() == 1);
	// and dragged out as before: where the button is let go
	p.drag("drawer:alarm", "square:19,17");
	CHECK(parts() == 2);
	well_formed(p.ui->draw());
}

TEST_CASE("ui: parts come out of the drawer, are set, wired and rigged with the pointer and the keys, and go back (Stage 13)") {
	Player p;
	p.click("pause");
	p.drag("item:flask", "square:25,27");
	p.drag("item:burner", "item:flask");
	p.drag("item:jar", "square:18,28");
	using V = std::vector<std::string>;
	const auto kinds = [&] {
		V out;
		for (const ItemView &v : p.ui->lab().view().items) {
			if (v.kind == "timer" || v.kind == "monitor" || v.kind == "alarm") {
				out.push_back(v.id);
			}
		}
		return out;
	};
	float x = 0, y = 0;
	// a monitor: it senses the flask, and its editor opens; the flask's temperature, between 30 and 40.5 C, typed and nudged
	p.drag("drawer:monitor", "square:15,16");
	CHECK(kinds() == V{ "monitor1" });
	CHECK(p.ui->selected() == "monitor1");
	CHECK(p.ui->message().find("sensing port") != std::string::npos); // it senses nothing yet: how to make it
	p.drag("sense:monitor1", "item:flask");
	p.click("edit:kind:vessel");
	p.click("edit:quantity:celsius");
	p.click("edit:compare:between");
	p.click("edit:value:0");
	p.ui->key(lab::Ui::KeyText, '3');
	p.ui->key(lab::Ui::KeyText, '0');
	p.click("edit:value:1");
	for (const char c : std::string("40")) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
	}
	p.click("edit:nudge:-1"); // the second value, focused: 40 + 0.1 * 5
	p.click("edit:nudge:1");
	p.click("edit:nudge:1");
	p.click("edit:nudge:1");
	p.click("edit:nudge:1");
	p.click("edit:nudge:1");
	p.click("edit:set");
	CHECK(p.ui->message().empty());
	ItemView m = p.item("monitor1");
	CHECK(m.part.watching);
	CHECK(m.part.quantity == lab::Quantity{ "flask", "celsius", "g" });
	CHECK(m.part.comparison.op == lab::Comparison::Between);
	CHECK(m.part.comparison.a == doctest::Approx(30.0));
	CHECK(m.part.comparison.b == doctest::Approx(40.4));
	CHECK_FALSE(p.ui->locate("edit:set", x, y)); // closed
	// edited again: a value that is not a number is refused, and the editor stays
	p.click("item:monitor1");
	p.click("part:edit");
	p.click("edit:value:0");
	p.ui->key(lab::Ui::KeyText, '-');
	p.ui->key(lab::Ui::KeyText, '.');
	p.ui->key(lab::Ui::KeyEnter);
	CHECK(p.ui->message().find("not a number") != std::string::npos);
	CHECK(reach::locate(*p.ui, "edit:set", x, y));
	p.ui->key(lab::Ui::KeyEscape);
	CHECK_FALSE(p.ui->locate("edit:set", x, y));
	CHECK(p.item("monitor1").part.comparison.a == doctest::Approx(30.0)); // unchanged
	// a timer: typed, as hh:mm:ss.mmm or seconds
	p.drag("drawer:timer", "square:17,16");
	p.click("edit:value");
	for (const char c : std::string("0:01:30")) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
	}
	p.click("edit:nudge:-1");
	p.click("edit:set");
	CHECK(p.item("timer1").part.preset == 89 * 60 * lab::STEP_TICKS);
	// an alarm, and a wire into it; a wire onto a timer asks which of its inputs
	p.drag("drawer:alarm", "square:19,16");
	CHECK(kinds() == V{ "monitor1", "timer1", "alarm1" });
	CHECK_FALSE(p.ui->locate("edit:set", x, y)); // an alarm has nothing to set
	p.drag("port:monitor1", "item:alarm1");
	p.drag("port:monitor1", "item:timer1");
	p.click("choose:wire");
	CHECK(p.ui->lab().view().wires == std::vector<lab::Wire>{ { "monitor1", "alarm1" }, { "monitor1", "timer1" } });
	p.drag("port:timer1", "item:timer1"); // onto its own reset
	p.click("choose:reset");
	CHECK(reach::locate(*p.ui, "edit:on:reset", x, y));
	p.click("edit:set");
	// a rig onto the burner's valve: on any change, 25 %
	p.drag("port:monitor1", "item:burner");
	p.click("edit:form:change");
	p.click("edit:change:value");
	p.ui->key(lab::Ui::KeyText, '2');
	p.ui->key(lab::Ui::KeyText, '0');
	p.click("edit:change:nudge:1");
	p.click("edit:change:nudge:1");
	p.click("edit:change:nudge:1");
	p.click("edit:change:nudge:1");
	p.click("edit:change:nudge:1");
	p.click("edit:set");
	// and onto the flask's stirring: stir when on, leave when off
	p.drag("port:monitor1", "item:flask");
	p.click("edit:off:leave");
	p.click("edit:set");
	const std::vector<lab::Rig> rigs = p.ui->lab().view().rigs;
	REQUIRE(rigs.size() == 3);
	CHECK(rigs[0].item == "timer1");
	CHECK(rigs[0].control == "reset");
	CHECK(rigs[1].change);
	CHECK(*rigs[1].any == doctest::Approx(0.25));
	CHECK(*rigs[2].on == 1.0);
	CHECK_FALSE(rigs[2].off.has_value());
	// a wire onto what has no control is refused with the reason
	p.drag("port:monitor1", "item:jar");
	CHECK(reach::locate(*p.ui, "edit:set", x, y)); // a vessel: its stirring
	p.click("edit:cancel");
	// the readout takes wires and rigs off again
	p.click("item:monitor1");
	p.click("part:unrig:flask:stir");
	p.click("part:unwire:timer1");
	CHECK(p.ui->lab().view().rigs.size() == 2);
	CHECK(p.ui->lab().view().wires.size() == 1);
	// a part dropped on equipment is refused; dragged along the bench, it moves; to the drawer, it goes
	p.drag("item:alarm1", "item:jar");
	CHECK(p.ui->message().find("free square") != std::string::npos);
	p.drag("item:alarm1", "square:21,16");
	CHECK(p.item("alarm1").col == 21);
	p.drag("item:timer1", "cabinet");
	CHECK(kinds() == V{ "monitor1", "alarm1" });
	CHECK(p.ui->lab().view().rigs.size() == 1); // its reset rig went with it
	well_formed(p.ui->draw());
}

TEST_CASE("ui: a person boiling down at 600x: a monitor closes the valve at 10 g, and an alarm stops the clock and shows why (Stage 13)") {
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:burner", "item:flask");
	p.drag("item:acid", "square:21,27");
	p.drag("item:acid", "item:flask");
	p.click("panel:pour");
	p.drag("drawer:monitor", "square:15,16");
	p.drag("sense:monitor1", "item:flask");
	p.click("edit:kind:material");
	p.click("edit:material:water");
	p.click("edit:measure:g");
	p.click("edit:compare:below");
	p.click("edit:value:0");
	p.ui->key(lab::Ui::KeyText, '1');
	p.ui->key(lab::Ui::KeyText, '0');
	p.click("edit:set");
	p.drag("port:monitor1", "item:burner");
	p.click("edit:on:value");
	p.ui->key(lab::Ui::KeyText, '0');
	p.click("edit:set");
	p.drag("drawer:alarm", "square:17,16");
	p.drag("port:monitor1", "item:alarm1");
	CHECK(p.ui->message().empty());
	p.click("valve:burner@1");
	p.click("speed:600");
	// a person: watching the screen, doing nothing
	for (int frame = 0; !p.ui->paused(); ++frame) {
		REQUIRE_MESSAGE(frame < 60 * 60, "the alarm never rang");
		p.ui->frame(1.0 / 60.0);
	}
	CHECK(p.grams("flask", "water") < 10.0);
	CHECK(p.grams("flask", "water") > 9.9);
	CHECK(p.item("burner").valve == 0.0);
	CHECK(p.ui->message().find("alarm1 rang: monitor1, flask: H2O(l) (g) below 10.000 g") != std::string::npos);
	CHECK(p.ui->selected() == "flask"); // what the monitor watched is shown
	const std::string at_ring = p.ui->lab().digest();
	p.ui->frame(1.0); // paused: nothing moves
	CHECK(p.ui->lab().digest() == at_ring);
	p.click("speed:600"); // playing on answers it
	CHECK(p.ui->lab().view().ringing.empty());
	CHECK_FALSE(p.ui->paused());
	p.ui->frame(1.0);
	CHECK(p.item("burner").valve == 0.0); // and the valve stays as the rig left it
	MESSAGE("the alarm rang at " << p.grams("flask", "water") << " g of water");
}

TEST_CASE("ui: chosen parts become a circuit, opened to work inside, nested, and given back (Stage 14)") {
	Player p;
	p.click("pause");
	float x = 0, y = 0, x1 = 0, y1 = 0;
	const auto make = [&](const char *kind, const char *square) {
		p.drag(std::string("drawer:") + kind, square);
		if (p.ui->locate("edit:cancel", x, y)) {
			p.click("edit:cancel");
		}
	};
	make("timer", "square:16,16");
	make("alarm", "square:18,17");
	make("monitor", "square:40,16"); // (Stage 779: right of the opened circuit, beside the cabinet card 512 px wide)
	p.drag("port:timer1", "item:alarm1");
	CHECK(p.seen("circuit:create", x, y)); // the part just made is chosen
	p.ui->key(lab::Ui::KeyEscape);
	CHECK_FALSE(p.ui->locate("circuit:create", x, y)); // nothing chosen
	// a rectangle around the timer and the alarm
	p.at("square:15,15", x, y);
	p.at("square:19,18", x1, y1);
	p.sweep(x, y, x1, y1);
	CHECK(p.ui->selection() == std::vector<std::string>{ "timer1", "alarm1" });
	p.click("circuit:create");
	CHECK(p.ui->message().empty());
	CHECK(p.ui->selected() == "circuit1");
	CHECK(p.item("circuit1").col == 16);
	CHECK_FALSE(p.seen("item:timer1", x, y)); // inside it, not on the bench
	CHECK(p.seen("item:circuit1", x, y));
	// opened: what is in it is on the screen, and worked on there
	p.click("part:open");
	REQUIRE(p.seen("item:timer1", x, y));
	p.drag("item:timer1", "inner:4,3");
	CHECK(p.item("timer1").col == 4);
	CHECK(p.item("timer1").row == 3);
	p.drag("drawer:monitor", "inner:0,3"); // out of the drawer, into it
	CHECK(p.item("monitor2").part.in == "circuit1");
	CHECK_FALSE(p.ui->locate("edit:cancel", x, y)); // it senses nothing: its settings wait for that (Stage 26)
	p.drag("port:timer1", "item:monitor1"); // a wire out of it, to the bench
	CHECK(p.ui->lab().view().wires.size() == 2);
	p.drag("item:alarm1", "square:44,18"); // out of the panel: it stays in (Stage 779: right of it, beside the cabinet card)
	CHECK(p.ui->message().find("stays in it") != std::string::npos);
	CHECK(p.item("alarm1").part.in == "circuit1");
	p.click("circuit:close");
	CHECK_FALSE(p.ui->locate("item:alarm1", x, y));
	// the timer at zero rings the alarm in the circuit: the circuit is what is shown
	p.click("speed:60");
	for (int frame = 0; !p.ui->paused(); ++frame) {
		REQUIRE_MESSAGE(frame < 60 * 30, "the alarm in the circuit never rang");
		p.ui->frame(1.0 / 60.0);
	}
	CHECK(p.ui->message().find("alarm1 rang: timer1 at 00:00:00.000") != std::string::npos);
	p.click("pause"); // answered
	// nested: the circuit and the monitor into another
	p.click("item:circuit1");
	p.click_with("item:monitor1", lab::Ui::ModShift);
	p.click("circuit:create");
	CHECK(p.item("circuit1").part.in == "circuit2");
	p.click("part:open");
	p.click("item:circuit1"); // inside the outer one
	p.click("part:open");
	CHECK(reach::locate(*p.ui, "item:timer1", x, y));
	CHECK(reach::locate(*p.ui, "circuit:up", x, y));
	p.click("circuit:up");
	CHECK(reach::locate(*p.ui, "item:circuit1", x, y));
	CHECK_FALSE(p.ui->locate("item:timer1", x, y));
	p.click("circuit:close");
	// given back, from the readout
	p.click("item:circuit2");
	p.click("part:give_back");
	CHECK(p.item("circuit1").place == "bench");
	CHECK(p.item("monitor1").place == "bench");
	p.click("item:circuit1");
	p.click("part:give_back");
	CHECK(p.item("timer1").place == "bench");
	CHECK(p.item("alarm1").place == "bench");
	CHECK(p.item("monitor2").place == "bench");
	well_formed(p.ui->draw());
}

TEST_CASE("ui: a person makes a controller, lets it sense the flask, holds it at 60 C and rigs it to the burner; at 600x the flask is held there (Stage 26)") {
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:burner", "item:flask");
	p.drag("item:acid", "square:21,27");
	p.drag("item:acid", "item:flask");
	p.click("panel:pour");
	p.drag("drawer:controller", "square:15,16");
	CHECK(p.ui->message().find("sensing port") != std::string::npos);
	p.drag("sense:controller1", "item:flask");
	p.click("edit:kind:vessel");
	p.click("edit:quantity:celsius");
	p.click("edit:speed:fast");
	p.click("edit:value:0");
	p.ui->key(lab::Ui::KeyText, '6');
	p.ui->key(lab::Ui::KeyText, '0');
	p.click("edit:set");
	CHECK(p.ui->message().empty());
	CHECK(p.item("controller1").part.watching);
	CHECK(p.item("controller1").part.target == 60.0);
	CHECK(p.item("controller1").part.speed == 2);
	CHECK_FALSE(p.item("controller1").part.tuned); // nothing rigged yet
	p.drag("port:controller1", "item:burner"); // no settings: the valve follows its level
	CHECK(p.ui->message().empty());
	CHECK(p.item("controller1").part.trying); // its trial runs beside the lab, untuned meanwhile (Stage 39)
	p.click("speed:600");
	for (int frame = 0; frame < 60 * 10; ++frame) { // ten seconds of a person's watching: 100 minutes of the lab
		p.ui->frame(1.0 / 60.0);
	}
	CHECK(p.item("controller1").part.tuned);
	// (Stage 514: 60 C takes 7 W and a Bunsen's least flame is many times that, so it is opened and shut: the water
	// swings by 0.4 C in steps of a second and 1.5 C in steps of ten, at 600x. Stage 441: its steam condenses on its upper
	// wall, 53 C where it was 33, and it cools twice as fast: 59.7 to 62.2 C in steps of ten, 60.7 in the mean as before.
	// So what it is held at is read over a hundred minutes more, and not at one moment of the swing: the user's, 2026-12-17)
	constexpr int WATCHED = 60 * 10;
	double sum = 0.0, off = 0.0;
	for (int frame = 0; frame < WATCHED; ++frame) {
		p.ui->frame(1.0 / 60.0);
		const double t = p.item("flask").celsius;
		sum += t;
		off = std::max(off, std::fabs(t - 60.0));
	}
	MESSAGE("the flask held at " << sum / WATCHED << " C in the mean, at most " << off << " C off; the controller's level " << p.item("controller1").part.level);
	CHECK(std::fabs(sum / WATCHED - 60.0) < 1.0);
	CHECK(off < 2.5);
	well_formed(p.ui->draw());
}

int body_of(const lab::OpticsScene &scene, const std::string &id) {
	// (Stage 61: a supply's box in Supplies has the id its first copy has: the copy's body is the one off that panel)
	namespace L = lab::optics_layout;
	const int first = lab::optics_body(scene, id);
	if (first < 0) {
		return first;
	}
	const float wanted = scene.table[static_cast<size_t>(L::HEADER_VECS + first * L::BODY_VECS + L::IDS) * 4];
	for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
		const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
		if (scene.table[at + static_cast<size_t>(L::IDS) * 4] == wanted && scene.table[at + static_cast<size_t>(L::RECT) * 4] >= 240.0f) {
			return b;
		}
	}
	return first;
}

TEST_CASE("ui: a vessel carried over another is poured by hand: held, it goes to where its lip is over the other's mouth and turns about its lip, and pours once its liquid reaches the lip; let go, it turns back and is in the hand again; the right button's menu sets it upside down (Stage 27, Stage 31)") {
	Player p;
	p.drag("item:flask", "square:25,23");
	p.drag("item:acid", "square:18,23");
	float ax = 0, ay = 0, fx = 0, fy = 0;
	p.at("item:acid", ax, ay);
	p.at("item:flask", fx, fy);
	p.ui->pointer(ax, ay, true); // picked up
	p.ui->pointer(ax, ay, false);
	for (int k = 1; k <= 20; ++k) {
		p.ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
		p.ui->frame(1.0 / 60.0);
	}
	CHECK(p.item("flask").liquid_ml == 0.0);
	const double all_acid = p.item("acid").liquid_ml;
	p.ui->pointer(fx, fy, true); // held over the flask: to the pouring place, then tilting further each frame
	for (int k = 0; k < 15; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	// a quarter of a second in: on its way to the pouring place and turning, its liquid not yet at its lip (the bottle
	// is half full), nothing poured
	const lab::ItemView early = p.item("acid");
	CHECK(early.pours_into >= 0);
	CHECK(early.tilt > 0.2);
	CHECK(early.tilt < 0.95);
	CHECK(early.turn > 0.3);
	CHECK(early.head_cm <= 0.0);
	CHECK(p.item("flask").liquid_ml == 0.0);
	for (int k = 0; k < 16; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	// (Stage 174) half a second in: at the pouring place, turned to where its liquid first leaves its lip
	const lab::ItemView there = p.item("acid");
	CHECK(there.tilt > early.tilt);
	CHECK(there.head_cm > 0.0);
	{
		// drawn turned about its lip, which is over the middle of the flask's mouth, a little above it
		const lab::OpticsScene &scene = p.ui->optics();
		const int body = body_of(scene, "acid");
		REQUIRE(body >= 0);
		const double *lie = &scene.lies[static_cast<size_t>(body) * lab::optics_layout::SHAPE_BLOCK * 4];
		CHECK(lie[3] == doctest::Approx(there.turn).epsilon(1e-6)); // (it came from the left: it pours from its right lip, clockwise)
		float flask_x = 0, flask_y = 0;
		p.at("item:flask", flask_x, flask_y);
		CHECK(lie[4] == doctest::Approx(flask_x).epsilon(0.01));
		CHECK(lie[5] < flask_y);
		CHECK(lab::check_O1(scene) == "");
	}
	for (int k = 0; k < 45; ++k) { // (Stage 1754: 0.77 s into the plan, its top at 0.375 s: 1.27 s from the press at 60 frames a second) // [1754 C: the plan's 1.5 s: hold and die-away, user 12-30 10:48:26Z]
		p.ui->frame(1.0 / 60.0);
	}
	// held 1.27 s (Stage 1754: the plan's 0.77 s): its liquid over the lip and running, at the most the plan's top, 1.5 times
	// its mean, all of it over 1.5 s: all mL/s; the bottle short of its full tilt
	CHECK(p.item("acid").tilt < 1.0);
	CHECK(p.item("acid").head_cm > 0.0);
	CHECK(p.item("acid").pours_ml_s > 10.0);
	CHECK(p.item("acid").pours_ml_s <= 0.96 * all_acid); // (Stage 1754, group D: the plan's top is all / (0.75 x 1.5 s) = 0.889 x all; 8 % over it is 0.96 x all, as ui.23's bound: main's 105 was the 5 s plan's)
	const double running_at = p.item("acid").pours_ml_s;
	const double running = p.item("flask").liquid_ml;
	CHECK(running > 5.0);
	const double held_at = p.item("acid").tilt;
	p.ui->pointer(fx, fy, false); // let go: it turns back upright, and the pour ends in the hand
	for (int k = 0; k < 10; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	// (Stage 174: slowly while its liquid runs, the stream dying away; then fast) (Stage 1754: 10 frames are 0.17 s of the 0.3 s it dies away
	// over, as Stage 1739's 10 frames at twice the clock were of its 0.6 s: the same share of it)
	CHECK(p.item("acid").tilt < held_at);
	CHECK(p.item("acid").tilt > 0.5 * held_at);
	CHECK(p.item("acid").pours_ml_s < running_at);
	CHECK(p.item("acid").pours_into >= 0); // (on its way back)
	for (int k = 0; k < 230; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	CHECK(p.item("acid").tilt == 0.0);
	CHECK(p.item("acid").pours_into < 0);
	const double poured = p.item("flask").liquid_ml;
	CHECK(poured >= running);
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	CHECK(p.item("flask").liquid_ml == doctest::Approx(poured).epsilon(1e-3));
	// the right button: the full menu; upside down, with its cap shut
	p.ui->pointer(fx, fy, true, lab::Ui::ModRight);
	p.ui->pointer(fx, fy, false, lab::Ui::ModRight);
	p.click("panel:invert");
	CHECK(p.item("acid").inverted);
	CHECK(p.item("acid").cap == 0.0);
	p.click("cap:acid@0.5"); // its cap, in the readout: half open
	CHECK(p.item("acid").cap == doctest::Approx(0.5).epsilon(0.02));
	const double before = p.item("flask").liquid_ml;
	for (int k = 0; k < 120; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	CHECK(p.item("flask").liquid_ml > before + 2.0);
	well_formed(p.ui->draw());
}

// (Stage 174) A hand's pour as the screen shows it, frame by frame: how fast the vessel turns (degrees a second) and
// how fast its middle moves (pixels a second), from the scene's lie of its body; and what runs.
struct HandFrame {
	bool down = false;
	double lab_s = 0.0, tilt = 0.0, angle = 0.0, x = 0.0, y = 0.0, flow = 0.0, liquid = 0.0;
	bool aloft = false;
};
HandFrame hand_frame(Player &p, const std::string &id, bool down, int64_t from_ticks) {
	HandFrame h;
	h.down = down;
	const lab::ItemView v = p.item(id);
	h.lab_s = static_cast<double>(p.ui->lab().view().ticks - from_ticks) / 6.0e7;
	h.tilt = v.tilt;
	h.flow = v.pours_ml_s + v.drips_ml_s;
	h.liquid = v.liquid_ml;
	h.aloft = !v.aloft.empty();
	const lab::OpticsScene &scene = p.ui->optics();
	const int body = body_of(scene, id);
	if (body >= 0) {
		const double *lie = &scene.lies[static_cast<size_t>(body) * lab::optics_layout::SHAPE_BLOCK * 4];
		const double dx = lie[8] + lie[10] / 2.0 - lie[4], dy = lie[9] + lie[11] / 2.0 - lie[5];
		h.angle = lie[3] * 180.0 / 3.141592653589793;
		h.x = lie[4] + dx * lie[6] - dy * lie[7];
		h.y = lie[5] + dx * lie[7] + dy * lie[6];
	}
	return h;
}
// The largest change from one frame to the next in how fast it turns (degrees a second) and its middle moves
// (pixels a second), while it is turned (upright, in the hand, its rectangle stands on whole pixels); and how many
// frames turned it back while the button was held.
struct Smooth {
	double turning = 0.0, moving = 0.0;
	int back_while_held = 0;
};
Smooth smooth_of(const std::vector<HandFrame> &f) {
	Smooth s;
	for (size_t k = 2; k < f.size(); ++k) {
		const HandFrame &a = f[k - 2], &b = f[k - 1], &c = f[k];
		if (a.angle == 0.0 || b.angle == 0.0 || c.angle == 0.0) {
			continue;
		}
		s.turning = std::max(s.turning, std::fabs((c.angle - b.angle) - (b.angle - a.angle)) * 60.0);
		s.moving = std::max(s.moving, std::hypot((c.x - b.x) - (b.x - a.x), (c.y - b.y) - (b.y - a.y)) * 60.0);
		s.back_while_held += c.down && b.down && c.angle < b.angle - 1.0e-9 ? 1 : 0;
	}
	return s;
}

TEST_CASE("ui: where the hand's approach hands over to its pour no frame is a jerk: the turn's and the move's speed change by under ten a frame, from the hand's place at its lip on, at 60 and 45 frames a second, the bottle as it stands and with 30 mL left (Stage 1673)") {
	// (Judge, on the user's behalf, 2026-12-28: "the easing must not move the jerk to frames nobody checks": the largest change of how fast it turns
	// and moves is read in each frame from the click, and the window from where the hand stands at its pouring place is held to the limit of main's
	// own, 10; and the pour begins within a second)
	for (const double keep : { 0.0, 30.0 }) {
		for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
			CAPTURE(keep);
			CAPTURE(dt);
			Player p;
			p.drag("item:flask", "square:25,23");
			p.drag("item:acid", "square:18,23");
			if (keep > 0.0) {
				std::string why;
				REQUIRE_MESSAGE(p.ui->lab().command(R"({"do": "pour", "from": "acid", "to": "flask", "ml": )" + std::to_string(p.item("acid").liquid_ml - keep) + "}", why), why);
			}
			float ax = 0, ay = 0, fx = 0, fy = 0;
			p.at("item:acid", ax, ay);
			p.at("item:flask", fx, fy);
			p.ui->pointer(ax, ay, true);
			p.ui->pointer(ax, ay, false);
			for (int k = 1; k <= 20; ++k) {
				p.ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
				p.ui->frame(1.0 / 60.0);
			}
			const int64_t pressed = p.ui->lab().view().ticks + 30000000;
			p.ui->pointer(fx, fy, true);
			std::vector<HandFrame> frames;
			int out_at = -1, arrived = -1;
			const int n = static_cast<int>(2.0 / dt);
			for (int k = 0; k < n; ++k) {
				p.ui->frame(dt);
				frames.push_back(hand_frame(p, "acid", true, pressed));
				const HandFrame &h = frames.back();
				if (out_at < 0 && k > 0 && (h.flow > 0.0 || h.aloft)) {
					out_at = k;
				}
			}
			p.ui->pointer(fx, fy, false);
			REQUIRE(out_at > 0);
			for (int k = 1; k < n; ++k) {
				if (arrived < 0 && frames[static_cast<size_t>(k)].angle > 45.0 && std::abs(frames[static_cast<size_t>(k)].angle - frames[static_cast<size_t>(k - 1)].angle) < 0.05 * dt * 60.0) {
					arrived = k;
				}
			}
			REQUIRE(arrived > 0);
			const Smooth held = smooth_of(std::vector<HandFrame>(frames.begin() + std::max(0, arrived - 2), frames.end())); // (from two frames before it: its own frame is judged)
			const Smooth whole = smooth_of(std::vector<HandFrame>(frames.begin(), frames.end()));
			MESSAGE("hand-over, " << keep << " mL kept, " << 1.0 / dt << " fps: at its place at frame " << arrived << ", the first liquid at frame " << out_at << " (" << static_cast<double>(out_at) * dt
				<< " s of the screen's); from there its turning's speed changes by " << held.turning << " deg/s and its middle's by " << held.moving << " px/s a frame at the most; from the click " << whole.turning << " and " << whole.moving);
			CHECK(held.turning < 10.0);
			CHECK(held.moving < 10.0);
			CHECK(static_cast<double>(out_at) * dt < 1.0);
		}
	}
}

TEST_CASE("ui: a hand's pour takes two seconds of the lab's clock from the press whatever is in it: to the pouring place in half a second of the screen's, nothing out before it is there; then the plan's one and a half seconds: the stream climbs in a bell to one and a half times the mean flow, falls to the line and ends there, the vessel turning and moving without a jump in its speed and never back while held; held still, its pour bar's second first (Stage 172, 174, 345, 1754)") {
	for (const double keep : { 0.0, 30.0 }) { // the bottle as it stands (some 240 mL), and with 30 mL left in it
		CAPTURE(keep);
		Player p;
		p.drag("item:flask", "square:25,23");
		p.drag("item:acid", "square:18,23");
		if (keep > 0.0) {
			std::string why;
			REQUIRE_MESSAGE(p.ui->lab().command(R"({"do": "pour", "from": "acid", "to": "flask", "ml": )" + std::to_string(p.item("acid").liquid_ml - keep) + "}", why), why);
		}
		float ax = 0, ay = 0, fx = 0, fy = 0;
		p.at("item:acid", ax, ay);
		p.at("item:flask", fx, fy);
		p.ui->pointer(ax, ay, true); // picked up
		p.ui->pointer(ax, ay, false);
		for (int k = 1; k <= 20; ++k) {
			p.ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
			p.ui->frame(1.0 / 60.0);
		}
		const double all = p.item("acid").liquid_ml;
		// (Stage 345) held still, its bar's second: the pour as it was, half a second of the lab's clock later (at the
		// bar's second, its five seconds a press's, the hand's half second to the lip within them)
		const int64_t pressed = p.ui->lab().view().ticks + 30000000;
		p.ui->pointer(fx, fy, true);
		std::vector<HandFrame> frames;
		int arrived = -1; // the frame it stands at its pouring place, turned to where its liquid first leaves its lip
		int out_at = -1; // (Stage 1673) the first frame with liquid out of its lip: where the approach hands over to the plan
		for (int k = 0; k < 480; ++k) {
			p.ui->frame(1.0 / 60.0);
			frames.push_back(hand_frame(p, "acid", true, pressed));
			if (out_at < 0 && k > 0 && (frames[static_cast<size_t>(k)].flow > 0.0 || frames[static_cast<size_t>(k)].aloft)) {
				out_at = k;
			}
		}
		// its arrival is the hand's own: the first frame it stands at its pouring place, turned to where its liquid leaves its lip: its angle
		// changes by less than 0.05 degrees in a frame (as on main, where it rested; now the plan follows the approach with no rest between, and
		// the hand comes to stand there in the half second, the frame the first liquid is out being the next)
		REQUIRE(out_at > 0);
		for (int k = 1; k < 480; ++k) {
			if (arrived < 0 && frames[static_cast<size_t>(k)].angle > 45.0 && std::abs(frames[static_cast<size_t>(k)].angle - frames[static_cast<size_t>(k - 1)].angle) < 0.05) {
				arrived = k;
			}
		}
		p.ui->pointer(fx, fy, false);
		for (int k = 0; k < 60; ++k) {
			p.ui->frame(1.0 / 60.0);
			frames.push_back(hand_frame(p, "acid", false, pressed));
		}
		// to the pouring place in half a second of the screen's, and nothing out before it is there
		REQUIRE(arrived > 0);
		CHECK(arrived <= out_at); // (it stands there before the first of it is out)
		for (int k = 0; k < arrived; ++k) { // (the hand's own: nothing out before it begins to tip)
			CHECK(frames[static_cast<size_t>(k)].flow == 0.0);
			CHECK_FALSE(frames[static_cast<size_t>(k)].aloft);
		}
		CHECK(arrived <= 32); // (Stage 1673: the bar's wait is half a second now, the approach's own: no rest between, so its arrival is the first of it out)
		double first = -1.0, most = 0.0, most_at = 0.0, early = 0.0, at_four_and_a_half = -1.0, out_by_five = -1.0, last_flow = 0.0, steepest = 0.0, flow_was = 0.0;
		int rose_late = 0, fell_early = 0;
		double left_was = all;
		for (const HandFrame &h : frames) {
			if (!h.down) {
				break;
			}
			const bool out = h.flow > 0.0 || h.aloft || h.liquid < left_was - 1.0e-6;
			first = first < 0.0 && out ? h.lab_s : first;
			if (h.flow > most) {
				most = h.flow;
				most_at = h.lab_s;
			}
			if (h.flow > 0.0 && flow_was > 0.0) {
				steepest = std::max(steepest, std::fabs(h.flow - flow_was));
				// (against its way by more than a hundredth of its most in a frame)
				rose_late += h.lab_s > 1.2 && h.flow > flow_was + 0.01 * all / 2.5 ? 1 : 0; // (by hand, the plan's bell from its own start: up to 0.375 s, held to 1.125 s (what the lab lags is made up there, a little higher), and its descent to the end at 1.5 s) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
				fell_early += h.lab_s > 0.1 && h.lab_s < 0.35 && h.flow < flow_was - 0.01 * all / 2.5 ? 1 : 0; // (up all the way to the top, reached 0.38 s into the plan) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
			}
			flow_was = h.flow;
			early = h.lab_s <= 0.03 ? std::max(early, h.flow) : early; // (the plan's first frames: a bell's foot) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
			if (h.lab_s >= 1.0 && at_four_and_a_half < 0.0) { // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
				at_four_and_a_half = h.liquid; // (read at 1 s into the plan: by hand 0.81 of it out) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
			}
			if (h.lab_s >= 2.1 && out_by_five < 0.0) { // (the aim, the plan's 1.5 s, and a tenth) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
				out_by_five = all - h.liquid;
			}
			last_flow = h.flow > 0.0 || h.liquid < left_was - 1.0e-3 ? h.lab_s : last_flow; // (the last of it leaving the vessel, a thousandth of a mL a frame at least: the vessel's own evaporation is 2e-7; what is in the air falls on) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
			left_was = h.liquid;
		}
		const double peak = all / (0.75 * 1.5); // (the bell's top by hand: its area is 0.75 of the plan's 1.5 s, all of it out within) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		const Smooth s = smooth_of(frames);
		MESSAGE(all << " mL: at its pouring place in " << arrived + 1 << " frames; the first out at " << first << " s; the most " << most << " mL/s at " << most_at << " s (the plan's " << peak << " at 2.5); in its first second at the most "
					<< early << "; out by five seconds " << out_by_five << " mL; the last of it at " << last_flow << " s; its turning's speed changed by " << s.turning << " deg/s in a frame at the most, its middle's by " << s.moving << " px/s; steepest " << steepest << " of the most " << peak << " mL/s");
		CHECK(first >= 0.0); // (the plan's first frames, from the aim's end: by hand 0.017 s) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(first < 0.12); // (the bell's foot: a 30 mL crucible's first frame out at 0.1 s) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(most <= 1.095 * peak); // [1754 E pending Judge: was 1.08; the plan's steepest reads 1.0907; user 2026-12-31T20:40:29Z "yes, land it"] // (the plan's top, by hand: all / (0.75 x 1.5 s); what the lab lags is made up a little higher) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(most >= 0.92 * peak); // (the plan wins over the law: 2.18 times it for the 240.9 mL bottle, Stage 1754) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(most_at - first > 0.35); // (by hand the top is reached 0.375 s into the plan and held to 1.125 s) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(most_at - first < 1.15); // (from the first liquid out, as the last is: the lab's clock here starts 4 to 6 frames before the lip's first drop; read 1.10 s from it) // (the bell climbs 0.375 s and falls 0.375 s: its top lies between 0.375 s and 1.125 s) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(early < 0.03 * peak); // it starts slow: nothing in the aim // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(steepest < 0.08 * peak); // and smoothly: no jump in it (the bell's rise a frame at 60 a second: 0.067 of the top) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(rose_late == 0); // down all the way from its most
		CHECK(fell_early == 0); // and up all the way to it
		CHECK(at_four_and_a_half > 0.2 * all); // not out before its time: by hand 0.72 of it out at 1 s into the plan, 0.28 left // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(at_four_and_a_half < 0.4 * all); // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(out_by_five > 0.995 * all); // and out by 2.1 s, but what its lip keeps // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		// (Judge, 2026-12-31: a second bound, from the press, named from its parts: the 0.5 s to the pouring place, the lip's 0.1 s to its first drop, the plan's 1.5 s and a frame; `pressed` is 0.5 s after the press) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(0.5 + last_flow <= 0.5 + 0.1 + 1.5 + 1.0 / 60.0 + 1.0e-6); // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(last_flow - first > 1.3); // (the pour runs 1.5 s from its first liquid out) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(last_flow - first <= 1.5 + 1.0 / 60.0 + 1.0e-6); // (read from its first liquid out: the lab's clock here starts 4 to 6 frames before the lip's first drop) // (the user, 2026-12-28T19:00:59Z: "the entire pour last 1.5 seconds and not any longer"; 2026-12-30T09:11:03Z: "time and target line strictly enforced": at the plan's last step what is owed to a drop leaves) // [1754 E: ui.23 on the plan: 1.5 s, user 12-28 19:00:59Z, 12-30 10:48:26Z]
		CHECK(p.item("acid").tilt < 1.0); // (let go: on its way back)
		// no jump in how fast it turns or moves: at the most what its moves' own curves change by in a frame (the whole
		// way, some 90 degrees, in half a second: 12 x 90 / 0.5^2 deg/s^2, 72 deg/s in a frame); the old hand's jumps were
		// 110 deg/s and more, where it began to turn and where it came upright
		CHECK(s.turning < 75.0);
		CHECK(s.moving < 120.0);
		CHECK(s.back_while_held == 0);
		// and at its pouring place, held, from the first drop past the last (the user's fourth look, 2026-12-05: "After
		// the last drop, the vessel jerks suddenly to move the lip above the exact center of the target liquid"): the
		// hand follows its stream's reach as it follows its tilt, so a step in what runs is no jump in where it is (it
		// was 85 px/s in a frame where the lip's film took hold of its last drops; 2 now)
		const Smooth held = smooth_of(std::vector<HandFrame>(frames.begin() + arrived, frames.begin() + 480));
		MESSAGE("held at its pouring place: its turning's speed changed by " << held.turning << " deg/s in a frame at the most, its middle's by " << held.moving << " px/s");
		CHECK(held.turning < 10.0); // (5.2: where the approach hands over to the plan, its follower starting from rest)
		CHECK(held.moving < 10.0);
	}
}

// (Stage 345, GAME_SPEC §13, To a mark; the user, 2026-12-08) A hand's pour with its bar: the bottle carried over the
// flask and pressed there; the bar's foot at the press, BAR_PX (300) tall for what the bottle holds to its brim.
// (Stage 381) where a lock onto stops at heights ys puts a pointer at y: the nearest within 6 px and within a third of
// the way to its nearest other stop (one within a pixel of it is one with it); none: y
float bar_lock(const std::vector<float> &ys, float y) {
	float best = y, off = 1e9f;
	for (size_t k = 0; k < ys.size(); ++k) {
		float reach = 6.0f;
		for (size_t j = 0; j < ys.size(); ++j) {
			const float apart = std::fabs(ys[j] - ys[k]);
			reach = j != k && apart >= 1.0f ? std::min(reach, apart / 3.0f) : reach;
		}
		if (std::fabs(y - ys[k]) <= reach && std::fabs(y - ys[k]) < off) {
			off = std::fabs(y - ys[k]);
			best = ys[k];
		}
	}
	return best;
}

struct BarPour {
	Player p;
	float fx = 0, fy = 0;
	// (Stage 381) the pour bar's foot, at the pivot the bottle turns about; what the bottle and the flask held at the press
	float foot = 0;
	double from0 = 0.0, into0 = 0.0;
	std::string into = "flask"; // (Stage 381) what it pours into
	// (`press_dx`: pressed that far right of the target's middle; the bottle hung there pours from its left lip)
	explicit BarPour(float zoom = 0.0f, int acid_col = 18, const std::string &target = "flask", float press_dx = 0.0f, bool lab_stands = false, const std::string &also = "") : into(target) {
		if (!also.empty()) { // (a second vessel on the bench, put there before the bottle is taken up)
			p.drag("item:" + also, "square:31,23");
		}
		p.drag("item:" + into, "square:25,23");
		p.drag("item:acid", "square:" + std::to_string(acid_col) + ",23");
		if (zoom > 0.0f) { // (the room seen closer, at the flask)
			float zx = 0, zy = 0;
			p.at("item:" + into, zx, zy);
			p.ui->zoom(zx, zy, zoom);
			p.ui->frame(1.0 / 60.0);
		}
		float ax = 0, ay = 0;
		p.at("item:acid", ax, ay);
		p.at("item:" + into, fx, fy);
		fx += press_dx;
		p.ui->pointer(ax, ay, true); // picked up
		p.ui->pointer(ax, ay, false);
		for (int k = 1; k <= 20; ++k) {
			p.ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
			p.ui->frame(1.0 / 60.0);
		}
		from0 = p.item("acid").liquid_ml;
		into0 = p.item(into).liquid_ml;
		if (lab_stands) { // (Stage 1709: the clock held, so the bars' height is read with no liquid on the move)
			p.click("pause");
			REQUIRE(p.ui->paused());
			p.ui->pointer(fx, fy, false);
		}
		p.ui->pointer(fx, fy, true);
		p.ui->frame(1.0 / 60.0);
		float bx = 0, by = 0;
		if (p.ui->locate("pourbar", bx, by)) {
			foot = by + 150.0f;
		}
	}
	// (Stage 1685) the press's x is the pair's centre line, and the mL column's side until the pointer is 5 px past it:
	// these cases read the bar's marks there, as the pair's mL column
	void frames(int n, float x, float y, bool down = true) {
		for (int k = 0; k < n; ++k) {
			p.ui->pointer(x, y, down);
			p.ui->frame(1.0 / 60.0);
		}
	}
	float mark_y(double printed) {
		float x = 0, y = 0;
		REQUIRE_MESSAGE(reach::locate(*p.ui, "pourbar:mark@" + std::to_string(printed), x, y), "no mark " << printed);
		return y;
	}
	float target_y() {
		float x = 0, y = 0;
		REQUIRE(reach::locate(*p.ui, "pourbar:target", x, y));
		return y;
	}
	double flow() { return p.item("acid").pours_ml_s + p.item("acid").drips_ml_s; }
	// (Stage 381) every target either bar locks onto, true mL to be left in the bottle, from the bottom up: its foot,
	// the bottle's marks, the flask's marks at what would leave it there, and what the bottle holds now
	std::vector<double> stops() {
		const lab::glass::Vessel *from = lab::glass::find("bottle", 500);
		const ItemView flask = p.item(into);
		const lab::glass::Vessel *to = lab::glass::find(flask.glassware, flask.nominal_ml);
		const double most = p.item("acid").liquid_ml;
		std::vector<double> out{ 0.0, most };
		for (const lab::glass::Vessel::Mark &m : from->marks) {
			const double at = m.ml / p.item("acid").print_scale;
			if (at > 0.0 && at < most) {
				out.push_back(at);
			}
		}
		for (const lab::glass::Vessel::Mark &m : to->marks) {
			const double at = into0 + from0 - m.ml / flask.print_scale;
			if (at > 0.0 && at < most) {
				out.push_back(at);
			}
		}
		std::sort(out.begin(), out.end());
		return out;
	}
	float bar_y(double ml) { return foot - static_cast<float>(ml / lab::glass::find("bottle", 500)->capacity() * 300.0); }
	// where the pour bar's target stands with the pointer at a height on it (under what the bottle holds)
	float expect_at(float y) {
		std::vector<float> ys;
		for (const double at : stops()) {
			ys.push_back(bar_y(at));
		}
		return bar_lock(ys, y);
	}
	// what it holds, as its marks read it (a value printed stands at its true volume over its print's scale)
	double printed() { return p.item("acid").liquid_ml * p.item("acid").print_scale; }
};

TEST_CASE("ui: a hand's pour is twice as quick as it was: held still, all of it is out by two and three quarter seconds of the screen's clock from the press (Stage 1673; the user, 2026-12-27, play note 8)") {
	Player p;
	p.drag("item:flask", "square:25,23");
	p.drag("item:acid", "square:18,23");
	float ax = 0, ay = 0, fx = 0, fy = 0;
	p.at("item:acid", ax, ay);
	p.at("item:flask", fx, fy);
	p.ui->pointer(ax, ay, true); // picked up
	p.ui->pointer(ax, ay, false);
	for (int k = 1; k <= 20; ++k) {
		p.ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
		p.ui->frame(1.0 / 60.0);
	}
	const double all = p.item("acid").liquid_ml;
	p.ui->pointer(fx, fy, true);
	int empty_frame = -1;
	for (int k = 1; k <= 600; ++k) {
		p.ui->frame(1.0 / 60.0);
		if (empty_frame < 0 && p.item("acid").liquid_ml < 0.005 * all) {
			empty_frame = k;
		}
	}
	MESSAGE(all << " mL: all but its lip's out at " << empty_frame / 60.0 << " s of the screen's clock from the press");
	CHECK(empty_frame > 0);
	CHECK(empty_frame < 165); // (was 5.2 s, 313 frames: half of it is 157; measured 158, 2.6 s: the half second's wait and the plan's five lab seconds at twice the speed; Judge, 2026-12-28)
}

// (Stage 1673; Judge, 2026-12-28: "a mark moved in mid-pour is what a player does all the time") the hand's pour begun again: a pour held
// at the foot of the bar, its mark moved up mid-pour (the bottle stops at the lip, waits, and pours on to the new mark): how fast the bottle turns
// and moves changes by under ten a frame, a full bottle at 60 and 45 frames a second
TEST_CASE("ui: a hand's pour begun again, the mark moved mid-pour, is no jerk: the turn's and the move's speed change by under ten a frame at 60 and 45 frames a second, a full bottle (Stage 1673)") {
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
		CAPTURE(dt);
		BarPour b;
		const float x = b.fx;
		std::vector<HandFrame> frames;
		const int64_t ticks0 = b.p.ui->lab().view().ticks;
		const auto frame = [&](float y, bool down) {
			b.p.ui->pointer(x, y, down);
			b.p.ui->frame(dt);
			frames.push_back(hand_frame(b.p, "acid", down, ticks0));
		};
		for (int k = 0; k < 900 && !(b.flow() > 5.0); ++k) {
			frame(b.fy, true);
		}
		REQUIRE_MESSAGE(b.flow() > 5.0, "the pour began");
		for (int j = 0; j < 20; ++j) {
			frame(b.fy, true);
		}
		const size_t moved_at = frames.size();
		// 120 px up the bar leaves a share of the bottle's brim; held there it waits, then pours on to it
		const float up = b.foot - 120.0f;
		const double before = b.p.item("acid").liquid_ml;
		for (int j = 0; j < 900 && !(b.flow() > 5.0 && j > 5); ++j) {
			frame(up, true);
		}
		for (int j = 0; j < 40; ++j) {
			frame(up, true);
		}
		const Smooth moved = smooth_of(std::vector<HandFrame>(frames.begin() + static_cast<std::ptrdiff_t>(moved_at > 2 ? moved_at - 2 : 0), frames.end()));
		MESSAGE((1.0 / dt) << " fps, the mark moved mid-pour at frame " << moved_at << " (" << before << " mL held then): its turning's speed changes by " << moved.turning << " deg/s and its middle's by " << moved.moving << " px/s a frame at the most");
		CHECK(moved.turning < 10.0);
		CHECK(moved.moving < 10.0);
	}
}

TEST_CASE("ui: a hand's pour re-aimed, the mark moved mid-pour, runs no frame above what the plan before it ran, the new plan's flow told from the first frame (Stage 1754; Judge, 2026-12-31)") {
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
		CAPTURE(dt);
		BarPour b;
		const float x = b.fx;
		for (int k = 0; k < 900 && !(b.flow() > 5.0); ++k) {
			b.p.ui->pointer(x, b.fy, true);
			b.p.ui->frame(dt);
		}
		REQUIRE_MESSAGE(b.flow() > 5.0, "the pour began");
		double before = 0.0;
		for (int j = 0; j < 20; ++j) {
			b.p.ui->pointer(x, b.fy, true);
			b.p.ui->frame(dt);
			before = std::max(before, b.flow());
		}
		const float up = b.foot - 60.0f;
		double after = 0.0, prev = b.flow(), rise = 0.0;
		for (int j = 0; j < 600; ++j) {
			b.p.ui->pointer(x, up, true);
			b.p.ui->frame(dt);
			after = std::max(after, b.flow());
			rise = std::max(rise, b.flow() - prev);
			prev = b.flow();
		}
		MESSAGE("largest rise in a frame " << rise << " mL/s");
		MESSAGE((1.0 / dt) << " fps: " << before << " mL/s before the mark moved, at most " << after << " after");
		CHECK(rise < 40.0); // [1754 E: no frame leaps up (214 mL/s in one frame on a build that tells the last plan's flow after a move; 11.5 now), user 2026-12-30]
		CHECK(after <= before * 1.02 + 0.01); // [1754 E: the lab's flow after a moved mark never leaps over the plan's before it (a frame at 218 against 135 was the jerk), user 2026-12-30]
	}
}

// (Stage 1673; Judge, 2026-12-28) the frames from a let-go on, judged: the let-go's own frames (the frame the cut of the turning speed falls in and the one after,
// the second difference of an angle reaching two frames back) by a rule with no number in it: the change of the turning speed is no more than LET_GO_SLACK times the turning speed of
// the frame before the cut (the bottle stops, it is not thrown back; both frames of the cut are held to the speed before it: the second frame's own
// speed before is already the stopped bottle's, near 0, where a ratio says nothing), the same for the middle's speed; every other frame from there on by the limit, the change of the
// turning speed and of the middle's under `limit` a frame (deg/s, px/s as `smooth_of` reads them). Written after the numbers. (Stage 1739; the user, 2026-12-29T20:38:42Z: the bottle
// eases upright from the let-go in one law at a held acceleration, the whole way 0.55 s)
// (Judge, 2026-12-28, after these numbers: 1.02: the dying-away begins in the let-go's own frame, the bottle turning back at up to 0.8 % of its speed and the middle
// moving on by up to 1.45 %; the number is his, kept in Stage 1739)
constexpr double LET_GO_SLACK = 1.02;
struct LetGoJudged {
	int cut_fails = 0, other_turn_fails = 0, other_move_fails = 0;
	double cut_turn = 0.0, cut_turn_before = 0.0, cut_move = 0.0, cut_move_before = 0.0, other_turn = 0.0, other_move = 0.0;
	size_t other_at = 0;
	double frame[2][4] = {}; // (the two frames of the let-go: the turning's change and its speed before, the middle's change and its speed before)
};
LetGoJudged judge_let_go(const std::vector<HandFrame> &f, size_t let_go, double limit, double move_limit = -1.0) {
	const double move_cap = move_limit < 0.0 ? limit : move_limit;
	LetGoJudged j;
	double base_turn = 0.0, base_move = 0.0; // (the speeds before the cut: what both of its frames are held to)
	for (size_t k = std::max<size_t>(let_go, 2); k < f.size(); ++k) {
		const HandFrame &a = f[k - 2], &b = f[k - 1], &c = f[k];
		if (a.angle == 0.0 || b.angle == 0.0 || c.angle == 0.0) {
			continue;
		}
		const double turn = std::fabs((c.angle - b.angle) - (b.angle - a.angle)) * 60.0, before = std::fabs(b.angle - a.angle) * 60.0;
		const double move = std::hypot((c.x - b.x) - (b.x - a.x), (c.y - b.y) - (b.y - a.y)) * 60.0, move_before = std::hypot(b.x - a.x, b.y - a.y) * 60.0;
		if (k <= let_go + 1) {
			const double row[4] = { turn, before, move, move_before };
			std::copy(row, row + 4, j.frame[k - let_go]);
			if (k == let_go) {
				base_turn = before;
				base_move = move_before;
			}
			j.cut_turn = std::max(j.cut_turn, turn);
			j.cut_turn_before = std::max(j.cut_turn_before, before);
			j.cut_move = std::max(j.cut_move, move);
			j.cut_move_before = std::max(j.cut_move_before, move_before);
			j.cut_fails += (turn > base_turn * LET_GO_SLACK + 1.0e-9 ? 1 : 0) + (move > base_move * LET_GO_SLACK + 1.0e-9 ? 1 : 0);
		} else {
			j.other_turn_fails += turn >= limit ? 1 : 0;
			j.other_move_fails += move >= move_cap ? 1 : 0;
			if (std::max(turn, move) > std::max(j.other_turn, j.other_move)) {
				j.other_at = k - let_go;
			}
			j.other_turn = std::max(j.other_turn, turn);
			j.other_move = std::max(j.other_move, move);
		}
	}
	return j;
}

// (Stage 1739; Judge, q1993) the let-go's way back judged by rules with no number in them, of what the ease itself drives: the turn's own share (the item's tilt, 0 to 1 of where it stood
// at the let-go) never rises and never passes upright, and the angle shown never goes further than it stood nor past upright; the let-go's own next frame may drift on only as far as main's 1.02 rule.
// The middle is NOT judged: it swings with the turn about the hand's hold (the full aim's, by 0.14 px of 58.7 at 60 a second), which is printed (`swing`) and named in the TDD
// (Judge changed the measured point after seeing that figure: the middle is the wrong point, the build is not)
struct LetGoShape {
	int tips_on = 0, below_upright = 0, tilt_rises = 0, tilt_past = 0, drift = 0, swing = 0;
};
LetGoShape judge_shape(const std::vector<HandFrame> &f, size_t let_go) {
	LetGoShape j;
	const HandFrame &end = f.back();
	const auto dist = [&](size_t k) { return std::hypot(f[k].x - end.x, f[k].y - end.y); };
	bool shrunk = false;
	for (size_t k = let_go + 1; k < f.size(); ++k) {
		const double step = f[k].angle - f[k - 1].angle;
		if (k == let_go + 1) {
			j.drift += step > std::fabs(f[let_go].angle - f[let_go - 1].angle) * LET_GO_SLACK + 1.0e-9 ? 1 : 0;
		} else {
			j.tips_on += step > 1.0e-9 ? 1 : 0;
		}
		j.tilt_rises += (k >= let_go + 2 && f[k].tilt > f[k - 1].tilt + 1.0e-12) ? 1 : 0;
		j.tilt_past += (f[k].tilt > f[let_go].tilt + 1.0e-12 || f[k].tilt < -1.0e-12) ? 1 : 0;
		j.below_upright += f[k].angle < -1.0e-9 ? 1 : 0;
		if (dist(k) < dist(k - 1) - 1.0e-9) {
			shrunk = true;
		} else if (dist(k) > dist(k - 1) + 1.0e-9 && !shrunk) {
			++j.swing;
		}
	}
	return j;
}

TEST_CASE("ui: the way back judged by shape: a bottle that tips on for two frames, one whose way back begins outward for two frames, or one past upright fires the checks; one that eases back does not (Stage 1739)") {
	// (an angle turning 0.5 degree a frame to the let-go at frame 19; `out` frames of tipping on from `from`, then 5 degrees a frame down to `floor`)
	const auto way = [](int from, int out, double floor) {
		std::vector<HandFrame> f(40);
		double angle = 40.0;
		for (int k = 0; k < 40; ++k) {
			if (k < 20 || (k >= from && k < from + out)) {
				angle += 0.5;
			} else {
				angle = std::max(angle - 5.0, floor);
			}
			f[static_cast<size_t>(k)].angle = angle;
			f[static_cast<size_t>(k)].tilt = angle / 100.0;
			f[static_cast<size_t>(k)].x = 100.0 - angle;
			f[static_cast<size_t>(k)].y = 100.0;
		}
		return f;
	};
	const LetGoShape good = judge_shape(way(20, 0, 0.0), 19), tips = judge_shape(way(22, 2, 0.0), 19), outward = judge_shape(way(20, 2, 0.0), 19), upright = judge_shape(way(20, 0, -3.0), 19);
	CHECK(good.tips_on + good.tilt_rises + good.tilt_past + good.below_upright + good.drift == 0);
	CHECK(tips.tips_on > 0);
	CHECK(tips.tilt_rises > 0);
	CHECK(outward.drift + outward.tips_on > 0);
	CHECK(outward.tilt_past > 0);
	CHECK(upright.below_upright > 0);
	CHECK(upright.tilt_past > 0);
}

TEST_CASE("ui: the let-go judged: a bottle that only stops passes, one thrown back by more than its speed fires the first rule (at 5 % of its speed too), a step of 12 two frames later the second (Stage 1673)") {
	const auto line = [](int back_at, double after, int step_at) { // (an angle turning 0.2 degree a frame, until frame 20, then `after` degrees a frame; a step of 0.2 more from `step_at`)
		std::vector<HandFrame> f(40);
		double angle = 40.0;
		for (int k = 0; k < 40; ++k) {
			angle += k < back_at ? 0.2 : after + (step_at >= 0 && k >= step_at ? 0.2 : 0.0);
			f[static_cast<size_t>(k)].angle = angle;
			f[static_cast<size_t>(k)].x = 100.0;
			f[static_cast<size_t>(k)].y = 100.0;
		}
		return f;
	};
	const LetGoJudged stops = judge_let_go(line(20, 0.0, -1), 20, 10.0), thrown = judge_let_go(line(20, -0.1, -1), 20, 10.0), slight = judge_let_go(line(20, -0.01, -1), 20, 10.0), step = judge_let_go(line(20, 0.0, 22), 20, 10.0);
	CHECK(stops.cut_fails == 0);
	CHECK(stops.other_turn_fails == 0);
	CHECK(thrown.cut_fails == 1);
	CHECK(thrown.other_turn_fails == 0);
	CHECK(slight.cut_fails == 1);
	CHECK(step.cut_fails == 0);
	CHECK(step.other_turn_fails == 1);
}

// (Stage 1673; the review, 2026-12-29; Judge, 2026-12-29) a hand's pour frame is ONE frame and one batch: the frame's budget is the frame's (a clock that costs
// half a ms a read, a budget of 4 ms): the steps of its rounds took no more of it than the one budget and a piece (the minimum of one step, which the budget
// cannot go under); and a clock read that threw in a frame's steps (the host catches it and goes on) leaves the next frames as a twin's that never threw: the lab's clock
// advances as the twin's (the first two frames after the throw repay what a lost read cost, up to 1.6 times the twin's; the sum is the twin's within a quarter step), and the tilt follows
TEST_CASE("ui: a hand's pour frame is one frame, and its steps take no more than the budget and a piece; a clock read that threw leaves the next frames as a twin's that never threw (Stage 1673)") {
	BarPour b;
	double fake = 0.0;
	b.p.ui->set_clock([&] {
		fake += 0.5;
		return fake;
	});
	b.p.ui->set_budget(4.0);
	double most_used = 0.0;
	for (int k = 0; k < 60; ++k) {
		const uint64_t was = b.p.ui->frames_made();
		b.p.ui->pointer(b.fx, b.fy, true);
		b.p.ui->frame(1.0 / 60.0);
		CHECK(b.p.ui->frames_made() - was == 1);
		most_used = std::max(most_used, b.p.ui->budget_used_ms());
	}
	Player idle;
	double fake_idle = 0.0;
	idle.ui->set_clock([&] {
		fake_idle += 0.5;
		return fake_idle;
	});
	idle.ui->set_budget(4.0);
	idle.ui->frame(1.0 / 60.0);
	idle.ui->frame(1.0 / 60.0);
	const double piece = idle.ui->budget_used_ms();
	MESSAGE("the steps of a pour's frame took " << most_used << " ms of the budget of 4 at the most; a piece (a frame's steps when nothing is held) " << piece);
	REQUIRE(piece > 0.0);
	CHECK(most_used <= 4.0 + piece);
	// (a clock read that throws in a frame's steps: the host catches it and goes on; the thrower and a twin pressed alike, both with a clock that
	// reads the same; at a known frame (the 100th, a pour flowing) the thrower's next clock read throws; the 10 frames from the first one after it
	// go as the twin's: the time a lost read cost is repaid over the first two (each up to 1.6 times the twin's ticks), the rest advance as the twin's,
	// the sum over all of them is the twin's within a quarter step, and the tilt follows; a read after steps ran (the 6th) must not have them run twice)
	for (const int skip : { 0, 2, 5 }) { // (the read of the frame that throws: the first, or after some steps ran)
		CAPTURE(skip);
		BarPour thrower, twin;
		double fake_a = 0.0, fake_b = 0.0;
		int arm_in = -1; // (reads left before the throw: -1 none)
		int threw_at = -1, frame_now = -1;
		thrower.p.ui->set_budget(4.0);
		twin.p.ui->set_budget(4.0);
		thrower.p.ui->set_clock([&] {
			if (arm_in == 0) {
				arm_in = -1;
				threw_at = frame_now;
				throw std::runtime_error("a read threw");
			}
			arm_in -= arm_in > 0 ? 1 : 0;
			fake_a += 0.5;
			return fake_a;
		});
		twin.p.ui->set_clock([&] {
			fake_b += 0.5;
			return fake_b;
		});
		int64_t sum_a = 0, sum_b = 0; // (the lab's ticks run from the throw frame's start)
		constexpr int THROW_FRAME = 100; // (a pour flowing: the hand's half second, the bar's second and some of the pour)
		for (int k = 0; k <= THROW_FRAME; ++k) {
			frame_now = k;
			arm_in = k == THROW_FRAME ? skip : -1;
			const int64_t ta0 = thrower.p.ui->lab().view().ticks, tb0 = twin.p.ui->lab().view().ticks;
			twin.p.ui->pointer(twin.fx, twin.fy, true);
			twin.p.ui->frame(1.0 / 60.0);
			try {
				thrower.p.ui->pointer(thrower.fx, thrower.fy, true);
				thrower.p.ui->frame(1.0 / 60.0);
			} catch (const std::exception &) {
			}
			if (k == THROW_FRAME) {
				sum_a = thrower.p.ui->lab().view().ticks - ta0;
				sum_b = twin.p.ui->lab().view().ticks - tb0;
				MESSAGE("THROW at read " << skip << " of frame " << k << ": thrower " << sum_a << " ticks, twin " << sum_b);
				CHECK(std::abs(thrower.p.item("acid").tilt - twin.p.item("acid").tilt) < 0.1);
			}
		}
		REQUIRE_MESSAGE(threw_at == THROW_FRAME, "the clock read threw in frame " << threw_at << ", not " << THROW_FRAME);
		REQUIRE(thrower.p.item("acid").liquid_ml < thrower.from0 - 1.0); // (a pour flowing at the throw)
		for (int k = 0; k < 10; ++k) {
			const int64_t ta = thrower.p.ui->lab().view().ticks, tb = twin.p.ui->lab().view().ticks;
			thrower.p.ui->pointer(thrower.fx, thrower.fy, true);
			twin.p.ui->pointer(twin.fx, twin.fy, true);
			thrower.p.ui->frame(1.0 / 60.0);
			twin.p.ui->frame(1.0 / 60.0);
			const int64_t da = thrower.p.ui->lab().view().ticks - ta, db = twin.p.ui->lab().view().ticks - tb;
			CAPTURE(k);
			MESSAGE("THROW at read " << skip << ", frame " << k << " after: thrower " << da << " ticks, twin " << db << ", tilt " << thrower.p.item("acid").tilt << " / " << twin.p.item("acid").tilt);
			sum_a += da;
			sum_b += db;
			CHECK_MESSAGE(sum_a <= (k + 2) * lab::STEP_TICKS, "the thrower's running total passed real time: ", sum_a, " ticks in ", k + 2, " frames"); // [1754 mend 3: the running total never passes real time (Judge, 2026-12-31)]
			CHECK(da > 0);
			CHECK(da >= db - db / 10);
			// (the frames right after the throw repay what the thrown frame did not run, a frame's worth at most carried, over two frames at most:
			// up to 1.5 times the twin's and a tenth; from the third frame on, a tenth of the twin's)
			CHECK(da <= db + lab::STEP_TICKS / 4); // [1754 B: a hitch is repaid by one step (1/240 s) at most, the rest dropped; the user: 1x or lower while pouring, Judge 2026-12-31]
			CHECK(std::abs(thrower.p.item("acid").tilt - twin.p.item("acid").tilt) < 0.1);
		}
		// (what the throw frame did not run is repaid, and what it did run is not run again: over the throw frame and the 10 after, a quarter of a lab step at most apart: a tick run twice is a step's worth, less the frames' rounding)
		// [1754 B: a hitch's lost ticks are repaid by one step at most, the rest dropped (the pour is slower, which is allowed): the thrower's total is never over the twin's, and no more than the lost frame and a step under it]
		CHECK_MESSAGE(sum_a <= sum_b, "thrower ran " << sum_a << " ticks, twin " << sum_b);
		CHECK_MESSAGE(sum_b - sum_a <= lab::STEP_TICKS, "thrower ran " << sum_a << " ticks, twin " << sum_b);
	}
}

// (Stage 1673; the review, 2026-12-29) the clock's menu does not say "keeping 1x" at every pour: the speed the frame kept to is rescaled with the clock
// when a pour doubles it
TEST_CASE("ui: a pour doubling the clock does not flash the budget's \"keeping\" warning (Stage 1673)") {
	BarPour b;
	// (the case's own clock, as the throw cases beside it have: a read is half a millisecond, whatever the machine; on the real clock a sanitizer's build on
	// a runner truly fell behind the 8 ms and the menu was right to say "keeping": the failure of main's run 52653135274)
	double fake = 0.0;
	b.p.ui->set_clock([&] {
		fake += 0.5;
		return fake;
	});
	b.p.ui->set_budget(8.0);
	for (int k = 0; k < 60; ++k) {
		b.p.ui->pointer(b.fx, b.fy, true);
		b.p.ui->frame(1.0 / 60.0);
		CHECK_MESSAGE(b.p.ui->draw().text.find("keeping") == std::string::npos, "frame " << k);
	}
}

// (Stage 1673; Judge, 2026-12-29) with the steps on their own thread a hand's pour frame is one batch: the screen's thread waits for the last frame's batch once a
// frame, never between rounds (the host's frames showed hitches of 20 to 70 ms where a round waited for the one before)
TEST_CASE("ui: a threaded hand's pour frame waits for the thread once, never between its rounds (Stage 1673)") {
	BarPour b;
	b.p.ui->set_threaded(true);
	b.p.ui->set_budget(4.0);
	int64_t most = 0;
	for (int k = 0; k < 90; ++k) {
		const int64_t was = b.p.ui->waits();
		b.p.ui->pointer(b.fx, b.fy, true);
		b.p.ui->frame(1.0 / 60.0);
		most = std::max<int64_t>(most, b.p.ui->waits() - was);
	}
	MESSAGE("the most collections that found the thread at work in a frame: " << most);
	CHECK(most <= 1);
	CHECK(b.p.ui->frames_made() >= 90);
}

// (Stage 1673; Judge, 2026-12-29) the pace of what is not the pour's own turn is kept: the bottle's way back after a let-go takes as long of the screen's time as it did
// with the rounds (the frames after the let-go's own run both rounds), and the bar's still second before the next pour is as long (a mark reached with the button held
// does not make every frame one round). The wait's counts are those of d0a881b09 (the two-batch path); two frames of slack. (Stage 1739; the user, 2026-12-29, q1954
// then the user, 2026-12-29T20:38:42Z, "1.4 is too long ... half a second even") the bottle's way back after a let-go is one ease upright (turning 13, the hand 24,
// 0.55 s) with the way to the hand beside it: 33 frames at 60 a second and 25 at 45, the case's two frames of slack apart. (0.5 s would be 30 / 23; the moving limit at full aim binds, and 33 / 25 is still short of main's 47 / 35.)
constexpr int BACK60 = 33, BACK45 = 25, WAIT60 = 40, WAIT45 = 30;
TEST_CASE("ui: a hand's pour: the way back after a let-go and the still second before the next pour keep the pace (Stage 1673)") {
	const int back_base[2] = { BACK60, BACK45 }, wait_base[2] = { WAIT60, WAIT45 };
	int which = 0;
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
		CAPTURE(dt);
		{
			BarPour b;
			std::vector<HandFrame> frames;
			const int64_t ticks0 = b.p.ui->lab().view().ticks;
			const auto frame = [&](bool down) {
				b.p.ui->pointer(b.fx, b.fy, down);
				b.p.ui->frame(dt);
				frames.push_back(hand_frame(b.p, "acid", down, ticks0));
			};
			const double start = b.p.item("acid").liquid_ml;
			for (int k = 0; k < 1500 && b.p.item("acid").liquid_ml > start - 100.0; ++k) {
				frame(true);
			}
			// (Stage 1739; Judge: the whole way, as the count was on main: from the let-go to the frame after which neither the angle nor the place changes again)
			int back = 0, quiet = 0;
			for (int f = 1; f <= 600 && quiet < 6; ++f) {
				frame(false);
				const HandFrame &l = frames.back(), &o = frames[frames.size() - 2];
				const bool still = l.angle == 0.0 && std::fabs(l.x - o.x) < 1e-6 && std::fabs(l.y - o.y) < 1e-6;
				quiet = still ? quiet + 1 : 0;
				back = still ? back : f;
			}
			MESSAGE("BACK " << (1.0 / dt) << " fps: the bottle is back in the hand " << back << " frames after the let-go");
			CHECK(back <= back_base[which] + 2);
		}
		{
			BarPour b;
			const float first = b.foot - 60.0f;
			for (int k = 0; k < 900 && !(b.flow() > 5.0); ++k) {
				b.p.ui->pointer(b.fx, first, true);
				b.p.ui->frame(dt);
			}
			int quiet = 0; // (the mark reached: the pour is over and the bar waits)
			for (int k = 0; k < 1500 && quiet < 30; ++k) {
				b.p.ui->pointer(b.fx, first, true);
				b.p.ui->frame(dt);
				quiet = b.flow() < 0.05 ? quiet + 1 : 0;
			}
			const float up = b.foot + 60.0f;
			const double at_mark = b.p.item("acid").liquid_ml;
			MESSAGE("MARK " << quiet << " quiet frames, " << at_mark << " mL held");
			int wait = 0;
			for (; wait < 900; ++wait) {
				b.p.ui->pointer(b.fx, up, true);
				b.p.ui->frame(dt);
				if (b.p.item("acid").liquid_ml < at_mark - 1.0) {
					break;
				}
			}
			MESSAGE("WAIT " << (1.0 / dt) << " fps: the next pour flows " << wait << " frames after the bar was moved");
			CHECK(wait <= wait_base[which] + 2);
		}
		++which;
	}
}


// (Stage 1673; the fourth review, 2026-12-29) the way back after a let-go says nothing (no refused turn), the emptied bottle held says its pour stopped once, and a pour
// held at its mark keeps the clock's warning out (the hand-over: let go, pressed again over another vessel, pours there)
TEST_CASE("ui: a hand's pour: a let-go says nothing, an emptied bottle held says it stopped once, a pour held at its mark flashes no warning (Stage 1673)") {
	for (const bool threaded : { false, true }) {
		for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
			for (int late = 0; late < 6; ++late) { // (let go at 6 consecutive frames: both rounds end the way back)
				// (0: let go where it was; 1: slid over another vessel with the button held, then let go; 2: let go, then pressed again over the other vessel
				// while the pour came back: Stage 1338's pour_next, the other vessel's pour from the hand)
				for (const int mode : { 0, 1, 2 }) {
					const bool handover = mode == 1, again = mode == 2;
					CAPTURE(threaded);
					CAPTURE(dt);
					CAPTURE(late);
					CAPTURE(mode);
					BarPour b(0.0f, 18, "flask", 0.0f, false, handover || again ? "beaker" : "");
					b.p.ui->set_threaded(threaded);
					b.p.ui->set_budget(8.0);
					b.p.ui->record("test");
					float ox = 0, oy = 0;
					std::string other = handover || again ? "beaker" : ""; // (the second vessel, on the bench from the start)
					if (!other.empty()) {
						REQUIRE_MESSAGE(b.p.item(other).place == "bench", "the second vessel is not on the bench");
						b.p.at("item:" + other, ox, oy);
					}
					const double other0 = !other.empty() ? b.p.item(other).liquid_ml : 0.0;
					const double start = b.p.item("acid").liquid_ml;
					for (int k = 0; k < 1500 && b.p.item("acid").liquid_ml > start - 100.0; ++k) {
						b.p.ui->pointer(b.fx, b.fy, true);
						b.p.ui->frame(dt);
					}
					for (int k = 0; k < late; ++k) {
						b.p.ui->pointer(handover ? ox : b.fx, handover ? oy : b.fy, true);
						b.p.ui->frame(dt);
					}
					for (int k = 0; k < (again ? 2 : 220); ++k) {
						b.p.ui->pointer(handover ? ox : b.fx, handover ? oy : b.fy, false);
						b.p.ui->frame(dt);
						CHECK_MESSAGE(b.p.ui->message().empty(), "frame " << k << ": " << b.p.ui->message());
					}
					if (again) { // (pressed over the other vessel before the first pour was back: it comes back, then pours there; held 15 s)
						for (int k = 0; k < static_cast<int>(15.0 / dt); ++k) {
							b.p.ui->pointer(ox, oy, true);
							b.p.ui->frame(dt);
							CHECK_MESSAGE(b.p.ui->message().empty(), "frame " << k << ": " << b.p.ui->message());
						}
						CHECK_MESSAGE(b.p.item(other).liquid_ml > other0 + 1.0, "pour_next was not taken: " << other << " held " << other0 << ", now " << b.p.item(other).liquid_ml);
					}
					const std::string journal = b.p.ui->take_journal();
					CHECK_MESSAGE(journal.find("\"ok\":false") == std::string::npos, "a refused command in the journal");
				}
			}
		}
	}
	{
		BarPour b;
		b.p.ui->set_budget(8.0);
		for (int k = 0; k < 900 && b.p.item("acid").liquid_ml > 0.5; ++k) { // (emptied, held on)
			b.p.ui->pointer(b.fx, b.fy, true);
			b.p.ui->frame(1.0 / 60.0);
		}
		b.p.ui->take_spoken();
		int stopped = 0;
		for (int k = 0; k < 300; ++k) { // (5 s held)
			b.p.ui->pointer(b.fx, b.fy, true);
			b.p.ui->frame(1.0 / 60.0);
			stopped += b.p.ui->take_spoken().find("The pour has stopped") != std::string::npos ? 1 : 0;
		}
		CHECK(stopped <= 1);
	}
	{
		BarPour b; // (a mark reached, the button held there 3 s under a budget: both rounds, no "keeping")
		b.p.ui->set_budget(8.0);
		const float first = b.foot - 60.0f;
		for (int k = 0; k < 600; ++k) {
			b.p.ui->pointer(b.fx, first, true);
			b.p.ui->frame(1.0 / 60.0);
			if (k > 300) {
				CHECK_MESSAGE(b.p.ui->draw().text.find("keeping") == std::string::npos, "frame " << k);
			}
		}
		// (3 s more at the mark: the lab's clock runs at the screen's since Stage 1754's plan, no more at twice it (Stage 1912, which mends this line: 3 s held are 3 s of the lab's))
		const int64_t t0 = b.p.ui->lab().view().ticks;
		for (int k = 0; k < 180; ++k) {
			b.p.ui->pointer(b.fx, first, true);
			b.p.ui->frame(1.0 / 60.0);
			CHECK_MESSAGE(b.p.ui->draw().text.find("keeping") == std::string::npos, "frame " << k);
		}
		const double lab_s = static_cast<double>(b.p.ui->lab().view().ticks - t0) / static_cast<double>(lab::TICKS_PER_SECOND);
		MESSAGE("the lab's clock over 3 s held at the mark: " << lab_s << " s");
		CHECK(lab_s >= 2.95);
	}
}

// (Stage 1673; the third review, 2026-12-29) the speed kept to is rescaled with the pour's pace alone: a slider moved from a held-back 600x to 1x says no "keeping 1/10x"
TEST_CASE("ui: from a held-back 600x to 1x by the slider, the budget's warning does not say keeping a tenth (Stage 1673)") {
	Player p;
	p.ui->set_budget(0.5);
	p.click("speed:600");
	for (int k = 0; k < 30; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	p.click("speed:1");
	for (int k = 0; k < 10; ++k) {
		p.ui->frame(1.0 / 60.0);
		CHECK_MESSAGE(p.ui->draw().text.find("keeping 1/10") == std::string::npos, "frame " << k);
	}
}

// (Stage 1673; Judge, 2026-12-28) a pour pressed anew after it was let go: at the same STATE of the pour (100 mL poured: in mid-pour; or 25 mL left:
// near its end), after the same LAB time let go (0.033, 0.1, 0.2 and 0.4 s at 60 a second, twice that at 45: a hand's pour holds
// two lab frames a frame), the pointer pressed where it was let go; the press on is printed, not judged (the measure multiplies by 60 there too: its readings are 1.33 times the true
// deg/s, the strict side; main reads 9.0 and 8.2 mid-pour, 5.4 and 4.9 near the end at 45)
TEST_CASE("ui: a hand's pour pressed anew after it was let go, in mid-pour and near its end, after the same lab time: the turn's and the move's speed from the let-go to the press are held to the way back's limits (Stage 1673)") {
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
		for (const double left : { 100.0, 25.0 }) {
			for (const int base : { 1, 3, 6, 12 }) {
				const int gone = base * 2; // [1754 A: the 1x clock, user 12-30 09:03:48Z]
				BarPour b;
				const float x = b.fx;
				std::vector<HandFrame> frames;
				const int64_t ticks0 = b.p.ui->lab().view().ticks;
				const auto frame = [&](bool down) {
					b.p.ui->pointer(x, b.fy, down);
					b.p.ui->frame(dt);
					frames.push_back(hand_frame(b.p, "acid", down, ticks0));
				};
				const double start = b.p.item("acid").liquid_ml;
				const double until = left > 50.0 ? start - left : left; // (mid-pour: 100 mL poured; near its end: 25 mL left)
				for (int k = 0; k < 1500 && b.p.item("acid").liquid_ml > until; ++k) {
					frame(true);
				}
				const size_t let_go = frames.size();
				const double flow0 = b.flow(), held0 = b.p.item("acid").liquid_ml, angle0 = frames.back().angle;
				for (int j = 0; j < gone; ++j) {
					frame(false);
				}
				const double flow1 = b.flow(), angle1 = frames.back().angle;
				const double held1 = b.p.item("acid").liquid_ml;
				for (int j = 0; j < 90; ++j) {
					frame(true);
				}
				b.p.ui->pointer(x, b.fy, false);
				const Smooth anew = smooth_of(std::vector<HandFrame>(frames.begin() + static_cast<std::ptrdiff_t>(let_go > 2 ? let_go - 2 : 0), frames.end()));
				const Smooth before = smooth_of(std::vector<HandFrame>(frames.begin() + static_cast<std::ptrdiff_t>(let_go > 32 ? let_go - 32 : 0), frames.begin() + static_cast<std::ptrdiff_t>(let_go)));
				const Smooth after = smooth_of(std::vector<HandFrame>(frames.begin() + static_cast<std::ptrdiff_t>(let_go + static_cast<size_t>(gone) + 2 < frames.size() ? let_go + static_cast<size_t>(gone) : frames.size() - 2), frames.end()));
				MESSAGE((1.0 / dt) << " fps, " << left << " mL left: the 30 frames before the let-go: " << before.turning << " deg/s " << before.moving << " px/s; after the press: " << after.turning << " " << after.moving);
				{ // (the frame of the worst reading, from the let-go and from the press; the flow's steepest change a frame from the press on)
					size_t worst = 0;
					double w = 0.0, steepest = 0.0;
					for (size_t k = let_go > 2 ? let_go - 2 : 2; k < frames.size(); ++k) {
						const double d = std::fabs((frames[k].angle - frames[k - 1].angle) - (frames[k - 1].angle - frames[k - 2].angle)) * 60.0;
						if (frames[k].angle != 0.0 && frames[k - 1].angle != 0.0 && frames[k - 2].angle != 0.0 && d > w) {
							w = d;
							worst = k;
						}
						if (k > let_go + static_cast<size_t>(gone)) {
							steepest = std::max(steepest, std::fabs(frames[k].flow - frames[k - 1].flow));
						}
					}
					MESSAGE("WORST " << (1.0 / dt) << " fps, " << left << " mL left, " << gone << " frames let go: " << w << " deg/s at frame " << static_cast<long>(worst) - static_cast<long>(let_go) << " from the let-go, " << static_cast<long>(worst) - static_cast<long>(let_go) - gone
						<< " from the press; flow then " << frames[worst].flow << " mL/s; the flow's steepest change from the press on " << steepest << " mL/s a frame");
				}
				MESSAGE((1.0 / dt) << " fps, " << left << " mL left: let go at frame " << let_go << " (flow " << flow0 << " mL/s, " << held0 << " mL held, " << angle0 << " deg), pressed again after " << gone << " frames ("
					<< flow1 << " mL/s, " << angle1 << " deg; " << held0 - held1 << " mL came after the let-go): its turning's speed changes by " << anew.turning << " deg/s and its middle's by " << anew.moving << " px/s a frame at the most");
				// (Stage 1739; the user, 2026-12-29T20:38:42Z, the whole way back in half a second; Judge: the old 10 goes for the way back alone, the limits are main's own at the same aim and rate:
				// turning 60 at 60 a second and 95 at 45, the middle's moving at the full aim 69 and 112)
				const double turn_cap = dt < 1.0 / 50.0 ? 60.0 : 95.0, move_lim = dt < 1.0 / 50.0 ? 69.0 : 112.0;
				const size_t press_at = let_go + static_cast<size_t>(gone); // (Judge, q1993: two spans: the let-go to the press by the way back's limits; the press on only printed, as main's 10 for the record)
				const LetGoJudged judged = judge_let_go(std::vector<HandFrame>(frames.begin(), frames.begin() + static_cast<std::ptrdiff_t>(press_at)), let_go, turn_cap, move_lim);
				const LetGoJudged from_press = judge_let_go(std::vector<HandFrame>(frames.begin() + static_cast<std::ptrdiff_t>(press_at > 2 ? press_at - 2 : 0), frames.end()), 2, 10.0);
				MESSAGE("PRESS " << (1.0 / dt) << " fps, " << left << " mL left, " << gone << " frames let go: from the press on the turning reads " << std::max(from_press.other_turn, from_press.cut_turn) << " and the moving " << std::max(from_press.other_move, from_press.cut_move) << " (main's limit 10)");
				MESSAGE("LETGO " << (1.0 / dt) << " fps, " << left << " mL left, " << gone << " frames let go: the let-go's own frames: the turning's speed changes by " << judged.cut_turn << " deg/s (it turned at " << judged.cut_turn_before << " the frame before), the middle's by " << judged.cut_move
					<< " px/s (" << judged.cut_move_before << ") [the first frame: " << judged.frame[0][0] << " after " << judged.frame[0][1] << ", " << judged.frame[0][2] << " after " << judged.frame[0][3] << "; the second: " << judged.frame[1][0] << " after " << judged.frame[1][1] << ", " << judged.frame[1][2] << " after " << judged.frame[1][3] << "]; every other frame from there on: the worst turning " << judged.other_turn << ", the worst moving " << judged.other_move << ", at frame " << judged.other_at << " from the let-go (main reads 6.8 and 9.0 mid-pour, 4.0 and 5.4 near the end, at 60 and 45, for the whole window)");
				CHECK(judged.cut_turn < turn_cap); // (the let-go's own frames: the ease begins in them from rest)
				CHECK(judged.cut_move < move_lim);
				CHECK(judged.other_turn_fails == 0); // (every other frame to the press)
				CHECK(judged.other_move_fails == 0);
				// (from the press on the readings are printed, not held to 10: they are 24-31 at 60 and 38-57 at 45, a plain press's own from rest being held by the press-again case at 1.1 times; Judge told)
			}
		}
	}
}

TEST_CASE("ui: pressed to pour by hand, a bar in mL stands beside the bottle, its foot at the pivot it turns about, as tall as the bottle holds to its brim; its marks the bottle's own, its last its nominal volume and none above it; gone when let go (Stage 381)") {
	BarPour b;
	const lab::glass::Vessel *g = lab::glass::find("bottle", 500);
	REQUIRE(g != nullptr);
	float bx = 0, by = 0, ix = 0, iy = 0;
	REQUIRE(reach::locate(*b.p.ui, "pourbar", bx, by));
	REQUIRE(reach::locate(*b.p.ui, "intobar", ix, iy));
	// (Stage 1685; the user, 2026-12-27 23:53Z, 28 07:44Z "Pouring bars: 2, Stacked": the pouring pair above the press, the target pair under
	// it, an equal margin each side, one height, the same columns; the pair's foot a margin over the press, the target pair's top a margin under it)
	CHECK((iy - 150.0f) - b.foot == doctest::Approx(28.0f));
	CHECK(b.foot < b.fy); // (over the press)
	CHECK(bx == doctest::Approx(ix)); // (the same columns)
	const double f = b.p.item("acid").print_scale;
	MESSAGE("the bottle holds " << g->capacity() << " mL to its brim; its print's scale " << f);
	// its marks: every 50 mL to 500, at their true volumes on a scale linear in mL; none past 500 (the brim's some 590)
	for (const double printed : { 50.0, 100.0, 250.0, 500.0 }) {
		CAPTURE(printed);
		CHECK(b.mark_y(printed) == doctest::Approx(b.foot - static_cast<float>(printed / f / g->capacity() * 300.0)).epsilon(1e-4));
	}
	float x = 0, y = 0;
	CHECK_FALSE(b.p.ui->locate("pourbar:mark@550", x, y));
	CHECK(g->capacity() > 520.0);
	CHECK(b.mark_y(500.0) > by - 150.0f); // (the last mark under the brim's top)
	// the target at its foot: all of it
	CHECK(b.target_y() == doctest::Approx(b.foot).epsilon(1e-4));
	b.frames(5, b.fx, b.fy, false);
	CHECK_FALSE(b.p.ui->locate("pourbar", x, y));
	CHECK_FALSE(b.p.ui->locate("intobar", x, y));
}

// (Stage 1709, BM1) a pointer sweeping down from the pour bar's top through the gap and the target bar to its foot, one pixel a frame, and back: the
// pouring pair's target line never turns back, a pour that would overflow its target included (the line leaps where the gap meets the target
// bar's top by what would be left over the brim, the pointer's own way)
TEST_CASE("ui: the pour bar's target line never turns back as the pointer sweeps both bars one pixel a frame, over a target the pour overflows too (Stage 1709)") {
	for (const std::string &target : { std::string("flask"), std::string("phenolphthalein") }) {
		CAPTURE(target);
		BarPour b(0.0f, 18, target, 0.0f, true);
		const ItemView into_v = b.p.item(b.into);
		const lab::glass::Vessel *into_g = lab::glass::find(into_v.glassware, into_v.nominal_ml);
		REQUIRE(into_g != nullptr);
		if (target == "phenolphthalein") {
			REQUIRE(b.into0 + b.from0 + b.p.item("phenolphthalein").solid_ml > into_g->capacity()); // (the 50 mL beaker: this pour overflows it)
		}
		const lab::glass::Vessel *g = lab::glass::find("bottle", 500);
		REQUIRE(g != nullptr);
		MESSAGE(target << ": the bottle holds " << b.from0 << " mL, the target " << b.into0 << " mL");
		for (const float dir : { 1.0f, -1.0f }) {
			std::vector<lab::BarFrame> frames;
			const float top = b.foot - 300.0f - 28.0f, bottom = b.foot + 28.0f + 300.0f + 28.0f; // (28 px beyond each bar's end: the pointer is read there too, held to the bar's end)
			// (the hand arrives and takes its aim, a move of more than a shake from where it pressed (Stage 381): a sweep begins from a line at rest, not from the press's "all")
			b.frames(2, b.fx, (dir > 0.0f ? top : bottom) - dir * 12.0f);
			for (float y = (dir > 0.0f ? top : bottom) - dir * 12.0f; (dir > 0.0f ? y < top : y > bottom); y += dir) {
				b.frames(1, b.fx, y);
			}
			b.frames(20, b.fx, dir > 0.0f ? top : bottom);
			for (float y = dir > 0.0f ? top : bottom; (dir > 0.0f ? bottom - y : y - top) > 0.0f; y += dir) {
				b.frames(1, b.fx, y);
				lab::BarFrame f;
				f.pointer_y = y;
				f.centre = b.foot + 14.0f; // (the press's centre: the pair's foot and the target pair's top a margin each side)
				f.line[0] = b.target_y();
				f.liquid_moving = b.flow() > 0.0;
				frames.push_back(f);
			}
			const std::vector<std::string> turns = lab::faults_BM1(frames);
			CHECK_MESSAGE(turns.empty(), (turns.empty() ? std::string() : turns.front()) << " (" << target << ", " << (dir > 0.0f ? "down" : "up") << ", " << turns.size() << " turns)");
			size_t judged = 0;
			for (const lab::BarFrame &f : frames) {
				judged += f.liquid_moving ? 0 : 1;
			}
			CHECK_MESSAGE(judged * 10 >= frames.size() * 9, "judged " << judged << " of " << frames.size());
			b.frames(1, b.fx, b.fy, false);
		}
	}
}

TEST_CASE("ui: the pour bar's target follows the pointer's height on the screen, the room seen closer as at 1x; it goes no higher than what the bottle holds, by the pointer or by its arrows (Stage 381)") {
	// (the user, 2026-12-09: "The cursor height is not in sync with the bar target line"; "limited to ... 0ml and
	// current ml in vessel"; Stage 381: its foot at the pivot, over the press)
	for (const float zoom : { 0.0f, 2.0f }) {
		CAPTURE(zoom);
		BarPour b(zoom);
		REQUIRE(b.foot > 0.0f);
		CHECK(b.foot < b.fy);
		const lab::glass::Vessel *g = lab::glass::find("bottle", 500);
		REQUIRE(g != nullptr);
		const double held = b.p.item("acid").liquid_ml;
		const float top_of_liquid = b.foot - static_cast<float>(held / g->capacity() * 300.0);
		MESSAGE("the bottle holds " << held << " mL: " << b.foot - top_of_liquid << " px up its bar");
		// under what it holds, the target where the pointer is (or on a mark within its few pixels)
		for (const float up : { 20.0f, 47.0f, 83.0f }) {
			CAPTURE(up);
			REQUIRE(b.foot - up > top_of_liquid);
			b.frames(2, b.fx, b.foot - up);
			CHECK(std::fabs(b.target_y() - (b.foot - up)) <= 6.0f);
			CHECK(b.target_y() == doctest::Approx(b.expect_at(b.foot - up)).epsilon(1e-4));
		}
		// over it: what it holds, no more
		for (const float up : { 299.0f, 260.0f }) {
			CAPTURE(up);
			b.frames(2, b.fx, b.foot - up);
			CHECK(b.target_y() == doctest::Approx(top_of_liquid).epsilon(1e-4));
		}
		b.p.ui->key(lab::Ui::KeyUp);
		CHECK(b.target_y() == doctest::Approx(top_of_liquid).epsilon(1e-4));
		b.frames(1, b.fx, b.fy, false);
	}
}

// (Stage 345; the user, 2026-12-09: the bar's writing "white with a black outline", nothing behind it) a text the
// screen draws white, edged by eight black copies of it a pixel off; its baseline's height (none: NAN)
float bar_writing(const lab::DrawList &d, const std::string &says) {
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type != lab::DrawCommand::Text || (c.color | 0xffu) != 0xffffffffu || std::string(d.text.c_str() + c.first) != says) {
			continue;
		}
		int edges = 0;
		for (size_t j = (k >= 8 ? k - 8 : 0); j < k; ++j) {
			const lab::DrawCommand &e = d.commands[j];
			const bool edge = e.type == lab::DrawCommand::Text && (e.color | 0xffu) == 0x000000ffu && std::string(d.text.c_str() + e.first) == says && std::fabs(e.x - c.x) <= 1.0f && std::fabs(e.y - c.y) <= 1.0f;
			edges += edge ? 1 : 0;
			if (edge) { // (Stage 1757: each edge has the alpha of its own word)
				CHECK_MESSAGE(std::abs(static_cast<int>(e.color & 0xffu) - static_cast<int>(c.color & 0xffu)) <= 2, "(Stage 1757) an edge of \"", says, "\" has its word's alpha: ", e.color & 0xffu, " against ", c.color & 0xffu);
			}
		}
		if (edges == 8) {
			const bool target_words = says.find(" after") != std::string::npos || says.find(" left") != std::string::npos || says.find("over the brim") != std::string::npos || says == "all";
			if (target_words) { // (the design keeps the target line's own words whole; the scale's figures follow their column's veil, eased)
				CHECK_MESSAGE((c.color & 0xffu) == 0xffu, "(Stage 1757) the target's words stay whole: alpha ", c.color & 0xffu, " of \"", says, "\"");
			} else {
				CHECK_MESSAGE((c.color & 0xffu) >= 126u, "(Stage 1757) a figure of the bars: nothing pours, so half or whole as its column's veil eases: alpha ", c.color & 0xffu, " of \"", says, "\"");
			}
			return c.y;
		}
	}
	return std::nanf("");
}

TEST_CASE("ui: the pour bar's numbers are the bottle's own, written white edged in black, and nothing is filled behind the bar where it is empty; its top says what the bottle holds to its brim (Stage 345)") {
	// (the user, 2026-12-09: "The bar doesn't have the values which are visible on the vessel itself"; then "Only keep
	// the bar outline and the liquid colors. The bar fill should be see through where it's empty")
	BarPour b;
	float bx = 0, by = 0;
	REQUIRE(reach::locate(*b.p.ui, "pourbar", bx, by));
	const lab::DrawList &d = b.p.ui->draw();
	const lab::glass::Vessel *g = lab::glass::find("bottle", 500);
	REQUIRE(g != nullptr);
	int numbers = 0;
	for (const lab::glass::Vessel::Mark &m : g->marks) {
		if (m.label < 0.0) {
			continue;
		}
		char label[32];
		std::snprintf(label, sizeof label, "%g", m.label);
		CAPTURE(label);
		CHECK_FALSE(std::isnan(bar_writing(d, label)));
		numbers += std::isnan(bar_writing(d, label)) ? 0 : 1;
	}
	CHECK(numbers >= 5);
	// (the user, 2026-12-09) its capacity as printed on it, beside its mark: 500 on the 500 mL bottle, not its brim's
	CHECK(bar_writing(d, "max 500 mL") == doctest::Approx(b.mark_y(500.0) + 5.0f).epsilon(1e-4));
	const float top = by - 150.0f;
	// over its liquid, under its brim: nothing of the bar's (from its outline on) filled across it but a mark's line
	const float empty_y = top + 12.0f;
	size_t from = d.commands.size();
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type == lab::DrawCommand::Outline && std::fabs(c.x + 0.5f * c.w - bx) < 0.5f && std::fabs(c.y + 0.5f * c.h - by) < 0.5f) {
			from = k;
		}
	}
	REQUIRE(from < d.commands.size());
	for (size_t k = from; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		if (c.type == lab::DrawCommand::Rect && c.h > 3.0f && (c.color & 0xffu) > 0u) {
			CHECK_FALSE((bx >= c.x && bx <= c.x + c.w && empty_y >= c.y && empty_y <= c.y + c.h));
		}
	}
}

TEST_CASE("ui: the pour bar's target is a level line across the bar alone, on its liquid, wherever the pointer is: past the bar's sides, over its top, under its foot (Stage 345)") {
	// (the user, 2026-12-09: "when the cursor is beyond the bar limits the target line becomes longer than the bar width
	// and non horizontal ... always horizontal ... on the bar, along its width ... on the liquid portion of the bar")
	BarPour b;
	float bx = 0, by = 0;
	REQUIRE(reach::locate(*b.p.ui, "pourbar", bx, by));
	const float left = bx - 14.0f, foot = by + 150.0f;
	const lab::glass::Vessel *g = lab::glass::find("bottle", 500);
	REQUIRE(g != nullptr);
	for (const auto &[x, y] : std::vector<std::pair<float, float>>{ { left - 200.0f, foot - 60.0f }, { left + 300.0f, foot - 90.0f }, { b.fx, foot - 400.0f }, { left + 250.0f, foot - 500.0f }, { b.fx, foot + 80.0f } }) {
		CAPTURE(x);
		CAPTURE(y);
		for (int f = 0; f < 20; ++f) { // (Stage 1685: a screen paints every frame; the ease of the line steps by the clock between paints, at most 0.1 s, so a look after 20 frames unpainted would see it part way)
			b.frames(1, x, y);
			b.p.ui->draw();
		}
		const lab::DrawList &d = b.p.ui->draw();
		size_t from = d.commands.size();
		for (size_t k = 0; k < d.commands.size(); ++k) {
			const lab::DrawCommand &c = d.commands[k];
			from = c.type == lab::DrawCommand::Outline && std::fabs(c.x - left) < 0.5f && std::fabs(c.w - 28.0f) < 0.5f && c.h == 300.0f && std::fabs(c.y - (foot - 300.0f)) < 0.5f ? k : from; // (Stage 1685: the pouring pair's, not the target pair's in the same columns)
		}
		REQUIRE(from < d.commands.size());
		for (size_t k = from; k < d.commands.size(); ++k) {
			CHECK(d.commands[k].type != lab::DrawCommand::Line); // (nothing slanted: no line to the pointer)
		}
		float tx = 0, ty = 0;
		REQUIRE(reach::locate(*b.p.ui, "pourbar:target", tx, ty));
		CHECK(tx == doctest::Approx(bx));
		const float liquid = foot - static_cast<float>(b.p.item("acid").liquid_ml / g->capacity() * 300.0);
		CHECK(ty >= liquid - 0.01f); // (on its liquid, not over it)
		CHECK(ty <= foot + 0.01f);
		// its line: across the bar, inside its outline, at the told target's height on the mL column (Stage 1685: the pair's layers' column
		// carries it too, at its own scale: at the pointer's height where the pointer is on that side and on the pair)
		bool level = false, level_ly = false;
		for (size_t k = from; k < d.commands.size(); ++k) {
			const lab::DrawCommand &c = d.commands[k];
			level = level || (c.type == lab::DrawCommand::Rect && std::fabs(c.y + 0.5f * c.h - ty) < 0.01f && c.x >= left - 0.01f && c.x + c.w <= left + 28.0f + 0.01f && c.w >= 26.0f - 0.01f);
			level_ly = level_ly || (c.type == lab::DrawCommand::Rect && c.h == 1.0f && std::fabs(c.y + 0.5f * c.h - y) < 1.5f && c.x >= left + 36.0f - 0.01f && c.x + c.w <= left + 64.0f + 0.01f && c.w >= 26.0f - 0.01f);
		}
		CHECK(level);
		if (x > left + 36.0f && y >= foot - 300.0f && y <= foot) { // (the pointer on the layers' side, on the pair)
			CHECK_MESSAGE(level_ly, "the layers' column's line at the pointer's height");
		}
	}
	b.frames(1, b.fx, b.fy, false);
}

TEST_CASE("ui: the pour bar's own marks and numbers are drawn over its other notes: nothing drawn after a number covers it, nor its \"max\" the 500 by it (Stage 345)") {
	// (the user, 2026-12-09: "The extra markers can hide the base markers, in particular the max marker always hides the
	// bar marker which corresponds to it")
	BarPour b;
	float bx = 0, by = 0;
	REQUIRE(reach::locate(*b.p.ui, "pourbar", bx, by));
	const float left = bx - 14.0f;
	const lab::DrawList &d = b.p.ui->draw();
	size_t from = d.commands.size();
	for (size_t k = 0; k < d.commands.size(); ++k) {
		const lab::DrawCommand &c = d.commands[k];
		from = c.type == lab::DrawCommand::Outline && std::fabs(c.x - left) < 0.5f && std::fabs(c.w - 28.0f) < 0.5f && c.h == 300.0f && std::fabs(c.y - (by - 150.0f)) < 0.5f ? k : from;
	}
	REQUIRE(from < d.commands.size());
	int numbers = 0;
	for (size_t k = from; k < d.commands.size(); ++k) {
		const lab::DrawCommand &n = d.commands[k];
		const std::string says = n.type == lab::DrawCommand::Text ? std::string(d.text.c_str() + n.first) : std::string();
		if (n.color != 0xffffffffu || says.empty() || says.find_first_not_of("0123456789.") != std::string::npos) {
			continue;
		}
		++numbers;
		// its box: a glyph some 7 px across at 12 px, from its baseline up 12
		const float x0 = n.x - 1.0f, x1 = n.x + 7.0f * static_cast<float>(says.size()) + 1.0f, y0 = n.y - 13.0f, y1 = n.y + 3.0f;
		for (size_t j = k + 1; j < d.commands.size(); ++j) {
			const lab::DrawCommand &c = d.commands[j];
			float cx0 = c.x, cx1 = c.x + c.w, cy0 = c.y, cy1 = c.y + c.h;
			if (c.type == lab::DrawCommand::Text) {
				const std::string t(d.text.c_str() + c.first);
				cx1 = c.x + 7.0f * static_cast<float>(t.size());
				cy0 = c.y - c.h;
				cy1 = c.y + 2.0f;
				if (t == says && std::fabs(c.x - n.x) <= 1.0f && std::fabs(c.y - n.y) <= 1.0f) {
					continue; // (its own edge)
				}
			} else if (c.type != lab::DrawCommand::Rect) {
				continue;
			}
			CAPTURE(says);
			CAPTURE(j);
			CHECK_FALSE((cx0 < x1 && cx1 > x0 && cy0 < y1 && cy1 > y0));
		}
	}
	CHECK(numbers >= 5);
	CHECK_FALSE(std::isnan(bar_writing(d, "500")));
	CHECK_FALSE(std::isnan(bar_writing(d, "max 500 mL")));
}

TEST_CASE("ui: a pour by hand held still waits the bar's second at the lip, nothing running, then pours all of it; moved to a mark and held there it leaves what the mark reads, the stream stopped (Stage 345)") {
	{
		BarPour b;
		double most = 0.0;
		for (int k = 0; k < 25; ++k) { // (the approach: still)
			b.frames(1, b.fx, b.fy);
			most = std::max(most, b.flow());
		}
		CHECK(most == 0.0);
		CHECK(b.p.item("acid").pours_into >= 0); // at the lip, waiting
		b.frames(420, b.fx, b.fy);
		CHECK(b.p.item("acid").liquid_ml < 0.01 * 240.0);
	}
	for (const double mark : { 100.0, 200.0 }) {
		CAPTURE(mark);
		BarPour b;
		const double all = b.p.item("acid").liquid_ml;
		const float y = b.mark_y(mark);
		b.frames(30, b.fx, y); // (moved up the bar to the mark)
		CHECK(b.target_y() == doctest::Approx(y).epsilon(1e-4));
		b.frames(480, b.fx, y); // held there: its second, then its five seconds, and a little
		const double left = b.printed(), capacity = lab::glass::find("bottle", 500)->capacity();
		MESSAGE("from " << all << " mL to the " << mark << " mark: " << left << " mL by its marks left, the stream " << b.flow() << " mL/s");
		CHECK(std::fabs(left - mark) < std::max(1.0, 0.01 * capacity));
		CHECK(b.flow() == 0.0);
		CHECK(b.p.item("acid").pours_into >= 0); // (still held at the lip)
	}
}

TEST_CASE("ui: moved while it pours, the hand's pour stops at the lip until the pointer holds still for the bar's second, then pours on to the new mark; above what is left, nothing runs (Stage 345)") {
	BarPour b;
	const double capacity = lab::glass::find("bottle", 500)->capacity();
	b.frames(75, b.fx, b.fy); // pouring all of it (a second and a half of the lab's into its five)
	REQUIRE(b.flow() > 1.0);
	const double moved_at = b.printed();
	const float y = b.mark_y(50.0);
	b.frames(1, b.fx, y); // moved to the 50 mark
	b.frames(25, b.fx, y); // what ran dies away (0.6 s of the lab's), the bottle at the lip
	CHECK(b.p.item("acid").pours_ml_s == 0.0); // (the lip's last drops may still fall)
	CHECK(b.p.item("acid").drips_ml_s < 0.5);
	CHECK(b.p.item("acid").pours_into >= 0);
	const double stopped = b.printed();
	CHECK(stopped < moved_at);
	b.frames(3, b.fx, y); // (Stage 1673: the last look, 29 of the wait's 30 frames: a pour a frame early is seen)
	CHECK(b.flow() == 0.0);
	CHECK(std::fabs(b.printed() - stopped) < 0.05); // (nothing runs while it waits: its second is not yet over)
	b.frames(450, b.fx, y); // its second held, then on to the mark
	MESSAGE("moved at " << moved_at << " mL, stopped at " << stopped << ", then to the 50 mark: " << b.printed());
	CHECK(std::fabs(b.printed() - 50.0) < std::max(1.0, 0.01 * capacity));
	// above what is left: nothing runs, it waits at the lip
	const double left = b.printed();
	const float up = b.mark_y(200.0);
	b.frames(240, b.fx, up);
	CHECK(b.printed() == doctest::Approx(left).epsilon(1e-6));
	CHECK(b.p.item("acid").pours_into >= 0);
}

TEST_CASE("ui: the pour bar's target locks onto a mark of either bar within a few pixels of it, not further; a move across that leaves the target where it was does not start its second again (Stage 381)") {
	BarPour b;
	const float y = b.mark_y(100.0);
	b.frames(1, b.fx, y - 4.0f);
	CHECK(b.target_y() == doctest::Approx(b.expect_at(y - 4.0f)).epsilon(1e-4)); // 4 px off: on the mark, or a nearer stop
	CHECK(std::fabs(b.target_y() - (y - 4.0f)) <= 6.0f);
	// a height more than its few pixels from every stop of either bar: where the pointer is
	float free_y = -1.0f;
	for (float off = 7.0f; off < 60.0f && free_y < 0.0f; off += 0.5f) {
		free_y = b.expect_at(y - off) == y - off ? y - off : -1.0f;
	}
	REQUIRE(free_y > 0.0f);
	b.frames(1, b.fx, free_y);
	CHECK(std::fabs(b.target_y() - free_y) < 0.5f);
	b.frames(1, b.fx, y + 3.0f); // back onto the mark
	// a hand that shakes a pixel or two about the mark, and moves sideways: the second runs on
	for (int k = 0; k < 90; ++k) {
		b.frames(1, b.fx - static_cast<float>(k % 30), y + static_cast<float>(k % 3) - 1.0f);
	}
	CHECK(b.flow() > 0.0); // (it pours: its second held)
}

TEST_CASE("ui: the pour bar is filled with what is in the bottle, to its volume on the bar, and falls as it pours; its arrows step its target a mark of either bar at a time and start its second again (Stage 381)") {
	BarPour b;
	const lab::glass::Vessel *g = lab::glass::find("bottle", 500);
	float bx = 0, by = 0;
	REQUIRE(reach::locate(*b.p.ui, "pourbar", bx, by));
	const auto fill_top = [&]() {
		// the bar's liquid: the drawn rectangles within the bar, the highest top of them
		const lab::DrawList &list = b.p.ui->draw();
		float top = 1e9f;
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.x - (bx - 14.0f + 1.0f)) < 0.01f && c.w > 20.0f && c.h < 300.0f) {
				top = std::min(top, c.y);
			}
		}
		return top;
	};
	const double held = b.p.item("acid").liquid_ml;
	CHECK(fill_top() == doctest::Approx(b.foot - static_cast<float>(held / g->capacity() * 300.0)).epsilon(1e-3));
	// the arrows: up a stop (the lowest of either bar's marks), up again, down; each starts the second again
	const std::vector<double> stops = b.stops();
	REQUIRE(stops.size() > 3);
	b.p.ui->key(lab::Ui::KeyUp);
	CHECK(b.target_y() == doctest::Approx(b.bar_y(stops[1])).epsilon(1e-4));
	b.p.ui->key(lab::Ui::KeyUp);
	CHECK(b.target_y() == doctest::Approx(b.bar_y(stops[2])).epsilon(1e-4));
	b.p.ui->key(lab::Ui::KeyDown);
	CHECK(b.target_y() == doctest::Approx(b.bar_y(stops[1])).epsilon(1e-4));
	b.frames(25, b.fx, b.fy);
	CHECK(b.flow() == 0.0); // (its half second, from the last key)
	b.frames(75, b.fx, b.fy);
	CHECK(b.flow() > 0.0);
	CHECK(fill_top() > b.foot - static_cast<float>(held / g->capacity() * 300.0) + 5.0f); // (fallen as it pours)
	b.frames(300, b.fx, b.fy);
	CHECK(std::fabs(b.p.item("acid").liquid_ml - stops[1]) < std::max(1.0, 0.01 * g->capacity()));
}

// (Stage 381, GAME_SPEC §13, To a mark; the user, 2026-12-09: "a bar for the target vessel, where it visualizes a
// simplified view of the target vessel, exactly like the pouring vessel bar ... the target line should be the expected
// volume after the pour, it should be reversly synced to the pouring bar target line, and be in the empty section")
// The target bar: what is poured into, as the pour bar is the bottle.
struct IntoBar {
	BarPour &b;
	const lab::glass::Vessel *to = nullptr;
	double scale = 1.0;
	float foot = 0;
	explicit IntoBar(BarPour &pour) : b(pour) {
		const ItemView v = b.p.item(b.into);
		to = lab::glass::find(v.glassware, v.nominal_ml);
		REQUIRE(to != nullptr);
		scale = v.print_scale;
		float x = 0, y = 0;
		REQUIRE(reach::locate(*b.p.ui, "intobar", x, y));
		foot = y + 150.0f;
	}
	float y_of(double ml) const { return foot - static_cast<float>(ml / to->capacity() * 300.0); }
	// the target bar's height for what is to be left in the bottle: what the flask will hold then
	float y_left(double left_ml) const { return y_of(b.into0 + b.from0 - left_ml); }
	float target() {
		float x = 0, y = 0;
		REQUIRE(reach::locate(*b.p.ui, "intobar:target", x, y));
		return y;
	}
	float mark(double printed) {
		float x = 0, y = 0;
		REQUIRE_MESSAGE(reach::locate(*b.p.ui, "intobar:mark@" + std::to_string(printed), x, y), "no mark " << printed);
		return y;
	}
	double printed() { return b.p.item(b.into).liquid_ml * scale; }
	// where its target stands with the pointer at a height on it
	float expect_at(float y) {
		std::vector<float> ys;
		for (const double at : b.stops()) {
			ys.push_back(y_left(at));
		}
		return bar_lock(ys, y);
	}
};

// a text the screen draws in a colour (its baseline's height; none: NAN)
float drawn_text(const lab::DrawList &d, const std::string &says, uint32_t colour) {
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && c.color == colour && std::string(d.text.c_str() + c.first) == says) {
			return c.y;
		}
	}
	return std::nanf("");
}

TEST_CASE("ui: the target bar stands beside what is poured into, its top at its top, on its side away from the bottle; the pour bar on the bottle's far side, its foot at the pivot; their heights apart, from either side, the room seen closer or not; both still as it pours (Stage 381)") {
	// (the user, 2026-12-09: "The bottom of the pouring bar should align with the tip tilt rotation pivot point. The top
	// of the target bar should be the top of the target vessel. This way - both don't overlap")
	for (const float zoom : { 0.0f, 2.0f }) {
		for (const int col : { 18, 32 }) {
			CAPTURE(zoom);
			CAPTURE(col);
			const bool from_left = col < 25;
			BarPour b(zoom, col, "flask", from_left ? 0.0f : 12.0f); // (from the right: pressed right of the flask's middle)
			float px = 0, py = 0, ix = 0, iy = 0;
			REQUIRE(reach::locate(*b.p.ui, "pourbar", px, py));
			REQUIRE(reach::locate(*b.p.ui, "intobar", ix, iy));
			// heights: the pour bar over the lip, the target bar from the flask's top down, the lip's gap apart
			const float gap = (iy - 150.0f) - (py + 150.0f);
			CHECK(gap > 5.0f);
			CHECK(gap < 30.0f);
			CHECK(iy - 150.0f < b.fy); // (the press on the flask, under its top)
			// sides: the target bar away from the bottle, the pour bar on the bottle's far side
			// (Stage 1685; the user, "Pouring bars: 2, Stacked": from either side, the same columns about the press, not beside the vessels)
			CHECK(ix == doctest::Approx(px));
			CHECK(std::fabs(px - b.fx) < 40.0f);
			// still as it pours
			b.frames(80, b.fx, b.fy); // [1754 B: 80 frames, not 150: the pour is 1.5 s, its stream runs from the 31st frame to the 118th; user 12-30 10:48:26Z]
			REQUIRE(b.flow() > 0.0);
			float qx = 0, qy = 0, jx = 0, jy = 0;
			REQUIRE(reach::locate(*b.p.ui, "pourbar", qx, qy));
			REQUIRE(reach::locate(*b.p.ui, "intobar", jx, jy));
			CHECK(qx == doctest::Approx(px).epsilon(1e-5));
			CHECK(qy == doctest::Approx(py).epsilon(1e-5));
			CHECK(jx == doctest::Approx(ix).epsilon(1e-5));
			CHECK(jy == doctest::Approx(iy).epsilon(1e-5));
			b.frames(1, b.fx, b.fy, false);
		}
	}
}

TEST_CASE("ui: the target bar's line is what the flask will hold after the pour, over what it holds, moving against the pour bar's by the bars' capacities; it says so as the flask's marks read it, and holds still as the flask fills to it (Stage 381)") {
	BarPour b;
	IntoBar into(b);
	const lab::glass::Vessel *from = lab::glass::find("bottle", 500);
	// at the press: all of it, added to what the flask holds
	REQUIRE(b.into0 + b.from0 < into.to->capacity());
	CHECK(into.target() == doctest::Approx(into.y_of(b.into0 + b.from0)).epsilon(1e-4));
	// two heights on the pour bar clear of every stop of either bar
	std::vector<float> free;
	for (float up = 30.0f; up < 200.0f && free.size() < 2; up += 1.0f) {
		const float y = b.foot - up;
		if (b.expect_at(y) == y && (free.empty() || up - (b.foot - free.back()) > 25.0f)) {
			free.push_back(y);
		}
	}
	REQUIRE(free.size() == 2);
	b.frames(2, b.fx, free[0]);
	const float t1 = into.target(), p1 = b.target_y();
	b.frames(2, b.fx, free[1]);
	const float t2 = into.target(), p2 = b.target_y();
	CHECK(p2 < p1); // (the pour bar's line up: less poured)
	CHECK(t2 - t1 == doctest::Approx((p1 - p2) * from->capacity() / into.to->capacity()).epsilon(1e-3)); // (the target's down)
	const double left = (b.foot - p2) / 300.0 * from->capacity(), after = b.into0 + b.from0 - left;
	CHECK(t2 == doctest::Approx(into.y_of(after)).epsilon(1e-4));
	CHECK(t2 <= into.y_of(b.p.item("flask").liquid_ml) + 0.01f); // (in its empty part)
	char says[64];
	std::snprintf(says, sizeof says, "%.0f mL after", after * into.scale);
	CHECK_FALSE(std::isnan(bar_writing(b.p.ui->draw(), says)));
	// poured: the line where it was, the flask filled to it
	b.frames(480, b.fx, free[1]);
	CHECK(into.target() == doctest::Approx(t2).epsilon(1e-4));
	MESSAGE("expected " << after << " mL in the flask; it holds " << b.p.item("flask").liquid_ml);
	CHECK(std::fabs(b.p.item("flask").liquid_ml - after) < std::max(1.0, 0.01 * from->capacity()));
}

TEST_CASE("ui: at the target bar's height the pointer drives its line, the pour bar's following: held at the flask's 100 mark, the flask ends at 100 by its marks (Stage 381)") {
	// (the user, 2026-12-09: "if it's at the height of the target bar, it should move the target bar target line")
	BarPour b;
	IntoBar into(b);
	const float m100 = into.mark(100.0);
	b.frames(30, b.fx, m100);
	CHECK(into.target() == doctest::Approx(m100).epsilon(1e-4));
	const double left = b.into0 + b.from0 - 100.0 / into.scale;
	CHECK(b.target_y() == doctest::Approx(b.bar_y(left)).epsilon(1e-4));
	b.frames(480, b.fx, m100);
	MESSAGE("the flask by its marks: " << into.printed() << " mL; the bottle " << b.p.item("acid").liquid_ml << " true mL, " << left << " meant");
	CHECK(std::fabs(into.printed() - 100.0) < 1.0);
	CHECK(b.flow() == 0.0);
}

TEST_CASE("ui: both bars lock onto both vessels' marks, whichever the pointer drives: on the pour bar near where the flask reads 100, on the target bar near where the bottle reads 100; the nearer wins (Stage 381)") {
	// (the user, 2026-12-09: "both should snap to markers regardless of which is the \"driver\"")
	BarPour b;
	IntoBar into(b);
	const double flask100 = b.into0 + b.from0 - 100.0 / into.scale; // (left in the bottle for the flask's 100)
	const float on_pour = b.bar_y(flask100);
	b.frames(2, b.fx, on_pour + 3.0f);
	CHECK(b.target_y() == doctest::Approx(b.expect_at(on_pour + 3.0f)).epsilon(1e-4));
	CHECK(std::fabs(b.target_y() - (on_pour + 3.0f)) <= 3.0f + 1e-3f); // (on it, or a stop nearer still)
	const double bottle100 = 100.0 / b.p.item("acid").print_scale;
	const float on_into = into.y_left(bottle100);
	b.frames(2, b.fx, on_into - 3.0f);
	CHECK(into.target() == doctest::Approx(into.expect_at(on_into - 3.0f)).epsilon(1e-4));
	CHECK(std::fabs(into.target() - (on_into - 3.0f)) <= 3.0f + 1e-3f);
	if (into.expect_at(on_into - 3.0f) == on_into) {
		CHECK(b.target_y() == doctest::Approx(b.mark_y(100.0)).epsilon(1e-4)); // (the pour bar's line on its own 100 mark)
	}
}

TEST_CASE("ui: a pour that would overflow what it pours into says so: the target bar's line at its brim in red, its outline red, a warning over it, \"N mL over the brim\"; driven under its brim, none; the pour is not refused (Stage 381)") {
	// (the user, 2026-12-09: "If the liquid will overflow, the target line should visually indicate so, perhaps with a
	// change of color or a spill warning icon")
	BarPour b(0.0f, 18, "phenolphthalein");
	IntoBar into(b);
	const double over = b.into0 + b.from0 + b.p.item("phenolphthalein").solid_ml - into.to->capacity();
	MESSAGE("the 50 mL beaker holds " << b.into0 << " mL, the bottle " << b.from0 << ": " << over << " mL over its brim");
	REQUIRE(over > 0.0);
	float x = 0, y = 0;
	CHECK(reach::locate(*b.p.ui, "intobar:spill", x, y));
	CHECK(y < into.foot - 300.0f); // (over the bar)
	CHECK(into.target() == doctest::Approx(into.foot - 300.0f).epsilon(1e-4)); // (at its brim)
	const lab::DrawList &d = b.p.ui->draw();
	char says[64];
	std::snprintf(says, sizeof says, "%.0f mL over the brim", over); // (Stage 1736: reworded from "spills N mL": the liquid heaps some mL over the brim before it runs)
	CHECK_FALSE(std::isnan(drawn_text(d, says, 0xf05a5affu)));
	bool red = false;
	for (const lab::DrawCommand &c : d.commands) {
		const bool is = c.type == lab::DrawCommand::Outline && (c.color | 0xffu) == 0xf05a5affu && std::fabs(c.h - 300.0f) < 0.01f && std::fabs(c.y - (into.foot - 300.0f)) < 0.01f;
		red = red || is;
		if (is) { // (Stage 1757: the alpha its own check: the nearest bar whole, the others half, a stream's quarter)
			const int al = static_cast<int>(c.color & 0xffu);
			CHECK_MESSAGE(al >= 126, "(Stage 1757) the red outline: nothing pours, so half or whole, alpha ", al);
		}
	}
	CHECK(red);
	// to the beaker's 50 mark from the target bar: no warning
	const float m50 = into.mark(50.0);
	b.frames(30, b.fx, m50);
	CHECK_FALSE(b.p.ui->locate("intobar:spill", x, y));
	CHECK(into.target() == doctest::Approx(m50).epsilon(1e-4));
	// to all of it, between the bars: the warning again, and the pour runs
	b.frames(2, b.fx, into.foot - 331.0f); // (just over the pouring pair's foot: 28 px over the target pair's top)
	CHECK(reach::locate(*b.p.ui, "intobar:spill", x, y));
	b.frames(80, b.fx, into.foot - 331.0f); // [1754 B: 80 frames, not 150: the pour is 1.5 s; user 12-30 10:48:26Z]
	CHECK(b.flow() > 0.0);
	CHECK_FALSE(b.p.ui->lab().failed());
}

TEST_CASE("ui: a hand that shakes a few pixels at the press keeps its target at all of it: held so, it pours all of it (Stage 381)") {
	BarPour b;
	const auto shake = [](int k) { return static_cast<float>((k * 7919) % 7 - 3); }; // -3 .. 3 px
	for (int k = 0; k < 60; ++k) {
		b.frames(1, b.fx + shake(k + 2), b.fy + shake(k));
	}
	CHECK(b.target_y() == doctest::Approx(b.foot).epsilon(1e-5));
	for (int k = 0; k < 420; ++k) {
		b.frames(1, b.fx + shake(k + 2), b.fy + shake(k));
	}
	CHECK(b.p.item("acid").liquid_ml < 0.01 * 240.0);
}

TEST_CASE("ui: a person pours to the flask's 100 mark by the target bar, brought there in half a second and shaking, then corrected mid-pour to its 150 mark: the flask ends at 150 by its marks; every invariant held (Stage 381)") {
	BarPour b;
	IntoBar into(b);
	const auto shake = [](int f) { return static_cast<float>((f * 7919) % 5 - 2) * 0.5f; }; // -1 .. 1 px
	int f = 0;
	const auto hold = [&](int n, float y) {
		for (int k = 0; k < n; ++k, ++f) {
			b.p.ui->pointer(b.fx + shake(f), y + shake(f + 3), true);
			b.p.ui->frame(1.0 / 60.0);
			REQUIRE_MESSAGE(!b.p.ui->lab().failed(), b.p.ui->message());
		}
	};
	const auto move = [&](float from, float to, int n) {
		for (int k = 1; k <= n; ++k, ++f) {
			b.p.ui->pointer(b.fx + shake(f), from + (to - from) * static_cast<float>(k) / static_cast<float>(n) + shake(f + 3), true);
			b.p.ui->frame(1.0 / 60.0);
		}
	};
	hold(18, b.fy); // a moment's look at the bars
	const float m100 = into.mark(100.0), m150 = into.mark(150.0);
	move(b.fy, m100, 30); // to the 100 mark in half a second
	hold(30 + 30 + 20, m100); // its half second still, its aim, then a third of a second into the pour [1754 B: the pour is 1.5 s (flow from the 31st frame to the 118th); it was 60 + 30 + 60 when the pour was longer; user 12-30 10:48:26Z]
	CHECK(b.flow() > 0.0);
	const double pouring = into.printed();
	CHECK(pouring > b.into0 * into.scale + 1.0);
	move(m100, m150, 15); // a correction: no, to the 150 mark
	hold(600, m150);
	MESSAGE("the flask: " << pouring << " mL by its marks a second into the pour to 100, then corrected to the 150 mark: " << into.printed());
	CHECK(std::fabs(into.printed() - 150.0) < 0.01 * lab::glass::find("bottle", 500)->capacity()); // (1 % of the bottle's brim, as Stage 345's)
	CHECK(b.flow() == 0.0);
	b.p.ui->pointer(b.fx, m150, false); // let go
	for (int k = 0; k < 120; ++k) {
		b.p.ui->frame(1.0 / 60.0);
	}
	CHECK_FALSE(b.p.ui->lab().failed());
	float x = 0, y = 0;
	CHECK_FALSE(b.p.ui->locate("intobar", x, y));
}

TEST_CASE("ui: a hand pouring asks its vessel's law at a few tilts a frame, not forty: what a frame of a held pour costs is its own pour's, not a search's (Stage 207)") {
	Player p;
	p.drag("item:flask", "square:25,23");
	p.drag("item:acid", "square:18,23");
	float ax = 0, ay = 0, fx = 0, fy = 0;
	p.at("item:acid", ax, ay);
	p.at("item:flask", fx, fy);
	p.ui->pointer(ax, ay, true);
	p.ui->pointer(ax, ay, false);
	for (int k = 1; k <= 20; ++k) {
		p.ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
		p.ui->frame(1.0 / 60.0);
	}
	// the tables of the vessel's volumes at a tilt built in each frame (lab::contents::plain_pour's: each 129 integrals
	// of the turned vessel): the step's own, at its new tilt, and what the hand's search for its tilt asks
	p.ui->pointer(fx, fy, true);
	unsigned long long was = lab::contents::pour_tables_built();
	const auto built = [&]() {
		const unsigned long long now = lab::contents::pour_tables_built(), these = now - was;
		was = now;
		return static_cast<double>(these);
	};
	p.ui->frame(1.0 / 60.0);
	const double pressed = built(); // (where its liquid comes to its lip: sixteen halvings, once)
	double held = 0.0, most = 0.0;
	int frames = 0;
	const unsigned long long levels_was = lab::contents::pour_levels_filled();
	for (int k = 1; k < 330; ++k) { // the approach, and its five seconds' pour
		p.ui->frame(1.0 / 60.0);
		const double n = built();
		held += n;
		most = std::max(most, n);
		++frames;
	}
	// (Stage 528) and the levels' volumes found for them: all 129 a table, before
	const double levels = static_cast<double>(lab::contents::pour_levels_filled() - levels_was) / frames;
	p.ui->pointer(fx, fy, false);
	double back = 0.0;
	for (int k = 0; k < 60; ++k) {
		p.ui->frame(1.0 / 60.0);
		back = std::max(back, built());
	}
	MESSAGE("levels' volumes found: " << levels << " a frame held");
	CHECK(levels <= 100.0);
	MESSAGE("tables built: " << pressed << " at the press, " << held / frames << " a frame held (" << most << " at the most), " << back << " a frame at the most let go");
	CHECK(p.item("acid").liquid_ml < 1.0); // (it poured)
	CHECK(pressed <= 20.0);
	CHECK(held / frames <= 8.0); // (Stage 174's hand: some 42 a frame, 30 ms of it)
	CHECK(most <= 16.0);
	CHECK(back <= 16.0);
}

TEST_CASE("ui: a hand goes to its pouring place, and back to the hand, in the same half second of the screen's time at any speed of the clock; ] and [ (or + and -) set the clock's speed a stop up and down (Stage 174; Stage 1421: 1, 2, 5 a decade)") {
	for (const double speed : { 1.0, 0.01 }) {
		CAPTURE(speed);
		Player p;
		p.drag("item:flask", "square:25,23");
		p.drag("item:acid", "square:18,23");
		// the clock's speed by its keys, from 1x
		const auto key = [&](char c) { p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c)); };
		if (speed < 1.0) {
			key('[');
			CHECK(p.ui->draw().text.find("1/2x") != std::string::npos);
			key('-');
			CHECK(p.ui->draw().text.find("1/5x") != std::string::npos);
			for (int k = 0; k < 4; ++k) { // (1/10x, 1/20x, 1/50x, 1/100x)
				key(k % 2 == 0 ? '[' : '-');
			}
			CHECK(p.ui->draw().text.find("1/100x") != std::string::npos);
		}
		float ax = 0, ay = 0, fx = 0, fy = 0;
		p.at("item:acid", ax, ay);
		p.at("item:flask", fx, fy);
		p.ui->pointer(ax, ay, true);
		p.ui->pointer(ax, ay, false);
		for (int k = 1; k <= 20; ++k) {
			p.ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
			p.ui->frame(1.0 / 60.0);
		}
		const int64_t pressed = p.ui->lab().view().ticks;
		p.ui->pointer(fx, fy, true);
		std::vector<HandFrame> frames;
		for (int k = 0; k < 30; ++k) { // (Stage 1673: the pour starts at the bar's half second, 30 frames: let go before it)
			p.ui->frame(1.0 / 60.0);
			frames.push_back(hand_frame(p, "acid", true, pressed));
		}
		const lab::ItemView there = p.item("acid");
		CHECK(there.head_cm > 0.0); // at its lip
		CHECK(frames.back().angle == doctest::Approx(frames[frames.size() - 2].angle).epsilon(1.0e-3)); // and come to rest there
		CHECK(frames.back().lab_s == doctest::Approx(30.0 / 60.0 * speed).epsilon(0.05)); // the lab's clock at its own speed meanwhile // [1754 A: the 1x clock, user 12-30 09:03:48Z]
		p.ui->pointer(fx, fy, false); // let go before anything has run: straight back
		for (int k = 0; k < 31; ++k) {
			p.ui->frame(1.0 / 60.0);
			frames.push_back(hand_frame(p, "acid", false, pressed));
		}
		CHECK(p.item("acid").pours_into < 0); // in the hand again
		CHECK(p.item("acid").tilt == 0.0);
		CHECK(p.item("flask").liquid_ml == 0.0);
		const Smooth s = smooth_of(frames);
		CHECK(s.turning < 75.0);
		CHECK(s.moving < 120.0);
		if (speed < 1.0) {
			for (int k = 0; k < 9; ++k) { // (1/50x ... 1x, 2x, 5x, 10x)
				key(k % 3 == 0 ? ']' : k % 3 == 1 ? '+' : '=');
			}
			const std::string text = p.ui->draw().text;
			CHECK(text.find("10x") != std::string::npos);
			CHECK(text.find("1/10x") == std::string::npos);
		}
	}
}

TEST_CASE("ui: a person steps the clock by its keys at their own pace, 1, 2, 5 a decade, and the sound's tape follows each step (Stage 1421)") {
	// the user's yes to q1415: the keys step through 2x and 5x (and 1/2x, 1/5x), so the tape is heard without the
	// slider. A person presses a key, listens a second or so, presses again; the clock is each stop in turn, its label
	// says so, and the mixer is told each speed (Stage 1359's tape)
	Player p;
	const auto key = [&](char c) {
		p.ui->key(lab::Ui::KeyText, static_cast<uint32_t>(c));
		for (int k = 0; k < 72; ++k) { // a person's 1.2 s between presses
			p.ui->frame(1.0 / 60.0);
		}
	};
	CHECK(p.ui->speed() == 1.0);
	const double ups[] = { 2.0, 5.0, 10.0, 20.0, 50.0, 100.0 };
	for (const double want : ups) {
		key(']');
		CAPTURE(want);
		CHECK(p.ui->speed() == doctest::Approx(want));
		CHECK(p.ui->draw().text.find(std::to_string(static_cast<int>(want)) + "x") != std::string::npos);
	}
	const double downs[] = { 50.0, 20.0, 10.0, 5.0, 2.0, 1.0, 0.5, 0.2, 0.1, 0.05 };
	for (const double want : downs) {
		key('-');
		CAPTURE(want);
		CHECK(p.ui->speed() == doctest::Approx(want));
	}
	CHECK(p.ui->draw().text.find("1/20x") != std::string::npos);
	// from a slider's place between the stops (60x), the keys go to the stop beside it: 100x up, 50x down
	p.click("speed:60");
	key('=');
	CHECK(p.ui->speed() == doctest::Approx(100.0));
	p.click("speed:60");
	key('[');
	CHECK(p.ui->speed() == doctest::Approx(50.0));
}

TEST_CASE("ui: a person pours by hand at their own pace: carries the bottle over slowly, holds, lets go as the acid runs, presses again before it is back upright, and lets go for good; the stream is the acid's, from the lip into the flask, while it runs and not after (Stage 31)") {
	Player p;
	p.drag("item:flask", "square:25,23");
	p.drag("item:acid", "square:18,23");
	float ax = 0, ay = 0, fx = 0, fy = 0;
	p.at("item:acid", ax, ay);
	p.at("item:flask", fx, fy);
	const auto frames = [&](int n, float x, float y, bool held) {
		for (int k = 0; k < n; ++k) {
			// a hand is never still: the pointer wanders a pixel or two
			p.ui->pointer(x + static_cast<float>((k * 7) % 3 - 1), y + static_cast<float>((k * 5) % 3 - 1), held);
			p.ui->frame(1.0 / 60.0);
			REQUIRE(lab::check_O1(p.ui->optics()) == "");
			REQUIRE_FALSE(p.ui->lab().failed());
		}
	};
	const auto stream = [&]() { return body_of(p.ui->optics(), "acid~stream"); };
	p.ui->pointer(ax, ay, true);
	p.ui->pointer(ax, ay, false);
	for (int k = 1; k <= 90; ++k) { // a second and a half on the way
		const float t = static_cast<float>(k) / 90.0f;
		p.ui->pointer(ax + (fx - ax) * t, ay + (fy - ay) * t, false);
		p.ui->frame(1.0 / 60.0);
	}
	frames(20, fx, fy, false); // over it, a moment
	CHECK(stream() < 0);
	p.ui->pointer(fx, fy, true);
	// held until the acid runs: the first of it comes when the lip is down to it
	int waited = 0;
	while (waited < 400 && !(p.item("acid").pours_ml_s > 0.0)) {
		frames(1, fx, fy, true);
		++waited;
	}
	REQUIRE(waited < 400);
	MESSAGE("held " << waited / 60.0 << " s before the acid ran: the bottle turned " << p.item("acid").turn * 180.0 / M_PI << " degrees");
	CHECK(p.item("acid").turn > 1.2);
	frames(12, fx, fy, true); // and a moment more
	{
		// the stream: from the bottle's lip down into the flask, of the acid itself (Stage 172: one body with the
		// bottle's acid, a path's shape; its box reaches from within the bottle to the flask's middle, where its axis is)
		const lab::OpticsScene &scene = p.ui->optics();
		const int s = stream();
		REQUIRE(s >= 0);
		namespace L = lab::optics_layout;
		const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + s * L::BODY_VECS + L::RECT) * 4];
		float flask_x = 0, flask_y = 0;
		p.at("item:flask", flask_x, flask_y);
		const lab::OpticsSection *section = nullptr;
		for (const lab::OpticsSection &each : scene.sections) {
			section = each.body == s ? &each : section;
		}
		REQUIRE(section != nullptr);
		REQUIRE(section->stream.a0 > 0.0);
		// (its far side is past the flask's middle by no more than the stream's own reach from its axis)
		const double cm_per_px = static_cast<double>(scene.table[static_cast<size_t>(L::HEADER_VECS + s * L::BODY_VECS + L::FORM) * 4 + 1]);
		const float far_side = rect[0] + rect[2] - flask_x;
		CHECK(far_side > 0.0f);
		CHECK(far_side < static_cast<float>(1.1 * std::max(section->stream.a0, section->stream.b0) / cm_per_px) + 1.0f);
		CHECK(body_of(scene, "acid~lip") < 0);
		CHECK(scene.groups); // (of the bottle's complex)
		// as deep as the mouth is wet, and thinner than that, where it leaves
		CHECK(section->stream.a0 > section->stream.b0);
		CHECK(2.0 * section->stream.b0 < p.item("acid").head_cm);
	}
	const double first = p.item("flask").liquid_ml;
	CHECK(first > 0.0);
	// let go: it turns back, and before it is upright the button is pressed again: it tilts again, and pours on
	frames(8, fx, fy, false);
	CHECK(p.item("acid").pours_into >= 0);
	p.ui->pointer(fx, fy, true);
	frames(100, fx, fy, true); // (Stage 345: its bar's second held, then it pours on)
	CHECK(p.item("acid").pours_into >= 0);
	CHECK(p.item("acid").pours_ml_s > 0.0);
	CHECK(p.item("flask").liquid_ml > first);
	// let go for good: upright, in the hand, no stream; and put down where it stood (Stage 174: turned back slowly
	// while it runs)
	frames(150, fx, fy, false);
	CHECK(p.item("acid").pours_into < 0);
	CHECK(stream() < 0);
	const double poured = p.item("flask").liquid_ml;
	frames(30, fx, fy, false);
	CHECK(p.item("flask").liquid_ml == doctest::Approx(poured).epsilon(1e-3));
	float home_x = 0, home_y = 0;
	p.at("square:18,23", home_x, home_y);
	frames(30, home_x, home_y, false);
	p.ui->pointer(home_x, home_y, true);
	p.ui->pointer(home_x, home_y, false);
	CHECK(p.item("acid").place == "bench");
	well_formed(p.ui->draw());
}

TEST_CASE("ui: a picture of a pour by hand, by the truth's own rays (written where LAB_PICTURE names a file, as a PPM) (Stage 31)") {
	const char *path = std::getenv("LAB_PICTURE");
	if (path == nullptr) {
		return;
	}
	Player p;
	p.drag("item:flask", "square:25,23");
	p.drag("item:acid", "square:18,23");
	float ax = 0, ay = 0, fx = 0, fy = 0;
	p.at("item:acid", ax, ay);
	p.at("item:flask", fx, fy);
	p.ui->pointer(ax, ay, true);
	p.ui->pointer(ax, ay, false);
	p.ui->pointer(fx, fy, false);
	p.ui->frame(1.0 / 60.0);
	p.ui->pointer(fx, fy, true);
	const int held = std::getenv("LAB_PICTURE_FRAMES") != nullptr ? std::atoi(std::getenv("LAB_PICTURE_FRAMES")) : 150;
	for (int k = 0; k < held; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	const lab::OpticsScene scene = p.ui->optics();
	const int x0 = static_cast<int>(fx) - 260, y0 = static_cast<int>(fy) - 330, w = 420, h = 480;
	std::vector<double> rgb(static_cast<size_t>(w) * h * 3, 0.0);
	std::vector<std::thread> threads;
	std::atomic<int> next{ 0 };
	for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) {
		threads.emplace_back([&] {
			for (int y = next.fetch_add(1); y < h; y = next.fetch_add(1)) {
				for (int x = 0; x < w; ++x) {
					lab::optics_area_truth(scene, x0 + x, y0 + y, 1, &rgb[(static_cast<size_t>(y) * w + x) * 3]);
				}
			}
		});
	}
	for (std::thread &t : threads) {
		t.join();
	}
	std::FILE *out = std::fopen(path, "wb");
	REQUIRE(out != nullptr);
	std::fprintf(out, "P6\n%d %d\n255\n", w, h);
	for (size_t i = 0; i < rgb.size(); ++i) {
		const double v = std::min(std::max(rgb[i], 0.0), 1.0), encoded = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
		std::fputc(static_cast<int>(encoded * 255.0 + 0.5), out);
	}
	std::fclose(out);
	MESSAGE("the bottle turned " << p.item("acid").turn * 180.0 / M_PI << " degrees, pouring " << p.item("acid").pours_ml_s << " mL/s");
}

TEST_CASE("ui: a person seals the flask with the stopper, carried onto its neck, and caps the acid bottle from its readout; the stopper is rubber at the flask's mouth, the cap on the bottle's, bodies of the pass (Stage 28)") {
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:acid", "square:34,27");
	p.drag("item:stopper", "item:flask"); // put down on the flask: into its neck
	REQUIRE(p.item("stopper").place == "on");
	CHECK(p.item("flask").sealed);
	for (int k = 0; k < 10; ++k) { // the bench opens out of equilibrium: a moment for the acid's gas to settle at the room's pressure
		p.ui->frame(1.0 / 60.0);
	}
	p.click("item:acid");
	p.click("screw:acid");
	INFO(p.ui->message());
	CHECK(p.item("acid").screwed);
	CHECK(p.item("acid").sealed);
	p.ui->frame(0.0);
	namespace L = lab::optics_layout;
	const lab::OpticsScene &scene = p.ui->optics();
	float fx = 0, fy = 0;
	p.at("item:flask", fx, fy);
	int at_mouth = 0;
	for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
		const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
		const float kind = scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::FORM) * 4];
		at_mouth += kind == 3.0f && std::fabs(rect[0] + rect[2] / 2 - fx) < 2.0f && rect[2] < 50.0f ? 1 : 0; // a slab across the flask's axis, narrow: the stopper
	}
	CHECK(at_mouth == 1);
	p.click("screw:acid"); // off again
	CHECK_FALSE(p.item("acid").sealed);
	// pulled out: picked up off the neck and put down on the bench
	p.drag("item:stopper", "square:16,29");
	CHECK(p.item("stopper").place == "bench");
	CHECK_FALSE(p.item("flask").sealed);
}

TEST_CASE("ui: the room is a cube whose edge cells are black: a ray comes to the wall, to a black cell along an edge or to a white one, by where it goes; the wall's table has the room's black and white far off; the pass's rays and the truth's go to the same places (Stage 33)") {
	Player p;
	p.click("pause");
	p.drag("item:flask", "square:25,27");
	p.ui->frame(0.0);
	const lab::OpticsScene &scene = p.ui->optics();
	namespace L = lab::optics_layout;
	REQUIRE(scene.table[3 * 4 + 2] > 0.0f); // the room's side
	CHECK(scene.table[3 * 4 + 3] == doctest::Approx(scene.table[3 * 4 + 2] / 16.0f));
	CHECK(scene.far_left == 0.0); // a black cell
	CHECK(scene.far_right > 0.6); // any other cell off the wall: the room's white
	CHECK(scene.wall_beyond == doctest::Approx(scene.far_right));
	// the room itself: a cube about the screen's middle, its back face the wall
	const double side = scene.table[3 * 4 + 2], cell = scene.table[3 * 4 + 3], wall = scene.table[2 * 4], lo = 960.0 - 0.5 * side;
	const auto comes = [&](double px, double py, double pz, double tx, double ty, double tz, double landing[2]) {
		const double d = std::sqrt((tx - px) * (tx - px) + (ty - py) * (ty - py) + (tz - pz) * (tz - pz));
		const double from[3] = { px, py, pz }, along[3] = { (tx - px) / d, (ty - py) / d, (tz - pz) / d };
		return lab::optics_room_exit(scene, from, along, landing);
	};
	double at[2] = { 0.0, 0.0 };
	// straight on from the screen's middle: the wall, where it looks
	CHECK(comes(960, 540, 0, 960, 540, wall, at) == 0);
	CHECK(at[0] == doctest::Approx(960.0));
	CHECK(at[1] == doctest::Approx(540.0));
	// to the wall beyond the screen, short of its edge cells: the wall, there; into a cell along its edge: black
	CHECK(comes(960, 540, 0, lo + 1.5 * cell, 540, wall, at) == 0);
	CHECK(at[0] == doctest::Approx(lo + 1.5 * cell));
	CHECK(comes(960, 540, 0, lo + 0.5 * cell, 540, wall, at) == 2);
	CHECK(comes(960, 540, 0, 960, 540 + 0.5 * side - 0.5 * cell, wall, at) == 2);
	// sideways to the left face: white at its middle, black along its edge with the wall and its edge with the front
	CHECK(comes(960, 540, wall - 0.5 * side, lo, 540, wall - 0.5 * side, at) == 1);
	CHECK(comes(960, 540, wall - 0.5 * cell, lo, 540, wall - 0.5 * cell, at) == 2);
	CHECK(comes(960, 540, wall - side + 0.5 * cell, lo, 540, wall - side + 0.5 * cell, at) == 2);
	// up to the ceiling, and back to the front face: white at their middles, black in the front's corner
	CHECK(comes(960, 540, wall - 0.5 * side, 960, 540 - 0.5 * side, wall - 0.5 * side, at) == 1);
	CHECK(comes(960, 540, 0, 960, 540, wall - side, at) == 1);
	CHECK(comes(960, 540, 0, lo + 0.5 * cell, 540 - 0.5 * side + 0.5 * cell, wall - side, at) == 2);
	// and through a flask the pass's rays and the truth's go to the same places
	float fx = 0, fy = 0;
	p.at("item:flask", fx, fy);
	int rays = 0, apart = 0;
	for (int y = static_cast<int>(fy) - 70; y <= static_cast<int>(fy) + 70; ++y) { // (every row: the flask at the bench's half scale, Stage 134)
		for (int x = static_cast<int>(fx) - 60; x <= static_cast<int>(fx) + 60; ++x) {
			if (lab::optics_cover(scene, x, y) <= 0.0) {
				continue;
			}
			const lab::OpticsRay mine = lab::optics_ray(scene, x + 0.5, y + 0.5, 550.0), exact = lab::optics_exact_ray(scene, x + 0.5, y + 0.5, 550.0);
			++rays;
			apart += (mine.x < -5.0e4) != (exact.x < -5.0e4) || (mine.x > 5.0e4) != (exact.x > 5.0e4) || (std::fabs(mine.x) < 5.0e4 && std::hypot(mine.x - exact.x, mine.y - exact.y) > 1.0) ? 1 : 0;
		}
	}
	REQUIRE(rays > 2000);
	CHECK(apart * 100 <= rays); // (a ray in a hundred at most: at a rim the two tracers part by a hair)
}

TEST_CASE("ui: let go, a hand turns the bottle back slowly while its liquid runs: the stream dies away over three frames and more, never growing, its last falling on after it has stopped at the lip; then, its liquid under the lip, upright fast (Stage 174)") {
	Player p;
	p.drag("item:flask", "square:25,23");
	p.drag("item:acid", "square:18,23");
	float ax = 0, ay = 0, fx = 0, fy = 0;
	p.at("item:acid", ax, ay);
	p.at("item:flask", fx, fy);
	p.ui->pointer(ax, ay, true); // picked up
	p.ui->pointer(ax, ay, false);
	for (int k = 1; k <= 20; ++k) {
		p.ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
		p.ui->frame(1.0 / 60.0);
	}
	p.ui->pointer(fx, fy, true);
	// held until its stream runs at half a hand's rate
	bool running = false;
	for (int k = 0; k < 1500 && !running; ++k) {
		p.ui->frame(1.0 / 60.0);
		running = p.item("acid").pours_ml_s >= 100.0; // [1754 B: half the plan's top, 107 mL/s of this bottle, as 15 was half of main's hand's rate; the user, 12-28 19:00:59Z, 1.5 s]
	}
	REQUIRE(running);
	p.ui->pointer(fx, fy, false); // let go
	const double in_flask = p.item("flask").condensed_ml;
	double was = p.item("acid").pours_ml_s, tilt_was = p.item("acid").tilt, slowest_running = 1.0, fastest_running = 0.0, fastest_after = 0.0;
	int ran = 0, dripped = 0, tail = 0, upright = -1;
	for (int k = 0; k < 400 && upright < 0; ++k) {
		p.ui->frame(1.0 / 60.0);
		const lab::ItemView acid = p.item("acid");
		const double back = (tilt_was - acid.tilt) * 60.0; // a share of the full tilt a second
		tilt_was = acid.tilt;
		CHECK(back >= 0.0); // never on again
		if (acid.pours_ml_s > 0.0) {
			++ran;
			CHECK(dripped == 0); // (a stream, then drops: not back)
			CHECK((ran == 1 ? acid.pours_ml_s <= was : acid.pours_ml_s < was)); // dying away [1754 C: only the let-go frame's own reading, the last one's (110.760 = 110.760, then 4.483, 2.124, 0), may equal: the first pair; strict after; user 12-30 10:48:26Z]
			was = acid.pours_ml_s;
			slowest_running = std::min(slowest_running, back);
			fastest_running = std::max(fastest_running, back);
		} else if (acid.drips_ml_s > 0.0) {
			++dripped;
		} else if (acid.pours_into >= 0) {
			fastest_after = std::max(fastest_after, back);
		}
		tail += lab::optics_body(p.ui->optics(), "acid~tail0") >= 0 ? 1 : 0;
		if (acid.pours_into < 0) {
			upright = k;
		}
	}
	MESSAGE("its stream ran " << ran << " frames after it was let go, drops " << dripped << ", its last in the air " << tail << "; upright after " << upright);
	// (Stage 1739; the user, 2026-12-29T20:38:42Z) the stream after a let-go runs 3 frames and more, was 15: the bottle comes upright in one ease at a held acceleration (about 0.5 s),
	// what runs weakens with the tilt by the pour law, so the stream ends sooner than the stopped-then-turned-back one of Stage 174 (three frames and more)
	CHECK(ran >= 3); // (Stage 1739; the user, 2026-12-29T20:38:42Z: the whole way back in half a second)
	CHECK(ran <= 45);
	CHECK(fastest_running <= 13.0 * (ran + 1) / 60.0 * 1.05); // turned back at the held acceleration's own speed a frame after the let-go, not let fall back (Stage 1739)
	(void)slowest_running;
	CHECK(tail >= 2); // what was in the air as it stopped at the lip is seen falling on
	CHECK(fastest_after > 1.0); // under the lip: fast
	REQUIRE(upright > 0);
	CHECK(upright < 180);
	// what ran while it was turned back is in the flask: some millilitres, as the law has it at each angle
	const double more = p.item("flask").condensed_ml - in_flask;
	CHECK(more > 1.5);
	CHECK(more < 12.0);
}

namespace {
// (Stage 208) A layered pour: the layered beaker carried over the empty one by hand, its pictures read
struct LayeredPour {
	Player p;
	float fx = 0, fy = 0;
	LayeredPour() {
		std::string why;
		p.ui = lab::Ui::open(read("data/benches/layers.json"), why);
		REQUIRE_MESSAGE(p.ui != nullptr, why);
		p.ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen (an experiment opens fitted)
		p.ui->frame(1.0 / 60);
		float ax = 0, ay = 0;
		p.at("item:beaker", ax, ay);
		p.at("item:empty", fx, fy);
		p.ui->pointer(ax, ay, true);
		p.ui->pointer(ax, ay, false);
		for (int k = 1; k <= 20; ++k) { // carried over it, a third of a second
			p.ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
			p.ui->frame(1.0 / 60.0);
		}
	}
	// a set's liquid row (its absorption, band by band)
	static std::vector<float> row(const lab::OpticsScene &scene, int set) {
		namespace L = lab::optics_layout;
		const float *r = &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::LIQUID_ROW) * L::ROW)];
		return std::vector<float>(r, r + L::ROW);
	}
	static int set_of(const lab::OpticsScene &scene, int body) {
		namespace L = lab::optics_layout;
		return static_cast<int>(scene.table[static_cast<size_t>(L::HEADER_VECS + body * L::BODY_VECS + L::SET) * 4]);
	}
	// a set's band table: the count, then each band's set, from and to, its middle and its two shares (Stage 455)
	static const float *bands(const lab::OpticsScene &scene, int set) {
		namespace L = lab::optics_layout;
		return &scene.rows[static_cast<size_t>((set * L::ROWS_PER_SET + L::BANDS_ROW) * L::ROW)];
	}
	// how unlike two rows are: what they differ by over what they come to
	static double unlike(const std::vector<float> &a, const std::vector<float> &b) {
		double apart = 0.0, all = 0.0;
		for (size_t i = 0; i < a.size() && i < b.size(); ++i) {
			apart += std::fabs(static_cast<double>(a[i]) - static_cast<double>(b[i]));
			all += std::fabs(static_cast<double>(a[i])) + std::fabs(static_cast<double>(b[i]));
		}
		return all > 0.0 ? apart / all : 0.0;
	}
};
} // namespace

// (Stage 345) at a person's pace: the pointer brought up to a mark in half a second, shaking a pixel or so all the
// while (within its snap: the target stays), a correction made mid-pour; the layered beaker, every invariant checked
TEST_CASE("ui: the pour bar of a layered beaker says the volume at each boundary between its liquids and at its surface, and its target's volume (Stage 345)") {
	// (the user, 2026-12-09: "I want to see the max vessel capacity, the volume marks of each barrier between liquids in
	// the vessel, and the volume of the current target line")
	LayeredPour pour;
	Player &p = pour.p;
	for (int k = 0; k < 10; ++k) {
		p.ui->pointer(pour.fx, pour.fy, true);
		p.ui->frame(1.0 / 60.0);
	}
	const lab::ItemView beaker = p.item("beaker");
	REQUIRE(beaker.layers.size() >= 2); // (the green over the blue, their boundary's gradient in thinner layers)
	const double f = beaker.print_scale;
	float bx = 0, by = 0;
	REQUIRE(reach::locate(*p.ui, "pourbar", bx, by));
	const float foot = by + 150.0f;
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	REQUIRE(g != nullptr);
	const auto height = [&](double ml) { return foot - static_cast<float>(ml / g->capacity() * 300.0); };
	// each layer's top from the bottom: said at its height, or left out for a note said within 14 px of it
	std::vector<float> said{ foot, height(g->nominal_ml / f) }; // (the target, all of it; and its printed capacity)
	std::vector<std::pair<double, float>> tops; // (each top's volume, and where it is said: NAN where it is not)
	double under = 0.0;
	int shown = 0;
	for (auto it = beaker.layers.rbegin(); it != beaker.layers.rend(); ++it) {
		under += it->liquid_ml;
		char says[32];
		std::snprintf(says, sizeof says, "%.0f mL", under * f);
		tops.emplace_back(under, bar_writing(p.ui->draw(), says));
		if (!std::isnan(tops.back().second)) {
			said.push_back(height(under));
			++shown;
		}
	}
	for (const auto &[ml, at] : tops) {
		CAPTURE(ml);
		if (!std::isnan(at)) {
			CHECK(at == doctest::Approx(height(ml) + 5.0f).epsilon(1e-4));
		} else {
			bool near = false;
			for (const float y : said) {
				near = near || (std::fabs(y - height(ml)) < 14.0f && y != height(ml));
			}
			CHECK(near);
		}
	}
	MESSAGE(beaker.layers.size() << " layers, " << shown << " of their tops said");
	CHECK(shown >= 2); // (the boundary and the surface at the least)
	CHECK_FALSE(std::isnan(bar_writing(p.ui->draw(), "all"))); // (its target at its foot: all of it)
	// to the 100 mark: its target says so
	float x = 0, y = 0;
	REQUIRE(reach::locate(*p.ui, "pourbar:mark@100.000000", x, y));
	for (int k = 0; k < 3; ++k) {
		p.ui->pointer(pour.fx, y, true);
		p.ui->frame(1.0 / 60.0);
	}
	CHECK(bar_writing(p.ui->draw(), "100 mL left") == doctest::Approx(y + 5.0f).epsilon(1e-3));
	p.ui->pointer(pour.fx, y, false);
	p.ui->frame(1.0 / 60.0);
}

TEST_CASE("ui: a person pours the top of a layered beaker to a mark by its bar: shaking hands keep the target, a correction mid-pour is followed, what is left ends at the mark and the layer under it stays; every invariant held (Stage 345)") {
	LayeredPour pour;
	Player &p = pour.p;
	p.ui->pointer(pour.fx, pour.fy, true);
	p.ui->frame(1.0 / 60.0);
	const auto shake = [](int f) { return static_cast<float>((f * 7919) % 5 - 2) * 0.5f; }; // -1 .. 1 px
	const auto mark = [&](double printed) {
		float x = 0, y = 0;
		REQUIRE_MESSAGE(reach::locate(*p.ui, "pourbar:mark@" + std::to_string(printed), x, y), "no mark " << printed);
		return y;
	};
	const auto left = [&] { return p.item("beaker").liquid_ml * p.item("beaker").print_scale; };
	const double full = left();
	int f = 0;
	const auto hold = [&](int n, float x, float y) {
		for (int k = 0; k < n; ++k, ++f) {
			p.ui->pointer(x + shake(f), y + shake(f + 3), true);
			p.ui->frame(1.0 / 60.0);
			REQUIRE_MESSAGE(!p.ui->lab().failed(), p.ui->message());
		}
	};
	hold(18, pour.fx, pour.fy); // a moment's look at the bar
	const float to50 = mark(50.0);
	for (int k = 1; k <= 30; ++k, ++f) { // up to the 50 mark in half a second
		p.ui->pointer(pour.fx + shake(f), pour.fy + (to50 - pour.fy) * static_cast<float>(k) / 30.0f + shake(f + 3), true);
		p.ui->frame(1.0 / 60.0);
	}
	hold(30 + 10, pour.fx, to50); // (Stage 1754) its half second still, then 10 frames, a sixth of a second, into the plan's 1.5 s (its bell's climb is 0.375 s: some 5 % of what is to run is out, 6 mL of the 115): the correction below comes while it climbs, as a person's does // [1754 C: the plan's 1.5 s: hold and die-away, user 12-30 10:48:26Z]
	const double pouring = left();
	CHECK(pouring < full - 1.0); // (shaking within the snap did not keep its second from passing)
	CHECK(p.item("beaker").pours_ml_s > 0.0);
	const float to100 = mark(100.0);
	for (int k = 1; k <= 15; ++k, ++f) { // a correction: no, to the 100 mark
		p.ui->pointer(pour.fx + shake(f), to50 + (to100 - to50) * static_cast<float>(k) / 15.0f + shake(f + 3), true);
		p.ui->frame(1.0 / 60.0);
	}
	hold(600, pour.fx, to100);
	const double ended = left();
	MESSAGE("the layered beaker: " << full << " mL by its marks, " << pouring << " a sixth of a second into the pour to 50, then corrected to the 100 mark: " << ended); // [1754 C: the plan's 1.5 s: hold and die-away, user 12-30 10:48:26Z]
	CHECK(std::fabs(ended - 100.0) < 2.5); // (a 250 mL beaker's bar: 1 % of its brim)
	CHECK(p.item("beaker").pours_ml_s == 0.0);
	hold(30, pour.fx, to100);
	p.ui->pointer(pour.fx, to100, false); // let go
	for (int k = 0; k < 120; ++k) {
		p.ui->frame(1.0 / 60.0);
	}
	CHECK_FALSE(p.ui->lab().failed());
	// what was poured: the green on top, none of the blue under it
	const lab::ItemView got = p.item("empty");
	CHECK(lab::mol_of(got.contents, "nickel_ion") > 0.0);
	CHECK(lab::mol_of(got.contents, "copper_ion") < 0.02 * lab::mol_of(got.contents, "nickel_ion"));
}

TEST_CASE("ui: a layered vessel poured by hand: its stream is the layer at its lip, the top one's colour first, then the one under it, the change running down the stream from the lip; its last drops the last layer's (Stage 208)") {
	// the user, at Stage 174's fourth look: "I expect the top liquid to pour first, but the color of the stream is of
	// the bottom liquid or some mixture ... the visual color of the stream and drops are wrong"
	LayeredPour pour;
	Player &p = pour.p;
	std::vector<float> green, blue;
	{
		// the beaker's bands: the blue at the bottom, the green at the top (and between them, where the two meet, what
		// has diffused across)
		const lab::OpticsScene &scene = p.ui->optics();
		const int beaker = lab::optics_body(scene, "beaker");
		REQUIRE(beaker >= 0);
		const float *b = LayeredPour::bands(scene, LayeredPour::set_of(scene, beaker));
		REQUIRE(b[0] >= 2.0f);
		blue = LayeredPour::row(scene, static_cast<int>(b[1]));
		green = LayeredPour::row(scene, static_cast<int>(b[1 + lab::optics_layout::BAND_STRIDE * (static_cast<int>(b[0]) - 1)]));
		REQUIRE(LayeredPour::unlike(green, blue) > 0.2);
	}
	// what the stream is seen as, frame by frame: 1 the green, 2 changing (the blue at the lip, the green under it), 3
	// the blue; 0 none, or another
	int stage = 0, greens = 0, changes = 0, blues = 0, drops = 0, other_drops = 0;
	bool back = false;
	for (int f = 0; f < 500; ++f) { // (Stage 345: held still, its bar's second first)
		p.ui->pointer(pour.fx, pour.fy, f < 460);
		p.ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = p.ui->optics();
		CAPTURE(f);
		CAPTURE(lab::optics_body(scene, "beaker"));
		CAPTURE(body_of(scene, "beaker~stream"));
		REQUIRE(lab::check_O1(scene) == "");
		const int s = body_of(scene, "beaker~stream");
		int now = 0;
		if (s >= 0) {
			const int set = LayeredPour::set_of(scene, s);
			const float *b = LayeredPour::bands(scene, set);
			if (b[0] < 2.0f) {
				const std::vector<float> r = LayeredPour::row(scene, set);
				now = LayeredPour::unlike(r, green) < 0.03 ? 1 : LayeredPour::unlike(r, blue) < 0.03 ? 3 : 0;
			} else {
				// at the lip the bluer, the furthest down the greener
				const std::vector<float> lip = LayeredPour::row(scene, static_cast<int>(b[1])), down = LayeredPour::row(scene, static_cast<int>(b[1 + lab::optics_layout::BAND_STRIDE * (static_cast<int>(b[0]) - 1)]));
				CHECK(LayeredPour::unlike(lip, blue) < LayeredPour::unlike(down, blue));
				CHECK(LayeredPour::unlike(down, green) < LayeredPour::unlike(lip, green));
				now = 2;
			}
		}
		if (now > 0) {
			back = back || now < stage;
			stage = std::max(stage, now);
		}
		greens += now == 1 ? 1 : 0;
		changes += now == 2 ? 1 : 0;
		blues += now == 3 ? 1 : 0;
		// the drops it lets go at its end: the blue's
		for (const lab::FallingDrop &d : p.ui->falling_drops()) { // (Stage 1087: a drop in the air is a mask)
			if (d.id.rfind("beaker~drop", 0) == 0) {
				++drops;
				// (Stage 256) the bottom layer's, not the top one's: its blue, more blue than green (or too faint to tint)
				other_drops += !d.lens && ((d.rgba >> 16) & 0xff) > ((d.rgba >> 8) & 0xff) ? 1 : 0;
			}
		}
	}
	MESSAGE("frames of the green " << greens << ", changing " << changes << ", the blue " << blues << "; drops seen " << drops << ", not blue " << other_drops);
	CHECK(greens > 27); // the top layer, a third of the plan's 90 frames and more [1754 B: was 60 of a pour of 5 s and more; the pour is 1.5 s, the green 43 frames of 88, the blue 37; user 12-28 19:00:59Z]
	CHECK(changes >= 3); // the change runs down it
	CHECK(blues > 27); // then the one under it [1754 B: as the green's: 37 frames, never back, no drop not blue; user 12-28 19:00:59Z]
	CHECK_FALSE(back); // never back to the green
	// [1754 E: the line `drops > 0` is out: the 1.5 s pour lets no drop go at its end, and `drops >= 0` is no test; user 2026-12-31T20:40:29Z]
	CHECK(other_drops == 0);
	// and what the lab moved: the green and the blue in the empty beaker
	const lab::ItemView got = p.item("empty");
	CHECK(lab::mol_of(got.contents, "nickel_ion") > 0.0);
	CHECK(lab::mol_of(got.contents, "copper_ion") > 0.0);
}

TEST_CASE("ui: what is in the air falls at the frame's clock, not by the lab's whole steps: at forty-five frames a second (a step of the lab a frame, or two), the colour where a layered pour's next layer begins comes down its stream ever faster, by no jump (Stage 208)") {
	// the user, at Stage 174's fourth look: "a strange non smooth motion happening when the top liquid is nearly fully
	// poured". The lab takes its steps whole (Stage 117): at 45 frames a second its clock moves a step a frame and two
	// the next, and what falls was drawn by it.
	// (Stage 1754: the pace is gone, a frame of a hand's pour is one frame of the lab: 1/90 and 1/120 s are the lab's own steps here, as on main)
	for (const double seconds : { 1.0 / 90.0, 1.0 / 120.0 }) {
		CAPTURE(seconds);
		LayeredPour pour;
		Player &p = pour.p;
		std::vector<double> fronts; // where the blue's first is along the stream, cm, frame by frame
		for (int f = 0; f < static_cast<int>(6.0 / seconds) && fronts.size() < 40; ++f) { // (Stage 345: its bar's second first)
			p.ui->pointer(pour.fx, pour.fy, true);
			p.ui->frame(seconds);
			const lab::OpticsScene &scene = p.ui->optics();
			const int s = body_of(scene, "beaker~stream");
			const float *b = s >= 0 ? LayeredPour::bands(scene, LayeredPour::set_of(scene, s)) : nullptr;
			if (b != nullptr && b[0] >= 2.0f) {
				fronts.push_back(static_cast<double>(b[3]));
			} else if (!fronts.empty()) {
				break; // (landed)
			}
		}
		REQUIRE(fronts.size() >= 5);
		// past its shoulder (a centimetre down), each frame further than the last, and by no more than twice as far, to
		// the last frame before the change lands (Stage 353: there a bit behind another was drawn landed, 3.60 cm after
		// 1.72)
		int checked = 0;
		bool stood_once = false;
		for (size_t k = 2; k < fronts.size(); ++k) {
			const double was = fronts[k - 1] - fronts[k - 2], now = fronts[k] - fronts[k - 1];
			if (fronts[k - 2] < 1.0) {
				continue;
			}
			CAPTURE(k);
			CAPTURE(fronts[k - 2]);
			CHECK(now > 0.9 * was);
			// [1754 E: one standing frame at the front's first row (was == 0) once, as the plan's start holds it; everything after as main; user 2026-12-31T20:40:29Z]
			const bool stood = was == 0.0 && !stood_once;
			stood_once = stood_once || stood;
			CHECK((now < 2.0 * was || stood));
			++checked;
		}
		CHECK(checked >= 3);
	}
}

// (Stage 1673; Judge, 2026-12-28, places 3, 4, 5, 7, 12) the real 45 and 60 frames a second: a frame of a hand's pour holds two lab frames, so one fall
// shows fewer fronts: four falls are read, their first frames a phase apart, their fronts and judged steps counted together against main's 5 and 3,
// each step further than the one before and its growth the fall's own, within a quarter above and a quarter below of g dt^2 (g 981 cm/s^2, dt the lab
// time a frame holds); a front moved 1.4 cm forward (Stage 353's fault) breaks the law at both rates. The ratio of 2 is broken in one step at 60 (2.09: 1.80
// after 0.86) because a frame holds twice the lab time, which is what the user asked for. Tried and dropped: the fronts of the finer frames (1/90, 1/120)
// at the same lab time within 0.2 cm: they differ by up to 0.86 cm at 45 a second, the rounds being half as long there too, the hand's and the first
// liquid's start some milliseconds apart; not a comparison of the same thing
TEST_CASE("ui: what is in the air falls at the real frame rates of a hand's pour, 45 and 60 a second: each step further than the one before, its growth the fall's own (Stage 1673)") {
	const auto fall = [](double seconds, double phase) {
		std::vector<double> fronts; // where the blue's first is along the stream, cm, frame by frame
		LayeredPour pour;
		Player &p = pour.p;
		for (int f = 0; f < static_cast<int>(6.0 / seconds) && fronts.size() < 40; ++f) {
			p.ui->pointer(pour.fx, pour.fy, true);
			p.ui->frame(f == 0 && phase > 0.0 ? seconds * phase : seconds);
			const lab::OpticsScene &scene = p.ui->optics();
			const int s = body_of(scene, "beaker~stream");
			const float *b = s >= 0 ? LayeredPour::bands(scene, LayeredPour::set_of(scene, s)) : nullptr;
			if (b != nullptr && b[0] >= 2.0f) {
				fronts.push_back(static_cast<double>(b[3]));
			} else if (!fronts.empty()) {
				break; // (landed)
			}
		}
		return fronts;
	};
	// the steps held to the law: how many broke it, and how many were judged (past its shoulder, a centimetre down)
	const auto law = [](const std::vector<double> &fronts, double lab_dt, int &judged) {
		int broke = 0;
		const double gdt2 = 981.0 * lab_dt * lab_dt;
		for (size_t k = 2; k < fronts.size(); ++k) {
			const double was = fronts[k - 1] - fronts[k - 2], now = fronts[k] - fronts[k - 1];
			if (fronts[k - 2] < 1.0) {
				continue;
			}
			++judged;
			const double floor_g = judged <= 2 ? 0.35 : 0.75; // [1754 E: the plan's bell starts slower: 0.35 to 1.33 g dt^2 in the front's first two steps, 0.75 to 1.33 from the third (read 1.327 at 60 a second, phase 0.25); user 2026-12-31T20:40:29Z for the floors, 2027-01-01T09:44:57Z "yes, 1.33 times free fall is fine for the 1.5 second pour" for the upper]
			broke += (now > was && now - was < 1.33 * gdt2 && now - was > floor_g * gdt2) ? 0 : 1;
		}
		return broke;
	};
	// the law is seen to be tight: a synthetic free fall (a front at g t^2 / 2, every lab step of a frame, 14 frames) passes it, and the same with a front
	// 1.4 cm forward (Stage 353's fault) breaks it, at both rates; REQUIREd to have been judged (the real falls show 3 or 4 fronts each at 45)
	for (const double seconds : { 1.0 / 45.0, 1.0 / 60.0 }) {
		const double lab_dt = seconds; // [1754 A: the 1x clock, user 12-30 09:03:48Z]
		std::vector<double> free_fall;
		for (int k = 0; k < 14; ++k) {
			free_fall.push_back(0.5 * 981.0 * (k * lab_dt) * (k * lab_dt));
		}
		std::vector<double> faulty = free_fall;
		faulty[6] += 1.4;
		int judged = 0, again = 0;
		CHECK(law(free_fall, lab_dt, judged) == 0);
		REQUIRE(judged >= 3);
		CHECK_MESSAGE(law(faulty, lab_dt, again) > 0, "a front 1.4 cm forward is found at " << (1.0 / seconds) << " a second");
	}
	for (const double seconds : { 1.0 / 45.0, 1.0 / 60.0 }) {
		CAPTURE(seconds);
		const double lab_dt = seconds; // [1754 A: the 1x clock, user 12-30 09:03:48Z]
		int total_fronts = 0, checked = 0;
		for (const double phase : { 0.0, 0.25, 0.5, 0.75 }) {
			CAPTURE(phase);
			const std::vector<double> fronts = fall(seconds, phase);
			total_fronts += static_cast<int>(fronts.size());
			for (size_t k = 2; k < fronts.size(); ++k) {
				const double was = fronts[k - 1] - fronts[k - 2], now = fronts[k] - fronts[k - 1];
				if (fronts[k - 2] >= 1.0) {
					MESSAGE((1.0 / seconds) << " fps, phase " << phase << ": the front at " << fronts[k] << " cm, the step " << now << " after " << was << ", its growth " << now - was << " (" << (now - was) / (981.0 * lab_dt * lab_dt) << " of g dt^2)");
				}
			}
			int judged = 0;
			CHECK(law(fronts, lab_dt, judged) == 0);
			checked += judged;
		}
		MESSAGE("real " << (1.0 / seconds) << " fps: fronts " << total_fronts << ", judged steps " << checked);
		CHECK(total_fronts >= 5);
		CHECK(checked >= 3);
	}
}

TEST_CASE("ui: while the host's optical pass compiles for its GPU, a card over the pass says how far on, and the lab works meanwhile; none once every pass is compiled, nor with none given (Stage 197)") {
	Player p;
	const auto said = [&]() -> std::string {
		const lab::DrawList &list = p.ui->draw();
		for (size_t i = 0; i < list.commands.size(); ++i) {
			const lab::DrawCommand &c = list.commands[i];
			if (c.type == lab::DrawCommand::Text) {
				const std::string t(&list.text[static_cast<size_t>(c.first)]);
				if (t.rfind("Preparing the optical pass", 0) == 0) {
					CHECK(static_cast<int32_t>(i) >= list.above); // (over the pass: its picture is what it is about)
					return t;
				}
			}
		}
		return "";
	};
	CHECK(said().empty());
	p.ui->set_preparing(3, 8);
	CHECK(said() == "Preparing the optical pass for this GPU: 3 of 8 passes compiled");
	well_formed(p.ui->draw());
	p.click("pause");
	p.drag("item:flask", "square:25,27");
	CHECK(p.item("flask").place == "bench");
	p.ui->set_preparing(7, 8);
	CHECK(said() == "Preparing the optical pass for this GPU: 7 of 8 passes compiled");
	p.ui->set_preparing(8, 8);
	CHECK(said().empty());
	p.ui->set_preparing(0, 0);
	CHECK(said().empty());
}

// (Stage 381; the user, 2026-12-10: "The liquid colors on the bars flicker during a pour ... the bottom layer can take
// the color of the top layer for a moment as the top layer depletes, the target vessel color can become a pale white")
// The bars' fills, frame by frame, the scene composed each frame as the host has it: from the bottom up, each fill's
// colour (its rectangle within the bar's box, BAR_W - 2 wide)
std::vector<std::pair<float, uint32_t>> bar_fills(lab::Ui &ui, const std::string &bar) {
	float bx = 0, by = 0;
	std::vector<std::pair<float, uint32_t>> fills;
	if (!ui.locate(bar, bx, by)) {
		return fills;
	}
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.x - (bx - 14.0f + 1.0f)) < 0.01f && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f && c.h <= 300.0f && c.y >= by - 150.0f - 0.01f && c.y + c.h <= by + 150.0f + 0.01f) { // (Stage 1685: the pair's own height, the other pair standing in the same columns)
			fills.emplace_back(c.y + c.h, c.color);
		}
	}
	std::sort(fills.begin(), fills.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
	return fills;
}

TEST_CASE("ui: a layered beaker poured by hand keeps each bar's liquids in their own colours at every frame: the bottom layer never the top's, nothing pale where a liquid is (Stage 381)") {
	LayeredPour pour;
	Player &p = pour.p;
	int layered = 0, filled = 0;
	for (int f = 0; f < 520; ++f) {
		CAPTURE(f);
		p.ui->pointer(pour.fx, pour.fy, true);
		p.ui->frame(1.0 / 60.0);
		(void)p.ui->optics(); // (the host's: the scene made each frame)
		const ItemView beaker = p.item("beaker"), empty = p.item("empty");
		const std::vector<std::pair<float, uint32_t>> from = bar_fills(*p.ui, "pourbar"), into = bar_fills(*p.ui, "intobar");
		for (const auto &[y, colour] : from) {
			CHECK(colour != 0xc8dcf0ffu); // (the fill's colour when none was taken)
		}
		for (const auto &[y, colour] : into) {
			CHECK(colour != 0xc8dcf0ffu);
		}
		if (empty.liquid_ml > 5.0) {
			++filled;
			CHECK_FALSE(into.empty());
		}
		// the bottom layer, the blue, while there is more than a little of it under the green: its own colour
		if (beaker.layers.size() >= 2 && beaker.layers.back().liquid_ml > 5.0 && !from.empty()) {
			++layered;
			const uint32_t c = from.front().second;
			CHECK(((c >> 8) & 0xffu) > ((c >> 16) & 0xffu)); // (blue over green)
		}
	}
	CHECK(layered > 30);
	CHECK(filled > 100);
}


namespace {
// (Stage 475, GAME_SPEC §13 To a mark) Solids poured by hand as liquids are: a beaker of dry malachite, a beaker of water
// over a bed of black copper oxide, and an empty one; `from` carried over `to` by hand and pressed there
struct SolidPour {
	Player p;
	std::string from, to;
	float fx = 0, fy = 0, foot = 0;
	explicit SolidPour(const std::string &what, const std::string &over = "empty") : from(what), to(over) {
		std::string why;
		p.ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "dry", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [20, 22],
				"contents": {"malachite": {"g": 40, "particles": 1000000000}}},
			{"id": "muddy", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
				"contents": {"water": {"g": 120}, "copper_oxide": {"g": 60, "particles": 1000000000}}},
			{"id": "empty", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [35, 22]}]})",
				why);
		REQUIRE_MESSAGE(p.ui != nullptr, why);
		p.ui->whole_view(); // (Stage 290) the bench whole, as this test reads the screen
		p.ui->frame(1.0 / 60);
		float ax = 0, ay = 0;
		p.at("item:" + from, ax, ay);
		p.at("item:" + to, fx, fy);
		p.ui->pointer(ax, ay, true); // picked up
		p.ui->pointer(ax, ay, false);
		for (int k = 1; k <= 20; ++k) { // carried over it, a third of a second
			p.ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
			p.ui->frame(1.0 / 60.0);
		}
		p.ui->pointer(fx, fy, true);
		p.ui->frame(1.0 / 60.0);
		float bx = 0, by = 0;
		if (p.ui->locate("pourbar", bx, by)) {
			foot = by + 150.0f;
		}
	}
	// (Stage 1685) the press's x is the pair's centre line, and the mL column's side until the pointer is 5 px past it:
	// these cases read the bar's marks there, as the pair's mL column
	void frames(int n, float x, float y, bool down = true) {
		for (int k = 0; k < n; ++k) {
			p.ui->pointer(x, y, down);
			p.ui->frame(1.0 / 60.0);
		}
	}
	double grams(const std::string &id, const std::string &species) {
		double g = 0.0;
		for (const lab::SubstanceView &s : p.item(id).contents) {
			g += s.species == species ? s.g : 0.0;
		}
		return g;
	}
	// a bar's height for a true volume of a 250 mL beaker, from its foot
	static float px_of(double ml) { return static_cast<float>(ml / lab::glass::find("beaker", 250)->capacity() * 300.0); }
	// its stream, a path's body leaving its lip (a liquid's shape), in the scene as made
	bool streams_from_lip() {
		const lab::OpticsScene &scene = p.ui->optics();
		const int body = lab::optics_body(scene, from + "~stream");
		for (const lab::OpticsSection &s : scene.sections) {
			if (body >= 0 && s.body == body && s.stream.a0 > 0.0) {
				return true;
			}
		}
		return false;
	}
};
} // namespace

TEST_CASE("ui: a dry powder poured by hand has its bar as a liquid has, its bed as it stands, gaps and all; held still, all of it pours in the plan's five seconds after the bar's second, its stream leaving the lip as a liquid's (Stage 475)") {
	SolidPour s("dry");
	const lab::ItemView dry = s.p.item("dry");
	REQUIRE(dry.liquid_ml == 0.0);
	const double held = dry.held_ml(), malachite = s.grams("dry", "malachite");
	CHECK(held == doctest::Approx(dry.solid_ml / 0.5));
	float bx = 0, by = 0;
	REQUIRE(reach::locate(*s.p.ui, "pourbar", bx, by));
	REQUIRE(reach::locate(*s.p.ui, "pourbar:bed", bx, by));
	CHECK(2.0f * (s.foot - by) == doctest::Approx(SolidPour::px_of(held)).epsilon(0.02)); // (the band's middle, half its height up)
	MESSAGE("40 g of malachite: " << dry.solid_ml << " mL of grains, " << held << " mL as they stand");
	bool streamed = false;
	double most = 0.0;
	int k = 0;
	for (; k < 480; ++k) {
		s.frames(1, s.fx, s.fy);
		const lab::ItemView v = s.p.item("dry");
		most = std::max(most, v.pours_solid_ml_s);
		streamed = streamed || (v.pours_solid_ml_s > 0.0 && s.streams_from_lip());
		if (k < 25) {
			CHECK(v.pours_solid_ml_s == 0.0); // (the approach, and the bar's second: nothing runs)
		}
	}
	CHECK(streamed);
	CHECK(most > 0.0);
	CHECK(s.p.item("dry").held_ml() < 0.02 * held);
	s.frames(60, s.fx, s.fy, false); // (let go: what is in the air lands)
	CHECK(s.grams("empty", "malachite") == doctest::Approx(malachite).epsilon(0.02));
	CHECK_FALSE(s.p.ui->lab().failed());
}

// [1849 B, Judge 2026-12-30 on the user's word of 2026-12-29T17:47:54Z: everything pourable leaves in the pour's own time] a powder pours by the plan too, to its last grain (was main's course, 1754 B)
TEST_CASE("ui: a powder's pour is the plan's to its last grain: all of it is out within the plan's 1.5 s (Stage 1849 B)") {
	SolidPour s("dry");
	const double held = s.p.item("dry").held_ml();
	int first = -1, last = -1, emptied = -1;
	for (int k = 0; k < 900; ++k) {
		s.frames(1, s.fx, s.fy);
		const lab::ItemView v = s.p.item("dry");
		if (emptied < 0 && v.held_ml() < 0.02 * held) {
			emptied = k;
		}
		if (first < 0 && v.pours_solid_ml_s > 0.0) {
			first = k;
		}
		if (last < 0 && first >= 0 && v.held_ml() < 0.5 * held) {
			last = k; // (half of it out)
		}
	}
	REQUIRE(first >= 0);
	REQUIRE(last >= 0);
	CHECK(s.p.item("dry").held_ml() < 0.02 * held);
	MESSAGE("the powder ran from frame " << first << " to " << last << ": " << (last - first) / 60.0 << " s");
	MESSAGE("98 % out at frame " << emptied << ": " << (emptied - first) / 60.0 << " s after the first");
	CHECK((emptied - first) / 60.0 < 1.7); // (the plan of a liquid ends its pour in 1.5 s)
	CHECK((last - first) / 60.0 < 1.0); // (half out: the bell's half, well within the plan)
}

TEST_CASE("ui: water over a bed of oxide poured by hand to a mark over its bed: the water alone leaves, the bed stays (Stage 475)") {
	SolidPour s("muddy");
	const lab::ItemView muddy = s.p.item("muddy");
	const double oxide = s.grams("muddy", "copper_oxide");
	REQUIRE(muddy.bed_ml() > 10.0);
	float x = 0, y = 0;
	REQUIRE(reach::locate(*s.p.ui, "pourbar:mark@50.000000", x, y));
	REQUIRE(reach::locate(*s.p.ui, "pourbar:bed", x, y)); // (its band under its liquid's)
	REQUIRE(reach::locate(*s.p.ui, "pourbar:mark@50.000000", x, y));
	CHECK(50.0 / muddy.print_scale > muddy.bed_ml());
	s.frames(30, s.fx, y);
	s.frames(480, s.fx, y);
	const lab::ItemView after = s.p.item("muddy");
	MESSAGE("from " << muddy.held_ml() << " mL to the 50 mark: " << after.held_ml() * after.print_scale << " mL by its marks; its bed " << after.bed_ml() << " mL");
	CHECK(std::fabs(after.held_ml() * after.print_scale - 50.0) < 0.01 * lab::glass::find("beaker", 250)->capacity());
	CHECK(s.grams("muddy", "copper_oxide") == doctest::Approx(oxide).epsilon(1e-4));
	CHECK(s.grams("empty", "copper_oxide") == 0.0);
	CHECK_FALSE(s.p.ui->lab().failed());
}

// (Stage 1849 A) liquid over a bed, poured by hand to a line over the bed's top: the plan's, as any liquid's: a half second to wait, about a second
// of pouring at the lab's own clock, the line kept as the bar counts it (the bed's grains in it), and not a gram of the bed over
TEST_CASE("ui: at a person's pace, water over a bed of oxide poured by hand to a mark over its bed leaves in the plan's second and a half at the lab's own clock, the bed staying (Stage 1849)") {
	SolidPour s("muddy");
	float x = 0, y = 0;
	REQUIRE(reach::locate(*s.p.ui, "pourbar:mark@50.000000", x, y));
	s.frames(30, s.fx, y);
	int first = -1, last = -1;
	int64_t t_first = 0, t_last = 0;
	for (int k = 0; k < 480; ++k) {
		s.frames(1, s.fx, y);
		const lab::ItemView m = s.p.item("muddy");
		if (m.pours_ml_s > 0.0 || m.pours_solid_ml_s > 0.0) {
			if (first < 0) {
				first = k;
				t_first = s.p.ui->lab().ticks();
			}
			last = k;
			t_last = s.p.ui->lab().ticks();
		}
	}
	REQUIRE(first >= 0);
	CHECK_MESSAGE((last - first) / 60.0 < 1.6, "it ran from frame ", first, " to ", last);
	CHECK_MESSAGE(last / 60.0 < 2.0, "over by ", last / 60.0, " s");
	CHECK_MESSAGE(std::fabs(static_cast<double>(t_last - t_first) / 6.0e7 - (last - first) / 60.0) < 0.05, "the lab's clock kept step with the screen's while it poured: ", static_cast<double>(t_last - t_first) / 6.0e7, " s of the lab's in ", (last - first) / 60.0);
	CHECK(s.grams("empty", "copper_oxide") <= 0.02);
	const lab::ItemView after = s.p.item("muddy");
	CHECK_MESSAGE(std::fabs(after.held_ml() * after.print_scale - 50.0) < 0.3, "the line kept as the bar counts it: ", after.held_ml() * after.print_scale, " mL by its marks");
}

// (Stage 1849 A, Judge) beds of other solids under 120 g of water, each poured to a line over the bed (half way up its water) and to one just over its top, at 60 a second, and
// one of them at 30, 45 and 120: time, the line, the grams over. Fine grains are where the flow lifts the bed
namespace {
struct BedRun {
	double seconds = 0.0, held = 0.0, line = 0.0, over_g = 0.0;
	double bulk_s = 0.0; // (to the last frame that ran over half a mL a second; seconds: to the last drop)
	int first = -1, last = -1;
};
// (the bench as a string: what stands at src is poured by hand into the vessel to, by the pour bar to a line (in_bed: a share of its bed; just_over; or half of its water), or to all of it)
BedRun pour_run(const std::string &bench, const std::string &src, const std::string &to, const std::string &solid, const char *glassware, int ml, bool just_over, double fps, double in_bed, bool trace) {
	BedRun r;
	std::string why;
	Player p;
	p.ui = lab::Ui::open(bench, why);
	if (p.ui == nullptr) {
		FAIL("the bench of " << src << " did not open: " << why);
	}
	const double dt = 1.0 / fps;
	p.ui->whole_view();
	p.ui->frame(dt);
	float ax = 0, ay = 0, fx = 0, fy = 0;
	p.at("item:" + src, ax, ay);
	p.at("item:" + to, fx, fy);
	p.ui->pointer(ax, ay, true);
	p.ui->pointer(ax, ay, false);
	const int carry = static_cast<int>(std::lround(fps / 3.0));
	for (int k = 1; k <= carry; ++k) {
		p.ui->pointer(ax + (fx - ax) * k / carry, ay + (fy - ay) * k / carry, false);
		p.ui->frame(dt);
	}
	p.ui->pointer(fx, fy, true);
	p.ui->frame(dt);
	float bx = 0, by = 0;
	REQUIRE(p.ui->locate("pourbar", bx, by));
	const float foot = by + 150.0f;
	const lab::ItemView v0 = p.item(src);
	const double cap = lab::glass::find(glassware, ml)->capacity();
	const double bed = v0.bed_ml();
	r.line = in_bed >= 0.0 ? in_bed * bed : just_over ? bed + 1.0 : bed + 0.5 * (v0.held_ml() - bed); // (in_bed: a line in the bed, that share of it; 0 with no water: all of the heap)
	const float y = foot - static_cast<float>(r.line / cap * 300.0);
	const int64_t t0 = p.ui->lab().ticks();
	int64_t t_first = 0, t_last = 0, t_bulk = 0;
	const int frames = static_cast<int>(std::lround(fps * 10.0));
	for (int k = 0; k < frames; ++k) {
		p.ui->pointer(fx, k < static_cast<int>(fps / 2) ? foot : y, true);
		p.ui->frame(dt);
		const lab::ItemView m = p.item(src);
		if (trace && (k < 200 ? k % 6 == 0 : k % 30 == 0) && k < 1000) {
			const lab::Lab::PlanRan ran = p.ui->lab().pour_plan_ran(src);
			MESSAGE("trace k " << k << " held " << m.held_ml() << " bed " << m.bed_ml() << " liquid " << m.liquid_ml << " solid " << m.solid_ml << " flow " << m.pours_ml_s << " solid flow " << m.pours_solid_ml_s << " tilt " << m.tilt << " pores " << m.pores_ml << " loose " << m.loose_ml << " ran " << ran.ml << " owed " << ran.owed_ml);
		}
		if (m.pours_ml_s > 0.0 || m.pours_solid_ml_s > 0.0) {
			if (r.first < 0) {
				r.first = k;
				t_first = p.ui->lab().ticks();
			}
			r.last = k;
			t_last = p.ui->lab().ticks();
			if (m.pours_ml_s + m.pours_solid_ml_s > 0.5) {
				t_bulk = t_last;
			}
		}
	}
	(void)t0;
	r.seconds = static_cast<double>(t_last - t_first) / 6.0e7;
	r.bulk_s = static_cast<double>(t_bulk - t_first) / 6.0e7;
	const lab::ItemView after = p.item(src);
	r.held = after.held_ml();
	for (const lab::SubstanceView &sv : p.item(to).contents) {
		r.over_g += sv.species == solid ? sv.g : 0.0;
	}
	return r;
}
BedRun pour_bed_to(const std::string &solid, double g, double particles, bool just_over, double fps, double water_g = 120.0, double in_bed = -1.0, bool trace = false) {
	const std::string bench = std::string(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "bed", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
			"contents": {)") + (water_g > 0.0 ? std::string(R"("water": {"g": )") + std::to_string(water_g) + "}, " : std::string()) + "\"" + solid + R"(": {"g": )" + std::to_string(g) + R"(, "particles": )" + std::to_string(particles) + R"(}}},
		{"id": "empty", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [35, 22]}]})";
	return pour_run(bench, "bed", "empty", solid, "beaker", 250, just_over, fps, in_bed, trace);
}
} // namespace

TEST_CASE("ui: at a person's pace, beds of chalk, sand and iron(III) hydroxide under water, poured by hand to a line over the bed and to one just over its top, leave in the plan's time and keep the line (Stage 1849)") {
	struct Bed {
		const char *species;
		double g, particles, limit_s;
	};
	// (measured 2027-01-02: chalk 3.0 s both lines, quartz and the hydroxide 1.4 s; the line kept within 0.5 mL, nothing over)
	for (const Bed &b : { Bed{ "calcium_carbonate", 60.0, 1.0e10, 1.7 }, Bed{ "quartz", 60.0, 6.0e6, 1.7 }, Bed{ "iron_iii_hydroxide", 10.0, 1.0e10, 1.7 } }) {
		for (const bool just_over : { false, true }) {
			const BedRun r = pour_bed_to(b.species, b.g, b.particles, just_over, 60.0);
			const std::string at = std::string(b.species) + (just_over ? " just over its top" : " half way up its water");
			CHECK_MESSAGE(r.first >= 0, at, ": it poured");
			CHECK_MESSAGE(r.seconds < b.limit_s, at, ": ", r.seconds, " s of the lab's");
			CHECK_MESSAGE(std::fabs(r.held - r.line) < 0.5, at, ": held ", r.held, " mL, the line ", r.line);
			CHECK_MESSAGE(r.over_g <= 0.02, at, ": ", r.over_g, " g of the bed over");
		}
	}
	for (const double fps : { 30.0, 45.0, 120.0 }) {
		const BedRun r = pour_bed_to("quartz", 60.0, 6.0e6, false, fps);
		CHECK_MESSAGE(r.seconds < 1.7, "quartz at ", fps, " a second: ", r.seconds, " s of the lab's");
		CHECK_MESSAGE(std::fabs(r.held - r.line) < 0.5, "quartz at ", fps, " a second: held ", r.held, " mL, the line ", r.line);
		CHECK_MESSAGE(r.over_g <= 0.02, "quartz at ", fps, " a second: ", r.over_g, " g over");
	}
}

// (Stage 1849 B) the other beds, under water: a line in the bed (half of it, and 0.8 of it) and a pour of all of it, at 60 a second: the plan's time and the line, whatever the grain
TEST_CASE("ui: at a person's pace, chalk, quartz and the hydroxide under water are poured by hand to a line in their bed and all of it, in the plan's time (Stage 1849 B)") {
	struct Bed {
		const char *species;
		double g, particles, limit_s;
	};
	for (const Bed &b : { Bed{ "calcium_carbonate", 60.0, 1.0e10, 1.7 }, Bed{ "quartz", 60.0, 6.0e6, 1.7 }, Bed{ "iron_iii_hydroxide", 10.0, 1.0e10, 1.7 } }) {
		for (const double share : { 0.5, 0.8, 0.0 }) {
			const BedRun r = pour_bed_to(b.species, b.g, b.particles, false, 60.0, 120.0, share);
			const std::string at = std::string(b.species) + (share > 0.0 ? " a line at " + std::to_string(share) + " of its bed" : std::string(" all of it"));
			CHECK_MESSAGE(r.first >= 0, at, ": it poured");
			MESSAGE(at << ": " << r.bulk_s << " s (to the last drop " << r.seconds << "), held " << r.held << " of " << r.line << " mL");
			CHECK_MESSAGE(r.bulk_s < b.limit_s, at, ": ", r.bulk_s, " s of the lab's");
			// (the pointer is whole pixels, 0.83 mL of a beaker's bar each; a fine grain's bed is read by the bar at its own size, so the line is given 3.5 % more)
			CHECK_MESSAGE(r.held <= r.line + 1.0 + 0.035 * r.line, at, ": held ", r.held, " mL, the line ", r.line);
			CHECK_MESSAGE(r.held >= r.line - 1.0 - 0.035 * r.line, at, ": held ", r.held, " mL, the line ", r.line);
		}
	}
}

// (Stage 1849 B; the user's own cases, 2026-12-29) the puzzles as they have them: the wet sand of "Rinse, and rinse again" (20 g of quartz, its dish filled to 21 mL at the tap)
// and the chalk in cup A of "No room for water" (1 g in 70 g of water, to the brim), each poured by hand, all of it, into an empty vessel, at 60 a second
TEST_CASE("ui: at a person's pace, the wet sand of the small jug and the chalk of cup A are poured by hand, all of it, in the plan's time (Stage 1849 B)") {
	{
		nlohmann::json bench = nlohmann::json::parse(pupil::read("data/puzzles/small_jug.json"));
		for (nlohmann::json &item : bench.at("items")) {
			if (item.at("id") == "dish") {
				item["contents"]["water"]["g"] = 13.5; // (filled at the tap to 21 mL of sand and water, as the solution does: 7.5 mL of sand, 13.5 of water)
			}
		}
		bench.at("items").push_back(nlohmann::json::parse(R"({"id": "empty", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [30, 22]})"));
		const BedRun r = pour_run(bench.dump(), "dish", "empty", "quartz", "crucible", 30, false, 60.0, 0.0, false);
		MESSAGE("small jug's wet sand, all of it: " << r.bulk_s << " s (to the last drop " << r.seconds << "), held " << r.held << " mL, sand over " << r.over_g << " g");
		CHECK_MESSAGE(r.first >= 0, "the small jug's dish poured");
		CHECK_MESSAGE(r.bulk_s < 1.7, "the small jug's sand: ", r.bulk_s, " s");
		CHECK_MESSAGE(r.held < 12.0, "the small jug's sand keeps what its pores hold: ", r.held, " mL");
	}
	{
		nlohmann::json bench = nlohmann::json::parse(pupil::read("data/puzzles/small_jug.json"));
		for (nlohmann::json &item : bench.at("items")) {
			if (item.at("id") == "dish") {
				item["contents"]["water"]["g"] = 13.5;
			}
		}
		bench.at("items").push_back(nlohmann::json::parse(R"({"id": "empty", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [30, 22]})"));
		const BedRun r = pour_run(bench.dump(), "dish", "empty", "quartz", "crucible", 30, true, 60.0, -1.0, false); // (the water off and the sand kept: a line just over the top of its bed)
		MESSAGE("small jug's water off the sand: " << r.bulk_s << " s (to the last drop " << r.seconds << "), held " << r.held << " mL of the line " << r.line << ", sand over " << r.over_g << " g");
		CHECK_MESSAGE(r.bulk_s < 1.7, "the small jug's water off the sand: ", r.bulk_s, " s");
		CHECK_MESSAGE(r.over_g <= 0.05, "the sand stays in the dish: ", r.over_g, " g over");
	}
	{
		const BedRun r = pour_run(pupil::read("data/puzzles/no_room.json"), "cup_a", "cup_b", "calcium_carbonate", "beaker", 50, false, 60.0, 0.0, true);
		MESSAGE("cup A's chalk, all of it: " << r.bulk_s << " s (to the last drop " << r.seconds << "), held " << r.held << " mL, chalk over " << r.over_g << " g");
		CHECK_MESSAGE(r.first >= 0, "cup A poured");
		CHECK_MESSAGE(r.bulk_s < 1.7, "cup A's chalk: ", r.bulk_s, " s");
		CHECK_MESSAGE(r.held < 1.0, "cup A is empty: ", r.held, " mL");
	}
}

// (Stage 1849 B; the user, 2026-12-29: "everything that's pourable ... poured from a vessel in the duration of the pour itself") the old pour is gone: a line in the bed and a
// dry heap are the plan's too: solid and liquid leave inside its second and a half, at the lab's own clock, and what is left is the line
TEST_CASE("ui: at a person's pace, a line in the bed and a dry heap are poured by hand in the plan's time, at 30, 60 and 120 frames a second, and the line is kept (Stage 1849 B)") {
	for (const double fps : { 30.0, 60.0, 120.0 }) {
		const BedRun in_bed = pour_bed_to("quartz", 60.0, 6.0e6, false, fps, 120.0, 0.5);
		CHECK_MESSAGE(in_bed.first >= 0, "quartz, a line in its bed at ", fps, ": it poured");
		CHECK_MESSAGE(in_bed.seconds < 1.7, "quartz, a line in its bed at ", fps, ": ", in_bed.seconds, " s of the lab's");
		CHECK_MESSAGE(in_bed.held >= in_bed.line - 1.0, "quartz, a line in its bed at ", fps, ": held ", in_bed.held, " mL, beyond the line ", in_bed.line);
		CHECK_MESSAGE(in_bed.held <= in_bed.line + 0.5, "quartz, a line in its bed at ", fps, ": held ", in_bed.held, " mL, the line ", in_bed.line);
		if (fps == 60.0) { // (the offset at other lines: one pixel of the bar is a 300th of the vessel's capacity, 0.83 mL here; a steady offset is the pour's, a wandering one the pointer's)
			for (const double share : { 0.3, 0.4, 0.6, 0.7, 0.8 }) {
				const BedRun r = pour_bed_to("quartz", 60.0, 6.0e6, false, fps, 120.0, share);
				CHECK_MESSAGE(r.seconds < 1.7, "a line at ", share, " of the bed: ", r.seconds, " s");
				CHECK_MESSAGE(r.held >= r.line - 1.0, "a line at ", share, " of the bed: held ", r.held, " of ", r.line, " mL");
				CHECK_MESSAGE(r.held <= r.line + 0.5, "a line at ", share, " of the bed: held ", r.held, " of ", r.line, " mL");
			}
		}
		const BedRun dry = pour_bed_to("quartz", 60.0, 6.0e6, false, fps, 0.0, 0.0);
		CHECK_MESSAGE(dry.first >= 0, "a dry heap of quartz at ", fps, ": it poured");
		CHECK_MESSAGE(dry.seconds < 1.7, "a dry heap of quartz at ", fps, ": ", dry.seconds, " s of the lab's");
		CHECK_MESSAGE(dry.held <= 0.3, "a dry heap of quartz at ", fps, ": ", dry.held, " mL left in it");
		MESSAGE("at " << fps << ": a line in the bed " << in_bed.seconds << " s, held " << in_bed.held << " of " << in_bed.line << " mL, over " << in_bed.over_g << " g; a dry heap " << dry.seconds << " s, " << dry.held << " mL left, " << dry.over_g << " g over");
	}
}

// [1754 B: new, Judge 2026-12-31] a vessel with a solid under its liquid, poured by hand to its line and held 10 s more: nothing leaves after the stop,
// neither liquid nor solid (the line is kept after the pour as in it: neverover's half that was missing)
TEST_CASE("ui: a bed of oxide under water, poured by hand to its mark and held ten seconds after the stop: nothing more leaves it, liquid or solid (Stage 1754)") {
	SolidPour s("muddy");
	float x = 0, y = 0;
	REQUIRE(reach::locate(*s.p.ui, "pourbar:mark@50.000000", x, y));
	s.frames(30, s.fx, y);
	s.frames(480, s.fx, y);
	const lab::ItemView stopped = s.p.item("muddy");
	const double empty_oxide = s.grams("empty", "copper_oxide");
	REQUIRE(stopped.pours_ml_s == doctest::Approx(0.0).epsilon(1e-9));
	const double water_over = s.grams("empty", "water");
	s.frames(600, s.fx, y);
	const lab::ItemView held = s.p.item("muddy");
	CHECK(s.grams("empty", "water") == doctest::Approx(water_over).epsilon(1e-5)); // (what the open beaker loses to the air is not what leaves its lip: its liquid over the lip is the target's own)
	CHECK(held.held_ml() == doctest::Approx(stopped.held_ml()).epsilon(1e-4));
	CHECK(s.grams("empty", "copper_oxide") == doctest::Approx(empty_oxide).epsilon(1e-9));
	CHECK(held.pours_ml_s == doctest::Approx(0.0).epsilon(1e-9));
	CHECK(held.pours_solid_ml_s == doctest::Approx(0.0).epsilon(1e-9));
}

TEST_CASE("ui: water over a bed of oxide poured by hand to a target in its bed: first all the water runs, then the bed, until what is left is the target (Stage 475)") {
	SolidPour s("muddy");
	const lab::ItemView muddy = s.p.item("muddy");
	const double oxide = s.grams("muddy", "copper_oxide"), water = muddy.liquid_ml, target = 0.5 * muddy.bed_ml();
	const float y = s.foot - SolidPour::px_of(target);
	s.frames(30, s.fx, y);
	double water_when = -1.0;
	for (int k = 0; k < 720; ++k) {
		s.frames(1, s.fx, y);
		const lab::ItemView v = s.p.item("muddy");
		if (water_when < 0.0 && v.pours_solid_ml_s > 0.0) {
			water_when = v.liquid_ml;
		}
	}
	const lab::ItemView after = s.p.item("muddy");
	MESSAGE("target " << target << " mL of " << muddy.held_ml() << ": left " << after.held_ml() << " mL (" << after.liquid_ml << " of water, " << after.solid_ml << " of oxide); the bed began to run with " << water_when << " mL of water left");
	CHECK(water_when >= 0.0);
	CHECK(water_when < 0.15 * water); // (what its bed's gaps and its lip keep)
	CHECK(std::fabs(after.held_ml() - target) < 0.01 * lab::glass::find("beaker", 250)->capacity());
	CHECK(s.grams("muddy", "copper_oxide") < 0.8 * oxide);
	CHECK_FALSE(s.p.ui->lab().failed());
}

TEST_CASE("ui: the target bar counts what it pours into as it stands: its bed in its band, and what it will hold after over its bed (Stage 475)") {
	SolidPour s("muddy", "dry");
	const lab::ItemView dry = s.p.item("dry"), muddy = s.p.item("muddy");
	float x = 0, y = 0, ix = 0, iy = 0;
	REQUIRE(reach::locate(*s.p.ui, "intobar", ix, iy));
	const float into_foot = iy + 150.0f;
	REQUIRE(reach::locate(*s.p.ui, "intobar:bed", x, y));
	CHECK(2.0f * (into_foot - y) == doctest::Approx(SolidPour::px_of(dry.held_ml())).epsilon(0.02));
	REQUIRE(reach::locate(*s.p.ui, "intobar:target", x, y));
	CHECK(into_foot - y == doctest::Approx(SolidPour::px_of(dry.held_ml() + muddy.held_ml())).epsilon(0.01)); // (all of it poured: what both hold)
	s.frames(5, s.fx, s.fy, false);
}

TEST_CASE("ui: a second label typed on a secret vessel at a person's pace: the cursor carried to the cup and to its label button, the keys a few a second, each frame's field holding what was typed so far (Stage 1170)") {
	Player p(std::string(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "limits": {"secret": true}, "items": [
		{"id": "cup", "at": [20, 20], "kind": "vessel", "volume_ml": 50, "wall": "glass", "wall_g": 20, "label": "unknown A",
			"contents": {"water": {"g": 20}}}]})"));
	const auto element = [&](const std::string &name) {
		p.ui->draw();
		for (const lab::a11y::Element &e : p.ui->elements()) {
			if (e.name == name) {
				return e;
			}
		}
		std::string seen;
		for (const lab::a11y::Element &e : p.ui->elements()) {
			seen += e.name.find("cup") != std::string::npos ? e.name + " " : "";
		}
		FAIL("no element " << name << "; of the cup: " << seen);
		return lab::a11y::Element{};
	};
	// the cursor carried from where it rests to a target over half a second, a frame at a time, and clicked there (an
	// item by the right button, which chooses it)
	float cx = 10.0f, cy = 10.0f;
	const auto carry_and_click = [&](const std::string &name) {
		float tx = 0, ty = 0;
		REQUIRE_MESSAGE(reach::locate(*p.ui, name, tx, ty), name); // (Stage 679) as a hand finds it: a readout's booknote opened
		for (int k = 1; k <= 30; ++k) {
			p.ui->pointer(cx + (tx - cx) * static_cast<float>(k) / 30.0f, cy + (ty - cy) * static_cast<float>(k) / 30.0f, false, 0);
			p.ui->frame(1.0 / 60.0);
		}
		p.click(name); // (the player's own click, there: an item chosen by the right button)
		p.ui->frame(1.0 / 60.0);
		cx = tx;
		cy = ty;
	};
	carry_and_click("item:cup");
	carry_and_click("relabel:cup");
	CHECK(element("relabel:cup").role == lab::a11y::Role::TextField);
	// "acid?x", then a Backspace, eight keys a second: each frame between, the field holds the keys so far, no more
	std::string typed;
	const auto key_then_wait = [&](lab::Ui::Key key, uint32_t c, const std::string &after) {
		p.ui->key(key, c);
		for (int f = 0; f < 7; ++f) {
			p.ui->frame(1.0 / 60.0);
			REQUIRE(element("relabel:cup").value == after);
		}
	};
	for (const char c : std::string("acid?x")) {
		typed += c;
		key_then_wait(lab::Ui::KeyText, static_cast<uint32_t>(c), typed);
	}
	typed.pop_back();
	key_then_wait(lab::Ui::KeyBackspace, 0, typed);
	CHECK(p.item("cup").second_label.empty()); // (not yet kept)
	p.ui->key(lab::Ui::KeyEnter);
	p.ui->frame(1.0 / 60.0);
	CHECK(p.item("cup").second_label == "acid?");
	CHECK(element("item:cup").value.find("your label: \"acid?\"") != std::string::npos);
	CHECK(p.ui->draw().text.find("your label: \"acid?\"") != std::string::npos);
	CHECK(element("item:cup").value.find("H2O") == std::string::npos); // (secret: what it holds is not told)
	// Escape leaves it as it was
	carry_and_click("relabel:cup");
	p.ui->key(lab::Ui::KeyText, 'z');
	p.ui->frame(1.0 / 60.0);
	p.ui->key(lab::Ui::KeyEscape);
	p.ui->frame(1.0 / 60.0);
	CHECK(p.item("cup").second_label == "acid?");
	CHECK(element("relabel:cup").role == lab::a11y::Role::Button);
}

// ---- (Stage 1698, GAME_SPEC §13) THE NOTICE LINE: a refusal's reason where the player sees it, Details shut
TEST_CASE("at a person's pace: a refusal's reason is read on the screen with the Details panel shut (Stage 1698)") {
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:flask", "square:33,19");
	// what a person can read: drawn text, inside the screen, at half strength or more
	const auto says = [&](const std::string &words) {
		const lab::DrawList &d = p.ui->draw();
		std::string all;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type != lab::DrawCommand::Text || (c.color & 0xffu) < 0x80u || c.x < 0.0f || c.y < 64.0f || c.y > 1080.0f || c.x + 0.5f * c.h * static_cast<float>(c.count) > 1920.0f) {
				continue;
			}
			all.append(d.text.data() + c.first, static_cast<size_t>(c.count));
			all += ' ';
		}
		return all.find(words) != std::string::npos;
	};
	p.ui->frame(1.0 / 60.0);
	CHECK_FALSE_MESSAGE(says("stands there"), "said before anything was refused");
	p.drag("item:beaker", "square:31,16"); // a footprint over the flask's: refused
	REQUIRE(p.ui->message().find("stands there") != std::string::npos);
	double first = -1.0, last = -1.0, t = 0.0;
	bool at_two = false, at_five = true;
	for (int f = 0; f < 60 * 8; ++f, t += 1.0 / 60.0) {
		p.ui->frame(1.0 / 60.0);
		const bool now = says("stands there");
		if (now && first < 0.0) {
			first = t;
		}
		if (now) {
			last = t;
		}
		if (f == 120) {
			at_two = now;
		}
		if (f == 300) {
			at_five = now;
		}
	}
	CHECK_MESSAGE(first > 0.1, "the line came at once (SM1): first readable at " << first << " s"); // eased in, not at once
	CHECK_MESSAGE(first < 1.0, "the line took " << first << " s to come");
	CHECK_MESSAGE(at_two, "the line was gone two seconds on, before it could be read");
	CHECK_MESSAGE(!at_five, "the line was still up five seconds on");
	CHECK(last < 5.0);
}

TEST_CASE("at a person's pace: a refusal made under the experiments' list is read when the list is shut, eased in (Stage 1698)") {
	Player p;
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	p.drag("item:flask", "square:25,27");
	p.drag("item:flask", "square:33,19");
	p.drag("item:beaker", "square:31,16"); // refused, with the line up
	p.click("menu:experiments");
	for (int f = 0; f < 60 * 6; ++f) {
		p.ui->frame(1.0 / 60.0); // six seconds under the list: longer than the line's own time
	}
	p.click("menu:experiments"); // shut
	double worst = 0.0, prev = 0.0, best = 0.0;
	for (int f = 0; f < 60 * 2; ++f) {
		p.ui->frame(1.0 / 60.0);
		double a = 0.0;
		const lab::DrawList &d = p.ui->draw();
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && c.y > 400.0f && c.y < 440.0f && c.x > 380.0f && std::string(d.text.data() + c.first, static_cast<size_t>(c.count)).find("stands there") != std::string::npos) {
				a = static_cast<double>(c.color & 0xffu);
			}
		}
		worst = std::max(worst, std::abs(a - prev));
		prev = a;
		best = std::max(best, a);
	}
	CHECK_MESSAGE(best >= 128.0, "the refusal made under the list was never read after it");
	CHECK_MESSAGE(worst <= 14.0, "the line jumped in: " << worst << " of 255 in one frame");
}

TEST_CASE("at a person's pace: a new refusal replaces the one shown by easing, and the same one is told again (Stage 1698)") {
	Player p;
	p.drag("item:flask", "square:25,27");
	p.drag("item:flask", "square:33,19");
	p.drag("item:beaker", "square:37,19");
	// the notice line's drawn words and strength (0 where none): the text over the bench, at y 400 to 440
	const auto line = [&](std::string &words) {
		const lab::DrawList &d = p.ui->draw();
		words.clear();
		unsigned best = 0;
		for (const lab::DrawCommand &c : d.commands) {
			if (c.type == lab::DrawCommand::Text && c.y > 400.0f && c.y < 440.0f && c.x > 380.0f) {
				const std::string w(d.text.data() + c.first, static_cast<size_t>(c.count));
				if (w.find("stands there") != std::string::npos || w.find("empty") != std::string::npos) {
					words = w;
					best = c.color & 0xffu;
				}
			}
		}
		return best;
	};
	std::string words;
	const auto run = [&](double seconds) { // (frames, the line's strength each, the words)
		std::vector<std::pair<unsigned, std::string>> out;
		for (int f = 0; f < static_cast<int>(seconds * 60.0); ++f) {
			p.ui->frame(1.0 / 60.0);
			const unsigned a = line(words);
			out.emplace_back(a, words);
		}
		return out;
	};
	p.drag("item:beaker", "square:31,16"); // refused: the flask stands there
	REQUIRE(p.ui->message().find("flask") != std::string::npos);
	std::vector<std::pair<unsigned, std::string>> a = run(1.5);
	CHECK_MESSAGE(a.back().first >= 0xf0u, "the first line was not at full strength after 1.5 s: " << a.back().first);
	CHECK(a.back().second.find("flask") != std::string::npos);
	// another reason, while the first stands: the undo key, pressed until nothing is left to undo, says so
	for (int k = 0; k < 12 && p.ui->message().find("empty") == std::string::npos; ++k) {
		p.ui->key(lab::Ui::KeyUndo);
	}
	REQUIRE_MESSAGE(p.ui->message().find("empty") != std::string::npos, "message: " << p.ui->message());
	std::vector<std::pair<unsigned, std::string>> b = run(3.0);
	unsigned worst = 0;
	bool beaker_came = false, flask_went = false;
	for (size_t k = 1; k < b.size(); ++k) {
		worst = std::max(worst, b[k].first > b[k - 1].first ? b[k].first - b[k - 1].first : b[k - 1].first - b[k].first);
		beaker_came = beaker_came || b[k].second.find("empty") != std::string::npos;
		flask_went = flask_went || (b[k].first < 0x80u);
	}
	CHECK_MESSAGE(worst <= 14u, "the line jumped by " << worst << " of 255 in one frame");
	CHECK_MESSAGE(beaker_came, "the second reason never came");
	CHECK_MESSAGE((b.back().first >= 0xf0u && b.back().second.find("empty") != std::string::npos), "the second reason was not standing, whole, after 3 s");
	run(9.0); // gone
	CHECK_MESSAGE(run(0.1).back().first < 0x10u, "the line was still up 9 s on");
	p.drag("item:beaker", "square:31,16"); // the first, after it has gone...
	run(1.5);
	run(9.0); // ...and gone again
	CHECK_MESSAGE(run(0.1).back().first < 0x10u, "the line was still up 9 s on");
	p.drag("item:beaker", "square:31,16"); // the very same refusal, with nothing between: told again (the review's blocker)
	std::vector<std::pair<unsigned, std::string>> c = run(1.5);
	CHECK_MESSAGE((c.back().first >= 0xf0u && c.back().second.find("flask") != std::string::npos), "the same refusal was not told again");
	(void)flask_went;
}

// (Stage 1739; the user, 2026-12-29T20:38:42Z; Judge) after a let-go the bottle comes upright in one ease at a held acceleration: every frame from the let-go to its rest
// in the hand is judged, the one at angle 0 and the arrival included (`smooth_of` and `judge_let_go` skip those), the turning's speed changing by under 60 a frame at 60 and 95 at 45 (the
// middle's by the aim's own 135 / 86 / 69 and 216 / 138 / 112), the let-go's own two frames included (the ease begins in them from rest, a tipping speed not carried: the same limits as every other frame); what LEAVES the bottle after the let-go (not what lands
// in the flask: the stream in the air is more) is at most 1.17 / 10.4 / 20.6 mL at the three aims, the limits of Stage 1673 and never widened; the stream only weakens
TEST_CASE("ui: after a let-go the bottle comes upright in one ease: every frame judged from the let-go to its rest, angle 0 included; what leaves the bottle stays within 1.17 / 10.4 / 20.6 mL and the stream only weakens (Stage 1739)") {
	const struct { const char *name; float dy; double leaves; } aims[] = { { "slow", 150.0f, 1.17 }, { "middle", 60.0f, 10.4 }, { "full", -60.0f, 20.6 } };
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
		for (const auto &aim : aims) {
			CAPTURE(dt);
			CAPTURE(aim.name);
			BarPour c;
			c.p.ui->set_budget(1000.0);
			const float y = c.fy + aim.dy;
			const int64_t ticks0 = c.p.ui->lab().view().ticks;
			for (int k = 0; k < 600 && c.p.item("acid").pours_ml_s + c.p.item("acid").drips_ml_s <= 0.0; ++k) {
				c.p.ui->pointer(c.fx, y, true);
				c.p.ui->frame(dt);
			}
			std::vector<HandFrame> fr; // (the last two frames of the pour are the real ones: the speed before the let-go reads as it was)
			for (int j = 0; j < 38; ++j) {
				c.p.ui->pointer(c.fx, y, true);
				c.p.ui->frame(dt);
				if (j >= 36) {
					fr.push_back(hand_frame(c.p, "acid", true, ticks0));
				}
			}
			const double held0 = c.p.item("acid").liquid_ml;
			const size_t let_go = fr.size();
			int quiet = 0;
			double flow_before = c.flow(), worst_up = 0.0;
			for (int f = 0; f < 900 && quiet < 30; ++f) {
				c.p.ui->pointer(c.fx, y, false);
				c.p.ui->frame(dt);
				fr.push_back(hand_frame(c.p, "acid", false, ticks0));
				const ItemView v = c.p.item("acid");
				const double flow = v.pours_ml_s + v.drips_ml_s;
				worst_up = std::max(worst_up, flow - flow_before); // (the stream only weakens: none grows past the frame before)
				flow_before = flow;
				const HandFrame &l = fr.back(), &o = fr[fr.size() - 2];
				quiet = (flow <= 1e-9 && v.tilt <= 1e-3 && std::fabs(l.x - o.x) < 1e-6 && std::fabs(l.y - o.y) < 1e-6) ? quiet + 1 : 0;
			}
			REQUIRE(quiet >= 30);
			const double leaves = held0 - c.p.item("acid").liquid_ml;
			double turn = 0.0, move = 0.0;
			int fails_turn = 0, fails_move = 0;
			// (Stage 1739; the user, 2026-12-29T20:38:42Z; Judge) the moving's limit for the way back after a let-go ONLY, per aim (slow, middle, full): main's own at that aim (10 for all else): the way
			// to the hand runs beside the turn, the whole way 0.55 s; measured 98.7 / 55.2 / 62.7 at 60 and 168 / 94 / 112 at 45 (deg or px a second); the turning is 24 and 42
			const double move_limit[3][2] = { { 135.0, 216.0 }, { 86.0, 138.0 }, { 69.0, 112.0 } };
			const double MOVE_60 = move_limit[&aim - aims][0], MOVE_45 = move_limit[&aim - aims][1];
			for (size_t k = let_go; k < fr.size(); ++k) {
				const HandFrame &a = fr[k - 2], &b = fr[k - 1], &d = fr[k];
				const double t = std::fabs((d.angle - b.angle) - (b.angle - a.angle)) * 60.0;
				const double m = std::hypot((d.x - b.x) - (b.x - a.x), (d.y - b.y) - (b.y - a.y)) * 60.0;
				if (k > let_go + 1) { // (the let-go's own two frames are judged by `judge_let_go`: the stop and the change of speed there, by their own readings)
					turn = std::max(turn, t);
					move = std::max(move, m);
					fails_turn += t >= (dt < 1.0 / 50.0 ? 60.0 : 95.0) ? 1 : 0;
					fails_move += m >= (dt < 1.0 / 50.0 ? MOVE_60 : MOVE_45) ? 1 : 0;
				}
			}
			MESSAGE((1.0 / dt) << " fps " << aim.name << ": leaves " << leaves << " mL (limit " << aim.leaves << "), the worst turning " << turn << " deg/s and moving " << move << " px/s a frame from the let-go on, the stream grew by " << worst_up << " mL/s at the most");
			CHECK(leaves <= aim.leaves); // (Judge: the same 1.17 / 10.4 / 20.6 mL at both rates)
			int whole = 0; // (Stage 1739; Judge: the whole way back at this aim: frames from the let-go to the last that moves the angle or the place)
			for (size_t k = let_go + 1; k < fr.size(); ++k) {
				if (fr[k].angle != fr[k - 1].angle || std::fabs(fr[k].x - fr[k - 1].x) > 1e-6 || std::fabs(fr[k].y - fr[k - 1].y) > 1e-6) {
					whole = static_cast<int>(k - let_go);
				}
			}
			MESSAGE("WHOLE " << (1.0 / dt) << " fps, aim " << (&aim - aims) << " (0 slow, 1 middle, 2 full): the whole way back " << whole << " frames");
			CHECK(whole <= (dt < 1.0 / 50.0 ? BACK60 : BACK45) + 2);
			// (the let-go's own two frames: the ease begins in them, a tipping speed not carried, so the 1673 stop's slack does not apply: the same limits as every other frame)
			const LetGoJudged cut = judge_let_go(fr, let_go, dt < 1.0 / 50.0 ? 60.0 : 95.0, dt < 1.0 / 50.0 ? MOVE_60 : MOVE_45);
			CHECK(cut.cut_turn < (dt < 1.0 / 50.0 ? 60.0 : 95.0));
			CHECK(cut.cut_move < (dt < 1.0 / 50.0 ? MOVE_60 : MOVE_45));
			int still_frames = 0; // (the user's condition: it goes through an animation along the path: every frame from the let-go's second to the end moves the angle or the place)
			for (size_t k = let_go + 1; k < let_go + static_cast<size_t>(whole); ++k) {
				still_frames += (fr[k].angle == fr[k - 1].angle && std::fabs(fr[k].x - fr[k - 1].x) <= 1e-6 && std::fabs(fr[k].y - fr[k - 1].y) <= 1e-6) ? 1 : 0;
			}
			CHECK(still_frames == 0);
			const LetGoShape shape = judge_shape(fr, let_go); // (Judge, q1993: no throw-back, no passing upright)
			CHECK(shape.tips_on == 0);
			CHECK(shape.drift == 0);
			CHECK(shape.below_upright == 0);
			MESSAGE("SHAPE " << (1.0 / dt) << " fps aim " << (&aim - aims) << ": the middle swings away for " << shape.swing << " frames before it draws near (printed, not held)");
			CHECK(shape.tilt_rises == 0);
			CHECK(shape.tilt_past == 0);
			CHECK(fails_turn == 0);
			CHECK(fails_move == 0);
			CHECK(worst_up <= 1e-9);
			CHECK(fr.back().angle == 0.0);
		}
	}
}

// (Stage 1739; the inbox, q2030) a let-go where the pour has just ended at its mark (the bottle already turning up, nothing running) and one as the bar's wait dies away:
// turning and moving held to main's own reading in the same case (below): no stop for a frame and then the old speed back
TEST_CASE("ui: a let-go at the end of a pour to a mark, and one as the bar's wait dies away, keep the let-go's limits (Stage 1739)") {
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
		for (const int held : { 20, 45, 55, 70, 90, 130, 200, 260, 300, 330 }) { // (frames held at the 200 mark before the let-go: the wait, the pour, and its end)
			CAPTURE(dt);
			CAPTURE(held);
			BarPour b;
			const float y = b.mark_y(200.0);
			const int64_t ticks0 = b.p.ui->lab().view().ticks;
			std::vector<HandFrame> fr;
			for (int k = 0; k < 30; ++k) { // (moved up the bar to the mark)
				b.p.ui->pointer(b.fx, y, true);
				b.p.ui->frame(dt);
				if (k >= 28) {
					fr.push_back(hand_frame(b.p, "acid", true, ticks0));
				}
			}
			for (int k = 0; k < held; ++k) {
				b.p.ui->pointer(b.fx, y, true);
				b.p.ui->frame(dt);
				if (k >= held - 2) {
					fr.push_back(hand_frame(b.p, "acid", true, ticks0));
				}
			}
			const size_t let_go = fr.size();
			const bool runs = fr.back().flow > 0.0; // (only a let-go with liquid running takes the ease; the others are main's plain return, its limits and curve as they were, printed)
			for (int k = 0; k < 120; ++k) {
				b.p.ui->pointer(b.fx, y, false);
				b.p.ui->frame(dt);
				fr.push_back(hand_frame(b.p, "acid", false, ticks0));
			}
			double turn = 0.0, move = 0.0;
			long worst_k = 0;
			for (size_t k = let_go; k < fr.size(); ++k) { // (from the let-go itself: its first frame's stop and the next one's old speed are the fault judged; two frames held at the mark seed it)
				const HandFrame &a = fr[k - 2], &c = fr[k - 1], &d = fr[k];
				turn = std::max(turn, std::fabs((d.angle - c.angle) - (c.angle - a.angle)) * 60.0);
				const double m = std::hypot((d.x - c.x) - (c.x - a.x), (d.y - c.y) - (c.y - a.y)) * 60.0;
				if (m > move) {
					worst_k = static_cast<long>(k) - static_cast<long>(let_go);
				}
				move = std::max(move, m);
			}
			MESSAGE((1.0 / dt) << " fps, let go after " << held << " frames at the mark, " << (runs ? "liquid running" : "nothing running (main's plain return)") << ", the worst move at frame " << worst_k << ": the worst turning " << turn << " deg/s and moving " << move << " px/s a frame from the let-go on");
			// (Judge: main's own reading in this very case, measured first on main's tip (probe run ea07ef54f): with liquid running the turning 60.1 / 96.3 and the middle's moving 178.8 / 287.4 at 60 / 45
			// frames a second; with nothing running (a plain return, unchanged) 55.8 / 101.8 and 166.8 / 300.4; held here to the turning's 60 and 95 where liquid runs, and to main's figure otherwise)
			const bool fast = dt < 1.0 / 50.0;
			if (runs) {
				CHECK(turn < (fast ? 60.0 : 95.0));
				CHECK(move <= (fast ? 178.8 : 287.4));
			} else {
				CHECK(turn <= (fast ? 61.6 : 101.8)); // [1754 E: 60 fps 61.6 deg/s (was 55.8: the hand's way back after the plan's end); user 2026-12-31T20:40:29Z]
				CHECK(move <= (fast ? 179.0 : 300.4)); // [1754 E: 60 fps 179 px/s (was 166.8); user 2026-12-31T20:40:29Z]
			}
		}
	}
}

// (Stage 1739; Judge, 2026-12-29: the user was told that a press again "pours on at once") a press again over the same cup, 12, 20 and 30
// frames after a let-go (the way back is 33 frames; the 45 and 60 of the first draft are dropped: the bottle is in hand), pours again within 45 frames (0.75 s; main's own took 30 to 34): it does not wait for the hand's way back
TEST_CASE("ui: a press again over the same cup after a let-go pours on at once, not after the hand's way back (Stage 1739)") {
	for (const int after : { 12, 20, 30 }) { // (a press after the way back's 33 frames is no press again: the bottle is in the hand)
		CAPTURE(after);
		BarPour b;
		const float y = b.fy + 60.0f;
		const auto flow = [&] {
			const lab::ItemView v = b.p.item("acid");
			return v.pours_ml_s + v.drips_ml_s;
		};
		for (int k = 0; k < 600 && flow() <= 0.0; ++k) {
			b.p.ui->pointer(b.fx, y, true);
			b.p.ui->frame(1.0 / 60.0);
		}
		for (int k = 0; k < 38; ++k) {
			b.p.ui->pointer(b.fx, y, true);
			b.p.ui->frame(1.0 / 60.0);
		}
		for (int k = 0; k < after; ++k) {
			b.p.ui->pointer(b.fx, y, false);
			b.p.ui->frame(1.0 / 60.0);
		}
		REQUIRE(flow() < 1.0); // (the old stream is out)
		int pours = -1;
		for (int k = 0; k < 200 && pours < 0; ++k) {
			b.p.ui->pointer(b.fx, y, true);
			b.p.ui->frame(1.0 / 60.0);
			if (flow() >= 1.0) {
				pours = k;
			}
		}
		MESSAGE("pressed " << after << " frames after the let-go: pours again after " << pours << " frames");
		CHECK(pours >= 0);
		CHECK(pours <= 45); // (Judge, 2026-12-29: his 39 moved to 45 frames, 0.75 s, after the table: a press in the first half second takes the ease, up to 40)
	}
}

// (Stage 1739; Judge, 2026-12-29: "one try", from the speed at the press) a press again at every frame of the let-go's way back reads, in the turn and in the move
// (the second difference of each frame's step, a share of the full turn and of the hand's way a second), no more than a plain press from rest and a tenth, and
// pours within 45 frames (0.75 s) of the press; every third frame at 60 a second with the bottle full and at 45 with 25 mL left (the two worst), every tenth in the other two (every frame, run once on purpose: 5.9 min here, 2480 checks, all held)
TEST_CASE("ui: a press again at any frame of the let-go's way back reads no more than a plain press from rest and a tenth, and pours within 45 frames (Stage 1739)") {
	struct Read {
		double turn = 0.0, move = 0.0;
		int pours = -1;
	};
	const auto press_after = [](double dt, double left, int after) {
		BarPour b;
		std::vector<HandFrame> fr;
		const int64_t ticks0 = b.p.ui->lab().view().ticks;
		const auto frame = [&](bool down) {
			b.p.ui->pointer(b.fx, b.fy, down);
			b.p.ui->frame(dt);
			fr.push_back(hand_frame(b.p, "acid", down, ticks0));
		};
		const auto flow = [&] {
			const lab::ItemView v = b.p.item("acid");
			return v.pours_ml_s + v.drips_ml_s;
		};
		const double until = left > 50.0 ? b.p.item("acid").liquid_ml - left : left;
		for (int k = 0; k < 1500 && b.p.item("acid").liquid_ml > until; ++k) {
			frame(true);
		}
		for (int k = 0; k < after; ++k) {
			frame(false);
		}
		const size_t press = fr.size();
		Read r;
		bool dipped = false;
		for (int k = 0; k < 120; ++k) {
			frame(true);
			dipped = dipped || flow() < 1.0; // (only a flow that begins after the old stream has ended: below 1 mL/s once since the let-go)
			if (r.pours < 0 && dipped && k > 0 && flow() >= 1.0) {
				r.pours = k + 1;
			}
		}
		for (size_t k = press - 1; k < fr.size(); ++k) {
			const HandFrame &a = fr[k - 2], &c = fr[k - 1], &d = fr[k];
			r.turn = std::max(r.turn, std::fabs((d.angle - c.angle) - (c.angle - a.angle)) * 60.0);
			r.move = std::max(r.move, std::hypot((d.x - c.x) - (c.x - a.x), (d.y - c.y) - (c.y - a.y)) * 60.0);
		}
		return r;
	};
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
		for (const double left : { 100.0, 25.0 }) {
			const bool every = (dt < 1.0 / 50.0) == (left > 50.0);
			const Read plain = press_after(dt, left, 400);
			for (int after = 6; after <= (dt < 1.0 / 50.0 ? 30 : 22); after += every ? 3 : 10) { // (while the way back runs: 33 frames at 60 a second, 25 at 45)
				const Read r = press_after(dt, left, after);
				CAPTURE(dt);
				CAPTURE(left);
				CAPTURE(after);
				CHECK(r.turn <= 1.1 * plain.turn);
				CHECK(r.move <= 1.1 * plain.move);
				CHECK(r.pours >= 0);
				CHECK(r.pours <= 45); // (Judge, 2026-12-29: within 45 frames at either rate)
			}
		}
	}
}

// (Stage 1739; the review of 035347d14) a press and a release inside the first frames of the let-go's way back, while liquid still runs, keeps the ease: the bottle goes on
// upright as it was, not off for the hand at the ordinary half second while still pouring; the turn's speed changes, from the press on, by no more than 1.1 times main's own tap peak (the table below), no frame after the release leaves the angle unchanged
// while not upright, and the bottle ends upright
TEST_CASE("ui: a press and a release in the first frames of the let-go's way back keep the ease (Stage 1739)") {
	// one run: let go, `after` frames, pressed `held` frames, let go again, to rest: the worst change of the turning's speed from the press on, and the bottle's end
	const auto run = [](double dt, int held, int after, double &end_angle, int &stopped) {
		BarPour b;
		std::vector<HandFrame> fr;
		const int64_t ticks0 = b.p.ui->lab().view().ticks;
		const auto frame = [&](bool down) {
			b.p.ui->pointer(b.fx, b.fy, down);
			b.p.ui->frame(dt);
			fr.push_back(hand_frame(b.p, "acid", down, ticks0));
		};
		const double until = b.p.item("acid").liquid_ml - 100.0;
		for (int k = 0; k < 1500 && b.p.item("acid").liquid_ml > until; ++k) {
			frame(true);
		}
		for (int k = 0; k < after; ++k) {
			frame(false);
		}
		const size_t press = fr.size();
		for (int k = 0; k < held; ++k) {
			frame(true);
		}
		int quiet = 0;
		for (int k = 0; k < 900 && quiet < 30; ++k) {
			frame(false);
			const lab::ItemView v = b.p.item("acid");
			quiet = (v.pours_ml_s + v.drips_ml_s <= 1e-9 && v.tilt <= 1e-3) ? quiet + 1 : 0;
		}
		REQUIRE(quiet >= 30);
		double turn = 0.0;
		for (size_t k = press; k < fr.size(); ++k) {
			const HandFrame &a = fr[k - 2], &c = fr[k - 1], &d = fr[k];
			turn = std::max(turn, std::fabs((d.angle - c.angle) - (c.angle - a.angle)) * 60.0);
		}
		end_angle = fr.back().angle;
		// (the review of c3d288e18) the frames just after the release: while the bottle is not upright it still turns, as it did, never a frame of its angle unchanged (the dead stop the mend removed)
		stopped = 0;
		for (size_t k = press + static_cast<size_t>(held); k < std::min(fr.size(), press + static_cast<size_t>(held) + 3); ++k) {
			if (fr[k - 1].angle > 1e-6 && fr[k].angle == fr[k - 1].angle) {
				++stopped;
			}
		}
		return turn;
	};
	for (const double dt : { 1.0 / 60.0, 1.0 / 45.0 }) {
		// (main's own plain tap from rest, at this rate, 1, 2 and 4 frames held: what main reads (52fac10adf, the peak of the three the bar; run beside this build's: 49.7, 82.8, 106.8 and 87.3, 141.4, 179.7); Judge: the bar is 1.1 times main's,
		// the build's own up to 9 % more sudden at the release, answered by the user at 2026-12-30T09:04:42Z: A, with the quick tap)
		const double main_tap[2][3] = { { 45.6, 81.1, 104.2 }, { 80.2, 139.3, 172.2 } };
		for (const int held : { 1, 2, 4 }) {
			const double plain = *std::max_element(main_tap[dt < 1.0 / 50.0 ? 0 : 1], main_tap[dt < 1.0 / 50.0 ? 0 : 1] + 3); // (the peak over the tap lengths: a tap's release in the way back reads what a tap's does)
			double end = 1.0;
			for (const int after : { 3, 5, 8 }) {
				CAPTURE(dt);
				CAPTURE(held);
				CAPTURE(after);
				int stopped = -1;
				const double turn = run(dt, held, after, end, stopped);
				CHECK(stopped == 0);
				CHECK(turn <= 1.1 * plain);
				CHECK(end == 0.0);
			}
		}
	}
}
