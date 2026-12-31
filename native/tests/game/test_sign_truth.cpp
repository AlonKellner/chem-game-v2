// Stage 1531: a sign tells one true reaction (GAME_SPEC §13.24, §18 RS3; docs/TDD_1531_TRUTHFUL_SIGNS.md). Stage 1165's signs
// wrote false equations: a salt dissolving with a trace of the air's carbonic acid paired in ("NaCl(s) + HHCO3(aq) ->
// NaHCO3(aq) + HCl(aq)"), two or three changes summed with the moment's ratios as coefficients ("73 CO2(g) + ... 86
// HCO3-"), spectators borrowed to write a formula. Played on the benches of the puzzles that were reported, then over
// every puzzle's first lab seconds.
#include "lab/instruments.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <map>
#include <new>
#include <numeric>
#include <memory>
#include <set>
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
		out += "\n  " + s.equation + (s.running ? " (running)" : "") + "   [" + s.ionic + "]";
		for (const std::string &r : s.reactions) out += " " + r;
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

Reading read_first_seconds(const std::string &id, const std::string &bench_text, const std::vector<double> &times = { 0.5, 2.0, 6.0 }) {
	Reading out;
	std::string why;
	auto l = lab::Lab::open(bench_text, why);
	REQUIRE_MESSAGE(l != nullptr, id << ": " << why);
	l->set_checking(false);
	const bool hydrochloric = has(bench_text, "hydrochloric") || has(bench_text, "hydrogen_chloride") || has(bench_text, "chlorine");
	const bool nitric = has(bench_text, "nitric") || has(bench_text, "nitrogen_dioxide");
	double at = 0.0;
	for (const double t : times) {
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
					out.wrong += "\n" + id + " at " + std::to_string(t) + " s: an acid made where the bench has no source: " + s.equation + " [" + s.ionic + "]";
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

namespace {

// a flask of water and an acid, 6 g of chalk tipped in as the bench is set out (the bench Stage 1165 and 1531 read)
std::unique_ptr<lab::Lab> chalk_in(const std::string &acid, const std::string &mol, const std::string &grams) {
	const std::string text = R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
			"contents": {"water": {"g": 100}, ")" + acid + R"(": {"mol": )" + mol + R"(}}},
		{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9,
			"contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}],
		"setup": [{"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": )" + grams + "}]}";
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	return l;
}

} // namespace

TEST_CASE("sign truth: chalk in hydrochloric and in acetic acid tells one true reaction per sign at 0.5, 2, 6, 8 and 20 s (Stage 1541)") {
	// before the stage: "2 HCO3-(aq) + H+(aq) -> 2 CO2(aq) + H2O(l) + OH-(aq)", "3 CH3COOH(aq) + OH-(aq) -> 3 CH3COO-(aq) + H2O(l) + 2 H+(aq)",
	// "3 CaCO3(s) + 4 H+(aq) -> 3 CO2(g) + 3 Ca2+(aq) + H2O(l) + 2 OH-(aq)": (a scan of 24 such benches at six times: 107 of 144 readings failed)
	std::string wrong;
	int read = 0;
	for (const char *acid : { "hydrochloric_acid_aq", "acetic_acid_aq" }) {
		for (const char *mol : { "0.005", "0.02", "0.1" }) {
			for (const char *grams : { "1", "6", "18" }) {
				auto l = chalk_in(acid, mol, grams);
				double at = 0.0;
				for (const double t : { 0.5, 2.0, 6.0, 8.0, 20.0 }) {
					wait(*l, t - at);
					at = t;
					const lab::LabView view = l->view();
					const lab::ItemView &flask = item(view, "flask");
					++read;
					for (const std::string &r : { lab::check_RS1(flask), lab::check_RS3(flask) }) {
						if (!r.empty()) {
							wrong += "\n" + std::string(acid) + " " + mol + " mol, " + grams + " g at " + std::to_string(t) + " s: " + r + said(flask);
						}
					}
				}
			}
		}
	}
	CHECK(read == 90);
	CHECK_MESSAGE(wrong.empty(), wrong);
}

TEST_CASE("sign truth: chalk in acetic acid is CaCO3(s) taking H+, the acid giving H+ its own sign, no OH- in either (Stage 1541)") {
	auto l = chalk_in("acetic_acid_aq", "0.1", "6");
	wait(*l, 0.5);
	const lab::LabView view = l->view();
	const lab::ItemView &flask = item(view, "flask");
	MESSAGE(said(flask));
	bool chalk = false, acid = false;
	for (const lab::ReactionSign &s : flask.reactions) {
		CHECK_FALSE(has(s.ionic, "OH-"));
		const std::string left = s.ionic.substr(0, s.ionic.find(" -> "));
		chalk = chalk || (has(left, "CaCO3(s)") && has(left, "H+(aq)") && has(s.ionic, "Ca2+(aq)"));
		acid = acid || s.ionic.rfind("CH3COOH(aq) -> ", 0) == 0;
	}
	CHECK(chalk);
	CHECK(acid);
}

