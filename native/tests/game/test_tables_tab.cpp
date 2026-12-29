// Stage 1712 (GAME_SPEC §13.1 the tables' tab; S5 of the screen-information redesign, q1792): a handle on the right edge under the
// details', its panel the compendium, the periodic table and the reference tables, each a button with its words on it. Played at a
// person's pace (reference_hand.hpp): the pointer goes where a hand goes, a frame at a time, and finds a thing only where the screen
// shows it. TABLES_SVG=<dir> writes what the screen draws at each look as an SVG (the screen's own commands: the optical pass's bodies,
// the vessels, are the pass's and are not in it).
#include "reference_hand.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>

using namespace refbody;

namespace {

std::string svg_of(const lab::DrawList &list) {
	std::ostringstream o;
	const auto fill = [](uint32_t c) {
		char b[64];
		std::snprintf(b, sizeof b, "fill=\"#%06x\" fill-opacity=\"%.3f\"", c >> 8, static_cast<double>(c & 0xffu) / 255.0);
		return std::string(b);
	};
	const auto stroke = [](uint32_t c, float w) {
		char b[96];
		std::snprintf(b, sizeof b, "fill=\"none\" stroke=\"#%06x\" stroke-opacity=\"%.3f\" stroke-width=\"%.2f\"", c >> 8, static_cast<double>(c & 0xffu) / 255.0, static_cast<double>(w));
		return std::string(b);
	};
	o << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1920\" height=\"1080\" viewBox=\"0 0 1920 1080\"><rect width=\"1920\" height=\"1080\" fill=\"#1c2024\"/>\n";
	for (const lab::DrawCommand &c : list.commands) {
		switch (c.type) {
		case lab::DrawCommand::Rect:
			o << "<rect x=\"" << c.x << "\" y=\"" << c.y << "\" width=\"" << c.w << "\" height=\"" << c.h << "\" rx=\"" << (c.width >= 2.0f ? c.width : 0.0f) << "\" " << fill(c.color) << "/>\n";
			break;
		case lab::DrawCommand::Outline:
			o << "<rect x=\"" << c.x << "\" y=\"" << c.y << "\" width=\"" << c.w << "\" height=\"" << c.h << "\" rx=\"" << c.count << "\" " << stroke(c.color, c.width) << "/>\n";
			break;
		case lab::DrawCommand::Line:
			o << "<line x1=\"" << c.x << "\" y1=\"" << c.y << "\" x2=\"" << c.w << "\" y2=\"" << c.h << "\" " << stroke(c.color, c.width) << "/>\n";
			break;
		case lab::DrawCommand::Circle:
			o << "<circle cx=\"" << c.x << "\" cy=\"" << c.y << "\" r=\"" << c.w << "\" " << fill(c.color) << "/>\n";
			break;
		case lab::DrawCommand::Polygon: {
			o << "<polygon points=\"";
			for (int32_t k = 0; k < c.count; ++k) {
				o << list.points[static_cast<size_t>(2 * (c.first + k))] << "," << list.points[static_cast<size_t>(2 * (c.first + k) + 1)] << " ";
			}
			o << "\" " << fill(c.color) << "/>\n";
			break;
		}
		case lab::DrawCommand::Text: {
			std::string s = list.text.c_str() + c.first, e;
			for (const char ch : s) {
				e += ch == '<' ? "&lt;" : ch == '&' ? "&amp;" : std::string(1, ch);
			}
			const bool bold = c.width == 2.0f || c.width == 4.0f, turned = c.width >= 3.0f;
			o << "<text x=\"" << c.x << "\" y=\"" << c.y << "\" font-size=\"" << c.h << "\" font-family=\"Helvetica, Arial, sans-serif\" " << (bold ? "font-weight=\"bold\" " : "") << fill(c.color)
			  << (turned ? " transform=\"rotate(-90 " + std::to_string(c.x) + " " + std::to_string(c.y) + ")\"" : std::string()) << ">" << e << "</text>\n";
			break;
		}
		default:
			break;
		}
	}
	o << "</svg>\n";
	return o.str();
}

void look(Hand &hand, const std::string &name) {
	if (const char *dir = std::getenv("TABLES_SVG"); dir != nullptr) {
		std::ofstream(std::string(dir) + "/" + name + ".svg") << svg_of(hand.ui->draw());
	}
}

} // namespace

