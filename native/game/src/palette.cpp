// The author mode's palette (Stage 220, GAME_SPEC §13.11; docs/TDD_220_AUTHOR_MODE.md)
#include "lab/palette.hpp"

#include "lab/palette_data.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab {

using nlohmann::json;

namespace {

std::string spaced(std::string_view id) {
	std::string out(id);
	if (out.size() > 3 && out.compare(out.size() - 3, 3, "_aq") == 0) {
		out.resize(out.size() - 3);
	}
	std::replace(out.begin(), out.end(), '_', ' ');
	return out;
}

} // namespace

json empty_bench() {
	return json::parse(palette_data::PALETTE_JSON).at("bench");
}

bool jar_holds(const chem::SpeciesDef &s) {
	return !s.wall && !s.retired && s.charge == 0 && s.has_thermo;
}

// (Stage 546) a dissolved species so heavy that a jar's moles of it would not go into its water
static bool heavy(const chem::SpeciesTable &table, chem::SpeciesId id) {
	static const double over = json::parse(palette_data::PALETTE_JSON).at("jars").at("aqueous").at("heavy_g_mol").get<double>();
	return table.species(id).phase == chem::Phase::Aqueous && static_cast<double>(table.molar_mass_ug(id)) * 1e-6 > over;
}

json jar_amount(const chem::SpeciesTable &table, std::string_view species) {
	const chem::SpeciesId id = table.find(species);
	if (!table.has(id) || !jar_holds(table.species(id))) {
		return json();
	}
	const json jars = json::parse(palette_data::PALETTE_JSON).at("jars");
	switch (table.species(id).phase) {
	case chem::Phase::Solid:
		for (const json &fine : jars.at("solid").at("own_grains")) { // (Stage 1166: a clay is sold as its own fine grains)
			const chem::SpeciesDef &def = table.species(id);
			if (fine.get_ref<const std::string &>() == species && def.grain > 0.0) { // (Stage 1216: a json beside a string_view is ambiguous on Windows)
				const double g = jars.at("solid").at("g").get<double>(), m3 = g / (static_cast<double>(table.molar_mass_ug(id)) * 1e-6) * def.molar_volume;
				return { { "g", g }, { "particles", static_cast<int64_t>(m3 / (3.14159265358979323846 / 6.0 * def.grain * def.grain * def.grain)) } };
			}
		}
		return { { "g", jars.at("solid").at("g") }, { "particles", jars.at("solid").at("particles") } };
	case chem::Phase::Liquid:
		return { { "g", jars.at("liquid").at("g") } };
	case chem::Phase::Aqueous:
		if (heavy(table, id)) { // (Stage 546: a protein: so many grams, not so many moles)
			return { { "g", jars.at("aqueous").at("heavy_g") } };
		}
		return { { "mol", jars.at("aqueous").at("mol") } };
	case chem::Phase::Gas:
		return { { "mol", jars.at("gas").at("mol") } };
	}
	return json();
}

std::vector<json> palette(const chem::SpeciesTable &table) {
	const json data = json::parse(palette_data::PALETTE_JSON);
	std::vector<json> out(data.at("items").begin(), data.at("items").end());
	const json &jars = data.at("jars");
	const auto vessel = [](const json &rule, const std::string &id) {
		return json{ { "id", id }, { "kind", "vessel" }, { "glassware", rule.at("glassware") }, { "volume_ml", rule.at("volume_ml") }, { "wall", rule.at("wall") },
			{ "wall_g", rule.at("wall_g") } };
	};
	for (const chem::SpeciesDef &s : table.all_species()) {
		if (!jar_holds(s)) {
			continue;
		}
		const std::string id(s.id);
		const json amount = jar_amount(table, id);
		const char *rule = s.phase == chem::Phase::Solid ? "solid" : s.phase == chem::Phase::Liquid ? "liquid" : s.phase == chem::Phase::Aqueous ? "aqueous" : "gas";
		const json &r = jars.at(rule);
		json jar = vessel(r, id);
		jar["contents"] = { { id, amount } };
		if (s.phase == chem::Phase::Aqueous) {
			// the jar's own water, then its species (as before: the water first)
			jar["contents"] = { { "water", { { "g", r.at("water_g") } } }, { id, amount } };
			char molar[32];
if (heavy(table, table.find(s.id))) {
				std::snprintf(molar, sizeof molar, "%g g/L", std::round(r.at("heavy_g").get<double>() / (r.at("water_g").get<double>() / 1000.0) * 10.0) / 10.0);
			} else {
				std::snprintf(molar, sizeof molar, "%g M", std::round(r.at("mol").get<double>() / (r.at("water_g").get<double>() / 1000.0) * 100.0) / 100.0);
			}
			jar["label"] = spaced(id) + ", " + molar;
		}
		out.push_back(std::move(jar));
	}
	return out;
}

json with_palette(const json &file, const std::vector<json> &entries, std::vector<std::string> &added) {
	json out = file;
	if (!out.contains("items") || !out.at("items").is_array()) {
		out["items"] = json::array();
	}
	std::vector<std::string> taken;
	for (const json &j : out.at("items")) {
		taken.push_back(j.value("id", ""));
	}
	if (out.contains("goals") && out.at("goals").is_array()) {
		for (const json &g : out.at("goals")) {
			taken.push_back(g.value("id", ""));
		}
	}
	added.clear();
	for (const json &e : entries) {
		const std::string base = e.at("id").get<std::string>();
		std::string id = base;
		for (int n = 2; std::find(taken.begin(), taken.end(), id) != taken.end(); ++n) {
			id = base + std::to_string(n);
		}
		json supply = e;
		supply["id"] = id;
		supply.erase("at");
		out.at("items").push_back(std::move(supply));
		taken.push_back(id);
		added.push_back(id);
	}
	return out;
}

json without_palette(json bench, const std::vector<std::string> &added, const json &limits) {
	if (bench.contains("items") && bench.at("items").is_array()) {
		json kept = json::array();
		for (const json &j : bench.at("items")) {
			const std::string id = j.value("id", "");
			if (!j.contains("at") && std::find(added.begin(), added.end(), id) != added.end()) {
				continue; // a palette entry nobody took
			}
			kept.push_back(j);
		}
		bench["items"] = std::move(kept);
	}
	bench.erase("limits");
	if (!limits.is_null()) {
		bench["limits"] = limits;
	}
	return bench;
}

} // namespace lab