TEST_CASE("sign truth: RS3's water-ions and two-phase clauses fire on a corrupted trace (Stage 1541)") {
	lab::ItemView v;
	v.id = "flask";
	lab::ReactionSign good;
	good.equation = good.ionic = "CaCO3(s) + 2 H+(aq) -> CO2(g) + Ca2+(aq) + H2O(l)";
	v.reactions.push_back(good);
	CHECK(lab::check_RS3(v).empty());
	lab::ItemView ions = v; // H+ consumed and OH- formed: an acid's and a base's processes joined
	ions.reactions[0].equation = ions.reactions[0].ionic = "3 CaCO3(s) + 4 H+(aq) -> 3 CO2(g) + 3 Ca2+(aq) + H2O(l) + 2 OH-(aq)";
	CHECK(lab::check_RS3(ions).find("opposite sides") != std::string::npos);
	lab::ItemView reverse = v; // H+ formed and OH- consumed
	reverse.reactions[0].equation = reverse.reactions[0].ionic = "3 CH3COOH(aq) + OH-(aq) -> 3 CH3COO-(aq) + H2O(l) + 2 H+(aq)";
	CHECK(lab::check_RS3(reverse).find("opposite sides") != std::string::npos);
	lab::ItemView phases = v; // a species used up in one phase and made in another: a phase change joined to a reaction
	phases.reactions[0].equation = phases.reactions[0].ionic = "2 HCO3-(aq) + 11 CO2(aq) + Ca2+(aq) -> 12 CO2(g) + CaCO3(s) + H2O(l)";
	CHECK(lab::check_RS3(phases).find("two phases") != std::string::npos);
	lab::ItemView change = v; // the phase change alone is a sign
	change.reactions[0].equation = change.reactions[0].ionic = "CO2(aq) -> CO2(g)";
	CHECK(lab::check_RS3(change).empty());
	lab::ItemView water = v; // water's ions meeting, alone, is a sign
	water.reactions[0].equation = water.reactions[0].ionic = "H+(aq) + OH-(aq) -> H2O(l)";
	CHECK(lab::check_RS3(water).empty());
}

TEST_CASE("sign truth: every puzzle's signs hold at 0.5, 2, 6, 8 and 20 lab seconds (Stage 1541)") {
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int checked = 0;
	std::string wrong;
	for (const nlohmann::json &e : catalogue["experiments"]) {
		if (!e.contains("bench") || !e["bench"].is_string()) {
			continue;
		}
		const Reading r = read_first_seconds(e["id"].get<std::string>(), pupil::read("data/" + e["bench"].get<std::string>()), { 0.5, 2.0, 6.0, 8.0, 20.0 });
		CHECK(r.worst <= lab::ReactionSign::MOST_COEFFICIENT);
		wrong += r.wrong;
		++checked;
	}
	CHECK(checked >= 60);
	CHECK_MESSAGE(wrong.empty(), wrong);
}

// ---- Stage 1542: the signs along the steps (GAME_SPEC §13.24, §18 RS3; docs/TDD_1542_SIGNS_ALONG_THE_STEPS.md) ----

namespace {

// a sign's coefficients, in both texts: each a whole number (no "0.358 HCO3-(aq)")
bool all_whole(const lab::ReactionSign &s) {
	for (const std::string &text : { s.equation, s.ionic }) {
		for (size_t at = 0; at < text.size(); ++at) {
			if ((at == 0 || text[at - 1] == ' ') && text[at] >= '0' && text[at] <= '9') {
				const size_t end = text.find(' ', at);
				if (text.substr(at, end - at).find('.') != std::string::npos) {
					return false;
				}
			}
		}
	}
	return true;
}

// what a vessel's signs get wrong at this moment: RS1, RS3 (its clauses), and a non-whole coefficient
std::string wrong_at(const lab::ItemView &v, const std::string &what) {
	std::string out;
	for (const std::string &r : { lab::check_RS1(v), lab::check_RS3(v) }) {
		out += r.empty() ? std::string() : "\n" + what + ": " + r + said(v);
	}
	for (const lab::ReactionSign &s : v.reactions) {
		out += all_whole(s) ? std::string() : "\n" + what + ": a coefficient not whole: " + s.equation + " [" + s.ionic + "]" + said(v);
	}
	return out;
}

} // namespace

