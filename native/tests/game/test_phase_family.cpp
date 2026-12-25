// The family of phase changes as a set of tables is read (GAME_SPEC §8 "A substance's phases"; Stage 532,
// docs/TDD_532_PHASE_SIBLINGS.md): what it makes and by what, what it leaves to the data, what it refuses.
#include "chemdata/estimate.hpp"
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

// toluene, its liquid's row alone (CRC Handbook's)
json toluene() {
	return { { "id", "toluene" }, { "formula", "C7H8" }, { "phase", "l" }, { "smiles", "Cc1ccccc1" }, { "density", 0.8623 }, { "thermo", { { "hf_kj", 12.4 }, { "cp", 157.3 }, { "s0", 220.96 } } } };
}

} // namespace

TEST_CASE("phase family: what it makes stands after all the data lists, each saying what was estimated and how (Stage 532)") {
	const auto set = made({});
	size_t listed = 0, changes = 0;
	while (listed < set->species.size() && set->species[listed].made_from < 0) {
		++listed;
	}
	while (changes < set->reactions.size() && !set->reactions[changes].family) {
		++changes;
	}
	for (size_t s = listed; s < set->species.size(); ++s) {
		CHECK(set->species[s].made_from >= 0);
	}
	for (size_t r = changes; r < set->reactions.size(); ++r) {
		INFO(set->reactions[r].id);
		CHECK(set->reactions[r].family);
		CHECK_FALSE(set->reactions[r].explain.empty());
		CHECK_FALSE(set->reactions[r].notice_says.empty());
	}
	CHECK(set->species.size() - listed == 12); // (Stage 565: propane's, butane's, methanol's and propan-2-ol's solids too; Stage 582: three molten metals)
	// each salt with a solubility has the family's precipitation, but one whose crystallising is listed at its own rate: that alone
	const std::vector<std::pair<std::string, std::string>> by_hand = { { "potassium_hydrogen_tartrate", "potassium_hydrogen_tartrate_crystallization" }, { "potassium_nitrate", "potassium_nitrate_crystallization" } }; // (Stage 951; Stage 1294: saltpetre)
	size_t salts = 0, listed_salts = 0;
	for (const chemdata::SpeciesRow &row : set->species) {
		if (!row.dissolves.given) {
			continue;
		}
		INFO(row.id);
		const chemdata::ReactionRow *of_family = change_of(*set, row.id + "_precipitation");
		const auto own = std::find_if(by_hand.begin(), by_hand.end(), [&](const auto &x) { return x.first == row.id; });
		if (own == by_hand.end()) {
			REQUIRE(of_family);
			CHECK(of_family->family);
			++salts;
		} else {
			CHECK_FALSE(of_family);
			const chemdata::ReactionRow *listed_one = change_of(*set, own->second);
			REQUIRE(listed_one);
			CHECK_FALSE(listed_one->family);
			++listed_salts;
		}
	}
	CHECK(listed_salts == by_hand.size());
	const auto acids = static_cast<size_t>(std::count_if(set->species.begin(), set->species.end(), [](const chemdata::SpeciesRow &r) { return !r.from_acid.acid.empty(); }));
	CHECK(set->reactions.size() - changes == 26 + salts + acids); // (a precipitation a salt, Stage 539; iodine's two goings into water and a proton an acid, Stage 563; liquid iodine's freezing and boiling, Stage 572; each of its four liquids' freezing and its solid's subliming, Stage 565; three metals' freezing, Stage 582)
	// measured where it was: cyclohexane's density; estimated where not
	const chemdata::SpeciesRow *cyclohexane = row_of(*set, "solid_cyclohexane"), *dodecane = row_of(*set, "solid_dodecane");
	REQUIRE(cyclohexane);
	REQUIRE(dodecane);
	CHECK(cyclohexane->density == 0.8456);
	CHECK_FALSE(estimated(*cyclohexane, "density", "melt_density"));
	CHECK_FALSE(estimated(*cyclohexane, "melts", "joback_melting"));
	CHECK(estimated(*cyclohexane, "cp", "kopp"));
	CHECK(estimated(*dodecane, "density", "melt_density"));
	// the rule itself on the one solid measured, and within the 6 % its source gives it
	CHECK(1.12 * row_of(*set, "cyclohexane")->density == doctest::Approx(cyclohexane->density).epsilon(0.06));
}

