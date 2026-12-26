// Stage 1531: a sign tells one true reaction (GAME_SPEC §13.24, §18 RS3; docs/TDD_1531_TRUTHFUL_SIGNS.md). Stage 1165's signs
// wrote false equations: a salt dissolving with a trace of the air's carbonic acid paired in ("NaCl(s) + HHCO3(aq) ->
// NaHCO3(aq) + HCl(aq)"), two or three changes summed with the moment's ratios as coefficients ("73 CO2(g) + ... 86
// HCO3-"), spectators borrowed to write a formula. Played on the benches of the puzzles that were reported, then over
// every puzzle's first lab seconds.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

namespace {

std::unique_ptr<lab::Lab> puzzle(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/" + bench + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, bench << ": " << why);
	l->set_checking(false);
	return l;
}

void wait(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.command("{\"do\": \"wait\", \"seconds\": " + std::to_string(seconds) + "}", why), why);
}

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE_MESSAGE(at != v.items.end(), id);
	return *at;
}

std::string said(const lab::ItemView &v) {
	std::string out;
	for (const lab::ReactionSign &s : v.reactions) {
		out += "\n  " + s.equation + (s.running ? " (running)" : "");
	}
	return out;
}

// the largest coefficient of a sign's equation (1 where none)
double largest_coefficient(const lab::ReactionSign &s) {
	double most = 1.0;
	std::string text = s.equation;
	for (size_t at = 0; at < text.size(); ++at) {
		if ((at == 0 || text[at - 1] == ' ') && text[at] >= '0' && text[at] <= '9') {
			most = std::max(most, std::atof(text.c_str() + at));
		}
	}
	return most;
}

// the first lab seconds of a bench, at which the signs of every vessel are read: what is false, and the worst coefficient
struct Reading {
	double worst = 1.0;
	std::string wrong;
};

Reading read_first_seconds(const std::string &id, const std::string &bench_text) {
	Reading out;
	std::string why;
	auto l = lab::Lab::open(bench_text, why);
	REQUIRE_MESSAGE(l != nullptr, id << ": " << why);
	l->set_checking(false);
	const bool hydrochloric = has(bench_text, "hydrochloric") || has(bench_text, "hydrogen_chloride") || has(bench_text, "chlorine");
	const bool nitric = has(bench_text, "nitric") || has(bench_text, "nitrogen_dioxide");
	double at = 0.0;
	for (const double t : { 0.5, 2.0, 6.0 }) {
		wait(*l, t - at);
		at = t;
		const lab::LabView view = l->view();
		for (const lab::ItemView &v : view.items) {
			const std::string rs1 = lab::check_RS1(v), rs3 = lab::check_RS3(v);
			if (!rs1.empty() || !rs3.empty()) {
				out.wrong += "\n" + id + " at " + std::to_string(t) + " s: " + rs1 + rs3 + said(v);
			}
			for (const lab::ReactionSign &s : v.reactions) {
				out.worst = std::max(out.worst, largest_coefficient(s));
				const std::string right = s.equation.substr(s.equation.find(" -> ") == std::string::npos ? 0 : s.equation.find(" -> "));
				if ((has(right, "HCl(aq)") && !hydrochloric) || (has(right, "HNO3(aq)") && !nitric) || has(right, "H2CO3(aq)")) {
					out.wrong += "\n" + id + " at " + std::to_string(t) + " s: an acid made where the bench has no source: " + s.equation;
				}
			}
		}
	}
	return out;
}

} // namespace

TEST_CASE("sign truth: puzzle 22's salt and saltpetre dissolving are their own signs, a solid going to its ions (Stage 1531)") {
	auto l = puzzle("one_burner");
	wait(*l, 1.0);
	const lab::LabView view = l->view();
	for (const auto &[cup, solid, one, other] : std::vector<std::tuple<std::string, std::string, std::string, std::string>>{
				 { "salt", "NaCl(s)", "Na+(aq)", "Cl-(aq)" }, { "saltpetre", "KNO3(s)", "K+(aq)", "NO3-(aq)" } }) {
		const lab::ItemView &v = item(view, cup);
		MESSAGE(cup << ":" << said(v));
		CHECK(std::any_of(v.reactions.begin(), v.reactions.end(), [&](const lab::ReactionSign &s) {
			return s.equation.rfind(solid + " -> ", 0) == 0 && has(s.equation, one) && has(s.equation, other) && std::count(s.equation.begin(), s.equation.end(), '>') == 1;
		}));
		for (const lab::ReactionSign &s : v.reactions) {
			CHECK_FALSE(has(s.equation, "HHCO3"));
			CHECK_FALSE(has(s.equation, "HCO3"));
			CHECK_FALSE(has(s.equation, "HCl"));
			CHECK_FALSE(has(s.equation, "HNO3"));
		}
		CHECK(lab::check_RS1(v).empty());
		CHECK(lab::check_RS3(v).empty());
	}
}

