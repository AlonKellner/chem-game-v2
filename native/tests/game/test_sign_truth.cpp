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
