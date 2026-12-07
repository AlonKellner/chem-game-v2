// The cabinet's tabs (GAME_SPEC §13.1 Supplies, Stage 241): lab/themes.hpp.
#include "lab/themes.hpp"

#include "lab/signals.hpp"

#include "kinds.hpp"

namespace lab::themes {

using lab::KindDef;
using lab::kind_def;

namespace {

constexpr unsigned bit(Theme t) {
	return 1u << t;
}

// it holds something not the room's air (as Supplies' search calls one "empty", lab/search.hpp)
bool holds_matter(const ItemView &v) {
	double gas = 0.0;
	for (const SubstanceView &s : v.contents) {
		gas += !s.wall && s.phase == 'g' ? s.mol : 0.0;
	}
	for (const SubstanceView &s : v.contents) {
		const bool air = s.phase == 'g' && (s.species == "nitrogen" || s.species == "oxygen" || (s.species == "carbon_dioxide" && s.mol <= 1e-3 * gas));
		if (!s.wall && !air) {
			return true;
		}
	}
	return false;
}

} // namespace

unsigned of_kind(std::string_view kind) {
	unsigned out = bit(All);
	PartKind part = PartKind::Timer;
	if (part_kind_of(kind, part)) {
		out |= bit(Parts);
	}
	if (kind == "tubing") {
		out |= bit(Glass) | bit(Parts);
	}
	if (kind == "stopper") {
		out |= bit(Glass);
	}
	if (kind == "burner") {
		out |= bit(Heat);
	}
	if (const KindDef *def = kind_def(kind); def != nullptr && def->theme != nullptr && find(def->theme) > 0) {
		out |= 1u << find(def->theme); // (a kind written as components: its entry's, kinds.cpp)
	}
	return out;
}

unsigned of(const ItemView &v, bool shown) {
	if (v.kind == "burner" && !v.lamp.empty()) {
		return bit(All) | bit(Instruments); // a discharge lamp: a light's source, no heat
	}
	unsigned out = of_kind(v.kind);
	if (v.kind == "vessel" || v.kind == "balloon") {
		if (!holds_matter(v)) {
			return out | bit(Glass);
		}
		out |= bit(Materials);
		if (!shown) {
			return out; // (Stage 246: the file withholds pH)
		}
		// a liquid's own pH; a dry supply's, of 1 g of it in 100 g of water (Stage 246: ItemView::ph_in_water)
		const std::optional<double> ph = v.ph ? v.ph : v.ph_in_water;
		if (ph && *ph <= ACID_PH) {
			out |= bit(Acids);
		}
		if (ph && *ph >= BASE_PH) {
			out |= bit(Bases);
		}
		if (!ph) {
			// no pH where its excess of acid or base is past the activity model's range (chem::ph, PH_MOST_EXCESS): the
			// free hydrogen and hydroxide ions say which
			double h = 0.0, oh = 0.0;
			for (const SubstanceView &s : v.contents) {
				h += s.species == "hydrogen_ion" ? s.mol : 0.0;
				oh += s.species == "hydroxide_ion" ? s.mol : 0.0;
			}
			out |= h > oh ? bit(Acids) : oh > h ? bit(Bases) : 0u;
		}
	}
	return out;
}

int find(std::string_view key) {
	for (int k = 0; k < COUNT; ++k) {
		if (key == KEYS[k]) {
			return k;
		}
	}
	return -1;
}

} // namespace lab::themes