TEST_CASE("tables tab: from a fresh bench a person finds the elements page and a compound's page by the words written on the screen (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {})); // (a bench where some substances have been met)
	hand.pause(0.5);
	look(hand, "a-closed");
	float x = 0.0f, y = 0.0f;
	REQUIRE(hand.seen("booknote:tables", x, y));
	CHECK(hand.count_text("tables") >= 1);
	CHECK(hand.count_text("details") >= 1);
	hand.glide(x, y, 0.5);
	hand.pause(1.0); // (rested on the handle: nothing opens by a rest; the panel opens by a press)
	CHECK_FALSE(hand.seen("tables:elements"));
	hand.press("booknote:tables");
	hand.pause(0.8);
	look(hand, "b-open");
	CHECK(hand.count_text("compendium") >= 1);
	CHECK(hand.count_text("periodic table") == 0); // (two rows: the elements are a button of the compendium's; no door button repeats it)
	CHECK(hand.count_text("reference tables") >= 1);
	hand.press("tables:elements");
	hand.pause(0.5);
	look(hand, "c-elements");
	CHECK(hand.seen("ptable:1"));
	hand.press("tables:compounds");
	hand.pause(0.5);
	look(hand, "d-compounds");
	CHECK(hand.seen("compendium:search"));
	CHECK_FALSE(hand.seen("compendium:ptable"));
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	REQUIRE(!rows.empty());
	hand.press("tables:densities");
	hand.pause(0.6);
	look(hand, "f-densities");
	hand.press("tables:reactions");
	hand.pause(0.6);
	look(hand, "g-reactions");
	hand.press("tables:compounds");
	hand.pause(0.6);
	hand.press("compendium:open:" + rows.front()); // (a row's "open the page")
	hand.pause(0.5);
	look(hand, "e-compound-page");
	bool page = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		page = page || (e.name.rfind("page:", 0) == 0 && e.name.rfind("page:open:", 0) != 0);
	}
	CHECK(page);
}

// (SM1) the panel comes and goes over frames: its buttons' x moves by no more than a fifth of its travel in a frame
TEST_CASE("tables tab: at a person's pace the panel slides in from the right edge over frames, and slides back as it is shut, no frame jumping it (SM1) (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	float hx = 0.0f, hy = 0.0f;
	REQUIRE(hand.seen("booknote:tables", hx, hy));
	hand.glide(hx, hy, 0.5);
	hand.pause(0.5);
	hand.held = true; // (the press on the handle: the panel slides in from this frame)
	hand.frame();
	hand.held = false;
	std::vector<float> xs;
	for (int k = 0; k < 90; ++k) {
		hand.frame();
		float bx = 0.0f, by = 0.0f;
		xs.push_back(hand.seen("tables:elements", bx, by) ? bx : 1920.0f);
	}
	const float settled = xs.back();
	REQUIRE(settled < 1700.0f);
	REQUIRE(xs.front() > settled); // (shut at the start of the rest: not there at once)
	const float travel = 1920.0f - settled;
	int moving = 0;
	for (size_t k = 1; k < xs.size(); ++k) {
		INFO("frame ", k, ": ", xs[k - 1], " to ", xs[k]);
		CHECK(xs[k] <= xs[k - 1] + 0.01f);
		CHECK(xs[k - 1] - xs[k] <= 0.2f * travel);
		moving += xs[k] < xs[k - 1] - 0.01f ? 1 : 0;
	}
	CHECK(moving >= 8);
	std::vector<float> back{ xs.back() };
	const auto note = [&] {
		float bx = 0.0f, by = 0.0f;
		back.push_back(hand.seen("tables:elements", bx, by) ? bx : 1920.0f);
	};
	hand.ui->key(lab::Ui::KeyEscape); // (shut: it slides back)
	for (int k = 1; k <= 30; ++k) {
		hand.frame();
		note();
	}
	for (int k = 0; k < 60; ++k) {
		hand.frame();
		note();
	}
	CHECK(back.back() >= 1900.0f);
	for (size_t k = 1; k < back.size(); ++k) {
		INFO("frame ", k, ": ", back[k - 1], " to ", back[k]);
		CHECK(back[k] >= back[k - 1] - 0.01f);
		CHECK(back[k] - back[k - 1] <= 0.2f * travel);
	}
}

