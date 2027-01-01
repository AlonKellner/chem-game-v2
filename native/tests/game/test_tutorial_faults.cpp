// (Stage 1342; Playtest's beginners on standard_addition and job, main bff954172) Four faults of the cards and the
// benches' data (GAME_SPEC §13.2, §13.10): a card names which of several alike vessels it means by its given label, as
// the screen shows it; a given label says what a vessel is for, never that it is empty; a card names a record button by
// the button's own text; the pipette's check says how far short of its mark it stands, or over it.
#include <doctest/doctest.h>

#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <functional>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using json = nlohmann::json;

namespace {

json parsed(const std::filesystem::path &path) {
	std::ifstream f(path);
	std::stringstream s;
	s << f.rdbuf();
	return json::parse(s.str());
}

std::string data_dir() { return std::string(CHEM_REPO_ROOT) + "/data"; }

// a step's play's gestures of one kind ("click", "drag")
std::vector<json> gestures(const json &step, const char *kind) {
	std::vector<json> out;
	for (const json &g : step.value("play", json::array())) {
		if (g.is_object() && g.contains(kind)) {
			out.push_back(g.at(kind));
		}
	}
	return out;
}

// every item of a bench (and of a puzzle's), with its given label
void each_labelled(const json &j, const std::function<void(const json &)> &f) {
	if (j.is_object()) {
		if (j.contains("kind") && j.contains("label") && j.at("label").is_string()) {
			f(j);
		}
		for (const auto &[k, v] : j.items()) {
			each_labelled(v, f);
		}
	} else if (j.is_array()) {
		for (const json &v : j) {
			each_labelled(v, f);
		}
	}
}

json bench_of(const std::filesystem::path &tutorial, const json &t) { return parsed(tutorial.parent_path() / t.at("bench").get<std::string>()); }

const json *item_in(const json &bench, const std::string &id) {
	if (!bench.contains("items")) {
		return nullptr;
	}
	for (const json &i : bench.at("items")) { // (the bench's own, not a copy: its address is returned)
		if (i.value("id", std::string()) == id) {
			return &i;
		}
	}
	return nullptr;
}

} // namespace

// Fault 1: "right-click the empty cuvette" stopped a player with the beaker in hand: which of nine cuvettes? Every card
// that names a vessel by its label (`labelled "..."`) names the one its play carries to, by the label the screen shows
TEST_CASE("tutorials: a card that names a vessel as labelled names it by the given label of the one its play carries to (Stage 1342)") {
	int named = 0;
	for (const auto &file : std::filesystem::directory_iterator(data_dir() + "/tutorials")) {
		const json t = parsed(file.path());
		const json bench = bench_of(file.path(), t);
		int n = 0;
		for (const json &step : t.at("steps")) {
			++n;
			const std::string text = step.value("text", std::string());
			static const std::regex LABELLED("labelled \"([^\"]+)\"");
			for (std::sregex_iterator m(text.begin(), text.end(), LABELLED), end; m != end; ++m) {
				++named;
				const std::string said = (*m)[1].str();
				bool carried_to = false;
				for (const json &d : gestures(step, "drag")) {
					const std::string to = d.at(1).get<std::string>();
					const json *it = to.starts_with("item:") ? item_in(bench, to.substr(5)) : nullptr;
					carried_to = carried_to || (it != nullptr && it->value("label", std::string()) == said);
				}
				CHECK_MESSAGE(carried_to, file.path().filename().string() << " step " << n << ": labelled \"" << said << "\" is no label its play carries to");
				CHECK(said.size() <= 40); // shown whole (ui_labels.cpp's SHOWN_MOST)
			}
		}
	}
	CHECK(named >= 3);
	// the three cards Playtest found: each names its cuvette
	for (const auto &[name, id] : { std::pair{ "standard_addition", "a2" }, std::pair{ "job", "m5" }, std::pair{ "ammine", "sample" } }) {
		CAPTURE(name);
		const std::filesystem::path path = data_dir() + "/tutorials/" + name + ".json";
		const json t = parsed(path);
		const json bench = bench_of(path, t);
		const json *cuvette = item_in(bench, id);
		REQUIRE(cuvette != nullptr);
		int found = 0;
		for (const json &step : t.at("steps")) {
			for (const json &d : gestures(step, "drag")) {
				if (d.at(1) == std::string("item:") + id) {
					++found;
					CHECK(step.at("text").get<std::string>().find("the cuvette labelled \"" + cuvette->at("label").get<std::string>() + "\"") != std::string::npos);
					CHECK(step.at("text").get<std::string>().find("empty") == std::string::npos);
				}
			}
		}
		CHECK(found == 1);
	}
}

