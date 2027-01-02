// Stage 1846: an equation's letters in the colours of the molecules their atoms came from (GAME_SPEC §13.24 "Atoms and where
// they came from"; docs/TDD_1846_ATOM_COLOURS.md): the tints over every reaction of the tables, the two colourings' turn and
// AT2, the colours told apart without one of the eye's cones, and, at a person's pace, the sign's open panel, the log's row
// and the page's row under the pointer alone, nothing on a bench that hides what forms.
#include "lab/a11y.hpp"
#include "lab/atom_sources.hpp"
#include "lab/atom_tints.hpp"
#include "lab/look_b.hpp"
#include "lab/reaction_log.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

using lab::atoms::LEFT_INKS;
using lab::atoms::RIGHT_INKS;
constexpr uint32_t INK = 0xe6e6e6ffu;

std::string chalk_bench(bool hidden) {
	return std::string(R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, )") + (hidden ? R"("products_hidden": true, )" : "") + R"("items": [
		{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
			"contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
		{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9,
			"contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}],
		"setup": [{"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 6}]})";
}

// a text painted: its letters, colour (no alpha), strip
struct Drawn {
	std::string text;
	uint32_t rgb = 0;
	int style = 0;
	float x = 0.0f, y = 0.0f;
};

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 300.0f, y = 300.0f;
	bool held = false;
	std::vector<Drawn> drawn;
	explicit Hand(bool hidden = false) {
		std::string why;
		ui = lab::Ui::open(chalk_bench(hidden), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
	}
	void frame() {
		ui->pointer(x, y, held);
		ui->frame(1.0 / 60.0);
		const lab::DrawList &list = ui->draw();
		drawn.clear();
		for (const lab::DrawCommand &c : list.commands) {
			if (c.type == lab::DrawCommand::Text) {
				drawn.push_back(Drawn{ list.text.c_str() + c.first, c.color >> 8, static_cast<int>(c.width + 0.5f), c.x, c.y });
			}
		}
	}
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
	void go(const std::string &what) {
		float px = 0.0f, py = 0.0f, cx = 0.0f, cy = 0.0f;
		if (!ui->locate(what, px, py) && ui->locate("booknote:clock", cx, cy)) { // (Stage 779: a control in the clock's menu: the hand rests on its pill first)
			glide(cx, cy, 0.4);
			pause(0.4);
		}
		REQUIRE_MESSAGE(ui->locate(what, px, py), what << " not on the screen");
		glide(px, py, 0.4);
	}
	void click() {
		held = true;
		frame();
		held = false;
		frame();
	}
	// the chalk's sign lit, wholly shown: it stands while the hand rests on its vessel (Stage 1838)
	std::string sign() {
		go("item:flask");
		for (int k = 0; k < 900; ++k) {
			frame();
			for (const lab::Ui::SignView &s : ui->signs()) {
				if (s.vessel == "flask" && s.share >= 1.0f && s.takes && s.equation.find("CaCO3") != std::string::npos) {
					return s.name;
				}
			}
		}
		FAIL("no sign of the chalk's");
		return {};
	}
	bool any(const std::function<bool(const Drawn &)> &is) const { return std::any_of(drawn.begin(), drawn.end(), is); }
	// letters painted in just one of these colours
	template <size_t N> bool shows(const std::array<uint32_t, N> &inks) const {
		return any([&](const Drawn &d) { return std::any_of(inks.begin(), inks.end(), [&](uint32_t c) { return d.rgb == c >> 8; }); });
	}
	bool coloured() const { return shows(LEFT_INKS) || shows(RIGHT_INKS) || shows(lab::atoms::LEFT_ON_WHITE) || shows(lab::atoms::RIGHT_ON_WHITE); }
	bool strips() const { return any([](const Drawn &d) { return d.style >= 20; }); }
};

int step(uint32_t a, uint32_t b) {
	int most = 0;
	for (int s = 0; s < 24; s += 8) {
		most = std::max(most, std::abs(static_cast<int>((a >> s) & 0xffu) - static_cast<int>((b >> s) & 0xffu)));
	}
	return most;
}

// sRGB to OKLab as an eye without one of its cones sees it (Machado, Oliveira and Fernandes 2009, severity 1; 0 an eye with all)
std::array<double, 3> seen_by(uint32_t rgba, int eye) {
	static constexpr double M[4][3][3] = { { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } },
		{ { 0.152286, 1.052583, -0.204868 }, { 0.114503, 0.786281, 0.099216 }, { -0.003882, -0.048116, 1.051998 } },
		{ { 0.367322, 0.860646, -0.227968 }, { 0.280085, 0.672501, 0.047413 }, { -0.011820, 0.042940, 0.968881 } },
		{ { 1.255528, -0.076749, -0.178779 }, { -0.078411, 0.930809, 0.147602 }, { 0.004733, 0.691367, 0.303900 } } };
	double lin[3], c[3];
	for (int k = 0; k < 3; ++k) {
		const double v = ((rgba >> (24 - 8 * k)) & 0xffu) / 255.0;
		lin[k] = v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
	}
	for (int k = 0; k < 3; ++k) {
		c[k] = std::clamp(M[eye][k][0] * lin[0] + M[eye][k][1] * lin[1] + M[eye][k][2] * lin[2], 0.0, 1.0);
	}
	const double l = std::cbrt(0.4122214708 * c[0] + 0.5363325363 * c[1] + 0.0514459929 * c[2]), m = std::cbrt(0.2119034982 * c[0] + 0.6806995451 * c[1] + 0.1073969566 * c[2]),
				 s = std::cbrt(0.0883024619 * c[0] + 0.2817188376 * c[1] + 0.6299787005 * c[2]);
	return { 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s, 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s, 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s };
}

double apart(uint32_t a, uint32_t b, int eye) {
	const auto p = seen_by(a, eye), q = seen_by(b, eye);
	return std::sqrt((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2]));
}

} // namespace

TEST_CASE("atom colours: over every reaction of the tables each letter takes its own molecule's colour in one colouring and its atoms' in the other, and no run moves (Stage 1846)") {
	const nlohmann::json reactions = nlohmann::json::parse(pupil::read("data/reactions.json")).at("reactions");
	const chem::SpeciesTable &table = lab::table_of(nullptr);
	int tinted = 0, told = 0, split = 0;
	for (const nlohmann::json &r : reactions) {
		std::string equation = r.at("equation");
		if (const size_t both = equation.find("<->"); both != std::string::npos) {
			equation.replace(both, 3, "->");
		}
		CAPTURE(equation);
		const lab::atoms::Sources s = lab::atoms::sources_of(equation, table);
		const std::vector<lab::typeset::Run> plain = lab::equation_runs(equation, INK, table);
		std::vector<lab::typeset::Run> runs = plain;
		const bool is = lab::atoms::tint(runs, equation, table);
		told += s.told ? 1 : 0;
		tinted += is ? 1 : 0;
		CHECK((is == s.told || equation.find("potassium_nitrate") != std::string::npos)); // (written by its name, not its formula: no letters to colour)
		REQUIRE(runs.size() == plain.size());
		std::vector<std::pair<std::string, std::vector<uint32_t>>> first, second; // what each letter is painted, in order
		const std::vector<lab::typeset::Placed> laid = lab::typeset::lay(runs, 10.0f, 50.0f, 18.0f);
		for (size_t k = 0; k < runs.size(); ++k) {
			std::string whole;
			for (const lab::typeset::Tint &t : runs[k].tints) {
				CHECK(t.at == whole.size());
				whole += runs[k].text.substr(t.at, t.size);
			}
			CHECK((runs[k].tints.empty() || whole == runs[k].text));
			lab::typeset::Run bare = runs[k];
			bare.tints.clear();
			CHECK(bare == plain[k]);
			for (const double at : { 0.0, 1.0 }) {
				for (const lab::atoms::Piece &p : lab::atoms::pieces(runs[k], laid[k], lab::atoms::Glow{ 1.0f, at })) {
					split += p.parts > 1 && p.part == 0 ? 1 : 0;
					if (runs[k].tints.empty() || p.text.empty() || p.text[0] < 'A' || p.text[0] > 'Z') {
						continue;
					}
					auto &list = at > 0.5 ? second : first;
					if (p.part == 0) {
						list.push_back({ p.text, {} });
					}
					list.back().second.push_back(p.color);
				}
			}
		}
		if (!is) {
			continue;
		}
		std::vector<std::pair<std::string, std::vector<uint32_t>>> want_first, want_second;
		for (const bool right : { false, true }) {
			for (const lab::atoms::Letter &l : (right ? s.right : s.left).letters) {
				const size_t own_at = static_cast<size_t>(l.term);
				std::vector<uint32_t> others;
				for (const lab::atoms::Share &h : l.shares) {
					others.push_back(right ? LEFT_INKS[static_cast<size_t>(h.term)] : RIGHT_INKS[static_cast<size_t>(h.term)]);
				}
				const std::vector<uint32_t> own(others.size(), right ? RIGHT_INKS[own_at] : LEFT_INKS[own_at]);
				(right ? want_second : want_first).push_back({ l.element, own });
				(right ? want_first : want_second).push_back({ l.element, others });
			}
		}
		CHECK(first == want_first);
		CHECK(second == want_second);
	}
	CHECK(told == 188);
	CHECK(tinted == 187);
	CHECK(split > 50);
}

TEST_CASE("atom colours: a colouring stands 3 s and turns in 1 s, and AT2 holds the turn and fires on colours come at once, turned at once and past the whole (Stage 1846)") {
	using lab::atoms::Glow;
	using lab::atoms::second_at;
	CHECK(second_at(0.0) == 0.0);
	CHECK(second_at(2.99) == 0.0);
	CHECK(second_at(3.5) == doctest::Approx(0.5));
	CHECK(second_at(4.0) == doctest::Approx(1.0));
	CHECK(second_at(6.99) == doctest::Approx(1.0));
	CHECK(second_at(7.5) == doctest::Approx(0.5));
	CHECK(second_at(8.0) == doctest::Approx(0.0));
	CHECK_FALSE(lab::atoms::turning(1.0, 0.3));
	CHECK(lab::atoms::turning(2.8, 0.3));
	CHECK(lab::atoms::turning(3.5, 0.0));
	CHECK_FALSE(lab::atoms::turning(5.0, 0.3));
	CHECK(lab::atoms::turning(7.5, 0.0));
	std::vector<Glow> good;
	for (int k = 0; k < 1200; ++k) {
		good.push_back(Glow{ std::min(1.0f, static_cast<float>(k) / 9.0f), second_at(k / 60.0) });
	}
	CHECK(lab::atoms::check_AT2(good, 1.0 / 60.0) == "");
	const auto fires = [&](size_t at, Glow bad) {
		std::vector<Glow> g = good;
		g[at] = bad;
		return lab::atoms::check_AT2(g, 1.0 / 60.0).rfind("AT2", 0) == 0;
	};
	CHECK(fires(0, Glow{ 1.0f, 0.0 }));
	CHECK(fires(300, Glow{ 1.0f, 0.5 }));
	CHECK(fires(300, Glow{ 0.5f, 1.0 }));
	CHECK(fires(300, Glow{ 1.02f, 1.0 }));
	CHECK(fires(300, Glow{ 1.0f, 1.005 }));
}

TEST_CASE("atom colours: a side's colours are apart to every eye, seen on a card, and none is the goals' green or red (Stage 1846)") {
	const auto side = [](const auto &inks, size_t most, double least) {
		for (size_t a = 0; a < most; ++a) {
			for (size_t b = a + 1; b < most; ++b) {
				for (int eye = 0; eye < 4; ++eye) {
					CAPTURE(a);
					CAPTURE(b);
					CAPTURE(eye);
					CHECK(apart(inks[a], inks[b], eye) >= least);
				}
			}
		}
	};
	side(LEFT_INKS, 2, 0.15); // (most equations have two a side)
	side(LEFT_INKS, LEFT_INKS.size(), 0.09);
	side(RIGHT_INKS, 2, 0.15);
	side(RIGHT_INKS, RIGHT_INKS.size(), 0.09);
	for (const uint32_t l : LEFT_INKS) {
		for (const uint32_t r : RIGHT_INKS) {
			CHECK(apart(l, r, 0) >= 0.065);
		}
	}
	std::vector<uint32_t> all(LEFT_INKS.begin(), LEFT_INKS.end());
	all.insert(all.end(), RIGHT_INKS.begin(), RIGHT_INKS.end());
	for (const uint32_t c : all) {
		CAPTURE(c);
		CHECK(apart(c, 0x78c88cffu, 0) >= 0.09); // the goals' green
		CHECK(apart(c, 0xf05a5affu, 0) >= 0.09); // and red
		CHECK(apart(c, INK, 0) >= 0.08);
		CHECK(seen_by(c, 0)[0] - seen_by(0x383838ffu, 0)[0] >= 0.3); // light on the card
	}
}

TEST_CASE("atom colours: at a person's pace, a sign's panel opened colours its equation by itself, turns to the other colouring and back, and no letter's colour jumps (Stage 1846)") {
	Hand hand;
	const std::string name = hand.sign();
	CHECK_FALSE(hand.coloured());
	hand.go(name);
	std::map<std::string, uint32_t> before; // by its letters, strip and place
	bool first = false, second = false, back = false, strips = false;
	int worst = 0;
	for (int k = 0; k < 600; ++k) {
		hand.frame();
		const bool l = hand.shows(LEFT_INKS), r = hand.shows(RIGHT_INKS);
		CHECK_FALSE((l && r)); // (never both colourings whole)
		back = back || (second && l);
		second = second || (first && r);
		first = first || l;
		strips = strips || hand.strips();
		std::map<std::string, uint32_t> now;
		for (const Drawn &d : hand.drawn) {
			now[d.text + "#" + std::to_string(d.style) + "@" + std::to_string(std::lround(d.x)) + "," + std::to_string(std::lround(d.y))] = d.rgb;
		}
		if (first) {
			for (const auto &[key, c] : now) {
				if (const auto was = before.find(key); was != before.end()) {
					worst = std::max(worst, step(c, was->second));
				}
			}
		}
		before = std::move(now);
	}
	CHECK(first);
	CHECK(second);
	CHECK(back);
	CHECK(strips); // (the water's hydrogen or oxygen of two molecules)
	CHECK(worst <= 32); // (the focus's fade, a ninth of the way a frame, at most)
	hand.glide(300.0f, 300.0f, 0.5);
	hand.pause(0.5);
	CHECK_FALSE(hand.coloured());
}

TEST_CASE("atom colours: at a person's pace, a bench that hides what forms colours nothing in its sign's panel (Stage 1846)") {
	Hand hand(true);
	const std::string name = hand.sign();
	hand.go(name);
	bool open = false;
	for (int k = 0; k < 420; ++k) {
		hand.frame();
		open = open || !hand.ui->name_cards().empty();
		CHECK_FALSE(hand.coloured());
		CHECK_FALSE(hand.strips());
	}
	CHECK(open);
}

TEST_CASE("atom colours: at a person's pace, the log's rows and a page's are plain but the one under the pointer (Stage 1846)") {
	Hand hand;
	hand.sign();
	float px = 0.0f, py = 0.0f;
	bool white = false; // (Stage 1873: a page stands on a white card, the log does not)
	SUBCASE("the log") {
		hand.go("notebook");
		hand.click();
		hand.pause(0.4);
		hand.go("notebook:tab:reactions");
		hand.click();
		hand.pause(0.4);
		REQUIRE(hand.ui->locate("notebook:reaction:0", px, py));
	}
	SUBCASE("a page") {
		white = true;
		hand.ui->show_text(lab::typeset::markup("Some {name:calcium_carbonate} here.", lab::builtin_table()), 600.0f, 300.0f, 18.0f, 400.0f);
		hand.pause(0.1);
		hand.go("name:calcium_carbonate");
		hand.pause(0.6);
		hand.click();
		hand.pause(0.4);
		REQUIRE(hand.ui->compendium_page() == "calcium_carbonate");
		float cx = 0.0f, cy = 0.0f;
		REQUIRE(hand.ui->locate("page:calcium_carbonate", cx, cy));
		std::string row; // (rows are named by their place in the log: the chalk's, whichever it is)
		const auto found = [&] {
			for (const lab::a11y::Element &e : hand.ui->elements()) {
				if (e.name.rfind("page:reaction:", 0) == 0) {
					row = e.name;
					return true;
				}
			}
			return false;
		};
		for (int notch = 0; notch < 70 && !found(); ++notch) {
			hand.ui->zoom(cx, cy, 1.0f / 1.1f);
			hand.pause(0.15);
		}
		hand.pause(0.5);
		REQUIRE(found());
		REQUIRE(hand.ui->locate(row, px, py));
	}
	const auto &left = white ? lab::atoms::LEFT_ON_WHITE : LEFT_INKS;
	const auto &right = white ? lab::atoms::RIGHT_ON_WHITE : RIGHT_INKS;
	hand.glide(px, 1060.0f, 0.4); // (off every row)
	hand.pause(0.5);
	CHECK_FALSE(hand.coloured());
	hand.glide(px, py, 0.4);
	hand.pause(0.5);
	REQUIRE(hand.shows(left));
	std::set<long> lines; // the coloured letters' baselines: one row's
	for (const Drawn &d : hand.drawn) {
		if (std::any_of(left.begin(), left.end(), [&](uint32_t c) { return d.rgb == c >> 8; })) {
			lines.insert(std::lround(d.y));
		}
	}
	CHECK(*lines.rbegin() - *lines.begin() <= 60);
	hand.pause(3.6);
	CHECK(hand.shows(right));
	hand.glide(px, 1060.0f, 0.4);
	hand.pause(0.5);
	CHECK_FALSE(hand.coloured());
}

TEST_CASE("atom colours: on a white card each colour's twin is of its hue, read there, and as far from the others as they are; a letter goes to it from the card's own ink with no jump (Stage 1873)") {
	using lab::atoms::LEFT_ON_WHITE;
	using lab::atoms::RIGHT_ON_WHITE;
	const auto luminance = [](uint32_t c) {
		double y = 0.0;
		for (int k = 0; k < 3; ++k) {
			const double v = ((c >> (24 - 8 * k)) & 0xffu) / 255.0;
			y += std::array<double, 3>{ 0.2126, 0.7152, 0.0722 }[static_cast<size_t>(k)] * (v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4));
		}
		return y;
	};
	const auto side = [&](const auto &inks, const auto &twins) {
		for (size_t a = 0; a < twins.size(); ++a) {
			CAPTURE(a);
			CHECK(lab::atoms::on_white(inks[a]) == twins[a]);
			for (const uint32_t ground : { lab::look_b::CARD, lab::look_b::TAB_REST, lab::look_b::ROW_POINTED }) {
				CHECK((luminance(ground) + 0.05) / (luminance(twins[a]) + 0.05) >= 4.5); // (WCAG 2's least for small words)
			}
			const auto was = seen_by(inks[a], 0), is = seen_by(twins[a], 0);
			CHECK(std::fabs(std::remainder(std::atan2(was[2], was[1]) - std::atan2(is[2], is[1]), 6.283185307179586)) <= 0.05);
			CHECK(apart(twins[a], lab::look_b::INK, 0) >= 0.08);
			CHECK(apart(twins[a], lab::look_b::GOOD_INK, 0) >= 0.09);
			CHECK(apart(twins[a], lab::look_b::BAD_INK, 0) >= 0.09);
			for (size_t b = a + 1; b < twins.size(); ++b) {
				for (int eye = 0; eye < 4; ++eye) {
					CHECK(apart(twins[a], twins[b], eye) >= (b < 2 ? 0.15 : 0.09));
				}
			}
		}
	};
	side(LEFT_INKS, LEFT_ON_WHITE);
	side(RIGHT_INKS, RIGHT_ON_WHITE);
	for (const uint32_t l : LEFT_ON_WHITE) {
		for (const uint32_t r : RIGHT_ON_WHITE) {
			CHECK(apart(l, r, 0) >= 0.065);
		}
	}
	lab::typeset::Run run;
	run.text = "O";
	run.color = INK;
	run.tints.push_back(lab::typeset::Tint{ 0, 1, { LEFT_INKS[0] }, { RIGHT_INKS[1] } });
	uint32_t before = lab::look_b::INK;
	for (int k = 1; k <= 200; ++k) { // (the colours come, then turn)
		const lab::atoms::Glow glow{ std::min(1.0f, static_cast<float>(k) / 100.0f), std::max(0.0, (k - 100) / 100.0), true };
		const auto drawn = lab::atoms::pieces(run, lab::typeset::Placed{}, glow);
		REQUIRE(drawn.size() == 1);
		for (int shift = 8; shift < 32; shift += 8) {
			CHECK(std::abs(static_cast<int>((drawn[0].color >> shift) & 0xffu) - static_cast<int>((before >> shift) & 0xffu)) <= 4);
		}
		before = drawn[0].color;
	}
	CHECK(before == RIGHT_ON_WHITE[1]);
}
