// An experiment's unknowns as a seed rolls them (Stage 230, GAME_SPEC §13.11; docs/TDD_230_UNKNOWNS.md)
#include "lab/unknowns.hpp"

#include "lab/instruments.hpp"

#include <algorithm>

namespace lab {

double rolled(const nlohmann::json &value, uint64_t seed, const std::string &key) {
	if (value.is_array() && value.size() == 2) {
		const double lo = value.at(0).get<double>(), hi = value.at(1).get<double>();
		return lo + (hi - lo) * 0.5 * (1.0 + instruments::share(seed, key));
	}
	return value.get<double>();
}

size_t rolled_pick(size_t n, uint64_t seed, const std::string &item) {
	if (n == 0) {
		return 0;
	}
	const double u = 0.5 * (1.0 + instruments::share(seed, item + ":one_of"));
	return std::min(n - 1, static_cast<size_t>(u * static_cast<double>(n)));
}

uint64_t next_seed(uint64_t seed) {
	uint64_t z = seed + 0x9E3779B97F4A7C15ull;
	z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
	z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
	z ^= z >> 31;
	const uint64_t next = z >> 33;
	return next == 0 ? 1 : next;
}

} // namespace lab