TEST_CASE("sign truth: puzzle 4's acid poured onto the chalk under its water tells chalk and acid as one reaction, the bicarbonate's apart, every coefficient whole (Stage 1542)") {
	// before the stage (main 321491292e) at 0.5 s here, 3 s by the slider: "0.644 HCO3-(aq) + 5.68 CaCO3(s) + 12 H+(aq) -> 6.32 CO2(g) ..." / "0.358 HCO3-(aq) + 5.82 CaCO3(s) + 12 H+(aq) -> 6.18 CO2(g) + 5.82 Ca2+(aq) + 6.18 H2O(l)"
	auto l = puzzle("no_room");
	std::string why;
	REQUIRE_MESSAGE(l->command(R"({"do": "pour", "from": "acid", "to": "cup_a", "all": true})", why), why);
	std::string wrong;
	bool chalk = false;
	double at = 0.0;
	for (const double t : { 0.5, 3.0, 13.0 }) {
		wait(*l, t - at);
		at = t;
		const lab::LabView view = l->view();
		const lab::ItemView &cup = item(view, "cup_a");
		MESSAGE("cup_a at " << t << " s:" << said(cup));
		wrong += wrong_at(cup, "cup_a at " + std::to_string(t) + " s");
		for (const lab::ReactionSign &s : cup.reactions) {
			chalk = chalk || (s.ionic.rfind("CaCO3(s) + 2 H+(aq) -> ", 0) == 0 && !has(s.ionic, "HCO3-"));
			CHECK_FALSE((has(s.ionic, "CaCO3") && has(s.ionic, "HCO3-")));
		}
	}
	CHECK_MESSAGE(wrong.empty(), wrong);
	CHECK(chalk);
}

TEST_CASE("sign truth: a formula unit names a reagent only where the vessel holds it: no Ca(OH)2 over chalk under water (Stage 1542)") {
	// before the stage: puzzles 4 and 34 opened with "2 H2CO3(aq) + Ca(OH)2(aq) -> 2 H2O(l) + Ca(HCO3)2(aq)", no calcium hydroxide put there
	for (const char *bench : { "no_room", "count_the_acid" }) {
		auto l = puzzle(bench);
		std::string spelled; // what every vessel holds, by formula
		double at = 0.0;
		for (const double t : { 0.5, 2.0, 6.0 }) {
			wait(*l, t - at);
			at = t;
			const lab::LabView view = l->view();
			for (const lab::ItemView &v : view.items) {
				if (v.reactions.empty()) {
					continue;
				}
				MESSAGE(std::string(bench) << " " << v.id << " at " << t << " s:" << said(v));
				std::set<std::string> held;
				for (const lab::SubstanceView &c : v.contents) {
					if (c.mol > 0.0 || c.g > 0.0) {
						held.insert(c.formula);
					}
				}
				for (const lab::ReactionSign &s : v.reactions) {
					const auto sides = std::vector<std::string>{ s.equation.substr(0, s.equation.find(" -> ")) };
					for (const std::string reagent : { "Ca(OH)2(aq)", "H2CO3(aq)", "HHCO3(aq)" }) {
						CHECK_MESSAGE(!has(sides[0], reagent), bench << " " << v.id << " at " << std::to_string(t) << " s takes up " << reagent << " the vessel does not hold: " << s.equation);
					}
				}
			}
		}
	}
}

TEST_CASE("sign truth: RS3's whole-coefficient clause fires on a decimal coefficient (Stage 1542)") {
	lab::ItemView v;
	v.id = "flask";
	lab::ReactionSign good;
	good.equation = good.ionic = "CaCO3(s) + 2 H+(aq) -> CO2(g) + Ca2+(aq) + H2O(l)";
	v.reactions.push_back(good);
	CHECK(lab::check_RS3(v).empty());
	lab::ItemView sum = v;
	sum.reactions[0].equation = sum.reactions[0].ionic = "0.358 HCO3-(aq) + 5.82 CaCO3(s) + 12 H+(aq) -> 6.18 CO2(g) + 5.82 Ca2+(aq) + 6.18 H2O(l)";
	CHECK(lab::check_RS3(sum).find("not whole") != std::string::npos);
}

