// Several grain sizes settling in a vessel (GAME_SPEC §6, Sizes settling; Stage 513, docs/TDD_513_SIZES_SETTLE.md).
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

std::string vessel(const std::string &id, int col, const std::string &contents, const std::string &glass = R"("beaker", "volume_ml": 250)") {
	return R"({"id": ")" + id + R"(", "kind": "vessel", "glassware": )" + glass + R"(, "wall": "glass", "wall_g": 80, "at": [)" + std::to_string(col) + R"(, 7], "contents": )" + contents + "}";
}
std::unique_ptr<lab::Lab> open(const std::string &items) {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + items + "]}", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}
void wait(lab::Lab &l, double seconds) {
	ok(l, json{ { "do", "wait" }, { "seconds", seconds } }.dump());
}
lab::ItemView item(lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no item " << id);
	return {};
}
double width_um(double cm3, double grains) {
	return grains > 0.0 ? 1e4 * std::cbrt(cm3 / grains * 6.0 / 3.14159265358979323846) : 0.0;
}
// so many grains of malachite (4.0 g/cm^3) of a width in a gram
std::string malachite(double g, double um) {
	const double cm = um * 1e-4;
	return json{ { "malachite", { { "g", g }, { "particles", static_cast<int64_t>(g / 4.05 / (3.14159265358979323846 / 6.0 * cm * cm * cm)) } } } }.dump();
}
// 1 g of each width tipped into 200 mL of water and stirred up, the stirrer then stopped
std::unique_ptr<lab::Lab> stirred(const std::vector<double> &um, bool tall = false) {
	std::string items = vessel("both", 2, tall ? R"({"water": {"g": 90}})" : R"({"water": {"g": 200}})", tall ? R"("measuring_cylinder", "volume_ml": 100)" : R"("beaker", "volume_ml": 250)");
	for (size_t k = 0; k < um.size(); ++k) {
		items += "," + vessel("jar" + std::to_string(k), 7 + 5 * static_cast<int>(k), malachite(1.0, um[k]));
	}
	auto l = open(items);
	for (size_t k = 0; k < um.size(); ++k) {
		ok(*l, R"({"do": "tip", "species": "malachite", "from": "jar)" + std::to_string(k) + R"(", "to": "both", "all": true})");
	}
	ok(*l, R"({"do": "stir", "vessel": "both", "on": true})");
	wait(*l, 60);
	ok(*l, R"({"do": "stir", "vessel": "both", "on": false})");
	return l;
}

} // namespace

