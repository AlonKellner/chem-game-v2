#include "lab/fronts.hpp"

#include "chem/math.hpp"
#include "lab/flocs.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace lab::fronts {

Fallen fallen(const Size &size, double clock, double steeper) {
	const auto down = [&](double v) {
		const double d = v * std::max(clock, 0.0);
		return steeper * d > 1e-9 ? (chem::portable::exp(std::min(steeper * d, 700.0)) - 1.0) / steeper : d;
	};
	return { down(size.slow), down(size.fast) };
}

double depth_left(const Fallen &f, double reach, double over) {
	if (over > 0.0) {
		return over < reach ? std::max(depth_left(f, reach) - depth_left(f, over), 0.0) : 0.0;
	}
	if (!(reach > f.least)) {
		return 0.0;
	}
	if (!(f.most > f.least * (1.0 + 1e-9))) {
		return reach - f.least;
	}
	const double most = std::min(f.most, reach); // (what has not all landed)
	return (most - f.least) / (f.most - f.least) * (reach - 0.5 * (f.least + most));
}

double still_at(const Fallen &f, double under) {
	if (under < f.least) {
		return 0.0;
	}
	return f.most > f.least * (1.0 + 1e-9) ? std::min((under - f.least) / (f.most - f.least), 1.0) : 1.0;
}

std::vector<double> held_of(const std::vector<Size> &sizes, const std::vector<double> &had, double held) {
	std::vector<double> out = had;
	out.resize(sizes.size(), 0.0);
	const double was = std::accumulate(out.begin(), out.end(), 0.0);
	if (was > held) {
		for (double &m3 : out) {
			m3 *= std::max(held, 0.0) / was;
		}
		return out;
	}
	std::vector<size_t> order(sizes.size());
	std::iota(order.begin(), order.end(), size_t{ 0 });
	std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return sizes[a].slow + sizes[a].fast < sizes[b].slow + sizes[b].fast; });
	double more = held - was;
	for (const size_t k : order) {
		const double takes = std::clamp(more, 0.0, std::max(sizes[k].m3 - out[k], 0.0));
		out[k] += takes;
		more -= takes;
	}
	return out;
}

Settled settled(const std::vector<double> &held, const std::vector<Fallen> &was, const std::vector<Fallen> &now, double began, double level, double bed, double packing, double steeper) {
	Settled out;
	out.held = held;
	out.bed = bed;
	const double over = began - level;
	std::vector<double> thick(held.size(), 0.0); // (what of each stands a unit of height under its top)
	double all = 0.0;
	for (size_t k = 0; k < held.size(); ++k) {
		const double depth = depth_left(was[k], began - bed, over);
		// (a grain that began x under the rest is x (1 + steeper d) under them once they have fallen d: so much thinner)
		const double thins = (1.0 + steeper * 0.5 * (was[k].least + was[k].most)) / (1.0 + steeper * 0.5 * (now[k].least + now[k].most));
		thick[k] = depth > 0.0 ? held[k] / depth * std::min(thins, 1.0) : 0.0; // (none: it has come down)
		all += held[k];
	}
	const auto joins = [&](double at) { // what the bed takes, its top there
		double stays = 0.0;
		for (size_t k = 0; k < held.size(); ++k) {
			out.held[k] = std::min(thick[k] * depth_left(now[k], began - at, over), held[k]);
			stays += out.held[k];
		}
		return all - stays;
	};
	// the bed's top is where what it took, packed, reaches: what it takes grows with its height slower than the height does
	// (a cloud thinner than its bed), so there is one such
	double lo = bed, hi = std::max(std::min(bed + all / packing, std::min(level, began)), bed);
	for (int i = 0; i < 50 && hi - lo > 1e-13 * began; ++i) {
		const double mid = 0.5 * (lo + hi);
		(bed + joins(mid) / packing > mid ? lo : hi) = mid;
	}
	out.bed = bed + joins(0.5 * (lo + hi)) / packing;
	return out;
}

double hindrance(double share) {
	return chem::portable::pow(1.0 - std::clamp(share, 0.0, 1.0), flocs::constants().hindered);
}

double crowding(const std::vector<double> &held, const std::vector<double> &deep) {
	// (two sizes stand together as deep as the shallower of them does)
	double all = 0.0, squares = 0.0;
	for (size_t i = 0; i < held.size(); ++i) {
		all += held[i];
		for (size_t j = 0; j < held.size(); ++j) {
			const double deeper = std::max(deep[i], deep[j]);
			squares += deeper > 0.0 ? held[i] * held[j] / deeper : 0.0;
		}
	}
	return all > 0.0 ? std::min(squares / all, 1.0) : 0.0;
}

std::vector<Size> sizes_of(const std::vector<double> &m3, const std::vector<double> &diameter_m, const std::vector<double> &speed) {
	const size_t n = m3.size();
	std::vector<Size> out(n);
	const auto near = [&](size_t a, size_t b) { return diameter_m[a] <= SPREAD * diameter_m[b] && speed[a] > 0.0 && speed[b] > 0.0; };
	for (size_t k = 0; k < n; ++k) {
		const bool up = k > 0 && near(k - 1, k), down = k + 1 < n && near(k, k + 1);
		const double over = up ? std::sqrt(speed[k - 1] * speed[k]) : 0.0, under = down ? std::sqrt(speed[k] * speed[k + 1]) : 0.0;
		out[k].m3 = m3[k];
		out[k].fast = up ? over : down ? speed[k] * speed[k] / under : speed[k];
		out[k].slow = down ? under : up ? speed[k] * speed[k] / over : speed[k];
	}
	return out;
}

} // namespace lab::fronts
