// Stage 1944 (GAME_SPEC §13.33; the user, 2027-01-02: "The periodic table should have colors or other common periodic table indicators
// which help understand its structure"): families, groups' names, what a column or a period tells, and the tints' rule.
#include "lab/name_cards.hpp"
#include "lab/periodic_table.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <string>
#include <vector>

namespace {

using namespace lab::ptable;

std::vector<Slot> found(const std::set<std::string> &symbols) {
	std::vector<Slot> out(SLOTS);
	for (int z = 1; z <= SLOTS; ++z) {
		out[static_cast<size_t>(z - 1)].z = z;
	}
	for (const lab::ElementFacts &e : lab::element_facts()) {
		if (symbols.count(e.symbol) != 0) {
			Slot &s = out[static_cast<size_t>(e.z - 1)];
			s.element = &e;
			s.open = true;
		}
	}
	return out;
}

double linear(double v) {
	return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
}
double channel(uint32_t rgba, int k) {
	return linear(((rgba >> (24 - 8 * k)) & 0xffu) / 255.0);
}
// OKLab as an eye without one of its cones sees it (Stage 1846's measure: Machado, Oliveira and Fernandes 2009; 0 an eye with all)
std::array<double, 3> seen_by(uint32_t rgba, int eye) {
	static constexpr double M[4][3][3] = { { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } },
		{ { 0.152286, 1.052583, -0.204868 }, { 0.114503, 0.786281, 0.099216 }, { -0.003882, -0.048116, 1.051998 } },
		{ { 0.367322, 0.860646, -0.227968 }, { 0.280085, 0.672501, 0.047413 }, { -0.011820, 0.042940, 0.968881 } },
		{ { 1.255528, -0.076749, -0.178779 }, { -0.078411, 0.930809, 0.147602 }, { 0.004733, 0.691367, 0.303900 } } };
	double c[3];
	for (int k = 0; k < 3; ++k) {
		c[k] = std::clamp(M[eye][k][0] * channel(rgba, 0) + M[eye][k][1] * channel(rgba, 1) + M[eye][k][2] * channel(rgba, 2), 0.0, 1.0);
	}
	const double l = std::cbrt(0.4122214708 * c[0] + 0.5363325363 * c[1] + 0.0514459929 * c[2]), m = std::cbrt(0.2119034982 * c[0] + 0.6806995451 * c[1] + 0.1073969566 * c[2]),
				 s = std::cbrt(0.0883024619 * c[0] + 0.2817188376 * c[1] + 0.6299787005 * c[2]);
	return { 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s, 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s, 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s };
}
double apart(uint32_t a, uint32_t b, int eye) {
	const auto p = seen_by(a, eye), q = seen_by(b, eye);
	return std::hypot(p[0] - q[0], p[1] - q[1], p[2] - q[2]);
}
double luminance(uint32_t c) {
	return 0.2126 * channel(c, 0) + 0.7152 * channel(c, 1) + 0.0722 * channel(c, 2);
}

// the families that touch: side by side or one over the other in the table, the rows below with all that stands over them
std::set<std::pair<int, int>> touching() {
	std::set<std::pair<int, int>> out;
	std::array<std::array<int, COLUMNS + 2>, ROWS + 1> at{};
	for (int z = 1; z <= SLOTS; ++z) {
		const Place p = place_of(z);
		at[static_cast<size_t>(p.row)][static_cast<size_t>(p.column)] = static_cast<int>(family_of(p));
	}
	const auto pair = [&](int a, int b) {
		if (a > 0 && b > 0 && a != b) {
			out.insert({ std::min(a, b), std::max(a, b) });
		}
	};
	for (size_t r = 0; r < ROWS; ++r) {
		for (size_t c = 1; c <= COLUMNS; ++c) {
			pair(at[r][c], at[r][c + 1]);
			pair(at[r][c], at[r + 1][c]);
		}
	}
	pair(static_cast<int>(Family::AlkalineEarth), static_cast<int>(Family::Transition)); // (group 3's place in periods 6 and 7 is numbers)
	return out;
}

// the tints' rule (§13.33): "" where it holds
std::string broken(const std::array<uint32_t, FAMILIES> &tints, uint32_t ink) {
	const std::set<std::pair<int, int>> near = touching();
	for (int a = 1; a < FAMILIES; ++a) {
		const uint32_t ta = tints[static_cast<size_t>(a)];
		const double x = luminance(ta), y = luminance(ink);
		if ((std::max(x, y) + 0.05) / (std::min(x, y) + 0.05) < 4.5) {
			return "words on " + std::to_string(a);
		}
		if (apart(ta, 0xffffffffu, 0) < 0.045) {
			return std::to_string(a) + " from white";
		}
		for (int b = a + 1; b < FAMILIES; ++b) {
			for (int eye = 0; eye < 4; ++eye) {
				if (apart(ta, tints[static_cast<size_t>(b)], eye) < (near.count({ a, b }) != 0 ? 0.09 : 0.045)) {
					return std::to_string(a) + " from " + std::to_string(b) + ", eye " + std::to_string(eye);
				}
			}
		}
	}
	return {};
}

