// (PROBE, removed before landing) the colour NAMES the goals' own colour quantity gives liquids with a real dye: bromothymol blue in the
// water and the acid, iodine in the oil; every liquid in a cup of its own, 29 colour goals each.
#include "lab/colour_names.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <sstream>
#include <string>

TEST_CASE("PROBE dye colour names") {
	std::ostringstream out;
	const nlohmann::json base = nlohmann::json::parse(pupil::read("data/puzzles/pour_apart.json"));
	const auto read = [&](const char *name, const nlohmann::json &contents) {
		out << "\n" << name << ":";
		const auto &names = lab::colour_names();
		for (size_t from = 0; from < names.size(); from += 6) {
			nlohmann::json b = base;
			b["goals"] = nlohmann::json::array();
			for (auto &i : b["items"]) {
				if (i["id"] == "cup_a") {
					i["contents"] = contents;
				}
			}
			for (size_t k = from; k < from + 6 && k < names.size(); ++k) {
				b["goals"].push_back({ { "id", "c" + std::to_string(k) }, { "name", names[k] }, { "slot", int(k - from) + 1 }, { "item", "cup_a" },
					{ "terms", nlohmann::json::array({ { { "quantity", { { "what", "colour" }, { "measure", names[k] } } }, { "compare", "at_least" }, { "value", 1 } } }) } });
			}
			std::string why;
			auto l = lab::Lab::open(b.dump(), why);
			if (l == nullptr) {
				out << " refused: " << why;
				return;
			}
			std::string w2;
			l->command(R"({"do":"wait","seconds":3})", w2);
			for (const auto &g : l->view().goals) {
				if (g.met) {
					out << " [" << g.name << "]";
				}
			}
			if (from == 0) {
				for (const auto &i : l->view().items) {
					if (i.id == "cup_a") {
						out << " pH " << (i.ph ? *i.ph : -1.0) << ";";
					}
				}
			}
		}
	};
	using J = nlohmann::json;
	read("water", J{ { "water", { { "g", 50 } } } });
	read("water + BTB 2e-6", J{ { "water", { { "g", 50 } } }, { "sodium_bromothymol_blue_aq", { { "mol", 2e-6 } } } });
	read("water + BTB 2e-6 + NaHCO3 1e-5", J{ { "water", { { "g", 50 } } }, { "sodium_bromothymol_blue_aq", { { "mol", 2e-6 } } }, { "sodium_bicarbonate", { { "mol", 1e-5 } } } });
	read("acid + BTB 1e-6", J{ { "water", { { "g", 20 } } }, { "hydrochloric_acid_aq", { { "mol", 0.02 } } }, { "sodium_bromothymol_blue_aq", { { "mol", 1e-6 } } } });
	read("acid", J{ { "water", { { "g", 20 } } }, { "hydrochloric_acid_aq", { { "mol", 0.02 } } } });
	read("oil", J{ { "cyclohexane", { { "g", 23 } } } });
	read("oil + iodine_l 6e-4", J{ { "cyclohexane", { { "g", 23 } } }, { "iodine_l", { { "mol", 6e-4 } } } });
	read("oil + iodine_l 2e-4", J{ { "cyclohexane", { { "g", 23 } } }, { "iodine_l", { { "mol", 2e-4 } } } });
	CHECK_MESSAGE(false, out.str());
}