namespace {

// the solutions of puzzle_solutions.json, every `of`-th from `part` (the sorted ids: ten cases, each inside lab_tests' budget)
void sweep_solutions(size_t part, size_t of) {
	const nlohmann::json solutions = nlohmann::json::parse(pupil::read("native/tests/data/puzzle_solutions.json"));
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	std::map<std::string, std::string> bench_of;
	for (const nlohmann::json &e : catalogue["experiments"]) {
		if (e.contains("bench") && e["bench"].is_string()) {
			bench_of[e["id"].get<std::string>()] = e["bench"].get<std::string>();
		}
	}
	int puzzles = 0, steps_read = 0, readings = 0, refused = 0;
	std::string wrong;
	size_t index = 0;
	for (const auto &[id, given] : solutions.at("solutions").items()) {
		if (index++ % of != part) {
			continue;
		}
		if (!bench_of.count(id)) {
			continue;
		}
		std::map<std::string, nlohmann::json> ways;
		if (given.is_object()) {
			for (const auto &[name, steps] : given.at("ways").items()) {
				ways[name] = steps;
			}
		} else {
			ways[""] = given;
		}
		for (const auto &[way, steps] : ways) {
			std::string why;
			auto l = lab::Lab::open(pupil::read("data/" + bench_of[id]), why);
			REQUIRE_MESSAGE(l != nullptr, id << ": " << why);
			l->set_checking(false);
			++puzzles;
			const auto read = [&](const std::string &when) {
				const lab::LabView view = l->view();
				for (const lab::ItemView &v : view.items) {
					wrong += wrong_at(v, id + " " + way + " " + v.id + " " + when);
					++readings;
				}
			};
			size_t n = 0;
			for (nlohmann::json step : steps) {
				++n;
				if (step.contains("weigh") || step.contains("expect")) {
					continue;
				}
				step.erase("optional");
				const bool waiting = step.value("do", "") == "wait";
				const double seconds = waiting ? step.value("seconds", 0.0) : 0.0;
				if (!waiting && !l->command(step.dump(), why)) {
					++refused; // (a step the capped waits left refused, a solid not yet tipped: no sign is read there)
					continue;
				}
				// (a wait is played to 10 s at most; each step is read at one of 0.5, 2, 6 and 10 s after it, in turn, the first
				// of a solution at all five, to 20 s: the lab_tests' budget)
				const double cap = waiting ? std::min(seconds, 10.0) : (n == 1 ? 20.0 : 10.0);
				double at = 0.0;
				const std::vector<double> times = n == 1 ? std::vector<double>{ 0.5, 2.0, 6.0, 10.0, 20.0 } : std::vector<double>{ std::vector<double>{ 0.5, 2.0, 6.0, 10.0 }[n % 4] };
				for (const double t : times) {
					if (t > cap) {
						break;
					}
					wait(*l, t - at);
					at = t;
					read("step " + std::to_string(n) + " +" + std::to_string(t) + " s");
				}
				if (waiting && cap > at) {
					wait(*l, cap - at);
				}
				++steps_read;
			}
		}
	}
	MESSAGE(puzzles << " solutions, " << steps_read << " steps, " << readings << " vessel readings, " << refused << " steps refused");
	CHECK(puzzles >= 60 / static_cast<int>(of) - 1);
	CHECK_MESSAGE(wrong.empty(), wrong);
}

} // namespace

TEST_CASE("sign truth: every puzzle's signs hold after each step of its solution, at 0.5, 2, 6, 10 and 20 s, part 1 of 10 (Stage 1542)") {
	sweep_solutions(0, 10);
}

TEST_CASE("sign truth: every puzzle's signs hold after each step of its solution, at 0.5, 2, 6, 10 and 20 s, part 2 of 10 (Stage 1542)") {
	sweep_solutions(1, 10);
}

TEST_CASE("sign truth: every puzzle's signs hold after each step of its solution, at 0.5, 2, 6, 10 and 20 s, part 3 of 10 (Stage 1542)") {
	sweep_solutions(2, 10);
}

TEST_CASE("sign truth: every puzzle's signs hold after each step of its solution, at 0.5, 2, 6, 10 and 20 s, part 4 of 10 (Stage 1542)") {
	sweep_solutions(3, 10);
}

TEST_CASE("sign truth: every puzzle's signs hold after each step of its solution, at 0.5, 2, 6, 10 and 20 s, part 5 of 10 (Stage 1542)") {
	sweep_solutions(4, 10);
}

TEST_CASE("sign truth: every puzzle's signs hold after each step of its solution, at 0.5, 2, 6, 10 and 20 s, part 6 of 10 (Stage 1542)") {
	sweep_solutions(5, 10);
}

TEST_CASE("sign truth: every puzzle's signs hold after each step of its solution, at 0.5, 2, 6, 10 and 20 s, part 7 of 10 (Stage 1542)") {
	sweep_solutions(6, 10);
}

TEST_CASE("sign truth: every puzzle's signs hold after each step of its solution, at 0.5, 2, 6, 10 and 20 s, part 8 of 10 (Stage 1542)") {
	sweep_solutions(7, 10);
}

TEST_CASE("sign truth: every puzzle's signs hold after each step of its solution, at 0.5, 2, 6, 10 and 20 s, part 9 of 10 (Stage 1542)") {
	sweep_solutions(8, 10);
}

TEST_CASE("sign truth: every puzzle's signs hold after each step of its solution, at 0.5, 2, 6, 10 and 20 s, part 10 of 10 (Stage 1542)") {
	sweep_solutions(9, 10);
}

TEST_CASE("sign truth: puzzle 41's ice bath tells its freezing and melting and never its steam, at every second from 1 to 20 (Stage 1542)") {
	// before the stage: the steam condensing (H2O(g) -> H2O(l), 4.9e-7 mol/s, 0.022 W) was told from 3 s to 6 s, while the freezing
	// (3.66 W at 1 s) turned to melting and passed through 0.35 W: a fiftieth of the instant's largest is 0.007 W
	auto l = puzzle("four_clear_cups");
	std::set<std::string> told;
	for (int t = 1; t <= 20; ++t) {
		wait(*l, 1.0);
		const lab::LabView view = l->view();
		for (const lab::ItemView &v : view.items) {
			if (v.id != "ice bath" && v.label != "ice bath") {
				continue;
			}
			MESSAGE("t=" << t << said(v));
			CHECK_MESSAGE(v.reactions.size() == 1, "t=" << t << said(v));
			for (const lab::ReactionSign &s : v.reactions) {
				CHECK_FALSE(has(s.equation, "H2O(g)"));
				std::string joined;
				for (const std::string &r : s.reactions) {
					joined += r + " ";
				}
				told.insert(joined);
			}
		}
	}
	CHECK(told.size() == 1); // (freezing, then melting: one reaction both ways)
}

