#include "chem/lamm.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace chem::lamm {
namespace {

constexpr double FALLS = 2.0; // (parts' lengths a step: the stages' second order leaves the spreading to a hundredth)
constexpr int64_t MOST_STEPS = 4096; // (a step of the lab's past them is at its rest: L-stable, it lands on it)

// x / (e^x - 1), by its series near nought
double bernoulli(double x) {
	if (std::fabs(x) < 1e-3) {
		const double x2 = x * x;
		return 1.0 - 0.5 * x + x2 / 12.0 - x2 * x2 / 720.0;
	}
	return x > 700.0 ? x * exp(-x) : x / (exp(x) - 1.0);
}

// (I - h L) out = in, L the fluxes' matrix: down gap i goes a[i] n_i - b[i] n_{i+1}. An M-matrix: Thomas's needs no pivot
void solve(const std::vector<double> &a, const std::vector<double> &b, double h, const std::vector<double> &in, std::vector<double> &out, std::vector<double> &up) {
	const size_t n = in.size();
	for (size_t i = 0; i < n; ++i) {
		const double lo = i > 0 ? -h * a[i - 1] : 0.0;
		const double mid = 1.0 + (i + 1 < n ? h * a[i] : 0.0) + (i > 0 ? h * b[i - 1] : 0.0);
		const double pivot = mid - (i > 0 ? lo * up[i - 1] : 0.0);
		up[i] = i + 1 < n ? -h * b[i] / pivot : 0.0;
		out[i] = (in[i] - (i > 0 ? lo * out[i - 1] : 0.0)) / pivot;
	}
	for (size_t i = n - 1; i-- > 0;) {
		out[i] -= up[i] * out[i + 1];
	}
}

} // namespace

void carry(std::vector<double> &share, const Path &path, double d, double dt) {
	const size_t n = share.size();
	if (n < 2 || path.across.size() + 1 != n || path.apart.size() + 1 != n || path.sigma.size() + 1 != n || !(path.volume > 0.0) || !(d > 0.0) || !(dt > 0.0)) {
		return;
	}
	std::vector<double> a(n - 1), b(n - 1), first(n), next(n), up(n);
	double fastest = 0.0; // (parts' lengths a second)
	for (size_t i = 0; i + 1 < n; ++i) {
		const double g = d * path.across[i] / (path.apart[i] * path.volume), x = path.sigma[i] * path.apart[i];
		a[i] = g * bernoulli(-x);
		b[i] = g * bernoulli(x);
		fastest = std::max(fastest, d * std::fabs(path.sigma[i]) / path.apart[i]);
	}
	const double wants = fastest * dt / FALLS;
	const int64_t steps = wants < static_cast<double>(MOST_STEPS) ? static_cast<int64_t>(wants) + 1 : MOST_STEPS;
	constexpr double GAMMA = 0.29289321881345248; // 1 - 1/sqrt(2)
	const double h = dt / static_cast<double>(steps);
	for (int64_t k = 0; k < steps; ++k) {
		solve(a, b, GAMMA * h, share, first, up);
		// share + (1 - gamma) h L first, with gamma h L first = first - share
		for (size_t i = 0; i < n; ++i) {
			next[i] = share[i] + (1.0 - GAMMA) / GAMMA * (first[i] - share[i]);
		}
		solve(a, b, GAMMA * h, next, share, up);
	}
	// nothing under nought, and the sum kept
	double sum = 0.0;
	for (double &s : share) {
		s = s > 0.0 ? s : 0.0;
		sum += s;
	}
	for (double &s : share) {
		s = sum > 0.0 ? s / sum : 1.0 / static_cast<double>(n);
	}
}

double held_between(const std::vector<double> &share, double from, double to) {
	double out = 0.0;
	for (size_t k = from > 0.0 ? static_cast<size_t>(from) : 0; k < share.size() && static_cast<double>(k) < to; ++k) {
		const double lo = std::max(from, static_cast<double>(k)), hi = std::min(to, static_cast<double>(k) + 1.0);
		out += hi > lo ? share[k] * (hi - lo) : 0.0;
	}
	return out;
}

std::string check_FR1(const std::vector<double> &share, const std::vector<double> &ends, const std::vector<int64_t> &held) {
	char buffer[160];
	if (share.size() != PARTS) {
		return "FR1: a front of " + std::to_string(share.size()) + " parts";
	}
	double sum = 0.0;
	for (size_t k = 0; k < share.size(); ++k) {
		if (!(share[k] >= 0.0)) {
			std::snprintf(buffer, sizeof buffer, "FR1: part %zu of a front holds %g", k, share[k]);
			return buffer;
		}
		sum += share[k];
	}
	if (!(std::fabs(sum - 1.0) < 1e-9)) {
		std::snprintf(buffer, sizeof buffer, "FR1: a front's shares sum to %.12g", sum);
		return buffer;
	}
	double all = 0.0;
	for (const int64_t h : held) {
		all += static_cast<double>(h);
	}
	for (size_t i = 0; i < held.size() && i < ends.size(); ++i) {
		const double of = held_between(share, i > 0 ? ends[i - 1] : 0.0, ends[i]) * all;
		if (!(std::fabs(of - static_cast<double>(held[i])) <= SLACK + 1e-9 * all)) {
			std::snprintf(buffer, sizeof buffer, "FR1: layer %zu holds %lld quanta, its front %.1f", i, static_cast<long long>(held[i]), of);
			return buffer;
		}
	}
	return {};
}

} // namespace chem::lamm
