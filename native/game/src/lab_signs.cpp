// (Stage 1165, GAME_SPEC §13.24 Reaction signs; docs/TDD_1165_REACTION_SIGNS.md) each item's processes that turned over
// the last lab second, from the kernel's own extents (StepFlows::extent): summed as each step ends, a quarter of a
// lab-second a slot, and read as a view is made
#include "lab_impl.hpp"
#include "lab/calculator.hpp"

namespace lab {

auto Lab::Impl::tally_signs() -> void {
	// the step's own extents, kept only where a reaction turned: a few cells' few rows (nothing is solved again)
	const StepFlows &f = sim->flows();
	SignQuarter &q = sign_quarters[sign_now];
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

auto Lab::Impl::signs_of(const Item &x) const -> std::vector<ReactionSign> {
	std::vector<ReactionSign> out;
	if (!sim) {
		return out;
	}
	const SpeciesTable &table = this->table();
	const size_t rated = sim->rated().size(), all = rated + sim->equilibria().size();
	double seconds = 0.0;
	for (const SignQuarter &q : sign_quarters) {
		seconds += q.seconds;
	}
	if (!(seconds > 0.0)) {
		return out;
	}
	// what turned in its cells (its own, and its layers'), summed over the last lab second
	const std::vector<CellId> cells = holding(x);
	SparseCounts turned(all);
	for (const SignQuarter &q : sign_quarters) {
		for (const CellId c : cells) {
			if (c.index >= 0 && static_cast<size_t>(c.index) < q.extent.size() && q.extent[static_cast<size_t>(c.index)].size() == all) {
				q.extent[static_cast<size_t>(c.index)].each([&](size_t r, int64_t n) { turned[r] += n; });
			}
		}
	}
	const auto held = [&](SpeciesId s) { // mol, in all its cells
		int64_t n = 0;
		for (const CellId c : cells) {
			n += world().snapshot_cell(c).amount[static_cast<size_t>(s.index)];
		}
		return static_cast<double>(n) * MOL_PER_QUANTUM;
	};
	turned.each([&](size_t r, int64_t n) {
		const Reaction &reaction = r < rated ? sim->rated()[r] : sim->equilibria()[r - rated];
		const double rate = static_cast<double>(n) * MOL_PER_QUANTUM / seconds; // of its own terms (its ions)
		const bool reversed = rate < 0.0;
		ReactionSign sign;
		sign.id = std::string(reaction.id());
		sign.reversed = reversed;
		// as a student writes it, where the tables give it: a whole multiple `per` of its own terms (Stage 63)
		const std::span<const Term> written = calc::written_terms(reaction);
		sign.written = written.data() != reaction.terms().data();
		double per = 1.0;
		if (sign.written) {
			const Term &first = reaction.terms()[0];
			int64_t w = 0;
			for (const Term &t : written) {
				for (const auto &[ion, count] : table.as_species(t.species)) {
					w += ion.index == first.species.index ? static_cast<int64_t>(t.nu) * count : 0;
				}
			}
			per = w != 0 && first.nu != 0 ? static_cast<double>(w) / first.nu : 1.0;
		}
		sign.equation = calc::equation(table, reaction, reversed);
		sign.rate_mol_s = rate / per;
		// its heat at 25 C, sum nu hf of its own terms: known only where every species' formation enthalpy is
		if (const std::optional<double> dh = calc::heat_j_mol(table, reaction)) {
			sign.heat_j_mol = (reversed ? -*dh : *dh) * per;
			sign.watts = -rate * *dh;
		}
		double scarcest = std::numeric_limits<double>::infinity(); // of what it runs from: mol over its coefficient
		for (const Term &t : reaction.terms()) {
			if ((t.nu < 0) != reversed) {
				scarcest = std::min(scarcest, held(t.species) / std::abs(t.nu));
			}
		}
		// running: at least RUNNING_SHARE of its scarcer reactant a lab minute, a trace counted as TRACE_MOL
		sign.running = std::fabs(rate) * 60.0 >= ReactionSign::RUNNING_SHARE * std::max(scarcest, ReactionSign::TRACE_MOL);
		out.push_back(std::move(sign));
	});
	return out;
}

} // namespace lab