TEST_CASE("phase family: a liquid a pack brings with its structure alone freezes and boils, by its groups; one with no structure has what it lists (Stage 532)") {
	const auto set = made({ { "species.json", more(toluene()) } });
	const chemdata::SpeciesRow *solid = row_of(*set, "solid_toluene"), *vapour = row_of(*set, "toluene_vapour");
	REQUIRE(solid);
	REQUIRE(vapour);
	CHECK(estimated(*solid, "melts", "joback_melting"));
	CHECK(estimated(*solid, "fusion", "joback_fusion"));
	CHECK(estimated(*vapour, "boils", "joback_boiling"));
	CHECK(estimated(*vapour, "vaporization", "joback_vaporization"));
	CHECK(estimated(*vapour, "air_diffusion", "fuller"));
	for (const char *id : { "toluene_vaporization", "toluene_freezing", "solid_toluene_sublimation" }) {
		INFO(id);
		CHECK(change_of(*set, id) != nullptr);
	}
	// its groups': -CH3, =C< and five =CH- in a ring: 386.4 K (it boils at 383.8) and 195.1 K (it melts at 178.2)
	const chemdata::SpeciesRow *liquid = row_of(*set, "toluene");
	CHECK(liquid->boils.kelvin == doctest::Approx(198.2 + 23.58 + 31.01 + 5 * 26.73).epsilon(1e-9));
	CHECK(liquid->melts.kelvin == doctest::Approx(122.5 - 5.1 + 37.02 + 5 * 8.13).epsilon(1e-9));
	CHECK(std::abs(liquid->boils.kelvin - 383.8) < 10.0);

	// an estimate that would have a liquid solid at 25 C is not used: octanoic acid's groups melt at 340 K (it melts at 290)
	const auto acid = made({ { "species.json", more({ { "id", "octanoic_acid" }, { "formula", "C8H16O2" }, { "phase", "l" }, { "smiles", "CCCCCCCC(=O)O" }, { "density", 0.91 },
																 { "thermo", { { "hf_kj", -636.0 }, { "cp", 298.0 }, { "s0", 388.0 } } } }) } });
	CHECK(row_of(*acid, "solid_octanoic_acid") == nullptr);
	CHECK(row_of(*acid, "octanoic_acid_vapour") != nullptr);

	json bare = toluene();
	bare.erase("smiles");
	const auto without = made({ { "species.json", more(bare) } });
	CHECK(row_of(*without, "solid_toluene") == nullptr);
	CHECK(row_of(*without, "toluene_vapour") == nullptr);
	// measured values in its row come before its groups'
	json told = bare;
	told["melts"] = { { "celsius", -94.95 }, { "kj", 6.64 } };
	told["boils"] = { { "celsius", 110.6 }, { "kj", 33.18 }, { "cp", 103.7 }, { "cm2_s", 0.085 } };
	const auto measured = made({ { "species.json", more(told) } });
	solid = row_of(*measured, "solid_toluene");
	vapour = row_of(*measured, "toluene_vapour");
	REQUIRE(solid);
	REQUIRE(vapour);
	CHECK(vapour->estimated.empty());
	CHECK(vapour->cp == 103.7);
	CHECK(row_of(*measured, "toluene")->melts.kelvin == doctest::Approx(178.2).epsilon(1e-9));
}

