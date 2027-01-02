// An equation's letters in the colours of the molecules their atoms came from (Stage 1846, GAME_SPEC §13.24): lab/atom_tints.hpp.
#include "lab/atom_tints.hpp"

#include "chem/species.hpp"
#include "lab/atom_sources.hpp"
#include "lab/look_b.hpp"
#include "lab/name_cards.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <utility>

namespace lab::atoms {

namespace {

constexpr double CYCLE_S = 2.0 * (STILL_S + TURN_S);

double in_cycle(double t) {
	t = std::max(0.0, t);
	return t - CYCLE_S * static_cast<double>(static_cast<long long>(t / CYCLE_S));
}

double smooth(double s) {
	s = std::clamp(s, 0.0, 1.0);
	return s * s * (3.0 - 2.0 * s);
}

uint32_t mix(uint32_t a, uint32_t b, double s) {
	uint32_t out = 0;
	for (int shift = 0; shift < 32; shift += 8) {
		const double x = (a >> shift) & 0xffu, y = (b >> shift) & 0xffu;
		out |= static_cast<uint32_t>(x + (y - x) * s + 0.5) << shift;
	}
	return out;
}

bool digit(char c) {
	return c >= '0' && c <= '9';
}

// the equation's sources, kept: a list lays its rows each frame
const Sources &kept_sources(std::string_view equation, const chem::SpeciesTable &table) {
	struct Kept {
		const chem::SpeciesTable *table = nullptr;
		uint64_t serial = 0;
		std::map<std::string, Sources, std::less<>> by;
	};
	thread_local Kept kept;
	if (kept.table != &table || kept.serial != table.serial()) {
		kept = Kept{ &table, table.serial(), {} };
	}
	auto found = kept.by.find(equation);
	if (found == kept.by.end()) {
		found = kept.by.emplace(std::string(equation), sources_of(equation, table)).first;
	}
	return found->second;
}

// where a formula's own runs stand in `runs` from `from` on; runs.size() where they do not
size_t find_runs(const std::vector<typeset::Run> &runs, const std::vector<typeset::Run> &formula, size_t from) {
	for (size_t k = from; !formula.empty() && k + formula.size() <= runs.size(); ++k) {
		bool same = true;
		for (size_t i = 0; i < formula.size() && same; ++i) {
			const typeset::Run &a = runs[k + i], &b = formula[i];
			same = a.text == b.text && a.level == b.level && a.raised == b.raised;
		}
		if (same) {
			return k;
		}
	}
	return runs.size();
}

// one term's runs tinted: all of it in its own colour in its own side's colouring, its letters in their sources' in the other
void tint_term(std::vector<typeset::Run> &runs, size_t first, size_t count, const std::string &formula, const std::vector<const Letter *> &letters, uint32_t own, bool right) {
	const auto put = [&](typeset::Run &r, size_t at, size_t size, const std::vector<uint32_t> &others) {
		typeset::Tint t{ at, size, { own }, others };
		if (right) {
			std::swap(t.first, t.second);
		}
		r.tints.push_back(std::move(t));
	};
	size_t in = 0; // the formula's byte
	std::vector<uint32_t> before; // the letter before's colours, for its count
	for (size_t k = first; k < first + count; ++k) {
		typeset::Run &r = runs[k];
		r.tints.clear();
		if (r.raised) { // an ion's charge: no atom's
			put(r, 0, r.text.size(), {});
			continue;
		}
		for (size_t at = 0; at < r.text.size();) {
			const auto letter = std::find_if(letters.begin(), letters.end(), [&](const Letter *l) { return l->at == in; });
			if (letter != letters.end()) {
				before.clear();
				for (const Share &s : (*letter)->shares) {
					before.push_back(right ? LEFT_INKS[static_cast<size_t>(s.term)] : RIGHT_INKS[static_cast<size_t>(s.term)]);
				}
				put(r, at, (*letter)->size, before);
				at += (*letter)->size;
				in += (*letter)->size;
				continue;
			}
			// a count, a bracket, a hydrate's dot (two bytes here, one in the formula)
			const bool count_of_one = digit(r.text[at]) && before.size() == 1;
			const size_t size = in < formula.size() && formula[in] == '.' ? std::string_view("\u00b7").size() : 1;
			if (!digit(r.text[at])) {
				before.clear();
			}
			put(r, at, size, count_of_one ? before : std::vector<uint32_t>{});
			at += size;
			++in;
		}
	}
}

} // namespace

double second_at(double t) {
	const double c = in_cycle(t);
	return c < STILL_S + TURN_S ? smooth((c - STILL_S) / TURN_S) : 1.0 - smooth((c - 2.0 * STILL_S - TURN_S) / TURN_S);
}

bool turning(double t, double soon) {
	const double c = in_cycle(t), half = STILL_S + TURN_S;
	return (c < half ? c : c - half) > STILL_S - soon;
}

bool tint(std::vector<typeset::Run> &runs, std::string_view equation, const chem::SpeciesTable &table) {
	const Sources &s = kept_sources(equation, table);
	if (!s.told || s.left.formulas.size() > LEFT_INKS.size() || s.right.formulas.size() > RIGHT_INKS.size()) {
		return false;
	}
	struct Found {
		size_t first = 0, count = 0;
	};
	std::vector<Found> found; // every term's, the left's then the right's: all of them, or nothing is tinted
	size_t from = 0;
	for (const Side *side : { &s.left, &s.right }) {
		for (const std::string &f : side->formulas) {
			const std::vector<typeset::Run> own = typeset::formula_runs(f, 0, 0);
			const size_t at = find_runs(runs, own, from);
			if (at == runs.size()) {
				return false;
			}
			found.push_back(Found{ at, own.size() });
			from = at + own.size();
		}
	}
	for (size_t k = 0; k < found.size(); ++k) {
		const bool right = k >= s.left.formulas.size();
		const size_t term = right ? k - s.left.formulas.size() : k;
		const Side &side = right ? s.right : s.left;
		std::vector<const Letter *> letters;
		for (const Letter &l : side.letters) {
			if (l.term == static_cast<int>(term)) {
				letters.push_back(&l);
			}
		}
		tint_term(runs, found[k].first, found[k].count, side.formulas[term], letters, right ? RIGHT_INKS[term] : LEFT_INKS[term], right);
	}
	return true;
}

uint32_t on_white(uint32_t ink) {
	for (size_t k = 0; k < LEFT_INKS.size(); ++k) {
		if (ink >> 8 == LEFT_INKS[k] >> 8) {
			return (LEFT_ON_WHITE[k] & 0xffffff00u) | (ink & 0xffu);
		}
	}
	for (size_t k = 0; k < RIGHT_INKS.size(); ++k) {
		if (ink >> 8 == RIGHT_INKS[k] >> 8) {
			return (RIGHT_ON_WHITE[k] & 0xffffff00u) | (ink & 0xffu);
		}
	}
	return ink;
}

std::vector<Piece> pieces(const typeset::Run &run, const typeset::Placed &at, const Glow &glow) {
	if (run.tints.empty() || !(glow.share > 0.0f)) {
		return { Piece{ at.x, run.text, run.color, 0, 1 } };
	}
	// (Stage 1873) on white the blend is from look B's ink to the twins: turned after it was blended, a letter would jump
	const uint32_t plain = glow.white ? (look_b::INK & 0xffffff00u) | (run.color & 0xffu) : run.color;
	std::vector<Piece> out;
	for (const typeset::Tint &t : run.tints) {
		const float x = at.x + static_cast<float>(typeset::width(std::string_view(run.text).substr(0, t.at), at.size, run.face));
		const size_t parts = std::max({ size_t{ 1 }, t.first.size(), t.second.size() });
		const auto ink = [&](const std::vector<uint32_t> &of, size_t k) {
			if (of.empty()) {
				return plain;
			}
			const uint32_t own = (of[of.size() == 1 ? 0 : k] & 0xffffff00u) | (run.color & 0xffu);
			return glow.white ? on_white(own) : own;
		};
		for (size_t k = 0; k < parts; ++k) { // (one of the two colourings is the molecule's own: never two counts of strips)
			const uint32_t shown = mix(ink(t.first, k), ink(t.second, k), glow.second);
			out.push_back(Piece{ x, run.text.substr(t.at, t.size), mix(plain, shown, static_cast<double>(glow.share)), static_cast<int>(k), static_cast<int>(parts) });
		}
	}
	return out;
}

std::string check_AT2(std::span<const Glow> frames, double frame_s) {
	const double most_share = frame_s / cards::FADE_S + 0.01, most_second = 1.5 * frame_s / TURN_S + 0.01; // (a smoothstep's steepest: 1.5)
	Glow before;
	for (size_t k = 0; k < frames.size(); ++k) {
		const Glow &g = frames[k];
		const double share = static_cast<double>(g.share), moved = share - static_cast<double>(before.share), turned = g.second - before.second;
		char at[160];
		if (!(share >= 0.0 && share <= 1.0 && g.second >= 0.0 && g.second <= 1.0)) {
			std::snprintf(at, sizeof at, "AT2: frame %zu: a share of %g, %g of it the second colouring, is not within 0 and 1", k, share, g.second);
			return at;
		}
		if (std::fabs(moved) > most_share || std::fabs(turned) > most_second) {
			std::snprintf(at, sizeof at, "AT2: frame %zu: the colours' share moved %.3f (most %.3f), the second's %.3f (most %.3f)", k, moved, most_share, turned, most_second);
			return at;
		}
		before = g;
	}
	return {};
}

} // namespace lab::atoms
