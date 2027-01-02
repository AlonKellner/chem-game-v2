#include "lab/actions.hpp"

#include "kinds.hpp"
#include "ui_kinds.hpp"
#include "lab/glassware.hpp"
#include "lab/play.hpp"

namespace lab {

namespace {

const glass::Vessel *glass_of(const ItemView &v) { return v.kind == "vessel" && !v.glassware.empty() ? glass::find(v.glassware, v.nominal_ml) : nullptr; }
bool has_outlet(const ItemView &v) { return glass_of(v) != nullptr && glass_of(v)->outlet; }
bool has_mark(const ItemView &v) { return glass_of(v) != nullptr && glass_of(v)->mark; }
// (a drained paper holds a drop or two)
// (Stage 773) a drained paper holds its pores' water and its residue's: the screen's rule (Ui::Impl::residue_only)
// and play's (pours_into), so a wet residue is scraped, not stood on the vessel
bool residue_only(const ItemView &v) { return has_outlet(v) && v.solid_ml > 0.0 && paper_drained(v); }
// (Stage 185) what stands on it: a balance's pan (anything), a spectrophotometer's well (a vessel alone)
// (its entries': a kind a vessel stands on, `under`; what is not a vessel stands on it too, its stand's `any`)
bool is_stand(const ItemView &t) { return stand_kind(t.kind) != nullptr; }
bool stands_any(const ItemView &t) { return is_stand(t) && stand_kind(t.kind)->stand->any; }
const char *stand_words(const ItemView &t) { return stands_any(t) ? "Set it on the pan" : "Set it in the well"; }

// (Stage 437) a piece of glassware wider than the other's mouth, on the bench, on that free mouth
bool could_rest(const ItemView &a, const ItemView &b) {
	const glass::Vessel *own = glass_of(a), *under = glass_of(b);
	return own != nullptr && under != nullptr && a.kind == "vessel" && !a.syringe && !own->outlet && !own->is_paper() && a.place == "bench" && a.on < 0 && a.holds < 0 && b.kind == "vessel" &&
		   b.place == "bench" && b.holds < 0 && !b.syringe && !under->outlet && glass::rests_at(*own, under->mouth()) >= 0.0;
}

// (Stage 79) a syringe's tube to another's, or onto a vessel's mouth; (Stage 437) a wider glass resting on a mouth
bool could_join(const ItemView &a, const ItemView &b) {
	return (a.syringe && b.kind == "vessel" && !a.screwed && a.tube < 0 && a.on < 0 && (b.syringe ? b.tube < 0 && b.on < 0 && !b.screwed : b.holds < 0)) || could_rest(a, b);
}

// (Stage 1824, the user, 2027-01-01: "a funnel with contents cannot be rigged again") a drained paper with its residue, off its flask, on a
// free mouth again: dropped there it is scraped into the vessel, so its way back is a chip (`attach` never refused it)
bool could_return(const ItemView &a, const ItemView &b) {
	return residue_only(a) && a.place == "bench" && a.on < 0 && b.kind == "vessel" && b.place == "bench" && b.holds < 0 && !b.syringe && !has_outlet(b);
}

PairAction drop_of(const char *name, const char *label, std::string warn = "") { return PairAction{ name, label, std::move(warn), false, false }; }

// a vessel over a vessel: the pour panel's, a chip each (Stage 27, 47, 50, 52, 71, 79, 110)
void vessel_over_vessel(const ItemView &v, const ItemView &t, bool instruments, std::vector<PairAction> &out) {
	const bool pours = pours_into(v, t);
	if (pours && v.liquid_ml > 0.0) {
		std::string warn;
		if (t.nominal_ml > 0.0 && v.liquid_ml + t.liquid_ml + t.solid_ml > t.nominal_ml) {
			warn = "it holds " + std::to_string(static_cast<int>(t.nominal_ml)) + " mL: all of it runs over the brim";
		}
		out.push_back(PairAction{ "pour", "pour", warn, true, true });
		out.push_back(PairAction{ "gentle", "pour gently", warn, true, true }); // (Stage 47) laid on what is there
	}
	if (pours) {
		// (Stage 1511) a hand cannot pick one solid out of a mixed heap: from more than one solid (walls aside), one chip,
		// "the solid", all of them in proportion; from one, its name (by instruments: "the solid" still)
		std::string one;
		bool mixed = false;
		for (const SubstanceView &s : v.contents) {
			if (s.phase == 's' && !s.wall) {
				mixed = mixed || (!one.empty() && s.species != one);
				one = one.empty() ? s.species : one;
			}
		}
		if (!one.empty() && !v.slurry) { // (Stage 1689) where liquid stands free over the solids the way is the pour through a filter
			const bool whole = instruments || mixed;
			out.push_back(PairAction{ "tip:" + (whole ? std::string("solid") : one), "Tip " + (whole ? std::string("the solid") : one), "", true, true });
		}
	}
	if (has_mark(t) && !has_mark(v) && v.liquid_ml > 0.0) {
		out.push_back(PairAction{ "mark", "to the mark", "", false, true }); // (Stage 52) made up to its mark from what is over it
	}
	if (glass_of(v) != nullptr && glass_of(v)->is_paper()) {
		return; // (Stage 1858) a paper cone is poured from: it stands on nothing, nor bridges two
	}
	if (!v.glassware.empty() && !t.glassware.empty() && v.liquid_ml > 0.0 && t.liquid_ml > 0.0 && v.place == "bench" && t.place == "bench") {
		out.push_back(PairAction{ "bridge", "salt bridge", "", false, true }); // (Stage 110) from the one into the other
	}
	if (!v.glassware.empty() && !t.glassware.empty() && t.nominal_ml > v.nominal_ml) {
		out.push_back(PairAction{ "stand", "stand it in", "", false, true }); // (Stage 71)
	}
	if (could_join(v, t) || could_return(v, t)) {
		out.push_back(t.syringe ? PairAction{ "tube", "tube to it", "", false, true } : PairAction{ "attach", "on its mouth", "", false, true });
	}
	out.push_back(PairAction{ "invert", "upside down, with a cap", "", false, true }); // (Stage 40)
}

} // namespace

std::vector<PairAction> actions(const ItemView &v, const ItemView &t, bool instruments) {
	std::vector<PairAction> out;
	// the instrument's own (Stage 183, 185: its entry's drop)
	if (is_stand(v)) {
		if (t.kind == "vessel") {
			out.push_back(drop_of("onto", stand_words(v)));
		}
		return out;
	}
	if (rod_kind(v.kind)) {
		if (t.kind == "vessel") {
			out.push_back(drop_of("stand", "Stand it inside")); // (Stage 110)
		} else if (stands_any(t) && takes_on(t)) {
			out.push_back(drop_of("onto", "Set it on the pan")); // (Stage 151)
		}
		return out;
	}
	if (v.kind == "density_meter") {
		if (t.kind == "vessel") {
			out.push_back(drop_of("sample", "Draw a sample")); // (Stage 474)
		}
		return out;
	}
	if (v.kind == "burner") {
		if (t.kind == "vessel" && v.spirit && !t.glassware.empty() && t.place == "bench") {
			// (Stage 783) a spirit burner fits in a vessel: under it (its plain drop) or stood in it, a chip each; whether
			// it fits is the command's to say
			out.push_back(PairAction{ "heat", "heat", "", false, true });
			out.push_back(PairAction{ "stand", "stand it in", "", false, true });
		} else if (t.kind == "vessel") {
			out.push_back(drop_of("heat", "Under it"));
		} else if (stands_any(t) && v.spirit && takes_on(t)) {
			out.push_back(drop_of("onto", "Set it on the pan")); // (Stage 124)
		}
		return out;
	}
	if (v.kind == "balloon" || v.kind == "stopper") {
		if (t.kind == "vessel") {
			out.push_back(drop_of("attach", "On its mouth"));
		}
		return out;
	}
	if (v.kind != "vessel") {
		return out;
	}
	if (t.kind == "refractometer" || t.kind == "density_meter") {
		out.push_back(drop_of("sample", "A drop on it")); // (Stage 474)
		return out;
	}
	if (paper_over_funnel(v, t)) { // (Stage 1858, GAME_SPEC §13 The filter paper)
		const bool lined = glass_of(t)->paper_herzberg_s > 0.0;
		out.push_back(drop_of("line", "Set it in the funnel", lined ? "a paper is in it already: two run half as fast" : ""));
		return out;
	}
	if (has_outlet(v) && t.kind == "vessel" && !residue_only(v)) {
		// (Stage 52) a pipette, empty, draws to its mark from what it is dipped into; full, or a burette, stands on the
		// vessel, its tip in the mouth, and drains into it (Stage 85, 1631: empty is no more than its `empty_ml`)
		const glass::Vessel *made = glass::drawing(v.glassware, v.nominal_ml);
		out.push_back(made != nullptr && !(v.condensed_ml > made->empty_ml) ? drop_of("fill", "Draw it up") : drop_of("deliver", "Its tip in the mouth"));
		if (made != nullptr && v.condensed_ml > made->empty_ml) {
			// (Stage 1664) one press of its bulb: one drop of the tip's law (`drop`, Stage 1631), as often as it is pressed; its chip, not a plain drop
			out.push_back(PairAction{ "drop", "let a drop go", "", false, true });
		}
		return out;
	}
	if (is_stand(t) && takes_on(t)) {
		out.push_back(drop_of("onto", stand_words(t))); // (Stage 50, 55)
		return out;
	}
	if (t.kind == "burner") {
		if (t.oven || t.spirit) {
			out.push_back(drop_of("heat", t.oven ? "Into the oven" : "Over it")); // (Stage 85, 124)
		} else if (t.lamp.empty() && v.liquid_ml > 0.0) {
			out.push_back(drop_of("flame_test", "A loop in the flame")); // (Stage 82)
		}
		return out;
	}
	if (const KindDef *holder = kind_def(t.kind); holder != nullptr && holder->places > 0 && t.place == "bench") {
		out.push_back(drop_of("load", "Into a place")); // (Stage 423, 468)
		return out;
	}
	if (t.kind != "vessel") {
		return out;
	}
	if (v.condenser) {
		out.push_back(drop_of("attach", "On its mouth"));
		return out;
	}
	if (t.condenser) {
		return out; // (Stage 34) an outlet is led to a vessel by a line drawn from it
	}
	vessel_over_vessel(v, t, instruments, out);
	return out;
}

} // namespace lab
