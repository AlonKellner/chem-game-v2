#include "lab/buffering.hpp"

#include "chem/components.hpp"
#include "chem/math.hpp"
#include "chem/quantity.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

Buffering::Buffering(const chem::SpeciesTable &table, std::span<const chem::Reaction> equilibria, std::span<const double> quanta) {
	const int32_t water = table.find("water").index, proton = table.find("hydrogen_ion").index, hydroxide = table.find("hydroxide_ion").index;
	if (water < 0 || proton < 0 || hydroxide < 0 || !(quanta[static_cast<size_t>(water)] > 0.0)) {
		return;
	}
	// (water's ions are there however few: a speciation in whole amounts has none of one in a strong acid or base)
	const auto there = [&](int32_t s) {
		const double n = quanta[static_cast<size_t>(s)];
		return s == proton || s == hydroxide ? std::max(n, 1e-6) : n;
	};
	std::vector<chem::Reaction> dissolved;
	for (const chem::Reaction &r : equilibria) {
		const auto &terms = r.terms();
		if (std::all_of(terms.begin(), terms.end(), [&](const auto &t) {
				return (t.species.index == water || table.species(t.species).phase == chem::Phase::Aqueous) && there(t.species.index) > 0.0;
			})) {
			dissolved.push_back(r);
		}
	}
	const chem::Components c = chem::components_of(dissolved, false);
	if (!c.ok) {
		return;
	}
	for (const chem::SpeciesId s : c.species) {
		species_.push_back(s.index);
	}
	const auto column = [&](int32_t s) { return static_cast<size_t>(std::find(species_.begin(), species_.end(), s) - species_.begin()); };
	const size_t of_water = column(water), of_proton = column(proton), kinds = c.conserved.size();
	if (of_water == species_.size() || of_proton == species_.size()) {
		return;
	}
	for (const std::vector<int64_t> &row : c.conserved) {
		sums_.emplace_back(row.begin(), row.end());
	}
	// M w = C(H+) - C(water), M_cd = sum_i C_ci C_di n_i: symmetric, each row scaled by its own diagonal
	std::vector<std::vector<double>> m(kinds, std::vector<double>(kinds + 1, 0.0));
	std::vector<double> scale(kinds);
	for (size_t a = 0; a < kinds; ++a) {
		for (size_t i = 0; i < species_.size(); ++i) {
			for (size_t b = 0; b < kinds; ++b) {
				m[a][b] += sums_[a][i] * sums_[b][i] * there(species_[i]);
			}
		}
		scale[a] = 1.0 / std::sqrt(m[a][a]);
		m[a][kinds] = sums_[a][of_proton] - sums_[a][of_water];
	}
	for (size_t a = 0; a < kinds; ++a) {
		for (size_t b = 0; b < kinds; ++b) {
			m[a][b] *= scale[a] * scale[b];
		}
		m[a][kinds] *= scale[a];
	}
	for (size_t a = 0; a < kinds; ++a) {
		size_t pivot = a;
		for (size_t r = a + 1; r < kinds; ++r) {
			pivot = std::fabs(m[r][a]) > std::fabs(m[pivot][a]) ? r : pivot;
		}
		if (!(std::fabs(m[pivot][a]) > 0.0)) {
			return;
		}
		std::swap(m[a], m[pivot]);
		for (size_t r = 0; r < kinds; ++r) {
			const double f = r == a ? 0.0 : m[r][a] / m[a][a];
			for (size_t b = a; f != 0.0 && b <= kinds; ++b) {
				m[r][b] -= f * m[a][b];
			}
		}
	}
	for (size_t a = 0; a < kinds; ++a) {
		weight_.push_back(m[a][kinds] / m[a][a] * scale[a]);
	}
	ok_ = std::all_of(weight_.begin(), weight_.end(), [](double w) { return std::isfinite(w); });
}

std::optional<double> Buffering::ph_per_second(std::span<const std::pair<int32_t, double>> mol_s) const {
	if (!ok_) {
		return std::nullopt;
	}
	double up = 0.0;
	for (size_t a = 0; a < sums_.size(); ++a) {
		double added = 0.0;
		for (const auto &[s, d] : mol_s) {
			const auto at = std::find(species_.begin(), species_.end(), s);
			added += at != species_.end() ? sums_[a][static_cast<size_t>(at - species_.begin())] * d / chem::MOL_PER_QUANTUM : 0.0;
		}
		up += weight_[a] * added;
	}
	return -up / chem::portable::log(10.0);
}

} // namespace lab