// Fault 2: "empty cuvette, for + 0.100 mM" was still its label full, at pH 1.24. A given label stays on its vessel all
// through: it says what the vessel is for or what it was given, never that it is empty
TEST_CASE("benches and puzzles: no given label says a vessel is empty (Stage 1342)") {
	static const std::regex EMPTY("\\bempty\\b", std::regex::icase);
	int labels = 0;
	for (const char *dir : { "/benches", "/puzzles" }) {
		for (const auto &file : std::filesystem::directory_iterator(data_dir() + dir)) {
			if (file.path().extension() != ".json") {
				continue;
			}
			each_labelled(parsed(file.path()), [&](const json &item) {
				++labels;
				const std::string label = item.at("label").get<std::string>();
				const bool carried_only = file.path().filename() == "carry_safely.json" && label == "empty"; // (Stage 1799, the user's words: puzzle 1's beaker is only carried, never filled)
				CHECK_MESSAGE((carried_only || !std::regex_search(label, EMPTY)), file.path().filename().string() << " " << item.value("id", std::string()) << ": \"" << label << "\"");
			});
		}
	}
	CHECK(labels > 500);
}

// Fault 4: the card said "+ absorbance", the button "+ A". A card that plays a record button and quotes a "+ ..." names
// it by the button's own text
TEST_CASE("tutorials: a card names the record button it plays by the button's own text (Stage 1342)") {
	CHECK(lab::Ui::record_button("absorbance") == "+ A");
	CHECK(lab::Ui::record_button("reads_g") == "+ mass");
	CHECK(lab::Ui::record_button("condensed_ml") == "+ mL");
	static const std::regex QUOTED("\"(\\+ [^\"]+)\"");
	int quoted = 0;
	for (const auto &file : std::filesystem::directory_iterator(data_dir() + "/tutorials")) {
		const json t = parsed(file.path());
		int n = 0;
		for (const json &step : t.at("steps")) {
			++n;
			std::set<std::string> buttons;
			for (const json &c : gestures(step, "click")) {
				const std::string name = c.is_string() ? c.get<std::string>() : std::string();
				if (name.starts_with("record:")) {
					buttons.insert(lab::Ui::record_button(name.substr(name.rfind(':') + 1)));
				}
			}
			if (buttons.empty()) {
				continue;
			}
			const std::string text = step.value("text", std::string());
			for (std::sregex_iterator m(text.begin(), text.end(), QUOTED), end; m != end; ++m) {
				++quoted;
				CHECK_MESSAGE(buttons.count((*m)[1].str()) == 1, file.path().filename().string() << " step " << n << ": \"" << (*m)[1].str() << "\" is no button it plays");
			}
		}
	}
	CHECK(quoted > 100);
}

// Fault 5: "the pipette at its mark (now -5.01 mL)" meant 5.01 mL short of it
TEST_CASE("a mark's check row says how far short of its mark the liquid stands, or over it, not a signed number (Stage 1342)") {
	lab::Cond c;
	c.quantity = lab::Quantity{ "pipette", "mark_off_ml", "g" };
	const auto now = [&](double condensed_ml) {
		lab::LabView v;
		lab::ItemView p;
		p.id = "pipette";
		p.mark_ml = 5.0;
		p.condensed_ml = condensed_ml;
		v.items.push_back(p);
		return lab::now_of(c, lab::CondContext{ v, 1.0, false, std::string(), nullptr });
	};
	CHECK(now(-0.01) == "5.01 mL short of the mark");
	CHECK(now(3.0) == "2.00 mL short of the mark");
	CHECK(now(5.3) == "0.30 mL over the mark");
	CHECK(now(5.004) == "0.004 mL over the mark"); // within a hundredth: its thousandths, as the check's own 0.002 wants
	CHECK(now(4.996) == "0.004 mL short of the mark");
	CHECK(now(5.0) == "at the mark");
	// the number alone, in its unit, everywhere else (Stage 1158)
	CHECK(lab::shown(lab::Quantity{ "pipette", "mark_off_ml", "g" }, -5.01) == "-5.01 mL");
	// 13 tutorials' cards ask for a pipette at its mark: each check row of theirs reads so
	int asking = 0;
	for (const auto &file : std::filesystem::directory_iterator(data_dir() + "/tutorials")) {
		const std::string text = parsed(file.path()).dump();
		asking += text.find("mark_off_ml") != std::string::npos ? 1 : 0;
	}
	CHECK(asking >= 13);
}