TEST_CASE("phase family: what the data lists stands: a solid or a change of phase it has is not made again (Stage 532)") {
	const auto set = made({});
	CHECK(row_of(*set, "solid_water") == nullptr); // ice
	CHECK(change_of(*set, "water_freezing")->family == false);
	CHECK(change_of(*set, "iodine_sublimation")->family == false);
	CHECK(change_of(*set, "ethanol_vaporization")->family == false);
	// a listed sublimation of ice in the family's place, as slow as a file likes
	const auto own = made({ { "reactions.json", [](json &j) {
		j.at("reactions").push_back({ { "id", "ice_goes" }, { "explain", "Ice gives off its vapour." }, { "notice", { { "level", "event" }, { "says", "ice goes" } } }, { "equation", "H2O(s) -> H2O(g)" },
				{ "kinetics", { { "law", "surface" }, { "in", "H2O(s)" }, { "prefactor", 1e-9 }, { "activation_kj", 0.0 } } } });
	} } });
	CHECK(change_of(*own, "ice_goes") != nullptr);
	CHECK(change_of(*own, "ice_sublimation") == nullptr);
	// and a set with no estimators has what it lists and no more (a salt known by its solubility needs the file's laws,
	// Stage 539: here each is given a thermochemistry)
	// (Stage 582: nor the molten metals, whose rows its liquids then name no more)
	chemdata::Files files = with({ { "species.json", [](json &j) {
		for (json &row : j.at("species")) {
			if (row.erase("dissolves") > 0) {
				row.erase("tested"); // (Stage 880: the range of a law it no longer has)
				row["thermo"] = { { "hf_kj", -1000.0 }, { "cp", 100.0 }, { "s0", 100.0 } };
			}
		}
	} }, { "liquids.json", [](json &j) {
		for (const char *key : { "liquids", "pairs" }) {
			json &rows = j.at(key);
			rows.erase(std::remove_if(rows.begin(), rows.end(), [](const json &l) { return l.at("id").get<std::string>().rfind("molten_", 0) == 0; }), rows.end());
		}
	} } });
	const auto read = files.read;
	files.read = [read](std::string_view asked, std::string &out) { return asked != "estimators.json" && read(asked, out); };
	std::string why;
	const auto plain = chemdata::load_tables(files, why);
	REQUIRE_MESSAGE(plain != nullptr, why);
	CHECK(row_of(*plain, "solid_cyclohexane") == nullptr);
	CHECK(row_of(*plain, "molten_lead") == nullptr);
	CHECK(change_of(*plain, "ice_sublimation") == nullptr);
}

TEST_CASE("phase family: a row's \"melts\" or \"boils\" that cannot be is refused with its reason (Stage 532)") {
	const auto row = [](const char *id, const char *key, json value) {
		return [id = std::string(id), key = std::string(key), value](json &j) {
			for (json &s : j.at("species")) {
				if (s.at("id") == id) {
					s[key] = value;
				}
			}
		};
	};
	const std::vector<std::pair<std::string, Change>> bad{
		{ "boils is a liquid's", row("copper", "boils", { { "celsius", 2562.0 }, { "kj", 300.4 } }) },
		{ "melts is a liquid's", row("acetone", "melts", { { "celsius", -94.6 } }) },
		{ "no number of its", row("acetone", "melts", { { "celsius", -94.6 }, { "kj", -5.7 } }) },
		{ "no number of its", row("acetone", "melts", { { "celsius", -94.6 }, { "kj", 5.7 }, { "colour", 1 } }) },
		{ "no number of its", row("acetone", "boils", { { "celsius", 56.0 }, { "kj", 29.1 }, { "supercools", 3 } }) },
		{ "melts is a liquid's", row("acetone", "melts", { { "celsius", -300 }, { "kj", 5.7 } }) },
	};
	for (const auto &[says, change] : bad) {
		std::string why;
		CHECK(chemdata::load_tables(with({ { "species.json", change } }), why) == nullptr);
		INFO(why);
		CHECK(why.find(says) != std::string::npos);
	}
}

