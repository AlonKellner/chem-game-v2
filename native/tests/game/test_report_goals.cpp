// The report, the results and the goals authored (Stage 240, GAME_SPEC §13.11; §18 D21; the redesign's T-ED-4): the
// quantity picker's reach (every quantity the game's tutorials name, on their benches) and its reading (every
// quantity it offers evaluates); the report's and the results' panels and the goals written by the outbox's editor.
#include "authoring.hpp"
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/quantity_pick.hpp"
#include "lab/tables.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

// whether the picker's steps offer the name on the bench: its item, a kind of it with the quantity (a species found
// by its own id, as a person would type it, where the item does not hold it), and a material's measure
bool offered(const lab::LabView &view, const chem::SpeciesTable &table, const std::string &item, const std::string &what, const std::string &measure) {
	const std::vector<std::string> items = lab::pick_items(view);
	if (std::find(items.begin(), items.end(), item) == items.end()) {
		return false;
	}
	std::string typed = what;
	std::replace(typed.begin(), typed.end(), '_', ' ');
	for (const std::string &kind : lab::pick_kinds(view, item)) {
		const std::vector<std::string> whats = lab::pick_whats(view, item, kind, table, typed);
		if (std::find(whats.begin(), whats.end(), what) == whats.end()) {
			continue;
		}
		const std::vector<std::string> measures = lab::pick_measures(view, item, kind, what, table);
		// a material named without its measure is its grams (notebook.hpp)
		if (measure.empty() ? measures.empty() || kind == "material" : std::find(measures.begin(), measures.end(), measure) != measures.end()) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("report and goals: every quantity the game's tutorials name in a truth or a results line is one the picker offers on its bench (D21's reach) (Stage 240)") {
	const json catalogue = json::parse(pupil::read("data/experiments.json"));
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	const std::regex name(R"(\b([a-z_][a-z0-9_]*)\.([a-z_][a-z0-9_]*)(?:\.([a-z_][a-z0-9_]*))?\b)");
	std::ostringstream missed;
	int names = 0, misses = 0;
	for (const json &e : catalogue.at("experiments")) {
		if (!e.contains("tutorial") || !e.at("tutorial").is_string() || !e.contains("bench") || !e.at("bench").is_string()) {
			continue;
		}
		const json tutorial = json::parse(pupil::read("data/" + e.at("tutorial").get<std::string>()));
		std::string why;
		const auto lab = lab::Lab::open(pupil::read("data/" + e.at("bench").get<std::string>()), why);
		REQUIRE_MESSAGE(lab != nullptr, e.at("id") << ": " << why);
		const lab::LabView view = lab->view();
		const auto check = [&](const std::string &item, const std::string &what, const std::string &measure, const std::string &where) {
			++names;
			if (!offered(view, table, item, what, measure) && ++misses <= 40) {
				missed << e.at("id").get<std::string>() << " " << where << ": " << lab::pick_name(item, what, measure) << "\n";
			}
		};
		std::vector<std::string> truths;
		for (const json &r : tutorial.value("report", json::array())) {
			if (r.contains("truth")) {
				truths.push_back(r.at("truth").get<std::string>());
			}
			for (const json &c : r.value("choices", json::array())) {
				truths.push_back(c.at("truth").get<std::string>());
			}
		}
		for (const std::string &t : truths) {
			for (std::sregex_iterator m(t.begin(), t.end(), name), end; m != end; ++m) {
				check((*m)[1], (*m)[2], (*m)[3], "truth \"" + t + "\"");
			}
		}
		for (const json &r : tutorial.value("results", json::array())) {
			if (r.contains("quantity")) {
				const json &q = r.at("quantity");
				check(q.at("item"), q.at("what"), q.value("measure", ""), "results \"" + r.value("label", "") + "\"");
			} else if (r.contains("item") && r.contains("species")) {
				check(r.at("item"), r.at("species"), "g", "results \"" + r.value("label", "") + "\"");
			}
		}
	}
	MESSAGE(names << " quantities named");
	CHECK_MESSAGE(misses == 0, misses << " not offered by the picker:\n" << missed.str());
}

TEST_CASE("report and goals: every quantity the picker offers on every bench of the game evaluates there (D21's reading) (Stage 240)") {
	const chem::SpeciesTable &table = *lab::builtin_tables().species;
	const json catalogue = json::parse(pupil::read("data/experiments.json"));
	std::ostringstream failed;
	int names = 0, fails = 0;
	std::vector<std::string> seen;
	for (const json &e : catalogue.at("experiments")) {
		if (!e.contains("bench") || !e.at("bench").is_string() || std::find(seen.begin(), seen.end(), e.at("bench").get<std::string>()) != seen.end()) {
			continue;
		}
		seen.push_back(e.at("bench").get<std::string>());
		std::string why;
		const auto lab = lab::Lab::open(pupil::read("data/" + seen.back()), why);
		REQUIRE_MESSAGE(lab != nullptr, seen.back() << ": " << why);
		// every supply taken out once, into Storage: its first copy has the supply's id, the name a tutorial reads
		for (const lab::ItemView &supply : lab->view().supplies) {
			CHECK_MESSAGE(lab->command(json{ { "do", "take" }, { "supply", supply.id } }.dump(), why), seen.back() << ": " << supply.id << ": " << why);
		}
		const lab::LabView view = lab->view();
		for (const std::string &item : lab::pick_items(view)) {
			for (const std::string &kind : lab::pick_kinds(view, item)) {
				for (const std::string &what : lab::pick_whats(view, item, kind, table, "")) {
					std::vector<std::string> measures = lab::pick_measures(view, item, kind, what, table);
					if (measures.empty()) {
						measures.emplace_back();
					}
					for (const std::string &m : measures) {
						++names;
						double value = 0.0;
						std::string no;
						// a value, or none yet (a vessel's pH before it holds a liquid): a name the bench knows
						if (!lab::evaluate(lab::pick_name(item, what, m), view, value, no) && no.find("has none now") == std::string::npos && ++fails <= 40) {
							failed << seen.back() << ": " << lab::pick_name(item, what, m) << ": " << no << "\n";
						}
					}
				}
			}
		}
	}
	MESSAGE(names << " quantities offered on " << seen.size() << " benches");
	CHECK_MESSAGE(fails == 0, fails << " do not evaluate:\n" << failed.str());
}
