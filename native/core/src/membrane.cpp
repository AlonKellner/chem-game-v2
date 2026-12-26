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

double membrane_drive(double dp, double ln_a_from, double ln_a_to, double kelvin, double v_w, double driving_from, double driving_to) {
	return dp + GAS_CONSTANT * kelvin / v_w * (driving_from * ln_a_from - driving_to * ln_a_to);
}

namespace membrane {

bool gather(const SpeciesTable &table, const CellState &c, SpeciesId water, double m3, int k, Sums &sums, double &ln_a) {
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
			sums.solute_mol[k][sp] += mol;
		}
	}
	return true;
}

Driving driving(const SpeciesTable &table, const CellMeta::Divider &divider, const Sums &sums) {
	// (Stage 1463) Kedem and Katchalsky's sum of sigma_i d pi_i, each solute's own difference with its sign: a side's
	// osmotic pressure is its solutes', each by its share of the moles dissolved there, and each drives at its own
	// reflection (a held one's whole). One share a side, not one for the two: a leaky solute on one side takes nothing
	// from a held one's draw on the other, and solutes alike on both sides cancel whatever else is there
	Driving out;
	for (int k = 0; k < 2; ++k) {
		double weighted = 0.0, mol = 0.0;
		const size_t species_n = sums.solute_mol[k].size();
		for (size_t sp = 0; sp < species_n; ++sp) {
			const double n = sums.solute_mol[k][sp];
			if (n > 0.0) {
				weighted += reflection_of(table, divider, static_cast<int32_t>(sp)) * n;
				mol += n;
			}
		}
		out.share[k] = mol > 0.0 ? weighted / mol : 1.0;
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

double upstream_share(double pe) {
	if (!(pe > 1e-4)) {
		return 0.5 + std::max(pe, 0.0) / 12.0; // (its series: 1/2 + Pe/12 - Pe^3/720)
	}
	return 1.0 / -expm1(-pe) - 1.0 / pe; // (Pe without end, a permeability of nought: 1)
}

void drag(const SpeciesTable &table, const CellMeta::Divider &divider, const CellState &c, const CellState &d, double v_from, double v_to, double carried_m3, double area_s,
		double kelvin, std::vector<SpeciesAmount> &amounts) {
	// (Stage 1463: with or without a list of its own. A membrane of one reflection under 1 and a cut-off drove its water
	// to what it held, up the water's own potential against a crossing salt, and carried none of the salt to pay for it)
	for (size_t sp = c.amount.first(); sp < c.amount.size() && v_from > 0.0 && v_to > 0.0; sp = c.amount.after(sp)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(sp) });
		const double free = 1.0 - reflection_of(table, divider, static_cast<int32_t>(sp));
		if (def.phase != Phase::Aqueous || !(free > 0.0) || c.amount[sp] <= 0) {
			continue;
		}
		// (Stage 1463) its own crossing, m/s: the list's, else its D over the slab (no slab: the two sides' mean)
		const CellMeta::Divider::Solute *own = divider.solute(static_cast<int32_t>(sp));
		const double slab = divider.thickness * divider.formation;
		const double crossing = own != nullptr ? own->permeability : slab > 0.0 ? diffusion(table, SpeciesId{ static_cast<int32_t>(sp) }, kelvin) / slab : HUGE_VAL;
		const double pe = crossing > 0.0 ? (area_s > 0.0 ? free * carried_m3 / (crossing * area_s) : 0.0) : HUGE_VAL;
		const double w = upstream_share(pe);
		const double carried = w * static_cast<double>(c.amount[sp]) / v_from + (1.0 - w) * static_cast<double>(sp < d.amount.size() ? d.amount[sp] : 0) / v_to; // quanta/m^3
		const auto n = static_cast<int64_t>(std::min(free * carried * carried_m3, ACROSS_AT_MOST * static_cast<double>(c.amount[sp])));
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
