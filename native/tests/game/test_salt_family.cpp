// A salt by its solubility as a set of tables is read (GAME_SPEC §8 "A salt by its solubility"; Stage 539,
// docs/TDD_539_SALTS_ON_DEMAND.md): what a pack's salt is made of, what a listed reaction keeps, what is refused.
#include "chem/thermo.hpp"
#include "chemdata/tables.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;
using Change = std::function<void(json &)>;

chemdata::Files with(const std::map<std::string, Change> &changes) {
	const chemdata::Files disk = chemdata::directory(std::string(CHEM_REPO_ROOT) + "/data");
	std::map<std::string, std::string> texts;
	for (const auto &[name, change] : changes) {
		std::string text;
		REQUIRE(disk.read(name, text));
		json j = json::parse(text);
		change(j);
		texts[name] = j.dump();
	}
	chemdata::Files files = disk;
	files.read = [disk, texts](std::string_view asked, std::string &out) {
		const auto own = texts.find(std::string(asked));
		if (own != texts.end()) {
			out = own->second;
			return true;
		}
		return disk.read(asked, out);
	};
	return files;
}
std::shared_ptr<const chemdata::TableSet> made(const std::map<std::string, Change> &changes) {
	std::string why;
	const auto set = chemdata::load_tables(with(changes), why);
	REQUIRE_MESSAGE(set != nullptr, why);
	return set;
}
Change more(json row) {
	return [row](json &j) { j.at("species").push_back(row); };
}
const chemdata::SpeciesRow *row_of(const chemdata::TableSet &set, const std::string &id) {
	for (const chemdata::SpeciesRow &r : set.species) {
		if (r.id == id) {
			return &r;
		}
	}
	return nullptr;
}
const chemdata::ReactionRow *change_of(const chemdata::TableSet &set, const std::string &id) {
	for (const chemdata::ReactionRow &r : set.reactions) {
		if (r.id == id) {
			return &r;
		}
	}
	return nullptr;
}
bool estimated(const chemdata::SpeciesRow &row, const char *what, const char *method) {
	return std::find(row.estimated.begin(), row.estimated.end(), std::pair<std::string, std::string>(what, method)) != row.estimated.end();
}

// copper(II) chromate, as a pack would bring it (minteq.v4.dat's constant; no heat of it is measured)
json copper_chromate() {
	return { { "id", "copper_chromate" }, { "formula", "CuCrO4" }, { "phase", "s" }, { "density", 4.0 }, { "dissolves", { { "log_k", -5.44 } } } };
}
double log_k(const chemdata::TableSet &set, const chemdata::ReactionRow &r) { // of the solid's going into the solution
	double h = 0.0, s = 0.0;
	for (const chem::Term &t : r.terms) {
		h += t.nu * set.species[static_cast<size_t>(t.species.index)].hf;
		s += t.nu * set.species[static_cast<size_t>(t.species.index)].s0;
	}
	return (h - 298.15 * s) / (chem::GAS_CONSTANT * 298.15 * std::log(10.0));
}

} // namespace

TEST_CASE("salt family: a pack's salt of a formula, a density and a constant is a solid with its precipitation (Stage 539)") {
	const auto set = made({ { "species.json", more(copper_chromate()) } });
	const chemdata::SpeciesRow *salt = row_of(*set, "copper_chromate");
	REQUIRE(salt != nullptr);
	CHECK(salt->has_thermo);
	CHECK(estimated(*salt, "s0", "volume_entropy"));
	CHECK(estimated(*salt, "cp", "kopp"));
	const chemdata::ReactionRow *made_with = change_of(*set, "copper_chromate_precipitation");
	REQUIRE(made_with != nullptr);
	CHECK(made_with->family);
	CHECK(made_with->terms.size() == 3);
	CHECK(std::abs(log_k(*set, *made_with) - -5.44) < 1e-9);
	CHECK(made_with->explain.find("copper") != std::string::npos);
	CHECK(made_with->explain.find("chromate") != std::string::npos);
}

TEST_CASE("salt family: a salt whose heat is measured keeps it, and a listed reaction stands in place of the family's (Stage 539)") {
	json warm = copper_chromate();
	warm["dissolves"]["kj"] = -12.5;
	warm["dissolves"]["cp"] = 130.0;
	const auto set = made({ { "species.json", more(warm) }, { "reactions.json", [](json &j) {
		j.at("reactions").push_back({ { "id", "copper_chromate_comes_out" }, { "explain", "Listed." }, { "notice", { { "level", "detail" }, { "says", "copper chromate comes out" } } },
				{ "equation", "Cu+2(aq) + CrO4-2(aq) -> CuCrO4(s)" }, { "kinetics", { { "law", "equilibrium" } } } });
	} } });
	const chemdata::SpeciesRow *salt = row_of(*set, "copper_chromate");
	REQUIRE(salt != nullptr);
	CHECK(salt->cp == 130.0);
	CHECK(salt->estimated.empty());
	CHECK(change_of(*set, "copper_chromate_precipitation") == nullptr);
	const chemdata::ReactionRow *listed = change_of(*set, "copper_chromate_comes_out");
	REQUIRE(listed != nullptr);
	CHECK(std::abs(log_k(*set, *listed) - -5.44) < 1e-9);
}

TEST_CASE("salt family: a \"dissolves\" that cannot be is refused with its reason (Stage 539)") {
	const auto changed = [](const Change &change) {
		json row = copper_chromate();
		change(row);
		return row;
	};
	const struct {
		const char *why;
		json row;
	} refused[] = {
		{ "a solid's with a density and no thermo", changed([](json &r) { r["thermo"] = { { "hf_kj", -800 }, { "cp", 130 }, { "s0", 130 } }; }) },
		{ "a solid's with a density and no thermo", changed([](json &r) { r.erase("density"); }) },
		{ "gives log_k", changed([](json &r) { r["dissolves"] = { { "kj", 10 } }; }) },
		{ "no number of its", changed([](json &r) { r["dissolves"]["colour"] = 1; }) },
		{ "cp that is not above nought", changed([](json &r) { r["dissolves"]["cp"] = 0; }) },
		{ "is not the table's ions", changed([](json &r) { r["formula"] = "CuO"; r["form"] = "packs"; }) },
		{ "under nought", changed([](json &r) { r["dissolves"]["kj"] = -500; }) },
	};
	for (const auto &c : refused) {
		std::string why;
		CHECK(chemdata::load_tables(with({ { "species.json", more(c.row) } }), why) == nullptr);
		CHECK_MESSAGE(why.find(c.why) != std::string::npos, why);
	}
}