TEST_CASE("sizes settle: one solid in two sizes stirred up and left: the coarse down first, in minutes, the fine after it; its bed the coarse under the fine, each its own grains; saved halfway, the same (Stage 513)") {
	auto l = stirred({ 120.0, 30.0 });
	const lab::ItemView up = item(*l, "both");
	MESSAGE("stirred: held up " << up.suspended);
	REQUIRE(up.suspended > 0.95);
	double grains = 0.0, coarse_all = 0.0;
	for (const lab::ItemView::Held &h : up.held_sizes) {
		grains += h.grains;
		coarse_all += width_um(h.cm3, h.grains) > 60.0 ? h.cm3 : 0.0;
	}
	for (const auto &s : up.strata) {
		grains += s.grains[0];
	}
	REQUIRE(coarse_all > 0.0);
	double half_s = 0.0, last = up.suspended, coarse_gone = 0.0, all_gone = 0.0;
	std::string told;
	for (int k = 1; k <= 600 && !(all_gone > 0.0); ++k) {
		wait(*l, 1);
		const lab::ItemView v = item(*l, "both");
		double coarse = 0.0;
		for (const lab::ItemView::Held &h : v.held_sizes) {
			coarse += width_um(h.cm3, h.grains) > 60.0 ? h.cm3 : 0.0;
		}
		CHECK(v.suspended <= last + 1e-9);
		last = v.suspended;
		// (what has landed is no more grains than there are, of no width but its sizes')
		double landed = 0.0;
		for (const auto &s : v.strata) {
			landed += s.grains[0];
			CHECK(width_um(s.solids[0].second, s.grains[0]) > 25.0);
			CHECK(width_um(s.solids[0].second, s.grains[0]) < 130.0);
		}
		CHECK(landed <= grains * (1.0 + 1e-6));
		if (k % 10 == 0) {
			told += " " + std::to_string(k) + " s: " + std::to_string(v.suspended) + " (coarse " + std::to_string(coarse) + " cm3)";
		}
		half_s = !(half_s > 0.0) && v.suspended < 0.5 ? k : half_s;
		coarse_gone = !(coarse_gone > 0.0) && !(coarse > 0.01 * coarse_all) ? k : coarse_gone;
		all_gone = !(v.suspended > 0.0) ? k : 0.0;
		if (coarse_gone > 0.0 && coarse_gone == k) {
			std::string why;
			auto again = lab::Lab::load(l->save(), why);
			REQUIRE_MESSAGE(again != nullptr, why);
			CHECK(again->digest() == l->digest());
			wait(*again, 20);
			wait(*l, 20);
			k += 20;
			CHECK(again->digest() == l->digest());
			last = item(*l, "both").suspended;
		}
	}
	MESSAGE("down:" << told << "; coarse gone at " << coarse_gone << " s, all at " << all_gone << " s");
	CHECK(coarse_gone > 0.0);
	CHECK(all_gone > 3.0 * coarse_gone); // (both were held up while the liquid's turning died down)
	const lab::ItemView v = item(*l, "both");
	REQUIRE(v.strata.size() >= 2);
	const auto wide = [&](const lab::ItemView::Stratum &s) { return width_um(s.solids[0].second, s.grains[0]); };
	for (const auto &s : v.strata) {
		MESSAGE("stratum " << s.cm3 << " cm3 of " << wide(s) << " um");
	}
	CHECK(wide(v.strata.front()) > 2.0 * wide(v.strata.back()));
	CHECK(wide(v.strata.back()) > 29.0); // (the fine, and the last of the coarse that fell among them)
	CHECK(wide(v.strata.back()) < 36.0);
	CHECK(std::fabs(wide(v.strata.front()) - 120.0) < 5.0);
}

TEST_CASE("sizes settle: by height: under way, the top of the cloud is the fine grains' alone, what shades there less than under the coarse's front; no size of it lost (Stage 513)") {
	auto l = stirred({ 60.0, 30.0 }, true);
	bool seen = false;
	std::string told;
	for (int k = 0; k < 160; ++k) {
		wait(*l, 0.5);
		const lab::ItemView v = item(*l, "both");
		if (v.held_by_height.empty() || v.held_sizes.size() < 2) {
			continue;
		}
		double held = 0.0;
		for (const lab::ItemView::Held &h : v.held_sizes) {
			held += h.cm3;
		}
		CHECK(held == doctest::Approx(v.suspended * v.solid_ml).epsilon(1e-6));
		double mean = 0.0;
		for (const float x : v.held_by_height) {
			mean += static_cast<double>(x) / lab::ItemView::HELD_SAMPLES;
		}
		CHECK(mean == doctest::Approx(1.0).epsilon(1e-3)); // (over theirs mixed through: their mean one)
		const float low = v.held_by_height[8], high = v.held_by_height[48];
		told += " " + std::to_string(0.5 * (k + 1)) + " s: " + std::to_string(low) + " / " + std::to_string(high);
		seen = seen || (high > 0.0f && low > 1.15f * high);
	}
	MESSAGE("an eighth up / three quarters up:" << told);
	CHECK(seen);
}