TEST_CASE("sign truth: puzzles 4, 34 and 27 tell no sum, no spectator and no coefficient over twelve (Stage 1531)") {
	for (const char *bench : { "no_room", "count_the_acid", "hold_salt" }) {
		const Reading r = read_first_seconds(bench, pupil::read(std::string("data/puzzles/") + bench + ".json"));
		CHECK_MESSAGE(r.wrong.empty(), r.wrong);
		CHECK(r.worst <= lab::ReactionSign::MOST_COEFFICIENT);
	}
}

TEST_CASE("sign truth: a carbonic acid is never written with a doubled hydrogen, and a sign under a fiftieth of its vessel's largest is not told (Stage 1531)") {
	// plain salt water: the air's carbon dioxide going in is a few nanomoles a second, under any instrument
	auto l = puzzle("hold_salt");
	wait(*l, 3.0);
	const lab::LabView view = l->view();
	const lab::ItemView &cup = item(view, "cup_1");
	MESSAGE("cup_1:" << said(cup));
	for (const lab::ReactionSign &s : cup.reactions) {
		CHECK_FALSE(has(s.equation, "HHCO3"));
		CHECK_FALSE(has(s.equation, "HCl"));
		CHECK_FALSE(has(s.equation, "NaHCO3"));
	}
	CHECK(lab::check_RS1(cup).empty());
}

TEST_CASE("sign truth: RS3, a sign tells one reaction, fires on a corrupted trace (Stage 1531)") {
	lab::ItemView v;
	v.id = "flask";
	lab::ReactionSign good;
	good.equation = "CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)";
	good.ionic = "CaCO3(s) + 2 H+(aq) -> CO2(g) + Ca2+(aq) + H2O(l)";
	v.reactions.push_back(good);
	CHECK(lab::check_RS3(v).empty());
	lab::ItemView spectator = v; // a spectator on both sides
	spectator.reactions[0].equation = "NaCl(s) + CO2(g) -> NaCl(aq) + CO2(g)";
	CHECK(lab::check_RS3(spectator).rfind("RS3", 0) == 0);
	lab::ItemView sum = v; // the moment's ratios as coefficients
	sum.reactions[0].equation = "73 CO2(g) + 3 CO3 2-(aq) -> 86 HCO3-(aq)";
	CHECK(lab::check_RS3(sum).rfind("RS3", 0) == 0);
	lab::ItemView doubled = v;
	doubled.reactions[0].equation = "NaCl(s) + HHCO3(aq) -> NaHCO3(aq) + HCl(aq)";
	CHECK(lab::check_RS3(doubled).rfind("RS3", 0) == 0);
}

TEST_CASE("sign truth: every puzzle's first lab seconds tell signs that are one reaction each, none over twelve (Stage 1531)") {
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int checked = 0;
	double worst = 1.0;
	std::string wrong;
	for (const nlohmann::json &e : catalogue["experiments"]) {
		if (!e.contains("bench") || !e["bench"].is_string()) {
			continue;
		}
		const Reading r = read_first_seconds(e["id"].get<std::string>(), pupil::read("data/" + e["bench"].get<std::string>()));
		worst = std::max(worst, r.worst);
		wrong += r.wrong;
		++checked;
	}
	MESSAGE(checked << " puzzles' first seconds read; the worst coefficient " << worst);
	CHECK(checked >= 60);
	CHECK_MESSAGE(wrong.empty(), wrong);
	CHECK(worst <= lab::ReactionSign::MOST_COEFFICIENT);
}