bool tells(const Told &t, const std::string &words) {
	return std::any_of(t.lines.begin(), t.lines.end(), [&](const std::string &l) { return l.find(words) != std::string::npos; });
}

} // namespace

TEST_CASE("periodic structure: each place has its family, hydrogen none (Stage 1944)") {
	const auto of = [](int z) { return family_of(place_of(z)); };
	CHECK(of(1) == Family::None);
	CHECK(of(3) == Family::Alkali);
	CHECK(of(56) == Family::AlkalineEarth);
	CHECK(of(21) == Family::Transition);
	CHECK(of(30) == Family::Transition);
	CHECK(of(6) == Family::Boron);
	CHECK(of(7) == Family::Pnictogen);
	CHECK(of(16) == Family::Chalcogen);
	CHECK(of(53) == Family::Halogen);
	CHECK(of(2) == Family::Noble);
	CHECK(of(57) == Family::Inner);
	CHECK(of(103) == Family::Inner);
}

TEST_CASE("periodic structure: families that touch are 0.09 apart to four kinds of eye, others 0.045, words on each 4.5 to 1; the rule fires on the first drawing's tints (Stage 1944)") {
	std::array<uint32_t, FAMILIES> tints{};
	std::copy(std::begin(TINTS), std::end(TINTS), tints.begin());
	CHECK(touching().size() == 12);
	CHECK(broken(tints, 0x15181cffu) == "");
	CHECK_FALSE(broken({ 0xffffffffu, 0xffd0c2ffu, 0xffe3a8ffu, 0xd5e6f5ffu, 0xe6e9ecffu, 0xd9efc9ffu, 0xfff3a0ffu, 0xc5efe9ffu, 0xe3d6f5ffu, 0xf6d5e6ffu }, 0x15181cffu).empty());
	CHECK_FALSE(broken(tints, 0xffffffffu).empty());
}

TEST_CASE("periodic structure: a group is named as IUPAC has it, after its first element once that is found, and by its number before (Stage 1944)") {
	CHECK(group_name(17, found({})) == "halogens");
	CHECK(group_name(14, found({})) == "group 14");
	CHECK(group_name(14, found({ "Pb" })) == "group 14");
	CHECK(group_name(14, found({ "C" })) == "carbon group");
}

TEST_CASE("periodic structure: a column and a period tell of what is found alone: its ions, how many are hidden, and never a hidden element (Stage 1944)") {
	const Charges charges{ { "Na", { 1 } }, { "K", { 1 } }, { "Cu", { 2 } }, { "Ag", { 1 } }, { "Cs", { 1 } } };
	const Told alkali = column_told(1, found({ "H", "Na", "K" }), charges);
	CHECK(alkali.title == "Group 1: alkali metals");
	CHECK(tells(alkali, "hydrogen, sodium and potassium"));
	CHECK(tells(alkali, "sodium and potassium are both ions of charge 1+"));
	CHECK(tells(alkali, "Still hidden: 4"));
	CHECK(tells(alkali, "hydrogen, is over them, but is no alkali metal"));
	CHECK(tells(column_told(11, found({ "Cu", "Ag" }), charges), "copper 2+ and silver 1+"));
	CHECK(tells(column_told(12, found({}), charges), "not always counted"));
	CHECK(tells(period_told(4, found({ "Fe" })), "18 elements, atomic numbers 19 to 36"));
	CHECK(tells(period_told(6, found({})), "32 elements, atomic numbers 55 to 86"));
	// with one element hidden at a time, nothing of it is told by any column or period
	std::set<std::string> all;
	for (const lab::ElementFacts &e : lab::element_facts()) {
		all.insert(e.symbol);
	}
	for (const lab::ElementFacts &e : lab::element_facts()) {
		std::set<std::string> rest = all;
		rest.erase(e.symbol);
		const std::vector<Slot> slots = found(rest);
		std::vector<std::pair<int, std::string>> shown;
		const auto take = [&](const Told &t) {
			std::string words = t.title;
			for (const std::string &l : t.lines) {
				words += "; " + l;
			}
			shown.emplace_back(e.z, words);
		};
		for (int c = 1; c <= COLUMNS; ++c) {
			take(column_told(c, slots, charges));
		}
		for (int p = 1; p <= 7; ++p) {
			take(period_told(p, slots));
		}
		CHECK_MESSAGE(check_PT1(slots, shown) == "", e.symbol);
	}
}

TEST_CASE("periodic structure: a tile's fill stands for its weight on a scale that does not move with what is found (Stage 1944)") {
	CHECK(weight_share(*lab::element_of("Pb")) == doctest::Approx(207.2 / 300.0));
	CHECK(weight_share(*lab::element_of("Co")) > weight_share(*lab::element_of("Ni"))); // (heavier, though it comes first)
}