TEST_CASE("sizes settle: one solid of one size settles as it did, with no clock of its sizes (Stage 513)") {
	auto l = open(vessel("one", 2, R"({"water": {"g": 200}})") + "," + vessel("jar", 8, malachite(1.0, 60.0)));
	ok(*l, R"({"do": "tip", "species": "malachite", "from": "jar", "to": "one", "all": true})");
	ok(*l, R"({"do": "stir", "vessel": "one", "on": true})");
	wait(*l, 30);
	ok(*l, R"({"do": "stir", "vessel": "one", "on": false})");
	for (int k = 0; k < 20; ++k) {
		wait(*l, 1);
		CHECK(item(*l, "one").held_sizes.empty());
	}
	CHECK(l->save().find("\"falling\"") == std::string::npos);
}

TEST_CASE("sizes settle: poured off settled coarse grains, the cloudy liquid takes the fines it holds up and none of the coarse; each grain counted once (Stage 513)") {
	// 60 um grains and 30 um ones in a cylinder: the coarse down, the fine still half up, the liquid is poured into a beaker
	const std::string items = vessel("both", 2, R"({"water": {"g": 90}})", R"("measuring_cylinder", "volume_ml": 100)") + "," + vessel("jar0", 7, malachite(1.0, 60.0)) + "," + vessel("jar1", 12, malachite(1.0, 30.0)) + "," + vessel("off", 18, "{}");
	auto l = open(items);
	ok(*l, R"({"do": "tip", "species": "malachite", "from": "jar0", "to": "both", "all": true})");
	ok(*l, R"({"do": "tip", "species": "malachite", "from": "jar1", "to": "both", "all": true})");
	ok(*l, R"({"do": "stir", "vessel": "both", "on": true})");
	wait(*l, 60);
	ok(*l, R"({"do": "stir", "vessel": "both", "on": false})");
	const auto coarse_held = [&] {
		double cm3 = 0.0;
		for (const lab::ItemView::Held &h : item(*l, "both").held_sizes) {
			cm3 += width_um(h.cm3, h.grains) > 45.0 ? h.cm3 : 0.0;
		}
		return cm3;
	};
	int waited = 0;
	for (; waited < 200 && (item(*l, "both").held_sizes.empty() || coarse_held() > 0.0); ++waited) {
		wait(*l, 1);
	}
	const lab::ItemView before = item(*l, "both");
	MESSAGE("the coarse down after " << waited << " s, held up " << before.suspended);
	REQUIRE(before.suspended > 0.01);
	ok(*l, R"({"do": "hold", "item": "both", "over": "off"})");
	ok(*l, R"({"do": "pour", "from": "both", "rate": 1})");
	std::string why;
	for (int k = 0; k < 60 * 60 && item(*l, "off").liquid_ml < 60.0; ++k) { // (by hand: tilted until its cloud has run)
		REQUIRE(l->advance(1, why));
	}
	ok(*l, R"({"do": "pour", "from": "both", "rate": 0})");
	wait(*l, 2);
	MESSAGE("poured: left " << item(*l, "both").liquid_ml << " mL, held up " << item(*l, "both").suspended << "; off " << item(*l, "off").liquid_ml << " mL, " << item(*l, "off").solid_ml << " of solid");
	const auto grains = [&](const std::string &id) {
		std::vector<std::pair<double, double>> out; // (each size: its width, how many)
		const json report = json::parse(l->report());
		for (const json &v : report.at("items")) {
			if (v.at("id") != id) {
				continue;
			}
			for (const json &row : v.at("contents")) {
				if (row.value("species", std::string()) == "malachite") {
					if (row.contains("sizes")) {
						for (const json &of : row.at("sizes")) {
							out.emplace_back(of.at("size_um").get<double>(), of.at("particles").get<double>());
						}
					} else {
						out.emplace_back(row.at("size_um").get<double>(), row.at("particles").get<double>());
					}
				}
			}
		}
		return out;
	};
	double fine_off = 0.0, coarse_off = 0.0, coarse_left = 0.0, all_of = 0.0;
	for (const auto &[um, n] : grains("off")) {
		(um > 45.0 ? coarse_off : fine_off) += n;
		all_of += n;
	}
	for (const auto &[um, n] : grains("both")) {
		coarse_left += um > 45.0 ? n : 0.0;
		all_of += n;
	}
	MESSAGE("poured off: " << fine_off << " fine, " << coarse_off << " coarse; left: " << coarse_left << " coarse");
	CHECK(fine_off > 1000.0);
	CHECK(coarse_off == 0.0);
	CHECK(coarse_left > 2.0e6);
	const double tipped = 1.0 / 4.05 * 6.0 / 3.14159265358979323846 * (1.0 / std::pow(60e-4, 3.0) + 1.0 / std::pow(30e-4, 3.0));
	CHECK(all_of == doctest::Approx(tipped).epsilon(1e-4));
}

