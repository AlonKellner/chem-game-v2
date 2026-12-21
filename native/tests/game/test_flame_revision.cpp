// The flame solver's revision held (GAME_SPEC §12.5, A flame's fields; Stage 635, docs/TDD_635_RUNGS_FASTER.md): a rung
// is kept by the solver's declared revision (flame_field::SOLVER_REVISION), not by its source text, so a faster loop that
// keeps every bit solves no rung again. What holds the declaration to the truth: a sample of every kind of rung (free and
// under a floor, steady and flickering, each burner and fuel, a side's gas apart) solved again here as chem_flamegen
// solves it, to its last bit against the rung the build took. A change to the solver that moves a rung's bits, its
// revision left as it was, builds from the kept rungs and fails here; with its revision changed, every rung is solved
// again and these pass. (These run again wherever the solver's sources change: their entries are keyed by what they
// reach. The weekly uncached run solves every rung again and holds the kept ones to them.)
#include "lab/flame_data.hpp"
#include "lab/flame_field.hpp"
#include "lab/flame_sides.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace ff = lab::flame_field;

namespace {

// a rung of the build's, by its ladder's name, its place on the ladder and its floor's place in the kind's floors (-1:
// its free rung)
struct Sample {
	std::string kind;
	size_t at = 0;
	int floor = -1;
};

const ff::Kind &built_kind(const std::vector<ff::Kind> &all, const std::string &name) {
	const auto k = std::find_if(all.begin(), all.end(), [&name](const ff::Kind &x) { return x.name == name; });
	REQUIRE_MESSAGE(k != all.end(), "no ladder " << name << " in the build");
	return *k;
}

template <class T> bool bits(const T &a, const T &b) { return std::memcmp(&a, &b, sizeof(T)) == 0; }

// where two rungs differ, to the last bit ("": nowhere)
std::string differs(const ff::Rung &a, const ff::Rung &b) {
	const std::pair<const char *, bool> fields[] = {
		{ "param", bits(a.param, b.param) },
		{ "half_width_m", bits(a.half_width_m, b.half_width_m) },
		{ "height_m", bits(a.height_m, b.height_m) },
		{ "flicker_hz", bits(a.flicker_hz, b.flicker_hz) },
		{ "stoichiometric_m", bits(a.stoichiometric_m, b.stoichiometric_m) },
		{ "steps", bits(a.steps, b.steps) },
		{ "soot_ppm", bits(a.soot_ppm, b.soot_ppm) },
		{ "soot_ppm_cm2", bits(a.soot_ppm_cm2, b.soot_ppm_cm2) },
		{ "soot_from_m", bits(a.soot_from_m, b.soot_from_m) },
		{ "soot_k", bits(a.soot_k, b.soot_k) },
		{ "floor", bits(a.floor, b.floor) },
		{ "mean", bits(a.mean, b.mean) },
		{ "wave", bits(a.wave, b.wave) },
		{ "soot_under", bits(a.soot_under, b.soot_under) },
		{ "captured", a.captured.size() == b.captured.size() && (a.captured.empty() || std::memcmp(a.captured.data(), b.captured.data(), sizeof(double) * a.captured.size()) == 0) },
	};
	std::string out;
	for (const auto &[name, same] : fields) {
		if (!same) {
			out += std::string(out.empty() ? "" : ", ") + name;
		}
	}
	return out;
}

int threads() {
	const char *t = std::getenv("LAB_THREADS");
	return t != nullptr ? std::max(std::atoi(t), 1) : 1;
}

// a sample's rung solved as chem_flamegen solves it (its ladders: the line's, then its sides', each a burner's), and
// the build's; `nudge` a change to the solver's data (the self-test's: a solver that is not the one the rungs were made by)
std::pair<ff::Rung, ff::Rung> solved_and_built(const Sample &s, double nudge = 0.0) {
	const std::vector<ff::Kind> all = ff::built();
	const ff::Kind &kind = built_kind(all, s.kind);
	REQUIRE(s.at < kind.rungs.size());
	const ff::Rung &free = kind.rungs[s.at];
	REQUIRE(s.floor < static_cast<int>(kind.floors.size()));
	const ff::Rung &built = s.floor < 0 ? free : kind.floors[static_cast<size_t>(s.floor)][s.at];
	ff::Data data = ff::data_of(lab::flame::FLAME_JSON);
	data.gravity *= 1.0 + nudge;
	const std::vector<ff::SpiritMake> spirits = ff::spirit_makes(lab::flame::FLAME_JSON);
	const nlohmann::json field = nlohmann::json::parse(lab::flame::FLAME_JSON).at("field");
	// its ladder: a line (its own name), or a side ("<line>_<side>", its gas apart; the Bunsen's sides by its own line's
	// least, every other's by its line's)
	std::string base = s.kind;
	bool side = false;
	double gas = 0.0, most_high = 0.0;
	if (!field.contains(s.kind)) {
		base = s.kind.substr(0, s.kind.rfind('_'));
		const std::string name = s.kind.substr(s.kind.rfind('_') + 1);
		REQUIRE_MESSAGE(field.contains(base), "no ladder of " << s.kind);
		for (const nlohmann::json &x : field.at(base).at("sides")) {
			if (x.at("name").get<std::string>() == name) {
				side = true;
				most_high = x.value("most_high", 0.0);
				const double least = field.at(base).at("ladder").at(0).get<double>();
				gas = ff::side_gas(free.param, x.at("toward").get<double>(), least);
			}
		}
		REQUIRE_MESSAGE(side, "no side " << name << " of " << base);
	}
	const double floor_m = s.floor < 0 ? 0.0 : built.floor * free.height_m;
	ff::Rung rung = ff::solve(ff::rung_data(data, spirits, base, most_high), ff::rung_stream(data, spirits, s.kind, base, side, gas, free.param), free.param, floor_m, threads());
	rung.floor = s.floor < 0 ? 0.0 : built.floor;
	return { rung, built };
}

void held(const Sample &s) {
	const auto [rung, built] = solved_and_built(s);
	INFO(s.kind << " rung " << s.at << (s.floor < 0 ? std::string(" free") : " under floor " + std::to_string(s.floor)) << " (" << rung.steps << " steps)");
	CHECK_MESSAGE(differs(rung, built).empty(), "the solver makes it otherwise than the build took it (" << differs(rung, built)
					   << "): a change that moves a rung's bits changes lab::flame_field::SOLVER_REVISION");
}

} // namespace

