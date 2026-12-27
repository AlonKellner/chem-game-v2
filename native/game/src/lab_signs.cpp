// (Stage 1165, GAME_SPEC §13.24 Reaction signs; docs/TDD_1165_REACTION_SIGNS.md) each item's net processes over the last
// lab second, from the kernel's own extents (StepFlows::extent): summed as each step ends, a quarter of a lab-second a
// slot, and read as a view is made
#include "lab_impl.hpp"
#include "lab/calculator.hpp"
#include "chem/formula.hpp"

#include <array>
#include <cmath>
#include <map>
#include <numeric>
#include <set>

namespace lab {

namespace {

// a species' formula without its charge ("SO4-2": "SO4", "H2O": itself)
std::string bare(std::string_view formula) {
	size_t end = formula.size();
	while (end > 0 && formula[end - 1] >= '0' && formula[end - 1] <= '9') {
		--end;
	}
	return end > 0 && end < formula.size() && (formula[end - 1] == '+' || formula[end - 1] == '-') ? std::string(formula.substr(0, end - 1)) : std::string(formula);
}

// an ion's part of a salt's formula, `count` of it: an ion of more than one atom in brackets where there are more ("(NO3)2")
std::string part(const std::string &ion, int64_t count) {
	int capitals = 0;
	bool digit = false;
	for (const char c : ion) {
		capitals += c >= 'A' && c <= 'Z' ? 1 : 0;
		digit = digit || (c >= '0' && c <= '9');
	}
	return count == 1 ? ion : (capitals > 1 || digit ? "(" + ion + ")" : ion) + std::to_string(count);
}

// (Stage 1531) a salt's or acid's formula, its cation first: hydrogen's count joins the hydrogens an anion already names
// (H+ with HCO3-: H2CO3, never HHCO3; two H+ with HPO4 2-: H3PO4)
std::string salt_spelt(const std::string &cation, int64_t n_cation, const std::string &anion, int64_t n_anion) {
	if (cation == "H" && n_anion == 1 && anion.size() > 1 && anion[0] == 'H' && !(anion[1] >= 'a' && anion[1] <= 'z')) {
		size_t at = 1;
		while (at < anion.size() && anion[at] >= '0' && anion[at] <= '9') {
			++at;
		}
		const int64_t own = at > 1 ? std::stoll(anion.substr(1, at - 1)) : 1;
		const int64_t all = n_cation + own;
		return "H" + (all > 1 ? std::to_string(all) : std::string()) + anion.substr(at);
	}
	return part(cation, n_cation) + part(anion, n_anion);
}

// (Stage 1633) a formula as the species table spells it: itself where the table has a species of that formula, else the formula
// of a neutral species of the same atoms ("HCH3COO" is acetic acid's CH3COOH), else itself (a salt the table has no row for)
std::string as_tabled(const SpeciesTable &table, const std::string &formula) {
	static thread_local std::map<std::pair<const SpeciesTable *, int>, std::map<chemdata::AtomCounts, std::string>> atoms;
	static thread_local std::map<std::pair<const SpeciesTable *, int>, std::set<std::string>> spelt;
	const std::pair<const SpeciesTable *, int> key{ &table, table.species_count() };
	if (!atoms.count(key)) {
		atoms.clear();
		spelt.clear();
		std::map<chemdata::AtomCounts, std::string> &by = atoms[key];
		std::set<std::string> &all = spelt[key];
		for (int k = 0; k < key.second; ++k) {
			const SpeciesDef &d = table.species(SpeciesId{ k });
			all.insert(std::string(d.formula));
			chemdata::AtomCounts a;
			std::string why;
			if (d.charge == 0 && chemdata::parse_formula(d.formula, a, why)) {
				by.emplace(a, std::string(d.formula)); // (the first row of its atoms)
			}
		}
	}
	if (spelt[key].count(formula)) {
		return formula;
	}
	chemdata::AtomCounts a;
	std::string why;
	if (!chemdata::parse_formula(formula, a, why)) {
		return formula;
	}
	const auto at = atoms[key].find(a);
	return at != atoms[key].end() ? at->second : formula;
}

std::string salt_text(const SpeciesTable &table, const std::string &cation, int64_t n_cation, const std::string &anion, int64_t n_anion) {
	return as_tabled(table, salt_spelt(cation, n_cation, anion, n_anion));
}

const char *phase_text(Phase p) {
	return p == Phase::Solid ? "s" : p == Phase::Liquid ? "l" : p == Phase::Gas ? "g" : "aq";
}

// the least whole numbers each of `x` is, times one denominator up to MOST_DENOMINATOR, within `tolerance` of its own size,
// none over MOST_COEFFICIENT once divided by their greatest common divisor (Stage 1531)
std::optional<std::vector<int64_t>> least_whole(const std::vector<double> &x, double tolerance) {
	for (int d = 1; d <= ReactionSign::MOST_DENOMINATOR; ++d) {
		std::vector<int64_t> n;
		for (const double v : x) {
			const double t = v * d, r = std::round(t);
			if (!(r >= 1.0) || std::fabs(t - r) > tolerance * t) {
				break;
			}
			n.push_back(static_cast<int64_t>(r));
		}
		if (n.size() == x.size()) {
			int64_t g = 0;
			for (const int64_t k : n) {
				g = std::gcd(g, k);
			}
			int64_t most = 0;
			for (int64_t &k : n) {
				k /= g > 0 ? g : 1;
				most = std::max(most, k);
			}
			if (most > ReactionSign::MOST_COEFFICIENT) {
				continue; // (Stage 1531) a coefficient no student reads as one process's: written as shares instead
			}
			return n;
		}
	}
	return std::nullopt;
}

std::string coefficient(double c, bool whole) {
	if (whole) {
		return c == 1.0 ? std::string() : std::to_string(static_cast<int64_t>(c)) + " ";
	}
	char text[32];
	std::snprintf(text, sizeof text, "%.3g ", c);
	return text;
}

// a term of a net equation: a formula (its species of one formula changing one way, in the phase most of it is in)
struct Shown {
	std::vector<int32_t> species;
	std::string formula; // as the table spells it ("Ca+2")
	Phase phase = Phase::Solid;
	int32_t charge = 0;
	double mol_s = 0.0, most = 0.0; // its change (formed positive), and its largest member's size
	bool hub = false;
	double n = 0.0; // its coefficient
};

// what a side's terms and salts come to, written: "CaCO3(s) + 2 HCl(aq)"
struct Piece {
	std::string text; // its formula and phase
	double n = 0.0;
};

std::string side_text(const std::vector<Piece> &side, bool whole) {
	std::string out;
	for (const Piece &p : side) {
		out += (out.empty() ? "" : " + ") + coefficient(p.n, whole) + p.text;
	}
	return out;
}

// (§13.24) a net equation in formula units: each ion paired with the vessel's most plentiful spectator of the other charge,
// the spectators that pairs on one side and not the other paired with each other; "" where none pairs or no whole numbers
// fit
// (Stage 1542) H+ or OH- taken up is paired into an acid or a base only where the vessel holds that compound: the ion at
// least TOLD_SHARE of the counter-ion it pairs with (`held`: the vessel's ions, mol), or turns a TURNED_SHARE of it over the seconds read (an acid eaten as it is read). Else it stays an ion: no Ca(OH)2 over
// chalk under water, where the OH- is the water's trace beside the calcium
std::string molecular_of(const SpeciesTable &table, const std::vector<Shown> &kept, int32_t cation, int32_t anion, const std::map<int32_t, double> &held, double seconds) {
	std::vector<Piece> sides[2];
	std::map<int32_t, double> added[2]; // the spectators each side was given
	bool ions = false;
	for (const Shown &t : kept) {
		const int s = t.mol_s < 0.0 ? 0 : 1;
		if (t.charge == 0) {
			sides[s].push_back(Piece{ chem::written(t.formula) + "(" + phase_text(t.phase) + ")", t.n });
			continue;
		}
		ions = true;
		const int32_t partner = t.charge > 0 ? anion : cation;
		if (partner < 0) {
			return {};
		}
		const SpeciesDef &p = table.species(SpeciesId{ partner });
		const int64_t z = std::abs(t.charge), zp = std::abs(p.charge), l = std::lcm(z, zp);
		const std::string salt = t.charge > 0 ? salt_text(table, bare(t.formula), l / z, bare(p.formula), l / zp) : salt_text(table, bare(p.formula), l / zp, bare(t.formula), l / z);
		const double units = t.n / static_cast<double>(l / z);
		const auto have = [&](int32_t sp) { return held.count(sp) ? held.at(sp) : 0.0; };
		if (t.hub && s == 0 && !(have(t.species.front()) >= ReactionSign::TOLD_SHARE * have(partner) || std::fabs(t.mol_s) * seconds >= ReactionSign::TURNED_SHARE * have(partner))) {
			return {}; // (Stage 1542: an acid or a base taken up that the vessel does not hold is written in ions)
		}
		sides[s].push_back(Piece{ salt + "(aq)", units });
		added[s][partner] += units * static_cast<double>(l / zp);
	}
	if (!ions) {
		return {}; // (no ion to pair: its ionic form is its only one)
	}
	// each spectator as many on both sides: what one side has more of, the other side's own pair of them
	std::map<int32_t, double> extra[2];
	for (int s = 0; s < 2; ++s) {
		for (const auto &[p, n] : added[s]) {
			const double other = added[1 - s].count(p) ? added[1 - s].at(p) : 0.0;
			if (n > other) {
				extra[1 - s][p] = n - other; // (the other side's: it was given fewer of them)
			}
		}
	}
	for (int s = 0; s < 2; ++s) {
		if (extra[s].empty()) {
			continue;
		}
		if (extra[s].size() != 2) {
			return {};
		}
		const auto c = extra[s].begin(), a = std::next(c);
		const SpeciesDef &one = table.species(SpeciesId{ c->first }), &two = table.species(SpeciesId{ a->first });
		const SpeciesDef &cat = one.charge > 0 ? one : two, &an = one.charge > 0 ? two : one;
		const double n_cat = one.charge > 0 ? c->second : a->second;
		const int64_t zc = std::abs(cat.charge), za = std::abs(an.charge), l = std::lcm(zc, za);
		if ((cat.charge > 0) == (an.charge > 0) || std::fabs(n_cat * static_cast<double>(zc) - (one.charge > 0 ? a->second : c->second) * static_cast<double>(za)) > 1e-9 * n_cat) {
			return {};
		}
		sides[s].push_back(Piece{ salt_text(table, bare(cat.formula), l / zc, bare(an.formula), l / za) + "(aq)", n_cat / static_cast<double>(l / zc) });
	}
	// alike pieces together on a side, and what both sides have taken off both
	for (std::vector<Piece> &side : sides) {
		std::vector<Piece> joined;
		for (const Piece &p : side) {
			const auto at = std::find_if(joined.begin(), joined.end(), [&](const Piece &q) { return q.text == p.text; });
			if (at != joined.end()) {
				at->n += p.n;
			} else {
				joined.push_back(p);
			}
		}
		side = joined;
	}
	for (Piece &p : sides[0]) {
		for (Piece &q : sides[1]) {
			if (p.text == q.text) {
				const double both = std::min(p.n, q.n);
				p.n -= both;
				q.n -= both;
			}
		}
	}
	std::vector<double> all;
	for (std::vector<Piece> &side : sides) {
		side.erase(std::remove_if(side.begin(), side.end(), [](const Piece &p) { return !(p.n > 1e-12); }), side.end());
		for (const Piece &p : side) {
			all.push_back(p.n);
		}
	}
	const std::optional<std::vector<int64_t>> n = least_whole(all, 1e-9);
	if (!n || sides[0].empty() || sides[1].empty()) {
		return {};
	}
	size_t k = 0;
	for (std::vector<Piece> &side : sides) {
		for (Piece &p : side) {
			p.n = static_cast<double>((*n)[k++]);
		}
	}
	return side_text(sides[0], true) + " -> " + side_text(sides[1], true);
}

// a sign's size: its largest shown term's change, mol/s
double most_told(const std::vector<Shown> &kept) {
	double most = 0.0;
	for (const Shown &t : kept) {
		most = std::max(most, std::fabs(t.mol_s));
	}
	return most;
}

} // namespace

auto Lab::Impl::tally_signs() -> void {
	// the step's own extents, kept only where a reaction turned: a few cells' few rows (nothing is solved again)
	const StepFlows &f = sim->flows();
	const auto add = [&](SignQuarter &q) {
		if (q.extent.size() < f.extent.size()) {
			q.extent.resize(f.extent.size());
		}
		for (size_t c = 0; c < f.extent.size(); ++c) {
			const SparseCounts &went = f.extent[c];
			if (!went.any()) {
				continue;
			}
			SparseCounts &sum = q.extent[c];
			if (sum.size() != went.size()) {
				sum.assign(went.size()); // (a simulation of other reactions: what was summed of the last is no row of these)
			}
			went.each([&](size_t r, int64_t n) { sum[r] += n; });
		}
		q.seconds += sim->flows_seconds();
	};
	add(sign_quarters[sign_now]);
	if (sign_total) {
		add(*sign_total); // (Stage 1391, §13.32) the calculator's whole run
	}
}

auto Lab::Impl::next_sign_quarter() -> void {
	sign_now = (sign_now + 1) % SIGN_QUARTERS;
	SignQuarter &q = sign_quarters[sign_now];
	for (SparseCounts &row : q.extent) {
		if (row.any()) {
			row.assign(row.size());
		}
	}
	q.seconds = 0.0;
}

auto Lab::Impl::signs_into(const Item &x, ItemView &v) const -> void {
	signs_of(holding(x), sign_quarters, v); // what turned in its cells (its own, and its layers'), over the last lab second
}

auto Lab::Impl::signs_of(const std::vector<CellId> &cells, std::span<const SignQuarter> quarters, ItemView &v, bool tell_all) const -> void {
	if (!sim) {
		return;
	}
	const SpeciesTable &table = this->table();
	const size_t rated = sim->rated().size(), all = rated + sim->equilibria().size();
	double seconds = 0.0;
	for (const SignQuarter &q : quarters) {
		seconds += q.seconds;
	}
	if (!(seconds > 0.0)) {
		return;
	}
	SparseCounts turned(all);
	for (const SignQuarter &q : quarters) {
		for (const CellId c : cells) {
			if (c.index >= 0 && static_cast<size_t>(c.index) < q.extent.size() && q.extent[static_cast<size_t>(c.index)].size() == all) {
				q.extent[static_cast<size_t>(c.index)].each([&](size_t r, int64_t n) { turned[r] += n; });
			}
		}
	}
	if (!turned.any()) {
		return;
	}
	const auto held = [&](int32_t s) { // mol, in all its cells
		int64_t n = 0;
		for (const CellId c : cells) {
			n += world().snapshot_cell(c).amount[static_cast<size_t>(s)];
		}
		return static_cast<double>(n) * MOL_PER_QUANTUM;
	};
	// water and its ions are the hubs: a reaction joins no other by them
	const int32_t water = table.find("water").index, proton = table.find("hydrogen_ion").index, hydroxide = table.find("hydroxide_ion").index;
	const auto hub = [&](int32_t s) { return s >= 0 && (s == water || s == proton || s == hydroxide); };
	struct Went {
		const Reaction *reaction = nullptr;
		double rate = 0.0; // mol/s of its own terms, forward positive
		std::optional<double> dh;
		bool hubs = true; // it changes the hubs alone
	};
	std::vector<Went> went;
	std::map<int32_t, double> reacted;
	turned.each([&](size_t r, int64_t n) {
		Went w;
		w.reaction = r < rated ? &sim->rated()[r] : &sim->equilibria()[r - rated];
		w.rate = static_cast<double>(n) * MOL_PER_QUANTUM / seconds;
		w.dh = calc::heat_j_mol(table, *w.reaction);
		for (const Term &t : w.reaction->terms()) {
			w.hubs = w.hubs && hub(t.species.index);
			reacted[t.species.index] += t.nu * w.rate;
		}
		v.reactions_w += w.dh ? -w.rate * *w.dh : 0.0;
		v.reactions_w_known = v.reactions_w_known && w.dh.has_value();
		went.push_back(w);
	});
	for (const auto &[s, d] : reacted) {
		v.reacted.push_back(ReactionSign::Change{ s, d });
	}
	// (Stage 1531) those that share a species other than a hub, where one makes what the others use up (the species built up
	// by no more than BUILD_UP_SHARE of what passes through it): one process, the parts keeping their ratio. A species
	// that only builds up (made, not used up; or made much faster than used) joins nothing: two changes, two signs
	struct Group {
		std::vector<size_t> members;
		std::map<int32_t, double> net;
		double watts = 0.0;
		bool known = true;
		bool solo = false; // (Stage 1542) a reaction told alone, taking none of the water's ions
	};
	const auto add = [&](Group &g, size_t k, double share) {
		for (const Term &t : went[k].reaction->terms()) {
			g.net[t.species.index] += t.nu * went[k].rate * share;
		}
		g.watts += went[k].dh ? -went[k].rate * *went[k].dh * share : 0.0;
		g.known = g.known && went[k].dh.has_value();
		g.members.push_back(k);
	};
	// (Stage 1542) `cut`: (species, reaction) pairs by which that reaction joins no other: where a joined group's numbers are
	// not whole it is two processes, joined by a species that is drawn down (see `fits` below)
	std::set<std::pair<int32_t, size_t>> cut;
	std::set<size_t> lone; // (Stage 1542) reactions told each alone: where no cut makes a joined group's numbers whole
	const auto make_groups = [&]() {
		std::vector<size_t> root(went.size());
		std::iota(root.begin(), root.end(), size_t{ 0 });
		const auto top = [&](size_t k) {
			while (root[k] != k) {
				k = root[k] = root[root[k]];
			}
			return k;
		};
		struct Passing {
			double made = 0.0, used = 0.0;
			std::vector<size_t> by;
		};
		std::map<int32_t, Passing> passing;
		for (size_t k = 0; k < went.size(); ++k) {
			if (went[k].hubs) {
				continue;
			}
			for (const Term &t : went[k].reaction->terms()) {
				if (hub(t.species.index)) {
					continue;
				}
				Passing &p = passing[t.species.index];
				const double d = t.nu * went[k].rate;
				(d > 0.0 ? p.made : p.used) += std::fabs(d);
				p.by.push_back(k);
			}
		}
		for (const auto &[s, p] : passing) {
			if (p.made > 0.0 && p.used > 0.0 && std::fabs(p.made - p.used) <= ReactionSign::BUILD_UP_SHARE * std::max(p.made, p.used)) {
				size_t first = went.size();
				for (const size_t k : p.by) {
					if (cut.count({ s, k }) == 0) {
						first = first == went.size() ? k : first;
						root[top(k)] = top(first);
					}
				}
			}
		}
		// (Stage 1541) a phase change (all its terms one formula: CO2 in the water and out as gas) is joined to a reaction only
		// where it carries what that one makes; where the joined whole holds a formula used up in one phase and made in another
		// (CO2(aq) consumed, CO2(g) formed), the phase change was a process of its own, joined by a species it only shares: apart
		std::vector<char> alone(went.size(), 0);
		{
			std::map<size_t, std::map<int32_t, double>> net_of_root;
			for (size_t k = 0; k < went.size(); ++k) {
				if (!went[k].hubs) {
					for (const Term &t : went[k].reaction->terms()) {
						net_of_root[top(k)][t.species.index] += t.nu * went[k].rate;
					}
				}
			}
			const auto phase_change = [&](size_t k) {
				const auto &terms = went[k].reaction->terms();
				return terms.size() >= 2 && std::all_of(terms.begin(), terms.end(), [&](const Term &t) {
					return table.species(t.species).formula == table.species(terms.front().species).formula;
				});
			};
			for (const auto &[r, net] : net_of_root) {
				double largest = 0.0;
				for (const auto &[s, d] : net) {
					largest = std::max(largest, std::fabs(d));
				}
				bool split = false;
				for (const auto &[a, da] : net) {
					for (const auto &[b, db] : net) {
						split = split || (a < b && da * db < 0.0 && std::min(std::fabs(da), std::fabs(db)) > 1e-9 * largest &&
												 table.species(SpeciesId{ a }).formula == table.species(SpeciesId{ b }).formula);
					}
				}
				for (size_t k = 0; k < went.size() && split; ++k) {
					alone[k] = alone[k] || (!went[k].hubs && top(k) == r && phase_change(k));
				}
			}
		}
		std::vector<Group> groups, pool(1);
		std::vector<int> group_of(went.size(), -1);
		for (size_t k = 0; k < went.size(); ++k) {
			if (went[k].hubs) {
				add(pool[0], k, 1.0);
				continue;
			}
			if (alone[k] || lone.count(k)) {
				groups.emplace_back();
				groups.back().solo = lone.count(k) != 0;
				add(groups.back(), k, 1.0);
				continue;
			}
			int &g = group_of[top(k)];
			if (g < 0) {
				g = static_cast<int>(groups.size());
				groups.emplace_back();
			}
			add(groups[static_cast<size_t>(g)], k, 1.0);
		}
		// (Stage 1542) a species cut from joining (one passed through while also drawn down or built up) leaves the process that
		// makes it and the one that uses it up: where one group makes it and one uses it, the smaller carries its own amount
		// of the other, joined (chalk's carbonate to carbon dioxide, as much as chalk gave), and what the other turns beyond it
		// is a sign of its own (the water's own bicarbonate)
		for (const int32_t sp : [&] { std::set<int32_t> x; for (const auto &c : cut) { x.insert(c.first); } return x; }()) {
			int made = -1, used = -1, many = 0;
			for (size_t g = 0; g < groups.size(); ++g) {
				const bool cut_here = std::any_of(groups[g].members.begin(), groups[g].members.end(), [&](size_t k) { return cut.count({ sp, k }) != 0; });
				const double d = groups[g].net.count(sp) ? groups[g].net.at(sp) : 0.0;
				if (cut_here && d != 0.0) {
					(d > 0.0 ? made : used) = static_cast<int>(g);
					++many;
				}
			}
			if (many != 2 || made < 0 || used < 0) {
				continue;
			}
			const double m = groups[static_cast<size_t>(made)].net.at(sp), u = -groups[static_cast<size_t>(used)].net.at(sp);
			const bool drawn_down = m < u; // (the user is the larger: it carries m of its u with the maker's, the rest alone)
			Group &big = groups[static_cast<size_t>(drawn_down ? used : made)], &small = groups[static_cast<size_t>(drawn_down ? made : used)];
			const double carried = (drawn_down ? m / u : u / m);
			for (const auto &[species, d] : big.net) {
				small.net[species] += carried * d;
			}
			small.watts += carried * big.watts;
			small.known = small.known && big.known;
			small.members.insert(small.members.end(), big.members.begin(), big.members.end());
			for (auto &[species, d] : big.net) {
				d *= 1.0 - carried;
			}
			big.watts *= 1.0 - carried;
		}
		// (Stage 1541) what changes the hubs alone (water's ions meeting, H+ + OH- <-> H2O) is its own process, and joins another
		// only where that one makes an ion it takes up (H+ consumed while OH- is formed, or the other way): it takes just what
		// cancels the ion it holds in surplus, so no sign holds H+ and OH- on opposite sides; the rest of it is a sign of its own
		if (!pool[0].members.empty()) {
			const auto net_of = [](const Group &g, int32_t s) { return s >= 0 && g.net.count(s) ? g.net.at(s) : 0.0; };
			const double ph = net_of(pool[0], proton), po = net_of(pool[0], hydroxide);
			const double m = -ph; // the rate H+ and OH- are taken up at (negative: given off)
			double left = 1.0;
			if (m != 0.0 && std::fabs(ph - po) <= 1e-9 * std::fabs(m)) {
				std::vector<double> need(groups.size(), 0.0);
				double sum = 0.0;
				for (size_t g = 0; g < groups.size(); ++g) {
					if (groups[g].solo) {
					continue;
				}
				const double h = net_of(groups[g], proton), o = net_of(groups[g], hydroxide), scale = std::max(std::fabs(h), std::fabs(o));
					if (h * o < 0.0 && std::min(std::fabs(h), std::fabs(o)) > 1e-9 * scale) {
						need[g] = m > 0.0 ? std::max(h, o) : std::min(h, o); // (the surplus ion's amount: what cancels it)
						sum += need[g];
					}
				}
				const double fit = sum / m > 1.0 ? m / sum : 1.0;
				for (size_t g = 0; g < groups.size(); ++g) {
					if (need[g] != 0.0) {
						const double share = need[g] / m * fit;
						for (const size_t k : pool[0].members) {
							add(groups[g], k, share);
						}
						left -= share;
					}
				}
			}
			if (left > 1e-12) {
				Group own;
				for (const size_t k : pool[0].members) {
					add(own, k, left);
				}
				groups.push_back(std::move(own));
			}
		}
		return groups;

	};
	// the terms of a net, one a formula changing one way (CO2 into the water and out of it as gas: one CO2, in the phase most of
	// it is in), those under SHOWN_SHARE of the largest left out, the hubs last
	const auto kept_of = [&](const std::map<int32_t, double> &net) {
		std::vector<Shown> terms;
		double largest = 0.0;
		for (const auto &[sp, d] : net) {
			if (d == 0.0) {
				continue;
			}
			const SpeciesDef &def = table.species(SpeciesId{ sp });
			const auto at = std::find_if(terms.begin(), terms.end(), [&](const Shown &t) { return t.formula == def.formula && (t.mol_s > 0.0) == (d > 0.0); });
			Shown &t = at != terms.end() ? *at : terms.emplace_back();
			if (t.species.empty()) {
				t.formula = std::string(def.formula);
				t.charge = def.charge;
				t.hub = hub(sp);
			}
			t.species.push_back(sp);
			t.mol_s += d;
			if (std::fabs(d) > t.most) {
				t.most = std::fabs(d);
				t.phase = def.phase;
			}
			largest = std::max(largest, std::fabs(t.mol_s));
		}
		std::vector<Shown> kept;
		for (const Shown &t : terms) {
			if (std::fabs(t.mol_s) >= ReactionSign::SHOWN_SHARE * largest) {
				kept.push_back(t);
			}
		}
		std::sort(kept.begin(), kept.end(), [](const Shown &a, const Shown &b) { return a.hub != b.hub ? b.hub : a.species[0] < b.species[0]; });
		return kept;
	};
	// each term's size over the least
	const auto shares_of = [&](const std::vector<Shown> &kept, double &least) {
		least = std::numeric_limits<double>::infinity();
		for (const Shown &t : kept) {
			least = std::min(least, std::fabs(t.mol_s));
		}
		std::vector<double> shares;
		for (const Shown &t : kept) {
			shares.push_back(std::fabs(t.mol_s) / least);
		}
		return shares;
	};
	// (Stage 1542) a joined group whose terms fit no whole numbers (HCO3- 0.358, CaCO3 5.82: chalk's process and the water's own
	// bicarbonate's, one drawn down while the other passes it) is two processes: cut at the joining species it draws down the
	// most (made and used the most unlike), and joined again without it; until every group fits or none joins by a drawn-down species
	std::vector<Group> groups = make_groups();
	for (int round = 0; round < 12 && !tell_all; ++round) { // (the calculator's whole run tells every process, its intermediates summed: as it was)
		bool cut_one = false;
		for (const Group &g : groups) {
			std::vector<size_t> own;
			for (const size_t k : g.members) {
				if (!went[k].hubs) {
					own.push_back(k);
				}
			}
			std::sort(own.begin(), own.end());
			own.erase(std::unique(own.begin(), own.end()), own.end());
			if (own.size() < 2) {
				continue;
			}
			double least = 0.0;
			const std::vector<Shown> kept = kept_of(g.net);
			if (kept.empty() || least_whole(shares_of(kept, least), 0.05)) {
				continue;
			}
			int32_t worst = -1;
			double most_unlike = -1.0;
			std::map<int32_t, std::array<double, 3>> through; // made, used, members
			for (const size_t k : own) {
				for (const Term &t : went[k].reaction->terms()) {
					if (!hub(t.species.index)) {
						std::array<double, 3> &x = through[t.species.index];
						const double d = t.nu * went[k].rate;
						x[d > 0.0 ? 0 : 1] += std::fabs(d);
						x[2] += 1.0;
					}
				}
			}
			for (const auto &[sp, x] : through) {
				const double most = std::max(x[0], x[1]);
				if (x[0] > 0.0 && x[1] > 0.0 && x[2] >= 2.0 && most > 0.0 && std::fabs(x[0] - x[1]) <= ReactionSign::BUILD_UP_SHARE * most && cut.count({ sp, own.front() }) == 0 &&
					std::fabs(x[0] - x[1]) / most > most_unlike) { // (one that joined)
					most_unlike = std::fabs(x[0] - x[1]) / most;
					worst = sp;
				}
			}
			if (worst >= 0) {
				for (const size_t k : own) {
					cut_one = cut.insert({ worst, k }).second || cut_one;
				}
			} else {
				for (const size_t k : own) { // (nothing left to cut by: each of its reactions is a sign of its own)
					cut_one = lone.insert(k).second || cut_one;
				}
			}
		}
		if (!cut_one) {
			break;
		}
		groups = make_groups();
	}
	// the vessel's spectators: what it holds of the ions no process changes, the most plentiful of each charge
	std::map<int32_t, double> ions_held;
	for (const CellId c : cells) {
		world().snapshot_cell(c).amount.each([&](size_t s, int64_t n) {
			const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (def.charge != 0 && def.phase == Phase::Aqueous && !def.retired && !def.wall && n > 0) {
				ions_held[static_cast<int32_t>(s)] += static_cast<double>(n) * MOL_PER_QUANTUM;
			}
		});
	}
	double ions_total[2] = { 0.0, 0.0 }; // (Stage 1531) what it holds of anions and of cations, the hubs left out
	for (const auto &[s, n] : ions_held) {
		ions_total[table.species(SpeciesId{ s }).charge > 0 ? 1 : 0] += hub(s) ? 0.0 : n;
	}
	std::vector<std::pair<ReactionSign, double>> told;
	for (Group &g : groups) {
		ReactionSign sign;
		for (const auto &[s, d] : g.net) {
			if (d != 0.0) {
				sign.changes.push_back(ReactionSign::Change{ s, d });
			}
		}
		if (sign.changes.empty()) {
			continue;
		}
		std::sort(g.members.begin(), g.members.end());
		g.members.erase(std::unique(g.members.begin(), g.members.end()), g.members.end());
		for (const size_t k : g.members) {
			sign.reactions.emplace_back(went[k].reaction->id());
		}
		// one term a formula changing one way, a term under SHOWN_SHARE of the largest left out
		std::vector<Shown> kept = kept_of(g.net);
		double least = 0.0;
		std::vector<double> shares = shares_of(kept, least);
		const std::optional<std::vector<int64_t>> whole = least_whole(shares, 0.05);
		sign.whole = whole.has_value();
		if (!sign.whole) { // (Stage 1531) shares, none over MOST_COEFFICIENT
			double most = 0.0;
			for (const double x : shares) {
				most = std::max(most, x);
			}
			if (most > ReactionSign::MOST_COEFFICIENT) {
				for (double &x : shares) {
					x *= ReactionSign::MOST_COEFFICIENT / most;
				}
			}
		}
		size_t ref = 0;
		for (size_t k = 0; k < kept.size(); ++k) {
			kept[k].n = whole ? static_cast<double>((*whole)[k]) : shares[k];
			ref = std::fabs(kept[k].mol_s) > std::fabs(kept[ref].mol_s) ? k : ref;
		}
		sign.rate_mol_s = std::fabs(kept[ref].mol_s) / kept[ref].n;
		std::vector<Piece> sides[2];
		for (const Shown &t : kept) {
			sides[t.mol_s < 0.0 ? 0 : 1].push_back(Piece{ chem::written(t.formula) + "(" + phase_text(t.phase) + ")", t.n });
		}
		sign.ionic = side_text(sides[0], sign.whole) + " -> " + side_text(sides[1], sign.whole);
		// (Stage 1531) a solid going to its ions (and water) is dissolving: its own equation, in ions, no spectator borrowed
		bool dissolving = false, ions_out = false;
		{
			bool solid_in = false, other = false;
			for (const Shown &t : kept) {
				if (t.hub) {
					other = other || t.charge != 0;
				} else if (t.mol_s < 0.0) {
					solid_in = solid_in || t.phase == Phase::Solid;
					other = other || t.phase != Phase::Solid;
				} else {
					ions_out = ions_out || t.charge != 0;
					other = other || t.charge == 0;
				}
			}
			dissolving = solid_in && ions_out && !other;
		}
		// (Stage 1541) an acid or a base formed (H+ or OH- on the right) is ions in the water: paired with the vessel's most
		// plentiful spectator it writes a compound the vessel does not hold ("H2CO3" from CO3 2-), where one taken up (HCl
		// eaten by chalk) is a reagent the vessel does hold
		const bool formed_hub = std::any_of(kept.begin(), kept.end(), [](const Shown &t) { return t.hub && t.charge != 0 && t.mol_s > 0.0; });
		dissolving = dissolving || formed_hub; // (water splitting, H2O -> H+ + OH-, is one: its ions, never an acid and a base)
		if (sign.whole && !dissolving) {
			int32_t cation = -1, anion = -1;
			double most_cation = 0.0, most_anion = 0.0;
			for (const auto &[s, n] : ions_held) {
				if (g.net.count(s)) {
					continue; // (changed by it: no spectator)
				}
				if (hub(s)) {
					continue; // (Stage 1531: water's ions write acids and bases that are not there)
				}
				const bool positive = table.species(SpeciesId{ s }).charge > 0;
				if (n < ReactionSign::TOLD_SHARE * ions_total[positive ? 1 : 0]) {
					continue; // (Stage 1531: a trace beside the vessel's ions of its charge is no spectator to write a formula by)
				}
				int32_t &which = positive ? cation : anion;
				double &most = positive ? most_cation : most_anion;
				if (n > most) {
					most = n;
					which = s;
				}
			}
			sign.molecular = molecular_of(table, kept, cation, anion, ions_held, seconds);
		}
		sign.equation = sign.molecular.empty() ? sign.ionic : sign.molecular;
		if (g.known) {
			sign.watts = g.watts;
			sign.heat_j_mol = -g.watts / sign.rate_mol_s;
		}
		// running: its scarcer consumed species turned at least RUNNING_SHARE of itself a lab minute, and LEAST_MOL_MINUTE
		double share = -1.0, turns = 0.0, has = 0.0;
		for (const Shown &t : kept) {
			if (t.mol_s >= 0.0) {
				continue;
			}
			double h = 0.0;
			for (const int32_t s : t.species) {
				h += held(s);
			}
			const double of = h > 0.0 ? -t.mol_s / h : std::numeric_limits<double>::infinity();
			if (of > share) {
				share = of;
				turns = -t.mol_s * 60.0;
				has = h;
			}
		}
		sign.running = share >= 0.0 && turns >= std::max(ReactionSign::RUNNING_SHARE * has, ReactionSign::LEAST_MOL_MINUTE);
		// its size: its largest term's change, mol/s (Stage 1531: told only where an instrument there would read it)
		told.emplace_back(std::move(sign), most_told(kept));
	}
	// (Stage 1531) told where its amount or its heat is a TOLD_SHARE of its vessel's largest, and an instrument would read it;
	// (Stage 1542) one judged too small keeps its amount and is told again only after it has grown by TOLD_GROWTH
	double largest_of_all = 0.0, largest_watts = 0.0;
	for (const auto &[sign, size] : told) {
		largest_of_all = std::max(largest_of_all, size);
		largest_watts = std::max(largest_watts, sign.watts ? std::fabs(*sign.watts) : 0.0);
	}
	for (auto &[sign, size] : told) {
		std::string key = std::to_string(cells.empty() ? -1 : cells.front().index) + "|";
		for (const std::string &r : sign.reactions) {
			key += r + " ";
		}
		const bool small_amount = size < ReactionSign::TOLD_SHARE * largest_of_all;
		const bool small_heat = !sign.watts || std::fabs(*sign.watts) < ReactionSign::TOLD_SHARE * largest_watts;
		bool too_small = size * 60.0 < ReactionSign::LEAST_MOL_MINUTE || (small_amount && small_heat);
		const auto before = sign_untold.find(key);
		if (!tell_all && !too_small && before != sign_untold.end() && size < ReactionSign::TOLD_GROWTH * before->second) {
			too_small = true; // (it was too small a moment ago: not told for as much as it has moved since)
		}
		if (!tell_all) {
			if (too_small) {
				sign_untold[key] = before != sign_untold.end() ? std::min(before->second, size) : size;
			} else {
				sign_untold.erase(key);
			}
		}
		if (!tell_all && too_small) {
			v.untold_w += sign.watts.value_or(0.0);
			for (const ReactionSign::Change &c : sign.changes) { // (kept for RS1: what no sign tells)
				v.untold.push_back(c);
			}
		} else {
			v.reactions.push_back(std::move(sign));
		}
	}
}

void Lab::keep_totals(bool on) {
	impl_->sign_total.reset();
	if (on) {
		impl_->sign_total = Impl::SignQuarter{ {}, 0.0 }; // (not emplace(): clang with libstdc++ 15 finds a nested struct's
		// default member initialisers not yet usable where Impl declares the optional, so no default construction)
	}
}

Lab::Kept Lab::kept(std::span<const std::string> items) const {
	Kept out;
	if (!impl_->sign_total) {
		return out;
	}
	std::vector<CellId> cells;
	for (const std::string &id : items) {
		const int k = impl_->find(id);
		if (k >= 0) {
			for (const CellId c : impl_->holding(impl_->items[static_cast<size_t>(k)])) {
				if (std::find(cells.begin(), cells.end(), c) == cells.end()) {
					cells.push_back(c);
				}
			}
		}
	}
	ItemView v;
	v.id = items.empty() ? std::string() : items.front();
	impl_->signs_of(cells, std::span<const Impl::SignQuarter>(&*impl_->sign_total, 1), v, true); // (the calculator tells every process, slow ones too)
	out.processes = std::move(v.reactions);
	out.reacted = std::move(v.reacted);
	out.untold = std::move(v.untold);
	out.seconds = impl_->sign_total->seconds;
	return out;
}

std::string check_RS1(const ItemView &v) {
	std::map<int32_t, double> off;
	double largest = 0.0;
	for (const ReactionSign &s : v.reactions) {
		for (const ReactionSign::Change &c : s.changes) {
			off[c.species] += c.mol_s;
			largest = std::max(largest, std::fabs(c.mol_s));
		}
	}
	for (const ReactionSign::Change &c : v.untold) {
		off[c.species] += c.mol_s;
		largest = std::max(largest, std::fabs(c.mol_s));
	}
	for (const ReactionSign::Change &c : v.reacted) {
		off[c.species] -= c.mol_s;
		largest = std::max(largest, std::fabs(c.mol_s));
	}
	for (const auto &[s, d] : off) {
		if (std::fabs(d) > 1e-9 * largest) {
			return "RS1: " + v.id + "'s signs change species " + std::to_string(s) + " by " + std::to_string(d) + " mol/s more than its reactions did";
		}
	}
	return {};
}

namespace {

// an equation's two sides, each term's coefficient (1 where none written) and its text ("Ca2+(aq)")
std::vector<std::vector<std::pair<double, std::string>>> equation_sides(const std::string &equation) {
	std::vector<std::vector<std::pair<double, std::string>>> sides(2);
	const size_t arrow = equation.find(" -> ");
	if (arrow == std::string::npos) {
		return sides;
	}
	for (int k = 0; k < 2; ++k) {
		std::string rest = k == 0 ? equation.substr(0, arrow) : equation.substr(arrow + 4);
		for (size_t at = 0; at <= rest.size();) {
			size_t end = rest.find(" + ", at);
			end = end == std::string::npos ? rest.size() : end;
			std::string term = rest.substr(at, end - at);
			double n = 1.0;
			size_t digits = 0;
			while (digits < term.size() && ((term[digits] >= '0' && term[digits] <= '9') || term[digits] == '.')) {
				++digits;
			}
			if (digits > 0 && digits < term.size() && term[digits] == ' ') {
				n = std::atof(term.substr(0, digits).c_str());
				term = term.substr(digits + 1);
			}
			sides[static_cast<size_t>(k)].emplace_back(n, term);
			at = end + 3;
		}
	}
	return sides;
}

} // namespace

std::string check_RS3(const ItemView &v) {
	for (const ReactionSign &s : v.reactions) {
		for (const std::string &text : { s.equation, s.ionic }) {
			const auto sides = equation_sides(text);
			for (const auto &[n, term] : sides[0]) {
				for (const auto &[m, other] : sides[1]) {
					if (term == other) {
						return "RS3: " + v.id + "'s sign \"" + text + "\" holds " + term + " on both sides";
					}
				}
			}
			for (const auto &side : sides) {
				for (const auto &[n, term] : side) {
					if (n > ReactionSign::MOST_COEFFICIENT + 1e-9) {
						return "RS3: " + v.id + "'s sign \"" + text + "\" has a coefficient of " + std::to_string(n) + ", over " + std::to_string(ReactionSign::MOST_COEFFICIENT);
					}
				}
			}
			// (Stage 1542) a coefficient is a whole number: two processes summed with the moment's ratios come out "0.358 HCO3-"
			for (const auto &side : sides) {
				for (const auto &[n, term] : side) {
					if (std::fabs(n - std::round(n)) > 1e-6 * std::max(1.0, n)) {
						return "RS3: " + v.id + "'s sign \"" + text + "\" has a coefficient that is not whole (" + std::to_string(n) + " " + term + ")";
					}
				}
			}
			// (Stage 1541) water's ions on opposite sides: H+ consumed and OH- formed (or the reverse) is two processes joined
			for (int a = 0; a < 2; ++a) {
				const bool h = std::any_of(sides[static_cast<size_t>(a)].begin(), sides[static_cast<size_t>(a)].end(), [](const auto &t) { return t.second == "H+(aq)"; });
				const bool o = std::any_of(sides[static_cast<size_t>(1 - a)].begin(), sides[static_cast<size_t>(1 - a)].end(), [](const auto &t) { return t.second == "OH-(aq)"; });
				if (h && o) {
					return "RS3: " + v.id + "'s sign \"" + text + "\" has H+ and OH- on opposite sides";
				}
			}
			// (Stage 1541) a species on both sides in two phases is a phase change joined to a reaction, unless it is all the sign says
			if (sides[0].size() + sides[1].size() > 2) {
				for (const auto &[n, term] : sides[0]) {
					for (const auto &[m, other] : sides[1]) {
						if (term.substr(0, term.rfind('(')) == other.substr(0, other.rfind('('))) {
							return "RS3: " + v.id + "'s sign \"" + text + "\" holds " + term.substr(0, term.rfind('(')) + " on both sides, in two phases";
						}
					}
				}
			}
			// (Stage 1633) a formula as the species table spells it where the table has the compound: "HCH3COO" is acetic acid's
			// CH3COOH, whatever order its ions were paired in
			for (const auto &side : sides) {
				for (const auto &[n, term] : side) {
					const std::string formula = term.substr(0, term.rfind('('));
					if (!formula.empty() && formula.back() != '+' && formula.back() != '-' && as_tabled(builtin_table(), formula) != formula) {
						return "RS3: " + v.id + "'s sign \"" + text + "\" spells " + formula + " as the table does not (" + as_tabled(builtin_table(), formula) + ")";
					}
				}
			}
			for (size_t at = text.find("HH"); at != std::string::npos; at = text.find("HH", at + 1)) {
				const char next = at + 2 < text.size() ? text[at + 2] : ' ';
				if ((next >= 'A' && next <= 'Z') || next == '(') {
					return "RS3: " + v.id + "'s sign \"" + text + "\" writes a doubled hydrogen";
				}
			}
		}
	}
	return {};
}

} // namespace lab