TEST_CASE("phase family: a solid whose row says where it melts has its liquid, which melts there exactly with its heat (Stage 582)") {
	const auto melts = [](json value) {
		return [value](json &j) {
			for (json &s : j.at("species")) {
				if (s.at("id") == "copper") {
					s["melts"] = value;
				}
			}
		};
	};
	// copper (CRC Handbook's): its point, its heat of fusion, its liquid's density and heat capacity there
	const auto set = made({ { "species.json", melts({ { "celsius", 1084.62 }, { "kj", 13.26 }, { "density", 7.998 }, { "cp", 32.8 } }) } });
	const chemdata::SpeciesRow *solid = row_of(*set, "copper");
	const chemdata::SpeciesRow *liquid = row_of(*set, "molten_copper");
	REQUIRE(solid != nullptr);
	REQUIRE(liquid != nullptr);
	CHECK(liquid->phase->phase == chem::Phase::Liquid);
	CHECK(liquid->made_from == static_cast<int>(solid - set->species.data()));
	CHECK(liquid->estimated.empty());
	CHECK(liquid->cp == 32.8);
	CHECK(liquid->density == 7.998);
	// the two phases' Gibbs energies meet at the point, where a mole takes the heat given
	const double t = 1084.62 + 273.15, t25 = 298.15, dcp = liquid->cp - solid->cp;
	const double dh = liquid->hf - solid->hf + dcp * (t - t25), ds = liquid->s0 - solid->s0 + dcp * std::log(t / t25);
	CHECK(std::fabs(dh - 13.26e3) < 1e-6);
	CHECK(std::fabs(dh - t * ds) < 1e-6);
	// its freezing is the family's, at that point
	const chemdata::ReactionRow *freezing = change_of(*set, "molten_copper_freezing");
	REQUIRE(freezing != nullptr);
	CHECK(freezing->family);
	// a row that gives no density or heat capacity: each estimated, and said so
	const auto bare = made({ { "species.json", melts({ { "celsius", 1084.62 }, { "kj", 13.26 } }) } });
	const chemdata::SpeciesRow *guessed = row_of(*bare, "molten_copper");
	REQUIRE(guessed != nullptr);
	CHECK(estimated(*guessed, "density", "melt_density"));
	CHECK(estimated(*guessed, "cp", "kopp"));
	CHECK(guessed->density < solid->density); // (a melt stands lighter than its crystal, by the file's share)
	// and where the data lists the liquid, none is made: ice's water stands
	const auto listed = made({ { "species.json", [](json &j) {
		for (json &s : j.at("species")) {
			if (s.at("id") == "ice") {
				s["melts"] = { { "celsius", 0.0 }, { "kj", 6.01 } };
			}
		}
	} } });
	CHECK(row_of(*listed, "molten_ice") == nullptr);
}

TEST_CASE("phase family: a molten metal is seen as a liquid metal, by its solid's measured n + ik; a non-metal's melt has no index from its solid (Stage 582)") {
	const auto set = made({});
	const chem::SpeciesTable &table = set->table();
	const chem::optics::Media &media = table.media();
	for (const char *metal : { "lead", "zinc", "aluminium" }) {
		INFO(metal);
		const chemdata::SpeciesRow *molten = row_of(*set, std::string("molten_") + metal);
		REQUIRE(molten != nullptr);
		const auto liquid = chem::SpeciesId{ static_cast<int32_t>(molten - set->species.data()) };
		const auto solid = chem::SpeciesId{ molten->made_from };
		const chem::optics::Spectrum &n = media.refractive_index(liquid), &k = media.extinction_index(liquid);
		const chem::optics::Spectrum &r = media.spectrum(solid);
		// at every nanometre, Fresnel's reflectance at normal incidence from the liquid's n + ik is its solid's measured
		// reflectance (the solid's read between its points in reflectance, the liquid's in the dielectric function)
		for (size_t i = 0; i < n.size(); i += 20) {
			INFO(static_cast<int>(380 + i));
			CHECK(k[i] > 1.0);
			const double fresnel = ((n[i] - 1.0) * (n[i] - 1.0) + k[i] * k[i]) / ((n[i] + 1.0) * (n[i] + 1.0) + k[i] * k[i]);
			CHECK(fresnel == doctest::Approx(r[i]).scale(0.0).epsilon(0.01));
		}
	}
	// solid mercury's index is its liquid's, the other way (Stage 532); an oil's solid has no extinction of its own
	const chemdata::SpeciesRow *cyclo = row_of(*set, "solid_cyclohexane");
	REQUIRE(cyclo != nullptr);
	CHECK(media.extinction_index(chem::SpeciesId{ static_cast<int32_t>(cyclo - set->species.data()) })[200] == 0.0);
}
