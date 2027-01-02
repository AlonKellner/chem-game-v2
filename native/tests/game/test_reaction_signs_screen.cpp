// Stage 1367: the reaction signs on the screen (GAME_SPEC §13.24; docs/TDD_1367_REACTION_SIGNS_SCREEN.md; Screen's review
// of the mock-up). Each running net process of a vessel a badge beside its top-right corner, faded in over 2 s; a rest
// opens its panel (its equation, what it takes and makes as names, its heat), a press pins it, leaving unpins it; a press
// on the badge is the sign's and one a pixel off it is the vessel's; a carried vessel's badges fade out and back. Played
// at a person's pace: the pointer goes where a hand goes, a frame at a time, and finds a badge only where the screen shows it.
#include "lab/a11y.hpp"
#include "lab/lab.hpp"
#include "lab/name_cards.hpp"
#include "lab/screen_replay.hpp"
#include "lab/sign_cards.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

// chalk tipped into hydrochloric acid as the bench is set out: a sign that runs for minutes (its acid's share a lab minute
// stays over the floor long after), the jar of chalk beside it; `hidden` a puzzle's bench hiding what forms, `secret` a
// bench whose vessels are secret (Stage 1170; no goals, so never solved)
std::string chalk_bench(bool hidden, bool secret = false) {
	return std::string(R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, )") + (hidden ? R"("products_hidden": true, )" : "") +
		(secret ? R"("limits": {"secret": true}, )" : "") + R"("items": [
		{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
			"contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
		{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9,
			"contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}],
		"setup": [{"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 6}]})";
}

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

// a sign's value in the tree: its heat, given or taken with its watts now, or not known
bool heat_value(const std::string &v) {
	return ((v.rfind("gives heat, ", 0) == 0 || v.rfind("takes heat, ", 0) == 0) && v.ends_with(" W now")) || v == "not known";
}

// a badge's slot in its vessel's row: its name's last part
int slot_of(const std::string &name) {
	return std::stoi(name.substr(name.rfind(':') + 1));
}

// where a badge of that slot stands: its left edge the vessel's right edge, then a badge and its gap a slot
float row_x(float vessel_right, const std::string &name) {
	return vessel_right + static_cast<float>(slot_of(name)) * (lab::signs::BADGE_PX + lab::signs::BADGE_GAP);
}

bool overlaps(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) {
	return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 300.0f, y = 300.0f;
	explicit Hand(bool hidden = false, bool secret = false) {
		std::string why;
		ui = lab::Ui::open(chalk_bench(hidden, secret), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		// (Stage 1838) signs stand only while the vessel is pointed at: the hand begins resting on the flask
		ui->frame(1.0 / 60.0);
		ui->draw();
		float fx = 0.0f, fy = 0.0f;
		if (ui->locate("item:flask", fx, fy)) {
			x = fx;
			y = fy;
		}
	}
	std::vector<lab::Ui::NameCardView> cards;
	std::vector<lab::Ui::SignView> signs;
	// a frame: the pointer where the hand is, the screen's frame and its picture; its cards and signs
	void frame(bool down = false) {
		ui->pointer(x, y, down);
		ui->frame(1.0 / 60.0);
		ui->draw();
		cards = ui->name_cards();
		signs = ui->signs();
	}
	// to (tx, ty) in `seconds`, eased as a reach is (minimum jerk)
	void glide(float tx, float ty, double seconds) {
		const float ax = x, ay = y;
		const int n = std::max(1, static_cast<int>(std::lround(seconds * 60.0)));
		for (int k = 1; k <= n; ++k) {
			const double t = static_cast<double>(k) / n;
			const float s = static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
			x = ax + (tx - ax) * s;
			y = ay + (ty - ay) * s;
			frame();
		}
	}
	void pause(double seconds) {
		for (int k = 0; k < static_cast<int>(std::lround(seconds * 60.0)); ++k) {
			frame();
		}
	}
	void click() {
		frame(true);
		frame(false);
	}
	// the chalk's sign: the one whose equation takes chalk first, else any of the flask's naming chalk
	const lab::Ui::SignView *chalk() const {
		const lab::Ui::SignView *any = nullptr;
		for (const lab::Ui::SignView &s : signs) {
			if (s.vessel == "flask" && s.equation.rfind("CaCO3(s) + ", 0) == 0) {
				return &s;
			}
			if (s.vessel == "flask" && any == nullptr && has(s.equation, "CaCO3")) {
				any = &s;
			}
		}
		return any;
	}
	// frames until the chalk's sign is lit and wholly shown (its fade's 2 s and some)
	void until_shown() {
		for (int k = 0; k < 600 && !(chalk() != nullptr && chalk()->share >= 1.0f); ++k) {
			frame();
		}
		REQUIRE_MESSAGE(chalk() != nullptr, "no sign of the chalk's on the flask");
		REQUIRE(chalk()->share == doctest::Approx(1.0f));
		REQUIRE(chalk()->takes);
	}
	const lab::Ui::NameCardView *card(const std::string &name) const {
		for (const lab::Ui::NameCardView &c : cards) {
			if (c.name == name) {
				return &c;
			}
		}
		return nullptr;
	}
	const lab::a11y::Element *element(const std::vector<lab::a11y::Element> &tree, const std::string &name) const {
		for (const lab::a11y::Element &e : tree) {
			if (e.name == name) {
				return &e;
			}
		}
		return nullptr;
	}
	bool held(const std::string &item) {
		const std::vector<lab::a11y::Element> tree = ui->elements();
		const lab::a11y::Element *e = element(tree, "item:" + item);
		return e != nullptr && (e->state & lab::a11y::Held) != 0;
	}
};

} // namespace

TEST_CASE("reaction signs: RS2 holds a sign's fade and fires on a sign come at once, gone at once and a share past 1 (Stage 1367)") {
	std::vector<float> smooth{ 0.0f };
	for (int k = 1; k <= 130; ++k) {
		smooth.push_back(lab::signs::toward(smooth.back(), k <= 120, 1.0 / 60.0, lab::signs::FADE_S));
	}
	CHECK(lab::signs::check_RS2(smooth, 1.0 / 60.0).empty());
	std::vector<float> hand{ 1.0f };
	for (int k = 0; k < 20; ++k) {
		hand.push_back(lab::signs::toward(hand.back(), false, 1.0 / 60.0, lab::signs::HAND_FADE_S));
	}
	CHECK(hand.back() == 0.0f);
	CHECK(lab::signs::check_RS2(std::vector<float>{ 0.0f, 0.06f, 0.12f }, 1.0 / 60.0).empty());
	CHECK(lab::signs::check_RS2(std::vector<float>{ 1.0f }, 1.0 / 60.0).rfind("RS2", 0) == 0); // (come at once)
	CHECK(lab::signs::check_RS2(std::vector<float>{ 0.0f, 0.07f, 0.14f, 0.0f }, 1.0 / 60.0).rfind("RS2", 0) == 0); // (gone at once)
	CHECK(lab::signs::check_RS2(std::vector<float>{ 0.0f, 0.06f, 0.6f }, 1.0 / 60.0).rfind("RS2", 0) == 0); // (a jump)
	CHECK(lab::signs::check_RS2(std::vector<float>{ 0.0f, 0.04f, 1.03f }, 1.0 / 60.0).rfind("RS2", 0) == 0); // (past 1)
}

TEST_CASE("reaction signs: a bench's products_hidden is read, kept by a save, and refused for what is not true or false (Stage 1367)") {
	std::string why;
	auto plain = lab::Lab::open(chalk_bench(false), why);
	REQUIRE_MESSAGE(plain != nullptr, why);
	CHECK_FALSE(plain->view().products_hidden);
	CHECK_FALSE(has(plain->save(), "products_hidden")); // (a bench without saves as before)
	auto hidden = lab::Lab::open(chalk_bench(true), why);
	REQUIRE_MESSAGE(hidden != nullptr, why);
	CHECK(hidden->view().products_hidden);
	auto again = lab::Lab::load(hidden->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->view().products_hidden);
	std::string bad = chalk_bench(true);
	bad.replace(bad.find("\"products_hidden\": true"), 23, "\"products_hidden\": \"yes\"");
	CHECK(lab::Lab::open(bad, why) == nullptr);
	CHECK(has(why, "products_hidden"));
}

TEST_CASE("reaction signs: a panel says the equation, what it takes and makes as names, and its heat; products_hidden names no product (Stage 1367)") {
	std::string why;
	auto l = lab::Lab::open(chalk_bench(false), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	std::string command_why;
	REQUIRE(l->command(R"({"do": "wait", "seconds": 0.5})", command_why));
	const lab::LabView v = l->view();
	const auto flask = std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "flask"; });
	REQUIRE(flask != v.items.end());
	const auto chalk = std::find_if(flask->reactions.begin(), flask->reactions.end(), [](const lab::ReactionSign &s) { return has(s.equation, "CaCO3"); });
	REQUIRE(chalk != flask->reactions.end());
	REQUIRE(chalk->running);
	const chem::SpeciesTable &table = lab::table_of(v.table);
	const auto words = [](const lab::cards::Content &c) {
		std::string all;
		for (const lab::cards::Line &line : c.over) {
			for (const lab::typeset::Run &r : line.runs) {
				all += r.text + (r.hover.empty() ? "" : "[" + r.hover + "]");
			}
			all += "\n";
		}
		return all;
	};
	lab::cards::Content shown;
	REQUIRE(lab::signs::content_of(*chalk, "the flask", true, false, table, shown));
	const std::string said = words(shown);
	MESSAGE(said);
	CHECK(has(said, "reaction in the flask"));
	CHECK(has(said, " -> "));
	CHECK(has(said, "[name:calcium_carbonate]"));
	CHECK(has(said, "makes"));
	CHECK(has(said, "[name:carbon_dioxide"));
	CHECK(has(said, "kJ/mol, gives heat, "));
	CHECK(shown.formula.empty()); // (no picture)
	CHECK(shown.label == "Chalk and acid: " + chalk->equation); // (Stage 1867: its name first)
	CHECK(shown.said.rfind("gives heat, ", 0) == 0);
	CHECK(shown.said.ends_with(" W now"));
	// its equation's formulas as the table spells them, counts lowered: CaCO3's 3 a level under
	const std::vector<lab::typeset::Run> eq = lab::signs::equation_runs("CaCO3(s) + 2 H+(aq) -> Ca2+(aq) + CO2(g) + H2O(l)", false, lab::cards::INK, table);
	CHECK(std::any_of(eq.begin(), eq.end(), [](const lab::typeset::Run &r) { return r.text == "3" && r.level == 1; }));
	CHECK(std::any_of(eq.begin(), eq.end(), [](const lab::typeset::Run &r) { return r.text.rfind("2", 0) == 0 && r.level == 1 && r.raised; })); // (Ca's charge, raised)
	CHECK(lab::signs::table_formula("Ca2+", table) == "Ca+2");
	CHECK(lab::signs::table_formula("SO4 2-", table) == "SO4-2");
	CHECK(lab::signs::table_formula("H+", table) == "H+1");
	// a puzzle's bench: what it takes named, what it makes a "?", in the panel and in the tree's words
	lab::cards::Content hid;
	REQUIRE(lab::signs::content_of(*chalk, "the flask", true, true, table, hid));
	const std::string hidden = words(hid);
	MESSAGE(hidden);
	CHECK(has(hidden, "[name:calcium_carbonate]"));
	CHECK(has(hidden, "?"));
	for (const char *product : { "CaCl", "CO2", "H2O", "carbon_dioxide", "calcium_chloride", "water]" }) {
		CHECK_MESSAGE(!has(hidden, product), product);
		CHECK_MESSAGE(!has(hid.label, product), product);
	}
	CHECK(hid.label.ends_with(" -> products to find out"));
	CHECK(hid.label.rfind("Acid dissolves a solid: CaCO3(s) + 2 HCl(aq)", 0) == 0); // (Stage 1867: its kind first)
	// the ring's mark by its heat
	CHECK(lab::signs::heat_of(*chalk) == lab::signs::Heat::Gives);
	lab::ReactionSign unknown = *chalk;
	unknown.heat_j_mol.reset();
	unknown.watts.reset();
	CHECK(lab::signs::heat_of(unknown) == lab::signs::Heat::Unknown);
	CHECK(lab::signs::value_of(unknown) == "not known");
	CHECK(lab::signs::heat_said(unknown) == "not known");
	lab::ReactionSign takes = *chalk;
	takes.heat_j_mol = 12.0e3;
	takes.watts = -3.25;
	CHECK(lab::signs::heat_of(takes) == lab::signs::Heat::Takes);
	CHECK(lab::signs::value_of(takes) == "takes heat, 3.2 W now");
}

TEST_CASE("reaction signs: a sign fades in over 2 s beside its vessel's top-right corner, with no frame's jump, outside its glass (Stage 1367)") {
	Hand hand;
	std::vector<float> shares;
	int frames_fading = 0, to_full = 0; // (to_full: the frames from the bench's load to the first with the sign wholly shown)
	for (int k = 0; k < 600; ++k) {
		hand.frame();
		to_full = k + 2; // (the hand's constructor ran one frame)
		const lab::Ui::SignView *s = hand.chalk();
		shares.push_back(s == nullptr ? 0.0f : s->share);
		frames_fading += s != nullptr && s->share > 0.0f && s->share < 1.0f ? 1 : 0;
		if (s != nullptr && s->share >= 1.0f) {
			break;
		}
	}
	REQUIRE(hand.chalk() != nullptr);
	CHECK(hand.chalk()->share == doctest::Approx(1.0f));
	const std::string rs2 = lab::signs::check_RS2(shares, 1.0 / 60.0);
	CHECK_MESSAGE(rs2.empty(), rs2);
	// over its 2 s: some 120 frames between none and all
	// (Stage 1838: the sign's 2 s fade runs from the bench's load, but is seen only once the pointer has rested on its vessel: counted from the load)
	CHECK_MESSAGE(to_full >= 115, "from the bench's load to the sign wholly shown: " << to_full << " frames");
	CHECK(to_full <= 125);
	CHECK(frames_fading <= 125);
	for (size_t k = 1; k < shares.size(); ++k) {
		CHECK(shares[k] >= shares[k - 1]);
	}
	// its badge beside the vessel's top-right corner: its top the vessel's, its left the vessel's right edge
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const lab::a11y::Element *flask = hand.element(tree, "item:flask");
	REQUIRE(flask != nullptr);
	const lab::Ui::SignView &s = *hand.chalk();
	CHECK(s.w == doctest::Approx(lab::signs::BADGE_PX));
	CHECK(s.x == doctest::Approx(row_x(flask->x + flask->w, s.name)).epsilon(1e-3));
	CHECK(s.y == doctest::Approx(flask->y).epsilon(1e-3));
	float lx = 0.0f, ly = 0.0f;
	REQUIRE(hand.ui->locate(s.name, lx, ly));
	CHECK(lx == doctest::Approx(s.x + s.w / 2.0f));
	CHECK(hand.ui->name_at(lx, ly) == s.name);
}

TEST_CASE("reaction signs: at a person's pace, a press on a badge pins its panel and takes nothing up; a press a pixel off it takes the vessel up (Stage 1367)") {
	Hand hand;
	hand.until_shown();
	const lab::Ui::SignView s = *hand.chalk();
	// to the badge's middle at a person's pace, and a press there at once (no rest): its panel open and pinned
	hand.glide(s.x + s.w / 2.0f, s.y + s.h / 2.0f, 0.6);
	hand.click();
	const lab::Ui::NameCardView *panel = hand.card(s.name);
	REQUIRE_MESSAGE(panel != nullptr, "no panel for " << s.name);
	CHECK(panel->open);
	CHECK(panel->pinned);
	CHECK_FALSE(hand.held("flask"));
	hand.pause(0.3);
	CHECK_FALSE(hand.held("flask"));
	// away, out of its badge, its panel and the gap: unpinned, it fades out
	hand.glide(s.x + s.w / 2.0f, s.y + 260.0f, 0.5);
	hand.pause(0.4);
	CHECK(hand.card(s.name) == nullptr);
	// a pixel left of the row's first place, its badge's left edge the glass's: on the glass, the press is the vessel's, as
	// a person's click carries it
	float ox = 0.0f;
	{
		const std::vector<lab::a11y::Element> tree = hand.ui->elements();
		const lab::a11y::Element *flask = hand.element(tree, "item:flask");
		REQUIRE(flask != nullptr);
		ox = flask->x + flask->w;
	}
	const float oy = s.y + s.h / 2.0f;
	CHECK(row_x(ox, "sign:flask:0") == doctest::Approx(ox));
	hand.glide(ox - 1.0f, oy, 0.6);
	hand.pause(0.1);
	CHECK(hand.ui->name_at(ox - 2.0f, oy) == "item:flask");
	hand.click();
	CHECK(hand.card(s.name) == nullptr);
	CHECK(hand.held("flask"));
}

TEST_CASE("reaction signs: at a person's pace, a rest opens the panel after 0.3 s, held across the gap, a press pins it and leaving unpins it, never over its vessel (Stage 1367)") {
	Hand hand;
	hand.until_shown();
	const lab::Ui::SignView s = *hand.chalk();
	const float bx = s.x + s.w / 2.0f, by = s.y + s.h / 2.0f;
	// beside it, then onto it: the rest counts from the frame the pointer is on the badge
	hand.glide(bx + 60.0f, by + 60.0f, 0.5);
	CHECK(hand.card(s.name) == nullptr);
	int frames_on = -1;
	std::vector<float> shares{ 0.0f };
	const float fx = hand.x, fy = hand.y;
	for (int k = 1; k <= 60 && hand.card(s.name) == nullptr; ++k) {
		const double t = std::min(1.0, k / 12.0);
		const float e = static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
		hand.x = fx + (bx - fx) * e;
		hand.y = fy + (by - fy) * e;
		hand.frame();
		if (frames_on < 0 && hand.ui->name_at(hand.x, hand.y) == s.name) {
			frames_on = 0;
		} else if (frames_on >= 0) {
			++frames_on;
		}
		const lab::Ui::NameCardView *c = hand.card(s.name);
		shares.push_back(c == nullptr ? 0.0f : c->share);
	}
	REQUIRE(hand.card(s.name) != nullptr);
	CHECK(frames_on >= 17); // (0.3 s of rest is 18 frames: not one before)
	CHECK(frames_on <= 19);
	CHECK_FALSE(hand.card(s.name)->pinned);
	for (int k = 0; k < 15; ++k) {
		hand.frame();
		shares.push_back(hand.card(s.name) == nullptr ? 0.0f : hand.card(s.name)->share);
	}
	const std::string nc1 = lab::cards::check_NC1(shares, 1.0 / 60.0);
	CHECK_MESSAGE(nc1.empty(), nc1);
	CHECK(shares.back() == doctest::Approx(1.0f));
	// on the screen, over none of its vessel
	const lab::Ui::NameCardView p = *hand.card(s.name);
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const lab::a11y::Element *flask = hand.element(tree, "item:flask");
	REQUIRE(flask != nullptr);
	CHECK_FALSE(overlaps(p.x, p.y, p.w, p.h, flask->x, flask->y, flask->w, flask->h));
	CHECK(p.x >= 0.0f);
	CHECK(p.x + p.w <= 1920.0f);
	CHECK(p.y >= 0.0f);
	CHECK(p.y + p.h <= 1080.0f);
	CHECK_FALSE(overlaps(p.x, p.y, p.w, p.h, s.x, s.y, s.w, s.h));
	// its words in the tree, and its names in it found where the panel shows them
	const lab::a11y::Element *sign = hand.element(tree, s.name);
	REQUIRE(sign != nullptr);
	CHECK(sign->role == lab::a11y::Role::Button);
	CHECK(sign->label.starts_with("Chalk ")); // (Stage 1867: its name first, as its process is then: with acid, or clouding out)
	CHECK(sign->label.ends_with(": " + s.equation));
	CHECK_MESSAGE(heat_value(sign->value), sign->value);
	float nx = 0.0f, ny = 0.0f;
	REQUIRE_MESSAGE(hand.ui->locate("name:calcium_carbonate", nx, ny), "chalk named in the panel");
	CHECK(nx >= p.x);
	CHECK(nx <= p.x + p.w);
	CHECK(ny >= p.y);
	CHECK(ny <= p.y + p.h);
	// to the panel's middle across the gap, at a person's pace: open all the way
	const float px = p.x + p.w / 2.0f, py = p.y + p.h - 8.0f; // (its heat's line: no name there)
	const float ax = hand.x, ay = hand.y;
	for (int k = 1; k <= 24; ++k) {
		const double t = k / 24.0;
		const float e = static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
		hand.x = ax + (px - ax) * e;
		hand.y = ay + (py - ay) * e;
		hand.frame();
		REQUIRE_MESSAGE(hand.card(s.name) != nullptr, "frame " << k);
		CHECK_MESSAGE(hand.card(s.name)->open, "frame " << k);
		CHECK_MESSAGE(hand.card(s.name)->share == doctest::Approx(1.0f), "frame " << k);
	}
	// pinned by a press on it; the vessel not taken up
	hand.click();
	REQUIRE(hand.card(s.name) != nullptr);
	CHECK(hand.card(s.name)->pinned);
	CHECK_FALSE(hand.held("flask"));
	// leaving its fold unpins it: it fades out, a little a frame
	hand.glide(px, p.y + p.h + 300.0f > 1070.0f ? p.y - 200.0f : p.y + p.h + 300.0f, 0.4);
	std::vector<float> out{ hand.card(s.name) == nullptr ? 0.0f : hand.card(s.name)->share };
	for (int k = 0; k < 20; ++k) {
		hand.frame();
		out.push_back(hand.card(s.name) == nullptr ? 0.0f : hand.card(s.name)->share);
	}
	CHECK(out.back() == 0.0f);
	CHECK(hand.card(s.name) == nullptr);
	for (size_t k = 1; k < out.size(); ++k) {
		CHECK(std::fabs(out[k] - out[k - 1]) <= 1.0f / 9.0f + 0.01f);
	}
}

TEST_CASE("reaction signs: at a person's pace, a carried vessel's badges fade out over frames and back as it is set down, and a zoom moves them with it, none popping (Stage 1367)") {
	Hand hand;
	hand.until_shown();
	const std::string name = hand.chalk()->name;
	const auto share = [&]() {
		for (const lab::Ui::SignView &s : hand.signs) {
			if (s.name == name) {
				return s.share;
			}
		}
		return 0.0f;
	};
	float fx = 0.0f, fy = 0.0f;
	REQUIRE(hand.ui->locate("item:flask", fx, fy));
	hand.glide(fx, fy, 0.6);
	std::vector<float> shares{ share() };
	hand.click();
	shares.push_back(share());
	REQUIRE(hand.held("flask"));
	// carried away a little, frame by frame: out over its quarter second, never at once
	for (int k = 1; k <= 30; ++k) {
		hand.x = fx - 4.0f * static_cast<float>(k);
		hand.frame();
		shares.push_back(share());
	}
	CHECK(shares.back() == 0.0f);
	int between = 0;
	for (const float s : shares) {
		between += s > 0.0f && s < 1.0f ? 1 : 0;
	}
	CHECK(between >= 10); // (HAND_FADE_S: some 15 frames between all and none)
	for (size_t k = 1; k < shares.size(); ++k) {
		CHECK_MESSAGE(std::fabs(shares[k] - shares[k - 1]) <= 1.0f / 15.0f + 0.01f, "frame " << k);
	}
	CHECK(hand.ui->locate(name, fx, fy) == false); // (a carried vessel's signs take no press)
	// set down where it was, and back over frames
	hand.glide(hand.x + 120.0f, hand.y, 0.5);
	hand.click();
	CHECK_FALSE(hand.held("flask"));
	std::vector<float> back{ share() };
	for (int k = 0; k < 60; ++k) {
		hand.frame();
		back.push_back(share());
	}
	CHECK(back.back() == doctest::Approx(1.0f));
	for (size_t k = 1; k < back.size(); ++k) {
		CHECK_MESSAGE(std::fabs(back[k] - back[k - 1]) <= 1.0f / 15.0f + 0.01f, "frame " << k);
	}
	// a zoom, a little a frame about the vessel: its badge stays beside its corner, wholly shown, never popping
	float cx = 0.0f, cy = 0.0f;
	REQUIRE(hand.ui->locate("item:flask", cx, cy));
	std::vector<float> zoomed{ share() };
	for (int k = 0; k < 30; ++k) {
		hand.ui->zoom(cx, cy, 1.03f);
		hand.frame();
		zoomed.push_back(share());
		const std::vector<lab::a11y::Element> tree = hand.ui->elements();
		const lab::a11y::Element *flask = hand.element(tree, "item:flask");
		const auto s = std::find_if(hand.signs.begin(), hand.signs.end(), [&](const lab::Ui::SignView &v) { return v.name == name; });
		REQUIRE(flask != nullptr);
		REQUIRE(s != hand.signs.end());
		CHECK_MESSAGE(std::fabs(s->x - row_x(flask->x + flask->w, name)) <= 1.0f, "frame " << k);
		CHECK_MESSAGE(std::fabs(s->y - flask->y) <= 1.0f, "frame " << k);
		CHECK(s->w == doctest::Approx(lab::signs::BADGE_PX)); // (the screen's pixels at every zoom)
	}
	for (size_t k = 1; k < zoomed.size(); ++k) {
		CHECK_MESSAGE(std::fabs(zoomed[k] - zoomed[k - 1]) <= 1.0f / 15.0f + 0.01f, "frame " << k);
	}
}

TEST_CASE("reaction signs: at a person's pace, Tab comes to a sign after its vessel's own controls; it is a button whose label is the equation and whose value its heat (Stage 1367)") {
	Hand hand;
	hand.until_shown();
	const std::string name = hand.chalk()->name;
	hand.ui->focus("square:12,7");
	hand.frame();
	std::vector<std::string> walk;
	for (int k = 0; k < 40 && hand.ui->focused().rfind("sign:", 0) != 0; ++k) {
		hand.ui->key(lab::Ui::KeyTab);
		hand.frame();
		walk.push_back(hand.ui->focused());
	}
	REQUIRE_MESSAGE(hand.ui->focused().rfind("sign:flask:", 0) == 0, "Tab never came to a sign of the flask: " << (walk.empty() ? std::string() : walk.back()));
	// (the square stands for its vessel; its own controls first, each named for it, then its signs)
	for (size_t k = 0; k + 1 < walk.size(); ++k) {
		CHECK_MESSAGE(has(walk[k], ":flask"), walk[k]);
	}
	for (int k = 0; k < 4 && hand.ui->focused() != name; ++k) { // (the chalk's, where another sign of the flask came first)
		hand.ui->key(lab::Ui::KeyTab);
		hand.frame();
	}
	REQUIRE(hand.ui->focused() == name);
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const lab::a11y::Element *e = hand.element(tree, name);
	REQUIRE(e != nullptr);
	CHECK(e->role == lab::a11y::Role::Button);
	CHECK(e->group == "bench");
	const auto now = std::find_if(hand.signs.begin(), hand.signs.end(), [&](const lab::Ui::SignView &v) { return v.name == name; });
	REQUIRE(now != hand.signs.end());
	CHECK(e->label.starts_with("Chalk ")); // (Stage 1867: its name first)
	CHECK(e->label.ends_with(": " + now->equation)); // (the equation as written: its process's now)
	CHECK(has(e->label, " -> "));
	CHECK_MESSAGE(heat_value(e->value), e->value);
	// Enter pins its panel, as a press does
	hand.ui->key(lab::Ui::KeyEnter);
	for (int k = 0; k < 20; ++k) {
		hand.frame();
	}
	REQUIRE(hand.card(name) != nullptr);
	CHECK(hand.card(name)->pinned);
	CHECK_FALSE(hand.held("flask"));
}

TEST_CASE("reaction signs: at a person's pace, a puzzle's bench hides what forms: the panel shows ? and the tree says products to find out (Stage 1367)") {
	Hand hand(true);
	hand.until_shown();
	const lab::Ui::SignView s = *hand.chalk();
	hand.glide(s.x + s.w / 2.0f, s.y + s.h / 2.0f, 0.6);
	hand.pause(0.6);
	REQUIRE(hand.card(s.name) != nullptr);
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	const lab::a11y::Element *e = hand.element(tree, s.name);
	REQUIRE(e != nullptr);
	MESSAGE(e->label);
	CHECK(e->label.ends_with(" -> products to find out"));
	// what it makes, as its equation (unhidden, the screen's own) writes it, never in its words: each term of its right side
	const auto now = std::find_if(hand.signs.begin(), hand.signs.end(), [&](const lab::Ui::SignView &v) { return v.name == s.name; });
	REQUIRE(now != hand.signs.end());
	const std::string right = now->equation.substr(now->equation.find(" -> ") + 4);
	CHECK(has(e->label, ": " + now->equation.substr(0, now->equation.find(" -> ")))); // (Stage 1867: after its kind) (what it takes, as written)
	for (size_t at = 0; at < right.size();) {
		const size_t plus = right.find(" + ", at);
		std::string term = right.substr(at, plus == std::string::npos ? std::string::npos : plus - at);
		term = term.substr(term.find(' ') != std::string::npos && term[0] >= '0' && term[0] <= '9' ? term.find(' ') + 1 : 0);
		CHECK_MESSAGE(!has(e->label.substr(e->label.find(" -> ")), term), term);
		at = plus == std::string::npos ? right.size() : plus + 3;
	}
	// the panel names what it takes: a name of the screen's inside it
	const lab::Ui::NameCardView *panel = hand.card(s.name);
	bool named = false;
	for (const lab::a11y::Element &el : tree) {
		named = named || (el.name.rfind("name:", 0) == 0 && el.x >= panel->x && el.x + el.w <= panel->x + panel->w && el.y >= panel->y && el.y + el.h <= panel->y + panel->h);
	}
	CHECK(named);
}

TEST_CASE("reaction signs: at a person's pace, a secret bench's sign names nothing it takes or makes, in the tree or the drawing, its badge and heat still shown (Stage 1367)") {
	Hand hand(false, true);
	// the flask's first sign, lit and wholly shown (on a secret bench none is found by its equation)
	const auto first = [&]() -> const lab::Ui::SignView * {
		for (const lab::Ui::SignView &v : hand.signs) {
			if (v.vessel == "flask" && v.takes) {
				return &v;
			}
		}
		return nullptr;
	};
	for (int k = 0; k < 600 && !(first() != nullptr && first()->share >= 1.0f); ++k) {
		hand.frame();
	}
	REQUIRE_MESSAGE(first() != nullptr, "no sign shown on the secret bench's flask");
	REQUIRE(first()->share == doctest::Approx(1.0f)); // (its badge, its ring and its heat's mark, shown as on any bench)
	const lab::Ui::SignView s = *first();
	const std::vector<std::string> told = { "CaCO3", "HCl", "CO2", "CaCl", "H2O", "Ca2+", "HCO3", "Cl-", "H+" };
	const std::string before = hand.ui->draw().text;
	// to its badge at a person's pace, a rest: its panel opens; a press pins it
	hand.glide(s.x + s.w / 2.0f, s.y + s.h / 2.0f, 0.6);
	hand.pause(0.6);
	REQUIRE(hand.card(s.name) != nullptr);
	hand.click();
	hand.pause(0.3);
	const lab::Ui::NameCardView *p = hand.card(s.name);
	REQUIRE(p != nullptr);
	CHECK(p->pinned);
	CHECK_FALSE(hand.held("flask"));
	// the tree: each sign says that a process runs, and its heat; no name of the screen's within its panel
	const std::vector<lab::a11y::Element> tree = hand.ui->elements();
	int said = 0;
	for (const lab::a11y::Element &e : tree) {
		if (e.name.rfind("sign:", 0) == 0) {
			++said;
			CHECK(e.label == std::string(lab::signs::SECRET_WORDS));
			CHECK_MESSAGE(heat_value(e.value), e.value);
			for (const std::string &f : told) {
				CHECK_MESSAGE(!has(e.label, f), e.label);
				CHECK_MESSAGE(!has(e.value, f), e.value);
			}
		}
		if (e.name.rfind("name:", 0) == 0) {
			CHECK_MESSAGE(!overlaps(e.x, e.y, e.w, e.h, p->x, p->y, p->w, p->h), e.name);
		}
	}
	CHECK(said >= 1);
	// the drawing: the panel's words, and no formula more than before it opened
	const std::string after = hand.ui->draw().text;
	CHECK(has(after, "a process runs here"));
	for (const std::string &f : told) {
		const auto count = [&](const std::string &text) {
			size_t n = 0;
			for (size_t at = text.find(f); at != std::string::npos; at = text.find(f, at + 1)) {
				++n;
			}
			return n;
		};
		CHECK_MESSAGE(count(after) <= count(before), f);
	}
	CHECK(hand.ui->signs().front().equation == std::string(lab::signs::SECRET_WORDS));
}

TEST_CASE("reaction signs: at a person's pace, chalk in acid for two lab seconds: the badge's fade goes on across the frames where its sign splits, none jumps, its slot is kept (Stage 1531)") {
	// the acid is gone in about a lab second: the sign of the chalk's dissolving ends and what is left (the carbon dioxide
	// leaving, the bicarbonate settling) is its own signs; the chalk's badge passes to the one sharing most of its reactions
	Hand hand;
	std::map<std::string, std::vector<float>> shares; // each badge's share, frame by frame while it stands
	std::map<std::string, std::string> first_said, last_said;
	std::set<std::string> gone; // a badge that stood and was not in a later frame
	std::set<std::string> was;
	const float x0 = hand.x, y0 = hand.y, x1 = 900.0f, y1 = 520.0f; // the hand's reach across the game's view
	for (int k = 0; k < 120; ++k) {
		const double t = static_cast<double>(k + 1) / 120.0;
		const float e = static_cast<float>(t * t * t * (10.0 - 15.0 * t + 6.0 * t * t));
		hand.x = x0 + (x1 - x0) * e;
		hand.y = y0 + (y1 - y0) * e;
		hand.frame();
		std::set<std::string> now;
		for (const lab::Ui::SignView &s : hand.signs) {
			if (s.vessel != "flask") {
				continue;
			}
			now.insert(s.name);
			shares[s.name].push_back(s.share);
			first_said.emplace(s.name, s.equation);
			last_said[s.name] = s.equation;
		}
		for (const std::string &n : was) {
			if (now.count(n) == 0 && shares[n].back() > 0.0f) {
				gone.insert(n); // (a badge that vanished while it still had a share: a pop)
			}
		}
		was = now;
	}
	REQUIRE(!shares.empty());
	for (const auto &[name, series] : shares) {
		const std::string rs2 = lab::signs::check_RS2(series, 1.0 / 60.0);
		CHECK_MESSAGE(rs2.empty(), name << " (" << first_said[name] << " .. " << last_said[name] << "): " << rs2);
	}
	CHECK_MESSAGE(gone.empty(), "a badge vanished at once: " << (gone.empty() ? std::string() : *gone.begin()));
	// the first badge of the vessel (the chalk's) stands from its first frame to the last: its slot kept across the split
	REQUIRE(shares.count("sign:flask:1") == 1);
	CHECK(shares["sign:flask:1"].size() >= 100);
	CHECK(first_said["sign:flask:1"].rfind("CaCO3(s) + ", 0) == 0);
}

// (Stage 1745) a key's press on a reaction badge, played and replayed: the same panel open and pinned (a replay's press is the keys' for the faint pair's
// rule alone, not for the names, badges and cards, which read the keys' focus; passes on main: a guard)
TEST_CASE("reaction signs: Enter on a focused badge pins its panel, and a journal of it replays to the same panel (Stage 1745)") {
	Hand hand;
	hand.ui->record("test");
	hand.until_shown();
	const std::string name = hand.chalk()->name;
	hand.ui->focus(name);
	hand.frame();
	REQUIRE(hand.ui->focused() == name);
	hand.ui->key(lab::Ui::KeyEnter);
	for (int k = 0; k < 30; ++k) {
		hand.frame();
	}
	REQUIRE(hand.card(name) != nullptr);
	CHECK(hand.card(name)->open);
	const bool pinned = hand.card(name)->pinned;
	hand.ui->mark_journal();
	const std::string journal = hand.ui->take_journal();
	std::string why;
	std::unique_ptr<lab::ScreenReplay> rep = lab::ScreenReplay::open(journal, why);
	REQUIRE_MESSAGE(rep != nullptr, why);
	CHECK_MESSAGE(rep->verify(), rep->difference());
	lab::Ui &back = rep->ui();
	back.frame(1.0 / 60.0);
	back.draw();
	bool found = false;
	for (const lab::Ui::NameCardView &c : back.name_cards()) {
		if (c.name == name) {
			found = true;
			CHECK_MESSAGE(c.open, "replayed: the badge's panel is open as played");
			CHECK(c.pinned == pinned);
		}
	}
	CHECK_MESSAGE(found, "replayed: the badge's panel is there as played");
}
