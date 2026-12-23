// A membrane's crossing (GAME_SPEC §6 "A membrane", Stages 785 and 882), one facing pair's pieces (Stage 900: lifted out of
// Simulation::sideways as they were, each floating-point operation in its order, so a split vessel keeps every bit).
#include "membrane.hpp"

#include "chem/math.hpp"
#include "chem/thermo.hpp"

#include <algorithm>
#include <cmath>

namespace chem {

// (Stage 882) a species' reflection at a membrane: 1 where it is held back (heavier than its cut-off), its own where the
// membrane lists it, else the membrane's one for every crossing solute
double reflection_of(const SpeciesTable &table, const CellMeta::Divider &divider, int32_t species) {
	if (divider.holds_above_g > 0.0 && static_cast<double>(table.molar_mass_ug(SpeciesId{ species })) * 1e-6 > divider.holds_above_g) {
		return 1.0;
	}
	const CellMeta::Divider::Solute *x = divider.solute(species);
	return x != nullptr ? x->reflection : divider.reflection;
}

double membrane_drive(double dp, double ln_a_from, double ln_a_to, double kelvin, double v_w, double driving) {
	return dp + GAS_CONSTANT * kelvin / v_w * driving * (ln_a_from - ln_a_to);
}

namespace membrane {

bool gather(const SpeciesTable &table, const CellMeta::Divider &divider, const CellState &c, SpeciesId water, double m3, int k, Sums &sums, double &ln_a) {
	const double a = activity(table, c, water);
	if (!(a > 0.0)) {
		return false;
	}
	ln_a = chem::log(a);
	const double w = static_cast<double>(c.amount[static_cast<size_t>(water.index)]) * MOL_PER_QUANTUM;
	sums.held_mol[k] += w;
	sums.osmotic_mol[k] -= w * ln_a;
	sums.liquid_m3[k] += m3;
	for (size_t sp = c.amount.first(); sp < c.amount.size(); sp = c.amount.after(sp)) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(sp) });
		if (d.phase == Phase::Aqueous && c.amount[sp] > 0) {
			const double mol = static_cast<double>(c.amount[sp]) * MOL_PER_QUANTUM;
			(divider.holds_above_g > 0.0 && static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(sp) })) * 1e-6 > divider.holds_above_g ? sums.solute_held : sums.solute_passing) += mol;
			sums.solute_mol[k][sp] += mol;
		}
	}
	return true;
}

double driving(const SpeciesTable &table, const CellMeta::Divider &divider, const Sums &sums) {
	// a crossing solute drives water at its reflection's share (held ones whole): one share for the two sides
	const double solutes = sums.solute_held + sums.solute_passing;
	double out = solutes > 0.0 ? (sums.solute_held + divider.reflection * sums.solute_passing) / solutes : 1.0;
	if (!divider.solutes.empty() && sums.liquid_m3[0] > 0.0 && sums.liquid_m3[1] > 0.0) {
		// (Stage 882) each solute's at its own reflection, weighted by its share of the difference across (Kedem and
		// Katchalsky's sum of sigma_i d pi_i): the solutes alike on both sides drive nothing (alike on both sides, each by
		// its amount)
		double weighted = 0.0, across_c = 0.0, by_mol = 0.0, mol = 0.0;
		const size_t species_n = sums.solute_mol[0].size();
		for (size_t sp = 0; sp < species_n; ++sp) {
			const double n = sums.solute_mol[0][sp] + sums.solute_mol[1][sp];
			if (!(n > 0.0)) {
				continue;
			}
			const double sigma = reflection_of(table, divider, static_cast<int32_t>(sp));
			const double dc = std::fabs(sums.solute_mol[0][sp] / sums.liquid_m3[0] - sums.solute_mol[1][sp] / sums.liquid_m3[1]);
			weighted += sigma * dc;
			across_c += dc;
			by_mol += sigma * n;
			mol += n;
		}
		out = across_c > 0.0 ? weighted / across_c : mol > 0.0 ? by_mol / mol : out;
	}
	return out;
}

