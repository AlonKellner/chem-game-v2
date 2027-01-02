// A reaction's simple name (Stage 1867, GAME_SPEC §13.24 "Its name"; docs/TDD_1867_REACTION_NAMES.md): each of the table's has
// one for each way it runs, and a sign is named by the one reaction in it that is no mere step.
#include "lab/lab.hpp"
#include "lab/name_cards.hpp"
#include "lab/names.hpp"
#include "lab/reaction_names.hpp"
#include "lab/sign_cards.hpp"
#include "lab/tables.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cctype>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

std::string lower(std::string s) {
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}

// the names of the signs of the cup holding CONTENTS, from its first second to SECONDS
std::set<std::string> names_in(const std::string &contents, double seconds, const std::string &jar = "") {
	const std::string bench = R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
		{"id": "cup", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {)" +
			contents + "}}" + (jar.empty() ? "" : R"(, {"id": "jar", "at": [20, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9, "contents": {)" + jar + "}}") + "]" +
			(jar.empty() ? "" : R"(, "setup": [{"do": "tip", "from": "jar", "to": "cup", "species": "calcium_carbonate", "g": 6}])") + "}";
	std::string why;
	const auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	std::set<std::string> out;
	for (double t = 0.0; t < seconds; t += 1.0) {
		REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 1})", why), why);
		const lab::LabView v = l->view();
		for (const lab::ReactionSign &s : v.items.front().reactions) {
			CHECK(std::find(s.reactions.begin(), s.reactions.end(), s.main) != s.reactions.end());
			out.insert(lab::name_of(s, false).name);
		}
	}
	return out;
}

std::string said(const lab::cards::Content &c) {
	std::string all;
	for (const lab::cards::Line &line : c.over) {
		for (const lab::typeset::Run &r : line.runs) {
			all += r.text + " ";
		}
		all += "\n";
	}
	return all;
}

} // namespace

TEST_CASE("reaction names: every reaction of the table has one for each way it runs, within its length, none twice (Stage 1867)") {
	std::map<std::string, std::string> whose;
	size_t known = 0;
	const lab::Tables tables = lab::builtin_tables();
	for (const chem::Reaction &r : tables.reactions) {
		const std::string id(r.id());
		CAPTURE(id);
		const lab::ReactionName *n = lab::reaction_name_of(id);
		CHECK(n != nullptr);
		if (n == nullptr) {
			continue; // (each told, not the first alone)
		}
		++known;
		for (const bool backward : { false, true }) {
			CAPTURE(backward);
			for (const lab::ReactionWay *w : { &n->way(backward), &n->kind(backward) }) {
				CHECK(!w->name.empty());
				CHECK(!w->term.empty());
				CHECK(w->name.size() <= lab::REACTION_NAME_CHARS);
			}
			const auto [it, fresh] = whose.emplace(n->way(backward).name, id);
			CHECK_MESSAGE(fresh, n->way(backward).name << " is " << it->second << "'s too");
		}
	}
	CHECK(known == lab::reaction_names().size()); // (and none for a reaction there is not)
}

TEST_CASE("reaction names: what a bench that hides its products may say names no substance and no element (Stage 1867)") {
	std::set<std::string> secrets;
	for (const lab::SubstanceName &s : lab::substance_names()) {
		for (const std::string &name : { s.everyday, s.scientific }) {
			if (!name.empty() && name != "water") { // (what every bench here is wet with)
				secrets.insert(lower(name));
			}
		}
	}
	REQUIRE(secrets.count("rust") == 1);
	REQUIRE(secrets.count("zinc") == 1);
	const auto gives_away = [&](const std::string &text) -> std::string {
		const std::string words = " " + lower(text) + " ";
		for (const std::string &s : secrets) {
			if (words.find(" " + s + " ") != std::string::npos) {
				return s;
			}
		}
		return "";
	};
	CHECK(gives_away("Silver chloride clouds out") != ""); // (it fires)
	for (const lab::ReactionName &n : lab::reaction_names()) {
		for (const bool backward : { false, true }) {
			const lab::ReactionWay &kind = n.kind(backward);
			CHECK_MESSAGE(gives_away(kind.name) == "", kind.name);
			CHECK_MESSAGE(gives_away(kind.term) == "", kind.term);
		}
	}
}