TEST_CASE("sizes settle: the clear top of the coarse poured off, the fines of it go and the coarse still falling stay as many as they were (Stage 513)") {
	// 60 um grains and 30 um ones in a cylinder, the coarse's front a third of the way down: its top quarter poured off,
	// beside a cylinder let be for as long
	const auto set = [] {
		auto l = open(vessel("both", 2, R"({"water": {"g": 90}})", R"("measuring_cylinder", "volume_ml": 100)") + "," + vessel("jar0", 7, malachite(1.0, 60.0)) + "," + vessel("jar1", 12, malachite(1.0, 30.0)) + "," + vessel("off", 18, "{}"));
		ok(*l, R"({"do": "tip", "species": "malachite", "from": "jar0", "to": "both", "all": true})");
		ok(*l, R"({"do": "tip", "species": "malachite", "from": "jar1", "to": "both", "all": true})");
		ok(*l, R"({"do": "stir", "vessel": "both", "on": true})");
		wait(*l, 60);
		ok(*l, R"({"do": "stir", "vessel": "both", "on": false})");
		wait(*l, 40);
		return l;
	};
	const auto held = [](lab::Lab &l, bool coarse) {
		double cm3 = 0.0;
		for (const lab::ItemView::Held &h : item(l, "both").held_sizes) {
			cm3 += (width_um(h.cm3, h.grains) > 45.0) == coarse ? h.cm3 : 0.0;
		}
		return cm3;
	};
	auto poured = set(), let_be = set();
	const double coarse = held(*poured, true), fine = held(*poured, false);
	REQUIRE(coarse > 0.02);
	ok(*poured, R"({"do": "hold", "item": "both", "over": "off"})");
	ok(*poured, R"({"do": "pour", "from": "both", "rate": 1})");
	std::string why;
	for (int k = 0; k < 60 * 60 && item(*poured, "off").liquid_ml < 20.0; ++k) {
		REQUIRE(poured->advance(1, why));
		REQUIRE(let_be->advance(1, why));
	}
	ok(*poured, R"({"do": "pour", "from": "both", "rate": 0})");
	wait(*poured, 2); // (what is in the air lands)
	wait(*let_be, 2);
	const double off = item(*poured, "off").solid_ml;
	MESSAGE("held: coarse " << coarse << ", fine " << fine << " cm3; " << off << " cm3 poured off with " << item(*poured, "off").liquid_ml << " mL; then coarse " << held(*poured, true) << " where let be " << held(*let_be, true) << ", fine " << held(*poured, false) << " where let be " << held(*let_be, false));
	CHECK(off > 0.01);
	CHECK(held(*poured, true) == doctest::Approx(held(*let_be, true)).epsilon(0.05));
	CHECK(held(*poured, false) + off == doctest::Approx(held(*let_be, false)).epsilon(0.05));
}