// a vessel carried onto the OPEN panel and let go: the panel is no place to set a thing down; it goes back where it was taken from
TEST_CASE("tables tab: a vessel carried onto the open panel and let go goes back where it was, no menu opens, nothing is set down out of sight (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables"); // (the panel opens by a press)
	hand.pause(0.8);
	REQUIRE(hand.seen("tables:elements"));
	float ix = 0.0f, iy = 0.0f;
	std::string vessel;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		vessel = vessel.empty() && e.name.rfind("item:", 0) == 0 ? e.name : vessel;
	}
	REQUIRE(!vessel.empty());
	REQUIRE(hand.seen(vessel, ix, iy));
	hand.glide(ix, iy, 0.6);
	hand.held = true;
	hand.frame();
	hand.glide(1500.0f, 700.0f, 0.8); // (onto the panel, over the bench's last columns under it)
	hand.pause(0.3);
	CHECK(hand.seen("tables:elements")); // (the panel stays open under what is carried)
	hand.held = false;
	hand.frame();
	hand.pause(0.5);
	float jx = 0.0f, jy = 0.0f;
	REQUIRE(hand.seen(vessel, jx, jy));
	CHECK(jx == doctest::Approx(ix).epsilon(0.02)); // (back where it was taken from)
	CHECK(jy == doctest::Approx(iy).epsilon(0.02));
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		CHECK_MESSAGE(e.name.rfind("panel:", 0) != 0, "a pour menu opened: " << e.name);
	}
}

TEST_CASE("tables tab: the keyboard reaches the handle, Enter opens its panel with the buttons as stops, Escape shuts it (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	std::string reached;
	for (int k = 0; k < 400 && reached != "booknote:tables"; ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.pause(0.05);
		reached = hand.ui->focused();
	}
	REQUIRE_MESSAGE(reached == "booknote:tables", "Tab came to " << reached);
	hand.ui->key(lab::Ui::KeyEnter);
	hand.pause(0.6);
	CHECK(hand.seen("tables:elements"));
	bool stops = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		stops = stops || (e.name == "tables:densities" && !e.actions.empty() && e.group == "reference tab");
	}
	CHECK(stops);
	hand.ui->key(lab::Ui::KeyEscape);
	hand.pause(0.8);
	CHECK_FALSE(hand.seen("tables:elements"));
}

// (every press that opens a page lands in the tab: the player's notebook is not opened)
TEST_CASE("tables tab: a press that opens a page lands in the tab, the notebook left shut; its buttons open densities and reactions (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	hand.press("tables:compounds");
	hand.pause(0.4);
	const std::vector<std::string> rows = hand.ui->compendium_rows();
	REQUIRE(!rows.empty());
	hand.press("compendium:open:" + rows.front());
	hand.pause(0.5);
	bool notebook = false, page = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		notebook = notebook || e.name.rfind("notebook:tab:", 0) == 0;
		page = page || (e.name.rfind("page:", 0) == 0 && e.name.rfind("page:open:", 0) != 0);
	}
	CHECK(page);
	CHECK_FALSE(notebook);
	hand.press("tables:densities");
	hand.pause(0.6);
	bool density_row = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		density_row = density_row || e.name.rfind("reference:densities:", 0) == 0; // (a row only that page has)
	}
	CHECK(density_row);
	hand.press("tables:reactions");
	hand.pause(0.6);
	int equations = 0;
	{
		const lab::DrawList &list = hand.ui->draw();
		for (const lab::DrawCommand &c : list.commands) {
			equations += c.type == lab::DrawCommand::Text && std::string(list.text.c_str() + c.first).find(" -> ") != std::string::npos ? 1 : 0; // (a reaction's equation: only that page draws one)
		}
	}
	CHECK(equations >= 3);
	density_row = false;
	for (const lab::a11y::Element &e : hand.ui->elements()) {
		density_row = density_row || e.name.rfind("reference:densities:", 0) == 0;
	}
	CHECK_FALSE(density_row); // (the densities' rows are gone from the page now shown)
}