// ctest: threads 2
TEST_CASE("flame_revision: a Bunsen's free rung that puffs is solved again to its last bit (Stage 635)") { held({ "bunsen", 0, -1 }); }

// ctest: threads 2
TEST_CASE("flame_revision: a Bunsen's rung under its lowest floor, steady, is solved again to its last bit (Stage 635)") {
	const std::vector<ff::Kind> all = ff::built();
	held({ "bunsen", 0, static_cast<int>(built_kind(all, "bunsen").floors.size()) - 1 });
}

// ctest: threads 2
TEST_CASE("flame_revision: a side's rung (its gas apart from its air) under a floor, puffing, is solved again to its last bit (Stage 635)") {
	const std::vector<ff::Kind> all = ff::built();
	held({ "bunsen_more", 0, static_cast<int>(built_kind(all, "bunsen_more").floors.size()) - 1 });
}

// ctest: threads 2
TEST_CASE("flame_revision: another make's gas burner (the cartridge's propane) is solved again to its last bit (Stage 635)") { held({ "cartridge", 0, -1 }); }

// ctest: threads 2
TEST_CASE("flame_revision: a Meker's rung (a hole of its grid) under a floor is solved again to its last bit (Stage 635)") {
	const std::vector<ff::Kind> all = ff::built();
	held({ "meker", 0, static_cast<int>(built_kind(all, "meker").floors.size()) - 1 });
}

// ctest: threads 2
TEST_CASE("flame_revision: a spirit burner's free rung is solved again to its last bit (Stage 635)") { held({ "spirit", 0, -1 }); }

// ctest: threads 2
TEST_CASE("flame_revision: a spirit burner of another fuel (methanol) under a floor is solved again to its last bit (Stage 635)") {
	const std::vector<ff::Kind> all = ff::built();
	held({ "spirit_methanol", 0, static_cast<int>(built_kind(all, "spirit_methanol").floors.size()) - 1 });
}

// ctest: threads 2
TEST_CASE("flame_revision: the check fires on a solver that is not the one the rungs were made by, its revision unchanged (Stage 635)") {
	// a solver changed (its gravity by a part in a million million): the build's rung, kept under the same revision, is not
	// what it makes, and the comparison says so
	const std::vector<ff::Kind> all = ff::built();
	const auto [rung, built] = solved_and_built({ "bunsen", 0, static_cast<int>(built_kind(all, "bunsen").floors.size()) - 1 }, 1e-12);
	CHECK_FALSE(differs(rung, built).empty());
	// and the comparison is to the bit: a rung with one bit of one cell moved differs
	ff::Rung moved = built;
	uint32_t word = 0;
	std::memcpy(&word, &moved.mean[moved.mean.size() / 2], sizeof word);
	word ^= 1u;
	std::memcpy(&moved.mean[moved.mean.size() / 2], &word, sizeof word);
	CHECK(differs(moved, built) == "mean");
	CHECK(differs(built, built).empty());
}