TEST_CASE("sign truth: RS3 fires on an acid spelt H-first where the table has it (Stage 1633)") {
	lab::ItemView v;
	v.id = "flask";
	lab::ReactionSign good;
	good.equation = "CaCO3(s) + 2 CH3COOH(aq) -> CO2(g) + Ca(CH3COO)2(aq) + H2O(l)";
	good.ionic = "CaCO3(s) + 2 H+(aq) -> CO2(g) + Ca2+(aq) + H2O(l)";
	v.reactions.push_back(good);
	CHECK(lab::check_RS3(v).empty());
	lab::ItemView h_first = v; // the pairing's own order: the acid's hydrogen, then its carboxylate
	h_first.reactions[0].equation = "CaCO3(s) + 2 HCH3COO(aq) -> CO2(g) + Ca(CH3COO)2(aq) + H2O(l)";
	CHECK(lab::check_RS3(h_first).find("HCH3COO") != std::string::npos);
	lab::ItemView salt = v; // a compound the table has, spelt by atoms the other way round
	salt.reactions[0].equation = "NaCH3COO(aq) + HCl(aq) -> NaCl(aq) + CH3COOH(aq)";
	CHECK(lab::check_RS3(salt).find("NaCH3COO") != std::string::npos);
	lab::ItemView untabled = v; // a pairing's own spelling stands where the table has no ionic species of it: crystal violet's ion
	// with hydroxide has the atoms of its carbinol, C25H31N3O, made of no ions
	untabled.reactions[0].equation = "C25H30N3OH(aq) + HCl(aq) -> C25H30N3Cl(aq) + H2O(l)";
	CHECK(lab::check_RS3(untabled).empty());
}

namespace {

// water with sodium acetate dissolved, an acid and chalk tipped in: an acetate the vessel's most plentiful anion, so an acid taken
// up is paired with it where the vessel holds the acid
std::unique_ptr<lab::Lab> acetate_bench(const std::string &acid, const std::string &mol, const std::string &chalk_g) {
	const std::string text = R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
			"contents": {"water": {"g": 100}, "sodium_acetate": {"g": 20}, ")" + acid + R"(": {"mol": )" + mol + R"(}}},
		{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9,
			"contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}],
		"setup": [{"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": )" + chalk_g + "}]}";
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	return l;
}

} // namespace

TEST_CASE("sign truth: no sign of an acetate bench writes an acid the table spells otherwise, in acid, buffer and chalk (Stage 1633)") {
	// the acid paired with the vessel's acetate is where "HCH3COO" could be written: strong acid and weak, chalk or none
	std::string wrong, all;
	int read = 0;
	for (const char *acid : { "hydrochloric_acid_aq", "acetic_acid_aq" }) {
		for (const char *mol : { "0.02", "0.1", "0.3" }) {
			for (const char *grams : { "0.5", "6" }) {
				auto l = acetate_bench(acid, mol, grams);
				double at = 0.0;
				for (const double t : { 0.5, 2.0, 6.0, 20.0 }) {
					wait(*l, t - at);
					at = t;
					const lab::LabView view = l->view();
					const lab::ItemView &flask = item(view, "flask");
					++read;
					all += "\n" + std::string(acid) + " " + mol + " mol, " + grams + " g at " + std::to_string(t) + " s:" + said(flask);
					const std::string rs3 = lab::check_RS3(flask);
					if (!rs3.empty()) {
						wrong += "\n" + rs3 + said(flask);
					}
					for (const lab::ReactionSign &s : flask.reactions) {
						CHECK_FALSE(has(s.equation, "HCH3COO"));
					}
				}
			}
		}
	}
	MESSAGE(read << " readings:" << all);
	CHECK(read == 48);
	CHECK_MESSAGE(wrong.empty(), wrong);
}

TEST_CASE("sign truth: chalk in acetic acid writes the acid as the table does, CH3COOH, where 1542 had thought the spelling retired (Stage 1633)") {
	// on main 5dee0d5bc0 this bench's sign at 0.5 s read "CaCO3(s) + 2 HCH3COO(aq) -> CO2(g) + Ca(CH3COO)2(aq) + H2O(l)"
	auto l = chalk_in("acetic_acid_aq", "0.1", "6");
	wait(*l, 0.5);
	const lab::LabView view = l->view();
	const lab::ItemView &flask = item(view, "flask");
	MESSAGE(said(flask));
	bool chalk = false;
	for (const lab::ReactionSign &s : flask.reactions) {
		chalk = chalk || s.equation.rfind("CaCO3(s) + 2 CH3COOH(aq) -> ", 0) == 0;
		CHECK(lab::check_RS3(flask).empty());
	}
	CHECK(chalk);
}