TEST_CASE("reaction names: a sign is named by the one reaction in it that is no mere step (Stage 1867)") {
	SUBCASE("chalk in hydrochloric acid") {
		const std::set<std::string> names = names_in(R"("water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1})", 5, R"("calcium_carbonate": {"g": 20, "particles": 20000})");
		CHECK(names.count("Chalk and acid") == 1);
	}
	SUBCASE("table salt in water") {
		const std::set<std::string> names = names_in(R"("water": {"g": 100}, "sodium_chloride": {"g": 5, "particles": 20000})", 5);
		CHECK(names.count("Table salt dissolving") == 1);
	}
	SUBCASE("zinc in copper sulfate") {
		const std::set<std::string> names = names_in(R"("water": {"g": 100}, "copper_sulfate_aq": {"mol": 0.05}, "zinc": {"g": 2, "particles": 20000})", 5);
		CHECK(names.count("Zinc swaps with copper") == 1);
	}
	SUBCASE("baking soda and vinegar: all steps but the one that says both") {
		const std::set<std::string> names = names_in(R"("water": {"g": 100}, "acetic_acid_aq": {"mol": 0.05}, "sodium_bicarbonate_aq": {"mol": 0.05})", 20);
		std::string all;
		for (const std::string &n : names) {
			all += n + "; ";
		}
		CHECK_MESSAGE(names.count("Acid and baking soda") == 1, all);
	}
}

TEST_CASE("reaction names: a name shown stands two seconds before another takes its place (Stage 1867)") {
	lab::ReactionSign one, other;
	one.main = "iron_rusts";
	other.main = "zinc_in_acid";
	lab::signs::Named named;
	named.follow(one, 10.0);
	CHECK(named.main == "iron_rusts"); // (at once where there was none)
	int changes = 0;
	for (int k = 1; k <= 600; ++k) { // ten seconds in which the two turn alike, the larger the other each frame
		const std::string was = named.main;
		named.follow(k % 2 == 1 ? other : one, 10.0 + k / 60.0);
		changes += was != named.main ? 1 : 0;
		CHECK((k >= 120 || changes == 0));
	}
	CHECK(changes >= 4);
	CHECK(changes <= 5);
}

TEST_CASE("reaction names: a sign's panel and the tree say it over its equation; hidden products, its kind alone; a secret bench, neither (Stage 1867)") {
	lab::ReactionSign s;
	s.equation = "Ag+(aq) + Cl-(aq) -> AgCl(s)";
	s.main = "silver_chloride_precipitation";
	s.reactions = { s.main };
	const chem::SpeciesTable &table = lab::builtin_table();
	lab::cards::Content open, hidden, secret;
	REQUIRE(lab::signs::content_of(s, "the cup", true, false, table, open));
	REQUIRE(lab::signs::content_of(s, "the cup", true, true, table, hidden));
	REQUIRE(lab::signs::content_of(s, "the cup", true, false, table, secret, true));
	CHECK(said(open).find("Silver chloride clouds out precipitation") != std::string::npos);
	CHECK(open.label == "Silver chloride clouds out: " + s.equation);
	CHECK(said(hidden).find("Something clouds out precipitation") != std::string::npos);
	CHECK(said(hidden).find("chloride") == std::string::npos);
	CHECK(hidden.label.rfind("Something clouds out: ", 0) == 0);
	CHECK(said(secret).find("clouds out") == std::string::npos);
	CHECK(secret.label == lab::signs::SECRET_WORDS);
	s.backward = true;
	CHECK(lab::name_of(s, false).name == "Silver chloride dissolving");
	CHECK(lab::name_of(s, false).term == "dissolution");
}
