// The hood's and the room's air held to OSHA's own words (GAME_SPEC §13.25, Stage 1280, docs/DATA_SOURCES.md).
#include "lab/hood.hpp"

#include <doctest/doctest.h>

// (the gate test for data/hood.json: every number of it is quoted from 29 CFR 1910.1450 Appendix A, the National
// Research Council's recommendations, and read here at the conditions the document itself gives)
TEST_CASE("measured: OSHA's laboratory air, the room's changes and the hood's face (Stage 1280)") {
	const lab::hood::Room &r = lab::hood::room();
	const lab::hood::Face &f = lab::hood::face();

	SUBCASE("the room's rate is in the range C.4(f) calls normally adequate: \"Rate: 4-12 room air changes/hour\"") {
		CHECK(r.least == doctest::Approx(4.0));
		CHECK(r.most == doctest::Approx(12.0));
		CHECK(r.changes_per_h >= r.least);
		CHECK(r.changes_per_h <= r.most);
	}
	SUBCASE("the hood's face is in the range C.4(g) calls typical: \"typically 60-100 lfm\"") {
		// 60 and 100 linear feet a minute, in metres a second: 0.3048 m a foot, 60 s a minute
		CHECK(f.least == doctest::Approx(60.0 * 0.3048 / 60.0));
		CHECK(f.most == doctest::Approx(100.0 * 0.3048 / 60.0));
		CHECK(f.m_s >= f.least);
		CHECK(f.m_s <= f.most);
	}
	SUBCASE("the hood a person is owed is C.4(b)'s \"2.5 linear feet of hood space per person\"") {
		CHECK(f.space_per_person_m == doctest::Approx(2.5 * 0.3048));
	}
	SUBCASE("a hood of its own maker's size draws what its maker says: a four foot hood, its sash eighteen inches up") {
		// (the cross-check: 4 ft of face by an 18 in opening at the face's own speed is 590 to 775 cubic feet a minute,
		// which is what a maker's four foot hood is sold as; 1 m^3/s is 2118.88 cfm)
		const double cfm = lab::hood::drawn_m3_s(4.0 * 0.3048, 18.0 * 0.0254) * 2118.88;
		CHECK(cfm > 400.0);
		CHECK(cfm < 900.0);
	}
	SUBCASE("a room's whole air goes out in an hour as many times as its rate says") {
		CHECK(lab::hood::vent_share_rate() * 3600.0 == doctest::Approx(r.changes_per_h));
		CHECK(lab::hood::vent_share_rate() > 0.0);
	}
	SUBCASE("a face of no area draws nothing") {
		CHECK(lab::hood::drawn_m3_s(0.0, 0.5) == doctest::Approx(0.0));
		CHECK(lab::hood::drawn_m3_s(1.2, 0.0) == doctest::Approx(0.0));
		CHECK(lab::hood::drawn_m3_s(-1.0, 0.5) == doctest::Approx(0.0));
	}
}