double stiffness(double field, double rho_sum, double across_m2, double rt_v, double driving, double osmotic_mol, double held_mol, double v_w) {
	return (across_m2 > 0.0 ? field * 0.5 * rho_sum / across_m2 : 0.0) + rt_v * driving * osmotic_mol / (held_mol * held_mol * v_w);
}

double half_way(double net, double drive_mean, double stiff) {
	if (stiff > 0.0 && std::fabs(net) > 0.5 * std::fabs(drive_mean) / stiff) {
		return 0.5 * std::fabs(drive_mean) / stiff / std::fabs(net);
	}
	return 1.0;
}

double room_cap(double scale, double in, double room) {
	if (in > 0.0 && in * scale > 0.5 * std::max(room, 0.0)) {
		return 0.5 * std::max(room, 0.0) / in;
	}
	return scale;
}

int64_t water_quanta(const CellState &from, SpeciesId water, double m3, double v_w) {
	const int64_t there = from.amount[static_cast<size_t>(water.index)];
	const double mol = std::min(m3 / v_w, ACROSS_AT_MOST * static_cast<double>(there) * MOL_PER_QUANTUM);
	return static_cast<int64_t>(mol / MOL_PER_QUANTUM);
}

void drag(const SpeciesTable &table, const CellMeta::Divider &divider, const CellState &c, const CellState &d, double v_from, double v_to, double carried_m3,
		std::vector<SpeciesAmount> &amounts) {
	for (size_t sp = c.amount.first(); sp < c.amount.size() && v_from > 0.0 && v_to > 0.0 && !divider.solutes.empty(); sp = c.amount.after(sp)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(sp) });
		const double free = 1.0 - reflection_of(table, divider, static_cast<int32_t>(sp));
		if (def.phase != Phase::Aqueous || !(free > 0.0) || c.amount[sp] <= 0) {
			continue;
		}
		const double mean = 0.5 * (static_cast<double>(c.amount[sp]) / v_from + static_cast<double>(sp < d.amount.size() ? d.amount[sp] : 0) / v_to); // quanta/m^3
		const auto n = static_cast<int64_t>(std::min(free * mean * carried_m3, ACROSS_AT_MOST * static_cast<double>(c.amount[sp])));
		if (n > 0) {
			amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(sp) }, Amount{ n } });
		}
	}
}

void own_solutes(const CellMeta::Divider &divider, const CellState &a, const CellState &b, double vi, double vj, double height, double chord, double dt,
		std::vector<SpeciesAmount> &to_right, std::vector<SpeciesAmount> &to_left) {
	const auto listed = [&](const SpeciesAmount &m) { return divider.solute(m.species.index) != nullptr; };
	std::erase_if(to_right, listed);
	std::erase_if(to_left, listed);
	for (const CellMeta::Divider::Solute &x : divider.solutes) {
		const auto sp = static_cast<size_t>(x.species);
		const double na = sp < a.amount.size() ? static_cast<double>(a.amount[sp]) : 0.0, nb = sp < b.amount.size() ? static_cast<double>(b.amount[sp]) : 0.0;
		const double dc = na / vi - nb / vj; // quanta/m^3, the left's over the right's
		if (dc == 0.0 || !(x.permeability > 0.0)) {
			continue;
		}
		const double flow = x.permeability * std::fabs(dc) * height * chord * dt, half = 0.5 * std::fabs(dc) / (1.0 / vi + 1.0 / vj);
		const auto n = static_cast<int64_t>(std::min({ flow, half, ACROSS_AT_MOST * (dc > 0.0 ? na : nb) }));
		if (n > 0) {
			(dc > 0.0 ? to_right : to_left).push_back(SpeciesAmount{ SpeciesId{ x.species }, Amount{ n } });
		}
	}
}

void hold(const SpeciesTable &table, const CellMeta::Divider &divider, std::vector<SpeciesAmount> &to_right, std::vector<SpeciesAmount> &to_left) {
	if (divider.holds_above_g > 0.0) {
		const auto heavy = [&](const SpeciesAmount &m) { return static_cast<double>(table.molar_mass_ug(m.species)) * 1e-6 > divider.holds_above_g; };
		std::erase_if(to_right, heavy);
		std::erase_if(to_left, heavy);
	}
}

} // namespace membrane
} // namespace chem
