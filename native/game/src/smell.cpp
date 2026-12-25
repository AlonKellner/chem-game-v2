#include "lab/smell.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace lab::smell {

// (mixture.py's intensity_of) the chance it is detected, 1 / (1 + oav^-slope), times its Hill growth once it is
double intensity_of(double oav, const Psycho &psycho) {
	if (!(oav > 0.0)) {
		return 0.0;
	}
	const double detect = 1.0 / (1.0 + chem::pow(oav, -psycho.detect_slope));
	const double grown = 1.0 / (1.0 + chem::pow(psycho.half / oav, psycho.growth));
	return detect * grown;
}

Point point(std::span<const Part> parts, const Psycho &psycho) {
	Point out;
	out.weights.assign(parts.size(), 0.0);
	std::vector<double> each(parts.size(), 0.0);
	double share_sum = 0.0, some_sum = 0.0, norm_sum = 0.0;
	for (size_t k = 0; k < parts.size(); ++k) {
		const Smell *row = parts[k].row;
		const double oav = row != nullptr && row->threshold > 0.0 ? parts[k].fraction / row->threshold : 0.0;
		each[k] = intensity_of(oav, psycho);
		if (each[k] > 0.0) {
			share_sum += chem::pow(each[k], psycho.overshadow);
			some_sum += each[k];
			norm_sum += chem::pow(each[k], psycho.norm);
		}
	}
	if (!(share_sum > 0.0)) {
		return out; // nothing smelled: a neutral room's point, every number nought
	}
	for (size_t k = 0; k < parts.size(); ++k) {
		if (!(each[k] > 0.0)) {
			continue; // (not a term at all)
		}
		const double w = chem::pow(each[k], psycho.overshadow) / share_sum;
		out.weights[k] = w;
		for (size_t n = 0; n < SMELL_NUMBERS; ++n) {
			out.look[n] += w * parts[k].row->look[n];
		}
		out.pleasantness += each[k] * parts[k].row->pleasantness / some_sum;
		out.irritant = out.irritant || parts[k].row->irritant;
	}
	out.intensity = std::min(1.0, chem::pow(norm_sum, 1.0 / psycho.norm));
	return out;
}

std::string check_room(std::span<const double> room, std::span<const double> fractions, bool reached) {
	if (room.size() != fractions.size()) {
		return "SM-R1: the room's species and the reading's differ in number";
	}
	for (size_t s = 0; s < room.size(); ++s) {
		if (!(fractions[s] >= 0.0 && fractions[s] <= 1.0)) {
			return "SM-R1: species " + std::to_string(s) + "'s fraction " + std::to_string(fractions[s]) + " is outside 0 to 1";
		}
		if (!reached && fractions[s] != room[s]) {
			return "SM-R1: no mouth reaches it, yet species " + std::to_string(s) + "'s fraction is not the room's";
		}
	}
	return {};
}

std::string check_neutral(const Point &p) {
	const bool none = p.intensity == 0.0 && p.pleasantness == 0.0 && !p.irritant && std::all_of(p.look.begin(), p.look.end(), [](double v) { return v == 0.0; }) &&
		std::all_of(p.weights.begin(), p.weights.end(), [](double w) { return w == 0.0; });
	return none ? std::string{} : "SM-N1: no odorous gas, yet it smells (intensity " + std::to_string(p.intensity) + ")";
}

std::string check_within(const Point &p, std::span<const Part> parts) {
	for (size_t n = 0; n < SMELL_NUMBERS; ++n) {
		double lo = 1.0, hi = 0.0;
		bool any = false;
		for (size_t k = 0; k < parts.size() && k < p.weights.size(); ++k) {
			if (p.weights[k] > 0.0 && parts[k].row != nullptr) {
				lo = std::min(lo, parts[k].row->look[n]);
				hi = std::max(hi, parts[k].row->look[n]);
				any = true;
			}
		}
		const double slack = 1e-12;
		if (any && (p.look[n] < lo - slack || p.look[n] > hi + slack)) {
			return "SM-M1: its look's number " + std::to_string(n) + " is " + std::to_string(p.look[n]) + ", outside its parts' " + std::to_string(lo) + " to " + std::to_string(hi);
		}
	}
	return {};
}

std::string check_smooth(std::span<const Point> walk, double most) {
	for (size_t k = 1; k < walk.size(); ++k) {
		const Point &a = walk[k - 1], &b = walk[k];
		if (std::fabs(b.intensity - a.intensity) > most) {
			return "SM-M2: its intensity jumps by " + std::to_string(b.intensity - a.intensity) + " at step " + std::to_string(k);
		}
		for (size_t n = 0; n < SMELL_NUMBERS; ++n) {
			if (std::fabs(b.intensity * b.look[n] - a.intensity * a.look[n]) > most) {
				return "SM-M2: its look's number " + std::to_string(n) + " jumps at step " + std::to_string(k);
			}
		}
	}
	return {};
}

std::string check_odourless(const Point &without, const Point &with) {
	const bool same = without.intensity == with.intensity && without.pleasantness == with.pleasantness && without.look == with.look && without.irritant == with.irritant;
	return same ? std::string{} : "SM-M3: an odourless gas added changed its smell";
}

Point of_air(const std::map<std::string, double> &fractions, const Smells *smells, const Psycho &psycho) {
	std::vector<Part> parts;
	if (smells != nullptr) {
		for (const auto &[species, x] : fractions) {
			if (const Smell *row = smells->of_species(species); row != nullptr && x > 0.0) {
				parts.push_back(Part{ x, row });
			}
		}
	}
	return point(parts, psycho);
}

} // namespace lab::smell
