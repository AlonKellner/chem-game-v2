// The tubes' scene (GAME_SPEC §12.3, Bent cylinders; Stage 96).
#include "lab/bent_demo.hpp"

#include "lab/glassware.hpp"

#include <string>

namespace lab {

namespace {

constexpr uint32_t PAPER = 0xbababaff, INK = 0x303030ff, DIM = 0x585858ff;

SubstanceView substance(const char *species, char phase, double mol, double g, double ml, bool wall = false) {
	SubstanceView s;
	s.species = species;
	s.phase = phase;
	s.mol = mol;
	s.g = g;
	s.ml = ml;
	s.wall = wall;
	return s;
}

// a 250 mL beaker of copper sulfate solution, half a mole a litre
ItemView beaker(const char *id, double ml) {
	const glass::Vessel *g = glass::find("beaker", 250);
	ItemView it;
	it.id = id;
	it.kind = "vessel";
	it.glassware = "beaker";
	it.nominal_ml = 250;
	it.volume_ml = g != nullptr ? g->capacity() : 250.0;
	it.celsius = 20.0;
	it.liquid_ml = it.condensed_ml = ml;
	it.contents = { substance("water", 'l', ml / 18.015, ml, ml), substance("copper_sulfate_aq", 'a', 0.5 * ml / 1000.0, 0.5 * ml / 1000.0 * 159.6, 0.0), substance("glass", 's', 0.83, 50.0, 0.0, true) };
	it.wall_mm = g != nullptr ? 10.0 * g->wall : 2.0;
	it.floor_mm = g != nullptr ? 10.0 * g->floor : 3.0;
	return it;
}

// a tube's glass, with the solution in it or with none
ItemView tubing(const char *id, bool wet) {
	ItemView it;
	it.id = id;
	it.kind = "vessel";
	it.celsius = 20.0;
	it.liquid_ml = it.condensed_ml = wet ? 1.0 : 0.0;
	it.contents = { substance("glass", 's', 0.1, 6.0, 0.0, true) };
	if (wet) {
		it.contents.push_back(substance("water", 'l', 1.0 / 18.015, 1.0, 1.0));
		it.contents.push_back(substance("copper_sulfate_aq", 'a', 0.5e-3, 0.5e-3 * 159.6, 0.0));
		// and another liquid for a slug of its own (OpticsTube::Slug::layer 0): a chromate solution, a hundredth of a
		// mole a litre
		LayerView yellow;
		yellow.liquid_ml = 1.0;
		yellow.celsius = 20.0;
		yellow.contents = { substance("water", 'l', 1.0 / 18.015, 1.0, 1.0), substance("chromate_ion", 'a', 1.0e-5, 1.0e-5 * 116.0, 0.0) };
		it.layers = { yellow };
	}
	return it;
}

void text(DrawList &list, float x, float y, const std::string &s, uint32_t colour, float size) {
	DrawCommand c;
	c.type = DrawCommand::Text;
	c.color = colour;
	c.first = static_cast<int32_t>(list.text.size());
	c.count = static_cast<int32_t>(s.size());
	c.x = x;
	c.y = y;
	c.h = size;
	list.text += s;
	list.text.push_back('\0');
	list.commands.push_back(c);
}

} // namespace

BentDemo::BentDemo() : beaker_a_(beaker("higher", 170.0)), beaker_b_(beaker("lower", 60.0)), glass_wet_(tubing("tubing", true)), glass_dry_(tubing("tubing-dry", false)) {
	const glass::Vessel *g = glass::find("beaker", 250);
	const double ppc = PX_PER_CM;
	const double wide = g != nullptr ? 2.0 * g->widest() : 7.0, tall = g != nullptr ? g->height : 9.5, floor = g != nullptr ? g->floor : 0.3;
	const float bw = static_cast<float>(wide * ppc), bh = static_cast<float>(tall * ppc);
	// the higher beaker stands 7 cm over the lower one's foot, 16 cm to its left
	const float foot_b = 930.0f, foot_a = foot_b - static_cast<float>(7.0 * ppc);
	const float left_a = 260.0f, left_b = left_a + static_cast<float>(16.0 * ppc);
	bodies_.push_back(OpticsBody{ &beaker_a_, left_a, foot_a - bh, bw, bh });
	bodies_.push_back(OpticsBody{ &beaker_b_, left_b, foot_b - bh, bw, bh });
	// The siphon, as the user ruled tubing with a layer of its own (2026-11-29): from a centimetre over the higher
	// beaker's inside floor, a centimetre and a half right of its axis, up to a centimetre and a half over its rim (the
	// vessel's tube, cut at the rim); toward the eye by two layers' gap as it goes on up (the bridge: slanted, so that
	// it is seen as a stretch of tube; one straight toward the eye is seen along its bore, 8 cm of the solution deep, a
	// dark spot); across and down in the tubing layer, in front of the beakers (the rest); away from the eye again as
	// it comes down over the lower beaker (its bridge) and down to a centimetre over its floor (its tube).
	const double gap_px = 120.0; // (the room's: OpticsRoom::gap_px)
	const double rim = tall - floor - 1.0; // a beaker's rim over the tube's foot in it, cm
	const double slant = 6.0; // a bridge's rise as it crosses, cm
	const double over = rim + 1.5, top = over + slant, across = 16.0 - 3.0, fall = 7.0, forward = 2.0 * gap_px / ppc;
	const chem::Point3 corners[7] = { { 0, 0, 0 }, { 0, 0, over / 100.0 }, { 0, -forward / 100.0, top / 100.0 },
		{ across / 100.0, -forward / 100.0, top / 100.0 }, { across / 100.0, -forward / 100.0, (over - fall + slant) / 100.0 }, { across / 100.0, 0, (over - fall) / 100.0 }, { across / 100.0, 0, -fall / 100.0 } };
	siphon_.path = chem::bent_path(corners, 0.015);
	siphon_.bore = BORE;
	siphon_.wall = WALL;
	// (it runs: the solution all along it)
	// where it is cut: a little under each rim; and where each bridge meets the rest (the end of the turn that brings it
	// into the tubing layer's plane, the start of the one that takes it out)
	const std::vector<chem::PathPiece> &pieces = siphon_.path.pieces();
	std::vector<double> turns; // each arc's start and end along the path
	for (const chem::PathPiece &piece : pieces) {
		if (piece.radius > 0.0) {
			turns.push_back(piece.start);
			turns.push_back(piece.start + piece.length);
		}
	}
	const double length = siphon_.path.length();
	const double in_a = (rim - 0.3) / 100.0, in_b = length - (rim - 0.3) / 100.0;
	const double reached = turns.size() >= 10 ? turns[3] : in_a, leaves = turns.size() >= 10 ? turns[6] : in_b; // after the second turn; before the fourth
	OpticsBody section;
	section.item = &glass_wet_;
	section.x = left_a + bw / 2 + static_cast<float>(1.5 * ppc);
	section.y = foot_a - static_cast<float>((floor + 1.0) * ppc);
	section.tubing = &siphon_;
	OpticsBody first = section, bridge_a = section, rest = section, bridge_b = section, last = section;
	first.tubing_to = in_a;
	first.within = 0; // the vessel's tube: in the higher beaker, of its complex
	bridge_a.tubing_from = in_a;
	bridge_a.tubing_to = reached;
	bridge_a.layer_to = 2; // the bridge: a member of the placed layer, the tubing layer and the one between
	rest.tubing_from = reached;
	rest.tubing_to = leaves;
	rest.layer = 2; // the rest: of the tubing layer alone, its path's depth the room's
	rest.depth = static_cast<float>(2.0 * gap_px);
	bridge_b.tubing_from = leaves;
	bridge_b.tubing_to = in_b;
	bridge_b.layer_to = 2;
	last.tubing_from = in_b;
	last.within = 1; // the lower beaker's tube
	bodies_.push_back(first);
	bodies_.push_back(bridge_a);
	bodies_.push_back(rest);
	bodies_.push_back(bridge_b);
	bodies_.push_back(last);
	// an arch standing free: the solution up one leg and round the first turn, air beyond, a drop of another solution
	// (the chromate's yellow: a slug its own liquid's colour) at its far end
	const chem::Point3 legs[4] = { { 0, 0, 0 }, { 0, 0, 0.10 }, { 0.08, 0, 0.10 }, { 0.08, 0, 0.02 } };
	arch_.path = chem::bent_path(legs, 0.02);
	arch_.bore = BORE;
	arch_.wall = WALL;
	arch_.slugs = { { 0.45 * arch_.path.length(), true }, { 0.88 * arch_.path.length(), false }, { arch_.path.length(), true, 0 } };
	OpticsBody free;
	free.item = &glass_wet_;
	free.x = 1180.0f;
	free.y = foot_b;
	free.tubing = &arch_;
	bodies_.push_back(free);
	// an S in depth: up, toward the eye and over, away again and up; full
	const chem::Point3 bends[5] = { { 0, 0, 0 }, { 0, 0, 0.04 }, { 0.04, -0.03, 0.065 }, { 0.08, 0.02, 0.09 }, { 0.08, 0.02, 0.13 } };
	wave_.path = chem::bent_path(bends, 0.015);
	wave_.bore = BORE;
	wave_.wall = WALL;
	OpticsBody s_bend;
	s_bend.item = &glass_wet_;
	s_bend.x = 1520.0f;
	s_bend.y = foot_b;
	s_bend.tubing = &wave_;
	bodies_.push_back(s_bend);

	OpticsRoom room;
	room.x = room.y = 0;
	room.w = 1920;
	room.h = 1080;
	room.bench = 0.7305;
	room.elsewhere = 0.7305;
	room.wall_px = 20.0 * ppc; // the wall 20 cm behind, at this scale
	room.gap_px = gap_px;
	for (int k = 0; k * 2.0 * ppc < 1920.0; ++k) { // ruled every 2 cm
		room.shapes.push_back(OpticsShape{ static_cast<float>(k * 2.0 * ppc), 0.0f, 2.0f, 1080.0f, 0.5 });
	}
	for (int k = 0; k * 2.0 * ppc < 1080.0; ++k) {
		room.shapes.push_back(OpticsShape{ 0.0f, static_cast<float>(k * 2.0 * ppc), 1920.0f, 2.0f, 0.5 });
	}
	optics_compose(scene_, room, bodies_);
}

const DrawList &BentDemo::draw() {
	list_.commands.clear();
	list_.points.clear();
	list_.text.clear();
	DrawCommand paper; // under the optical pass: the wall's own grey
	paper.type = DrawCommand::Rect;
	paper.color = PAPER;
	paper.x = paper.y = 0;
	paper.w = 1920;
	paper.h = 1080;
	list_.commands.push_back(paper);
	list_.above = static_cast<int32_t>(list_.commands.size());
	text(list_, 60, 70, "Glass tubing, by the optical pass alone", INK, 24);
	text(list_, 60, 104, "A siphon between two beakers: the tube in each beaker is drawn with that beaker; a bridge from each comes toward", DIM, 17);
	text(list_, 60, 128, "the eye to the tubing's own layer, where the rest runs in front of them. An arch half full, a drop of a chromate solution at its end. An S toward the eye and back.", DIM, 17);
	return list_;
}

} // namespace lab
