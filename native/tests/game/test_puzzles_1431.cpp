// (Stage 1431) Puzzle 44, two dyes, six cups (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3), with
// methyl orange its second dye (Chem's Stage 1307): the colours its tubes take, as the screen shows them, held by the eye
// metric (GAME_SPEC §12.2: above EYE_VISIBLE a difference is seen; its limit the game's, set before this ran)
#include "lab/colour.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &path) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(path), why);
	REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}

// a tube's liquid by daylight across its middle, as the screen shows it
lab::CieLab seen(const lab::ItemView &v) {
	REQUIRE(v.spectrum.size() == chem::optics::COUNT);
	chem::optics::Spectrum factor{};
	for (size_t i = 0; i < factor.size(); ++i) {
		factor[i] = std::pow(10.0, -v.spectrum[i]);
	}
	return lab::shown(chem::optics::colour(factor));
}

} // namespace

TEST_CASE("puzzles: 44's colours: in the first dye acid and water are one yellow and the base blue; in methyl orange water and caustic soda are one colour and the acid red; so neither dye alone sorts the six and both do (Stage 1431)") {
	auto l = bench_of("data/puzzles/two_dyes.json");
	// a tube of each kind of cup in each dye, as the walk-through's: 2 mL of the cup, 0.5 mL of the dye
	const char *cups[] = { "c3", "c1", "c2" }; // acid, water, caustic soda
	const std::string kinds[] = { "acid", "water", "base" };
	lab::CieLab colour[2][3];
	int tube = 1;
	for (int dye = 0; dye < 2; ++dye) {
		for (int k = 0; k < 3; ++k) {
			const std::string t = "t" + std::to_string(tube++);
			must(*l, { { "do", "pour" }, { "from", cups[k] }, { "to", t }, { "ml", 2 } });
			must(*l, { { "do", "pour" }, { "from", dye == 0 ? "dye_1" : "dye_2" }, { "to", t }, { "ml", 0.5 } });
			must(*l, { { "do", "wait" }, { "seconds", 30 } });
			const lab::ItemView v = item(*l, t);
			colour[dye][k] = seen(v);
			MESSAGE((dye == 0 ? "the first dye" : "methyl orange") << ", " << kinds[k] << ": pH " << v.ph.value_or(-1.0) << ", L*a*b* " << colour[dye][k].l << " "
								<< colour[dye][k].a << " " << colour[dye][k].b);
		}
	}
	const auto apart = [&](int dye, int a, int b) {
		const double d = lab::eye_difference(colour[dye][a], colour[dye][b]);
		MESSAGE((dye == 0 ? "the first dye" : "methyl orange") << ": " << kinds[a] << " against " << kinds[b] << ", " << d << " apart (seen above " << lab::EYE_VISIBLE << ")");
		return d;
	};
	// the first dye: acid and water alike, the base apart from both
	CHECK(apart(0, 0, 1) <= lab::EYE_VISIBLE);
	CHECK(apart(0, 2, 1) > lab::EYE_VISIBLE);
	CHECK(apart(0, 2, 0) > lab::EYE_VISIBLE);
	CHECK(colour[0][2].b < 0.0); // blue
	CHECK(colour[0][1].b > 0.0); // yellow
	// methyl orange: water and caustic soda alike, the acid apart from both, and red
	CHECK(apart(1, 1, 2) <= lab::EYE_VISIBLE);
	CHECK(apart(1, 0, 1) > lab::EYE_VISIBLE);
	CHECK(apart(1, 0, 2) > lab::EYE_VISIBLE);
	CHECK(colour[1][0].a > colour[1][1].a); // redder
	// neither alone sorts the six: each leaves a pair alike; together each kind has its own pair of colours
	for (int a = 0; a < 3; ++a) {
		for (int b = a + 1; b < 3; ++b) {
			const bool told = apart(0, a, b) > lab::EYE_VISIBLE || apart(1, a, b) > lab::EYE_VISIBLE;
			CHECK_MESSAGE(told, kinds[a] << " and " << kinds[b] << " look alike in both");
		}
	}
}
