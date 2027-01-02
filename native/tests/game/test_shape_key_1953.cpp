// A body's shape tag is made of its vessel's shape, never of where the vessel lies in memory (Stage 1953, GAME_SPEC §12.3;
// docs/TDD_1953_A_TAG_FROM_AN_ADDRESS.md): one made of an address is another at every run, and a picture kept by it goes by chance.
#include <doctest/doctest.h>

#include "lab/glassware.hpp"
#include "lab/optics_scene.hpp"
#include "lab/lab.hpp"

#include <memory>
#include <vector>

namespace {

// a vessel of water drawn by a shape of its own
lab::OpticsScene drawn_by(std::shared_ptr<const lab::glass::Vessel> shape) {
	static const lab::ItemView vessel = [] {
		lab::ItemView it;
		it.id = "flask";
		it.kind = "vessel";
		it.volume_ml = 250.0;
		it.celsius = 20.0;
		it.liquid_ml = it.condensed_ml = 100.0;
		lab::SubstanceView water, glass;
		water.species = "water";
		water.phase = 'l';
		water.mol = 5.5;
		water.g = 100.0;
		glass.species = "glass";
		glass.phase = 's';
		glass.mol = 0.83;
		glass.g = 50.0;
		glass.wall = true;
		it.contents = { water, glass };
		it.wall_mm = 1.1;
		return it;
	}();
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	lab::OpticsBody body{ &vessel, 100.0f, 100.0f, 90.0f, 112.5f };
	body.shaped = std::move(shape);
	lab::OpticsScene scene;
	lab::optics_compose(scene, room, { body });
	return scene;
}

double shape_tag(const lab::OpticsScene &scene) {
	return scene.lies[28]; // (the first body's)
}

} // namespace

TEST_CASE("a body's shape tag is its vessel's shape: the same wherever in memory the vessel lies, another for another shape (Stage 1953)") {
	const lab::glass::Vessel *beaker = lab::glass::find("beaker", 250.0), *flask = lab::glass::find("conical_flask", 250.0);
	REQUIRE(beaker != nullptr);
	REQUIRE(flask != nullptr);
	const auto here = std::make_shared<const lab::glass::Vessel>(*beaker), there = std::make_shared<const lab::glass::Vessel>(*beaker);
	REQUIRE(here.get() != there.get());
	CHECK(lab::glass::shape_key(*here) == lab::glass::shape_key(*there));
	CHECK(lab::glass::shape_key(*here) != lab::glass::shape_key(*flask));
	CHECK(lab::glass::shape_key_kept(*here) == lab::glass::shape_key(*beaker));
	CHECK(lab::glass::shape_key_kept(*here) == lab::glass::shape_key(*beaker)); // (as it is kept)
	CHECK(lab::glass::shape_key_kept(*flask) == lab::glass::shape_key(*flask));
	const lab::OpticsScene a = drawn_by(here), b = drawn_by(there), other = drawn_by(std::make_shared<const lab::glass::Vessel>(*flask));
	REQUIRE(shape_tag(a) != 0.0);
	CHECK(shape_tag(a) == shape_tag(b));
	CHECK(a.table == b.table); // (and all that is made of it)
	CHECK(shape_tag(a) != shape_tag(other));
}

TEST_CASE("a vessel's shape is told by its kind, each of its measures and every number of its outline (Stage 1953)") {
	const lab::glass::Vessel *flask = lab::glass::find("conical_flask", 250.0);
	REQUIRE(flask != nullptr);
	const uint64_t as_it_is = lab::glass::shape_key(*flask);
	using lab::glass::Vessel;
	for (double Vessel::*measure : { &Vessel::height, &Vessel::diameter, &Vessel::wall, &Vessel::floor }) {
		Vessel moved = *flask;
		moved.*measure += 1.0e-9;
		CHECK(lab::glass::shape_key(moved) != as_it_is);
	}
	Vessel named = *flask;
	named.kind += "s";
	CHECK(lab::glass::shape_key(named) != as_it_is);
	for (const bool inside : { false, true }) {
		const size_t pieces = (inside ? flask->inside : flask->outside).size();
		REQUIRE(pieces > 0);
		for (size_t k = 0; k < pieces; ++k) {
			CAPTURE(inside);
			CAPTURE(k);
			lab::glass::Vessel moved = *flask;
			lab::glass::Piece &p = (inside ? moved.inside : moved.outside)[k];
			for (double *x : { &p.a.r, &p.a.y, &p.b.r, &p.b.y, &p.centre.r, &p.centre.y, &p.radius, &p.t0, &p.t1 }) {
				const double was = *x;
				*x += 1.0e-9;
				CHECK(lab::glass::shape_key(moved) != as_it_is);
				*x = was;
			}
			p.arc = !p.arc;
			CHECK(lab::glass::shape_key(moved) != as_it_is);
		}
	}
}