// (the verify's keys mode found it: the focus moved the pointer onto the handle, its rest opened the panel, and the ring ran round the panel and
// the Storage's for ever) the ring runs on past the handle, the pointer where the keys left it
TEST_CASE("tables tab: Tab round the ring comes to the bench's squares and the outbox, the pointer left on the handle by the keys opening nothing (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	bool outbox = false, handle = false;
	for (int k = 0; k < 80 && !outbox; ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.pause(0.5); // (a rest longer than the booknotes' own)
		handle = handle || hand.ui->focused() == "booknote:tables";
		outbox = outbox || (handle && hand.ui->focused() == "outbox");
	}
	CHECK(handle);
	CHECK(outbox);
	CHECK_FALSE(hand.seen("tables:elements"));
}

// (the Stage 1712 review) each table's foot, notes and low rows' sources stay inside the panel and the screen (RB1): the notebook's 1010 px height
// had placed them below the panel, off the screen
TEST_CASE("tables tab: each reference table's foot and notes are drawn within the panel, none below it or off the screen (RB1) (Stage 1712)") {
	Hand hand;
	hand.remember(progress_of(many(), {}));
	hand.pause(0.5);
	hand.press("booknote:tables");
	hand.pause(0.8);
	int marked = 0;
	for (const char *table : { "densities", "solubility", "dyes", "metals" }) {
		hand.press(std::string("tables:") + table);
		hand.pause(0.8);
		const lab::DrawList &list = hand.ui->draw();
		bool foot = false;
		float lowest = 0.0f;
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type != lab::DrawCommand::Text || c.x < 1400.0f || c.x >= 1870.0f) {
				continue;
			}
			const std::string s = list.text.c_str() + c.first;
			if (s == "whole" || s == "fit" || s.back() == 'x') {
				continue; // (the view's own buttons, in the room's corner)
			}
			lowest = std::max(lowest, c.y + 0.25f * c.h);
			foot = foot || s.find("each number's source") != std::string::npos;
			CHECK_MESSAGE(c.y + 0.25f * c.h <= 1012.75f, table << ": \"" << s << "\" at y " << c.y << " is below the panel");
		}
		CHECK_MESSAGE(foot, table << ": the foot (where a number's source is) is drawn");
		CHECK_MESSAGE(lowest > 900.0f, table << ": the panel's foot lies low in it");
		// a row's source box (its i pressed) opens within the panel
		std::string cite;
		for (const lab::a11y::Element &e : hand.ui->elements()) {
			cite = cite.empty() && e.name.rfind(std::string("reference:") + table + ":cite:", 0) == 0 ? e.name : cite;
		}
		marked += cite.empty() ? 0 : 1;
		if (!cite.empty()) {
			hand.press(cite);
			hand.pause(0.5);
			const lab::DrawList &open = hand.ui->draw();
			for (const lab::DrawCommand &c : open.commands) {
				const std::string word = c.type == lab::DrawCommand::Text ? std::string(open.text.c_str() + c.first) : std::string();
				if (c.type == lab::DrawCommand::Text && c.x >= 1400.0f && c.x < 1870.0f && word != "whole" && word != "fit" && word.back() != 'x') {
					CHECK_MESSAGE(c.y + 0.25f * c.h <= 1012.75f, table << ": a source box's \"" << word << "\" is below the panel");
				}
			}
			hand.press(cite);
		}
	}
	REQUIRE_MESSAGE(marked >= 2, "source markers found on the tables' rows: " << marked); // (the source-box step is no longer silent)
}