TEST_CASE("sizes settle: a jar set out in several sizes holds each, by weight; what is tipped from it keeps them; with sizes off, one size of as many grains; a bench that cannot be is refused, with why (Stage 522)") {
	const std::string mixed = R"({"polystyrene": {"g": 0.5, "sizes": [{"um": 120, "share": 2}, {"um": 60, "share": 1}, {"um": 40, "share": 1}]}})";
	const auto sizes = [](lab::Lab &l, const std::string &id) {
		const json report = json::parse(l.report()); // (kept while it is read)
		for (const json &i : report.at("items")) {
			if (i.at("id") != id) {
				continue;
			}
			for (const json &c : i.at("contents")) {
				if (c.at("species") == "polystyrene") {
					return c;
				}
			}
		}
		return json();
	};
	auto l = open(vessel("jar", 2, mixed) + "," + vessel("into", 9, R"({"water": {"g": 100}})"));
	const json jar = sizes(*l, "jar");
	MESSAGE(jar.dump());
	REQUIRE(jar.at("sizes").size() == 3);
	const double um[] = { 120.0, 60.0, 40.0 }, share[] = { 0.5, 0.25, 0.25 };
	for (size_t k = 0; k < 3; ++k) {
		CHECK(std::abs(jar.at("sizes")[k].at("size_um").get<double>() / um[k] - 1.0) < 2e-3);
		CHECK(std::abs(jar.at("sizes")[k].at("share").get<double>() / share[k] - 1.0) < 1e-6);
	}
	ok(*l, R"({"do": "tip", "species": "polystyrene", "from": "jar", "to": "into", "all": true})");
	wait(*l, 5);
	CHECK(sizes(*l, "into").at("sizes").size() == 3);
	std::string why;
	auto one = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "knobs": {"kinetics.sizes": false}, "items": [)" + vessel("jar", 2, mixed) + "]}", why);
	REQUIRE_MESSAGE(one != nullptr, why);
	wait(*one, 0.1); // (a knob is taken up as the lab steps)
	CHECK(!sizes(*one, "jar").contains("sizes"));
	CHECK(sizes(*one, "jar").at("particles") == jar.at("particles"));
	const auto refused = [&](const std::string &contents) {
		why.clear();
		return lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [)" + vessel("jar", 2, contents) + "]}", why) == nullptr && !why.empty();
	};
	CHECK(refused(R"({"polystyrene": {"g": 1, "particles": 10, "sizes": [{"um": 60, "share": 1}]}})"));
	CHECK(refused(R"({"polystyrene": {"g": 1, "sizes": []}})"));
	CHECK(refused(R"({"polystyrene": {"g": 1, "sizes": [{"um": 0, "share": 1}]}})"));
	CHECK(refused(R"({"water": {"g": 1, "sizes": [{"um": 60, "share": 1}]}})"));
	MESSAGE(why);
}