TEST_CASE("sign truth: a pairing is spelt by the ions of the table's species, its own spelling a fixed point of RS3's lookup, over every pair of ions (Stage 1633)") {
	const chem::SpeciesTable &table = lab::builtin_table();
	const auto id = [&](const char *name) {
		const chem::SpeciesId s = table.find(name);
		REQUIRE_MESSAGE(table.has(s), name);
		return s;
	};
	// the named pairings: the acid with its acid's own formula, a salt with its retired unit's, an acid's ion with a hydrogen
	CHECK(lab::pairing_text(table, id("hydrogen_ion"), 1, id("acetate_ion"), 1) == "CH3COOH");
	CHECK(lab::pairing_text(table, id("sodium_ion"), 1, id("acetate_ion"), 1) == "CH3COONa");
	CHECK(lab::pairing_text(table, id("potassium_ion"), 1, id("hydrogen_phthalate_ion"), 1) == "KHC8H4O4");
	CHECK(lab::pairing_text(table, id("hydrogen_ion"), 1, id("methyl_orange_ion"), 1) == "C14H15N3O3S");
	CHECK(lab::pairing_text(table, id("hydrogen_ion"), 1, id("methyl_red_ion"), 1) == "C15H15N3O2");
	// spellings that were right stay: HCl, the hydrogens joined (H2CO3, as the table has no acid of those atoms), a salt with no unit
	CHECK(lab::pairing_text(table, id("hydrogen_ion"), 1, id("chloride_ion"), 1) == "HCl");
	CHECK(lab::pairing_text(table, id("hydrogen_ion"), 1, id("bicarbonate_ion"), 1) == "H2CO3");
	CHECK(lab::pairing_text(table, id("calcium_ion"), 1, id("acetate_ion"), 2) == "Ca(CH3COO)2");
	// an isomer made of no ions is no pairing's spelling: crystal violet's ion with hydroxide has the atoms of its carbinol, C25H31N3O
	const std::string violet = lab::pairing_text(table, id("crystal_violet_ion"), 1, id("hydroxide_ion"), 1);
	CHECK(violet == "C25H30N3OH");
	CHECK(lab::spelt_as_table(table, violet) == violet);
	// every pair of the table's ions: what is written is what RS3 finds spelt as the table does
	int pairs = 0, respelt = 0;
	std::string listed;
	for (int c = 0; c < table.species_count(); ++c) {
		const chem::SpeciesDef &cat = table.species(chem::SpeciesId{ c });
		if (cat.charge <= 0 || cat.phase != chem::Phase::Aqueous || cat.retired || cat.wall) {
			continue;
		}
		for (int a = 0; a < table.species_count(); ++a) {
			const chem::SpeciesDef &an = table.species(chem::SpeciesId{ a });
			if (an.charge >= 0 || an.phase != chem::Phase::Aqueous || an.retired || an.wall) {
				continue;
			}
			const int64_t l = std::lcm(static_cast<int64_t>(cat.charge), static_cast<int64_t>(-an.charge));
			const std::string text = lab::pairing_text(table, chem::SpeciesId{ c }, l / cat.charge, chem::SpeciesId{ a }, l / -an.charge);
			CHECK_MESSAGE(lab::spelt_as_table(table, text) == text, cat.id << " + " << an.id << ": " << text);
			++pairs;
			bool tabled = false;
			for (const chem::SpeciesDef &d : table.all_species()) {
				tabled = tabled || (d.charge == 0 && d.phase == chem::Phase::Aqueous && d.formula == text);
			}
			if (tabled) {
				++respelt;
				listed += "\n  " + std::string(cat.id) + " + " + std::string(an.id) + " -> " + text;
			}
		}
	}
	MESSAGE(pairs << " pairs, " << respelt << " written as a table species' formula:" << listed);
	CHECK(pairs > 100);
	CHECK(respelt >= 14);
}

TEST_CASE("sign truth: the spellings are made by a table's serial, not by where it stands (Stage 1633)") {
	alignas(chem::SpeciesTable) unsigned char place[sizeof(chem::SpeciesTable)];
	const size_t before = lab::spelling_builds();
	auto *first = new (place) chem::SpeciesTable(lab::builtin_table());
	CHECK(lab::spelt_as_table(*first, "HCH3COO") == "CH3COOH");
	CHECK(lab::spelling_builds() == before + 1);
	CHECK(lab::spelt_as_table(*first, "NaCH3COO") == "CH3COONa"); // (the same table: made once)
	CHECK(lab::spelling_builds() == before + 1);
	first->~SpeciesTable();
	// another table of as many species at the same address (a loaded set freed and another loaded): its own spellings
	auto *second = new (place) chem::SpeciesTable(lab::builtin_table());
	CHECK(second->species_count() == lab::builtin_table().species_count());
	CHECK(second->serial() != lab::builtin_table().serial());
	CHECK(lab::spelt_as_table(*second, "HCH3COO") == "CH3COOH");
	CHECK(lab::spelling_builds() == before + 2);
	second->~SpeciesTable();
}

