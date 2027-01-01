// (Stage 1654, Watch's finding after Stage 890: a dish boiled dry stands near 130 C and 2 mL of cold water from the next cup breaks
// it) A puzzle whose bench has ONE dish and whose solution boils drops of several cups dry one after another tells the player to let
// the dish cool between them: its hints and its explanation. The walks of test_puzzles_1334.cpp and test_puzzles_1528.cpp wait
// until the dish is under 60 C; the texts say so.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <bit>
#include <cstdint>
#include <string>
#include <vector>

TEST_CASE("puzzle texts: the puzzles that boil several cups dry in one dish say to let the dish cool between them (Stage 1654)") {
	const nlohmann::json catalogue = nlohmann::json::parse(pupil::read("data/puzzles.json"));
	int seen = 0;
	for (const nlohmann::json &e : catalogue.at("experiments")) {
		const std::string id = e.at("id").get<std::string>();
		if (id != "salt_from_two") {
			continue;
		}
		++seen;
		std::string hints;
		for (const nlohmann::json &h : e.at("hints")) {
			hints += h.get<std::string>() + " ";
		}
		// (the words "dish cool": 41's ice-bath step already said "let it cool", which is not the dish)
		CHECK_MESSAGE(hints.find("dish cool") != std::string::npos, id << "'s hints do not say to let the dish cool");
		CHECK_MESSAGE(e.at("explain").get<std::string>().find("dish cool") != std::string::npos, id << "'s explanation does not say it");
	}
	CHECK(seen == 1); // (Stage 1795: 27's and 41's dish is of quartz, and needs no cooling)
}

TEST_CASE("puzzle dish: the quartz dish of 27 and 41 stands the full flame boiled dry, and the next cup's cold drops at once, cup after cup; the drops of salt water leave a crust and water none (Stage 1795)") {
	struct Row {
		const char *bench;
		std::vector<std::string> cups;
		std::vector<bool> salt;
	};
	const Row rows[] = { { "data/puzzles/hold_salt.json", { "cup_1", "cup_2", "cup_3", "cup_4", "cup_5", "cup_6" }, { true, false, true, false, true, false } },
		{ "data/puzzles/four_clear_cups.json", { "cup_c", "cup_d", "cup_e" }, { true, false, true } } };
	for (const Row &r : rows) {
		CAPTURE(r.bench);
		std::string why;
		auto l = lab::Lab::open(pupil::read(r.bench), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		const auto must = [&](const nlohmann::json &c) { REQUIRE_MESSAGE(l->command(c.dump(), why), c.dump() << ": " << why); };
		const auto dish = [&] {
			for (const lab::ItemView &v : l->view().items) {
				if (v.id == "dish") {
					return v;
				}
			}
			FAIL("no dish");
			return lab::ItemView{};
		};
		const auto crust = [&] { return lab::grams(dish(), "sodium_chloride") + lab::grams(dish(), "potassium_nitrate"); };
		for (size_t i = 0; i < r.cups.size(); ++i) {
			CAPTURE(r.cups[i]);
			const double before = crust();
			must({ { "do", "pour" }, { "from", r.cups[i] }, { "to", "dish" }, { "ml", 2 } });
			must({ { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } });
			must({ { "do", "valve" }, { "burner", "burner" }, { "to", 1 } });
			must({ { "do", "wait_until" }, { "item", "dish" }, { "species", "water" }, { "below_g", 0.01 }, { "timeout", 3000 } });
			must({ { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
			must({ { "do", "unheat" }, { "burner", "burner" } });
			CHECK_FALSE(dish().cracked);
			CHECK_FALSE(dish().burst);
			CHECK(dish().strain < 0.5); // (never even warned)
			CHECK((crust() > before + 0.01) == r.salt[i]);
		}
	}
}

TEST_CASE("puzzle dish: left dry over the full flame for twenty minutes, the quartz dish takes the next cup's cold 2 mL at once, every cup in turn, and then 20 mL (Stage 1813)") {
	struct Row {
		const char *bench;
		std::vector<std::string> cups;
		std::string full; // (a cup with 20 mL left)
	};
	const Row rows[] = { { "data/puzzles/hold_salt.json", { "cup_1", "cup_2", "cup_3", "cup_4", "cup_5", "cup_6" }, "cup_5" },
		{ "data/puzzles/four_clear_cups.json", { "cup_a", "cup_b", "cup_c", "cup_d", "cup_e" }, "cup_e" } };
	for (const Row &r : rows) {
		CAPTURE(r.bench);
		std::string why;
		auto l = lab::Lab::open(pupil::read(r.bench), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		const auto must = [&](const nlohmann::json &c) { REQUIRE_MESSAGE(l->command(c.dump(), why), c.dump() << ": " << why); };
		const auto dish = [&] {
			for (const lab::ItemView &v : l->view().items) {
				if (v.id == "dish") {
					return v;
				}
			}
			FAIL("no dish");
			return lab::ItemView{};
		};
		// the most its glass has held since the bench was opened, as the lab keeps it at its every read (the save's word; the
		// view tells only the last read)
		const auto most = [&] {
			const nlohmann::json bench = nlohmann::json::parse(l->save()).at("bench");
			for (const nlohmann::json &v : bench.at("items")) {
				if (v.at("id") == "dish") {
					// (a number in the save is its 64 bits, in hexadecimal after an f)
					return v.contains("strain_most") ? std::bit_cast<double>(static_cast<uint64_t>(std::stoull(v.at("strain_most").get<std::string>().substr(1), nullptr, 16))) : 0.0;
				}
			}
			FAIL("no dish");
			return 0.0;
		};
		// cold water onto the hot dry dish, all at once
		const auto cold = [&](const std::string &cup, double ml) {
			const double floor = dish().wall_c[0], before = most();
			must({ { "do", "pour" }, { "from", cup }, { "to", "dish" }, { "ml", ml } });
			must({ { "do", "wait" }, { "seconds", 20 } });
			MESSAGE(std::string(r.bench) << ": " << ml << " mL of " << cup << " onto its floor at " << floor << " C: the most so far " << 100.0 * before << " % of what cracks it, then " << 100.0 * most() << " %");
			CHECK(floor > 400.0); // (far hotter than what it boils)
			CHECK_FALSE(dish().cracked);
			CHECK_FALSE(dish().burst);
		};
		must({ { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } });
		must({ { "do", "valve" }, { "burner", "burner" }, { "to", 1 } });
		must({ { "do", "wait" }, { "seconds", 1200 } });
		for (const std::string &cup : r.cups) {
			cold(cup, 2);
			must({ { "do", "wait" }, { "seconds", 300 } });
		}
		must({ { "do", "wait" }, { "seconds", 900 } });
		cold(r.full, 20);
	}
}