TEST_CASE("sizes settle: where a cloud's top stands is read on its vessel's scale: it comes down at its grains' hindered speed, slower the more there is, to its sediment's level (Stage 522)") {
	// (acrylic beads of one size, 60 um, in a 100 mL cylinder at 1 and at 12 % of it by volume)
	std::vector<double> speeds;
	for (const double g : { 1.3, 14.6 }) {
		const double cm = 60e-4;
		auto l = open(vessel("cylinder", 2, json{ { "water", { { "g", 88 } } }, { "pmma", { { "g", g }, { "particles", static_cast<int64_t>(g / 1.19 / (3.14159265358979323846 / 6.0 * cm * cm * cm)) } } } }.dump(), R"("measuring_cylinder", "volume_ml": 100)"));
		ok(*l, R"({"do": "stir", "vessel": "cylinder", "on": true})");
		wait(*l, 60);
		const double whole = item(*l, "cylinder").cloud_ml, all = item(*l, "cylinder").condensed_ml;
		CHECK(whole == doctest::Approx(all).epsilon(0.02));
		ok(*l, R"({"do": "stir", "vessel": "cylinder", "on": false})");
		std::vector<double> at;
		std::string told;
		double last = all;
		for (int k = 0; k < 1200; ++k) {
			wait(*l, 1);
			const lab::ItemView v = item(*l, "cylinder");
			CHECK(v.cloud_ml >= 0.0);
			CHECK(v.cloud_ml <= last + 1e-6);
			last = v.cloud_ml;
			at.push_back(last);
			if (k % 100 == 0) {
				told += " " + std::to_string(last);
			}
			const auto read = lab::measure(l->view(), lab::Quantity{ "cylinder", "cloud_ml", "g" });
			REQUIRE(read);
			CHECK(*read == last);
		}
		MESSAGE(g << " g, its cloud's top each 100 s, mL:" << told);
		// (its fall from three quarters of the height to half of it)
		double from = 0.0, to = 0.0;
		for (size_t k = 0; k < at.size(); ++k) {
			from = !(from > 0.0) && at[k] < 0.75 * all ? static_cast<double>(k) : from;
			to = !(to > 0.0) && at[k] < 0.5 * all ? static_cast<double>(k) : to;
		}
		REQUIRE(to > from);
		speeds.push_back(0.25 * all / (to - from));
		const lab::ItemView v = item(*l, "cylinder");
		CHECK(v.suspended < 1e-6);
		CHECK(v.cloud_ml == doctest::Approx(v.solid_ml / v.bed_share).epsilon(0.02)); // its sediment
	}
	const double phi[2] = { 1.3 / 1.19 / 89.25, 14.6 / 1.19 / 100.4 };
	MESSAGE("falls " << speeds[0] << " and " << speeds[1] << " mL/s");
	CHECK(speeds[1] / speeds[0] == doctest::Approx(std::pow((1.0 - phi[1]) / (1.0 - phi[0]), 4.65)).epsilon(0.05));
}

TEST_CASE("sizes settle: a crowded cloud, most of whose grains fall alone, falls slower by how crowded it is all the way down, as Richardson and Zaki's law has it (Stage 513)") {
	// acrylic beads of 60 um (a hundredth of them in flocs) in a 100 mL cylinder, at 1 and at 12 % of it by volume: how long
	// from three quarters held up to a quarter, over how much of the cloud that is. (They take minutes: the stirrer's swirl,
	// which holds them up as it dies, is long gone)
	std::vector<double> rates;
	std::vector<double> share;
	for (const double g : { 1.3, 14.6 }) {
		const double water = 88.0;
		const double cm = 60e-4;
		auto l = open(vessel("cylinder", 2, json{ { "water", { { "g", water } } }, { "pmma", { { "g", g }, { "particles", static_cast<int64_t>(g / 1.19 / (3.14159265358979323846 / 6.0 * cm * cm * cm)) } } } }.dump(), R"("measuring_cylinder", "volume_ml": 100)"));
		ok(*l, R"({"do": "stir", "vessel": "cylinder", "on": true})");
		wait(*l, 60);
		REQUIRE(item(*l, "cylinder").suspended > 0.99);
		ok(*l, R"({"do": "stir", "vessel": "cylinder", "on": false})");
		double from = 0.0, to = 0.0;
		for (int k = 1; k < 4000 && !(to > 0.0); ++k) {
			wait(*l, 0.5);
			const double held = item(*l, "cylinder").suspended;
			from = !(from > 0.0) && held < 0.75 ? 0.5 * k : from;
			to = held < 0.25 ? 0.5 * k : to;
		}
		REQUIRE(to > from);
		const lab::ItemView v = item(*l, "cylinder");
		share.push_back(v.solid_ml / v.condensed_ml);
		// (what is held goes as the cloud's depth, and the bed rises to meet it: Kynch's shock, 1 / (1 - phi / packing))
		rates.push_back(0.5 * v.condensed_ml * (1.0 - share.back() / 0.5) / (to - from));
	}
	const double slower = std::pow((1.0 - share[1]) / (1.0 - share[0]), 4.65);
	MESSAGE("at " << share[0] << " and " << share[1] << " of it: " << rates[0] << " and " << rates[1] << " mL/s, " << rates[1] / rates[0] << " of it; Richardson and Zaki's " << slower);
	CHECK(rates[1] / rates[0] == doctest::Approx(slower).epsilon(0.07));
}