namespace {

// puzzle 24's ice bath with other contents, alone read
std::unique_ptr<lab::Lab> bath_of(double celsius, const nlohmann::json &contents) {
	nlohmann::json bench = nlohmann::json::parse(pupil::read("data/puzzles/cold_back.json"));
	for (nlohmann::json &x : bench.at("items")) {
		if (x.at("id") == "bath") {
			x["celsius"] = celsius;
			x["contents"] = contents;
		}
	}
	std::string why;
	auto l = lab::Lab::open(bench.dump(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	l->set_checking(false);
	return l;
}

// what a melting or a freezing of `mol_s` moves the vessel with all it holds by in ten lab minutes, C
double melting_moves_c(const lab::Lab &l, const std::string &id, double mol_s) {
	const double capacity = l.debug(id).heat_capacity;
	REQUIRE(capacity > 0.0);
	return std::fabs(mol_s) * 6010.0 * 600.0 / capacity;
}
constexpr double READ_C = 0.099; // the thermometer's 0.1 C, a hundredth less for 6010 J/mol and the capacity being round

bool melts_or_freezes(const lab::ReactionSign &s) {
	return s.equation == "H2O(s) -> H2O(l)" || s.equation == "H2O(l) -> H2O(s)";
}

nlohmann::json ice_and_water(double g) {
	return { { "ice", { { "g", g }, { "particles", 4000 } } }, { "water", { { "g", g } } } };
}

} // namespace

TEST_CASE("sign truth: an ice bath that starts at 0 C tells its freezing and melting and never its steam, at every second from 1 to 20 (Stage 1766)") {
	// before the stage "H2O(g) -> H2O(l)", 0.017 W, was told for 9 s while the freezing turned to melting: 0.43 mg a lab minute at
	// 200 g of each, 0.77 at 350 g, which neither the balance nor the thermometer reads
	for (const double g : { 200.0, 350.0 }) {
		auto l = bath_of(0.0, ice_and_water(g));
		bool melted = false;
		for (int t = 1; t <= 20; ++t) {
			wait(*l, 1.0);
			const lab::LabView view = l->view();
			const lab::ItemView &v = item(view, "bath");
			MESSAGE(g << " g, t=" << t << said(v));
			CHECK_MESSAGE(lab::check_RS1(v).empty(), lab::check_RS1(v));
			for (const lab::ReactionSign &s : v.reactions) {
				CHECK_MESSAGE(!has(s.equation, "H2O(g)"), g << " g, t=" << t << ": " << s.equation);
				const double moves_c = melting_moves_c(*l, "bath", s.rate_mol_s); // (beside the check: a REQUIRE inside its message locks doctest)
				CHECK_MESSAGE((!melts_or_freezes(s) || moves_c >= READ_C), "t=" << t << ": " << s.equation << ", " << moves_c << " C in ten minutes");
				melted = melted || s.equation == "H2O(s) -> H2O(l)";
			}
		}
		CHECK_MESSAGE(melted, g << " g: its melting is told");
	}
}

TEST_CASE("sign truth: a warm beaker's steam is told, which the balance reads (Stage 1766)") {
	auto l = bath_of(60.0, { { "water", { { "g", 200.0 } } } });
	wait(*l, 5.0);
	const lab::LabView view = l->view();
	const lab::ItemView &v = item(view, "bath");
	MESSAGE(said(v));
	CHECK(std::any_of(v.reactions.begin(), v.reactions.end(), [](const lab::ReactionSign &s) { return s.equation == "H2O(l) -> H2O(g)"; }));
}

TEST_CASE("sign truth: the finest balance that carries a load: 0.1 mg to 220 g, 10 mg to 620 g, none over it (Stage 1766)") {
	for (const auto &[load_g, readability_g] : { std::pair{ 50.0, 0.0001 }, std::pair{ 220.0, 0.0001 }, std::pair{ 221.0, 0.01 }, std::pair{ 620.0, 0.01 } }) {
		CAPTURE(load_g);
		REQUIRE(lab::instruments::finest_balance(load_g) != nullptr);
		CHECK(lab::instruments::finest_balance(load_g)->readability_g == readability_g);
	}
	CHECK(lab::instruments::finest_balance(621.0) == nullptr);
}

TEST_CASE("sign truth: a small cup's slow drying is told, which the analytical balance reads, and as slow a one of a litre beaker's is not (Stage 1766)") {
	// water at 15 C, 5 g in a 20 g cup (0.17 mg a lab minute) and 200 g in the litre beaker (0.52)
	for (const bool small : { true, false }) {
		CAPTURE(small);
		nlohmann::json bench = nlohmann::json::parse(pupil::read("data/puzzles/cold_back.json"));
		for (nlohmann::json &x : bench.at("items")) {
			if (x.at("id") == "bath") {
				x["celsius"] = 15.0;
				x["contents"] = { { "water", { { "g", small ? 5.0 : 200.0 } } } };
				if (small) {
					x["volume_ml"] = 50;
					x["wall_g"] = 20;
				}
			}
		}
		std::string why;
		auto l = lab::Lab::open(bench.dump(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		l->set_checking(false);
		wait(*l, 5.0);
		const lab::LabView view = l->view();
		const lab::ItemView &v = item(view, "bath");
		double load_g = 0.0;
		for (const lab::SubstanceView &row : v.contents) {
			load_g += row.g;
		}
		MESSAGE(load_g << " g" << said(v));
		CHECK((load_g < 220.0) == small);
		double told_g = -1.0; // in ten lab minutes
		for (const lab::ReactionSign &s : v.reactions) {
			CHECK_MESSAGE((small || !has(s.equation, "H2O(g)")), s.equation);
			told_g = s.equation == "H2O(l) -> H2O(g)" ? s.rate_mol_s * 18.015 * 600.0 : told_g;
		}
		CHECK((told_g >= 0.0) == small);
		CHECK(told_g < 0.01); // (the top-loading balance reads neither)
	}
}

TEST_CASE("sign truth: a bath full to the brim, over what any balance carries, tells its melting and never its steam (Stage 1766)") {
	auto l = bath_of(0.0, ice_and_water(500.0)); // 1.23 kg with its beaker: 3 mg of steam a lab minute, 0.02 C in ten
	bool melted = false;
	for (int t = 1; t <= 20; ++t) {
		wait(*l, 1.0);
		const lab::LabView view = l->view();
		const lab::ItemView &v = item(view, "bath");
		MESSAGE("t=" << t << said(v));
		CHECK_MESSAGE(lab::check_RS1(v).empty(), lab::check_RS1(v));
		for (const lab::ReactionSign &s : v.reactions) {
			CHECK_MESSAGE(!has(s.equation, "H2O(g)"), "t=" << t << ": " << s.equation);
			const double moves_c = melting_moves_c(*l, "bath", s.rate_mol_s); // (beside the check: a REQUIRE inside its message locks doctest)
			CHECK_MESSAGE((!melts_or_freezes(s) || moves_c >= READ_C), "t=" << t << ": " << s.equation << ", " << moves_c << " C in ten minutes");
			melted = melted || s.equation == "H2O(s) -> H2O(l)";
		}
	}
	CHECK(melted);
}

TEST_CASE("sign truth: a melting too slight for the thermometer is not told: puzzle 26's ice bath as its freezing turns to melting (Stage 1766)") {
	auto l = puzzle("salt_fire");
	const int32_t ice = l->view().table->find("ice").index;
	int slight = 0, told = 0;
	for (int t = 1; t <= 20; ++t) {
		wait(*l, 1.0);
		const lab::LabView view = l->view();
		const lab::ItemView &v = item(view, "bath");
		for (const lab::ReactionSign &s : v.reactions) {
			if (melts_or_freezes(s)) {
				++told;
				CHECK_MESSAGE(melting_moves_c(*l, "bath", s.rate_mol_s) >= READ_C, "t=" << t << ": " << s.equation);
			}
		}
		for (const lab::ReactionSign::Change &c : v.untold) {
			if (c.species == ice && c.mol_s != 0.0) {
				++slight;
				MESSAGE("t=" << t << ": untold, " << c.mol_s << " mol/s, " << melting_moves_c(*l, "bath", c.mol_s) << " C in ten minutes");
			}
		}
	}
	CHECK(slight >= 1);
	CHECK(told >= 10);
}

TEST_CASE("sign truth: a flask's slow drying is told open and not stoppered, where no mass leaves it (Stage 1766)") {
	nlohmann::json bench = nlohmann::json::parse(pupil::read("data/benches/pressure.json"));
	for (nlohmann::json &x : bench.at("items")) {
		if (x.at("id") == "flask") {
			x["celsius"] = 30.0; // (stoppered, 0.4 mg a lab minute goes into its own air at 5 s; 0.02 C in ten)
			x["wall_g"] = 80; // (with 100 g of water, what the 0.1 mg balance carries)
		}
	}
	for (const bool stoppered : { false, true }) {
		CAPTURE(stoppered);
		std::string why;
		auto l = lab::Lab::open(bench.dump(), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		l->set_checking(false);
		if (stoppered) {
			REQUIRE_MESSAGE(l->command(R"({"do": "attach", "item": "stopper", "to": "flask"})", why), why);
		}
		wait(*l, 5.0);
		const lab::LabView view = l->view();
		const lab::ItemView &v = item(view, "flask");
		MESSAGE(said(v));
		CHECK(v.sealed == stoppered);
		CHECK(std::any_of(v.reactions.begin(), v.reactions.end(), [](const lab::ReactionSign &s) { return has(s.equation, "H2O(g)"); }) != stoppered);
	}
}