TEST_CASE("sizes settle: in a tube with a conical tip what comes down on its wall slides to its bed: a cloud keeps its share as it falls, and spun, thins by how much further out it stands; of one size and of two the same (Stage 522)") {
	const lab::glass::Vessel *tube = lab::glass::find("centrifuge_tube", 15);
	REQUIRE(tube != nullptr);
	for (const bool two : { false, true }) {
		CAPTURE(two);
		// (two widths a tenth apart: near enough one that they fall alike)
		const auto beads = [&](double um) {
			return json{ { "water", { { "g", 13.0 } } }, { "polystyrene", { { "g", 0.05 }, { "sizes", two ? json::array({ { { "um", um }, { "share", 1 } }, { { "um", 1.1 * um }, { "share", 1 } } }) : json::array({ { { "um", um }, { "share", 1 } } }) } } } }.dump();
		};
		const std::string glass = R"("centrifuge_tube", "volume_ml": 15)";
		const auto let_go = [&](lab::Lab &l) {
			ok(l, R"({"do": "stir", "vessel": "tube", "on": true})");
			wait(l, 30);
			CHECK(item(l, "tube").suspended == doctest::Approx(1.0));
			ok(l, R"({"do": "stir", "vessel": "tube", "on": false})");
		};
		{ // standing on the bench
			auto l = open(vessel("tube", 2, beads(40), glass));
			let_go(*l);
			const double whole = item(*l, "tube").cloud_ml;
			int seen = 0;
			for (int k = 0; k < 120 && item(*l, "tube").cloud_ml > 0.3 * whole; ++k) {
				wait(*l, 10);
				const lab::ItemView v = item(*l, "tube");
				if (v.cloud_ml < 0.9 * whole && v.cloud_ml > 0.3 * whole) {
					CHECK(v.suspended == doctest::Approx(v.cloud_ml / whole).epsilon(0.03));
					++seen;
				}
			}
			CHECK(seen > 3);
		}
		{ // spun
			auto l = open(vessel("tube", 2, beads(5), glass) + "," + vessel("balance", 4, R"({"water": {"g": 13.05}})", glass) + R"(, {"id": "centrifuge", "kind": "centrifuge", "at": [10, 5]})");
			let_go(*l);
			const double whole = item(*l, "tube").cloud_ml;
			ok(*l, R"({"do": "load", "centrifuge": "centrifuge", "item": "tube"})");
			ok(*l, R"({"do": "load", "centrifuge": "centrifuge", "item": "balance"})");
			ok(*l, R"({"do": "lid", "centrifuge": "centrifuge", "open": false})");
			ok(*l, R"({"do": "spin", "centrifuge": "centrifuge", "rpm": 1000, "seconds": 480})");
			wait(*l, 480);
			const lab::ItemView v = item(*l, "tube");
			// (a straight tube: the grains part as they go out, as the radii they began at and have come to)
			const double began = 0.151 - 1e-2 * tube->level(whole), top = 0.151 - 1e-2 * tube->level(v.cloud_ml);
			MESSAGE(std::string(two ? "two sizes" : "one size") << ": spun, its top from " << whole << " to " << v.cloud_ml << " mL (" << began << " to " << top << " m out), " << v.suspended << " of it held");
			CHECK(v.cloud_ml < 0.8 * whole);
			// (of two, its top is the slower's, what is held the mean's)
			CHECK(v.suspended == doctest::Approx(v.cloud_ml / whole * began / top).epsilon(two ? 0.08 : 0.04));
		}
	}
}
