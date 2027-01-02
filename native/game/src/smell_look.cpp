// A smell as it is shown (T-SMELL-7, Stage 1992): lab/smell_look.hpp.
#include "lab/smell_look.hpp"

#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lab::smell {

namespace {

std::array<double, 3> linear_of(double l, double a, double b) { // OKLab to linear sRGB (looks._linear)
	const auto cube = [](double v) { return v * v * v; };
	const double l_ = cube(l + 0.3963377774 * a + 0.2158037573 * b), m_ = cube(l - 0.1055613458 * a - 0.0638541728 * b), s_ = cube(l - 0.0894841775 * a - 1.2914855480 * b);
	return { 4.0767416621 * l_ - 3.3077115913 * m_ + 0.2309699292 * s_, -1.2684380046 * l_ + 2.6097574011 * m_ - 0.3413193965 * s_,
		-0.0041960863 * l_ - 0.7034186147 * m_ + 1.7076147010 * s_ };
}

double soft_of(double k) { // procedural.soft_of
	return 2.0 * k * std::sqrt(std::max(k, 0.0));
}

// a source's word for how strong it is: the strength has its own line, by what is in the air here
bool of_strength(const std::string &word) {
	static const std::array<const char *, 6> said{ "faint", "mild", "weak", "strong", "powerful", "intense" };
	return std::any_of(said.begin(), said.end(), [&](const char *s) { return word == s; });
}

} // namespace

std::array<double, 3> colour_of(double c0, double c1, double c2) {
	const double lightness = 0.30 + 0.65 * c0, da = c1 * 2.0 - 1.0, db = c2 * 2.0 - 1.0;
	const double share = std::max(std::fabs(da), std::fabs(db)), norm = std::max(std::sqrt(da * da + db * db), 1e-12);
	double lo = 0.0, hi = 0.4; // the chroma the screen shows at that lightness and hue
	for (int i = 0; i < 9; ++i) {
		const double mid = 0.5 * (lo + hi);
		const std::array<double, 3> lin = linear_of(lightness, da / norm * mid, db / norm * mid);
		const bool ok = std::all_of(lin.begin(), lin.end(), [](double v) { return v >= -0.0005 && v <= 1.0005; });
		(ok ? lo : hi) = mid;
	}
	const double chroma = share < 1e-4 ? 0.0 : lo * share;
	std::array<double, 3> out = linear_of(lightness, da / norm * chroma, db / norm * chroma);
	for (double &v : out) {
		v = std::clamp(v, 0.0, 1.0);
		v = v <= 0.0031308 ? 12.92 * v : 1.055 * chem::pow(v, 1.0 / 2.4) - 0.055;
	}
	return out;
}

Look look_of(const std::array<double, SMELL_NUMBERS> &n) {
	Look out;
	out.front = colour_of(n[0], n[1], n[2]);
	out.back = colour_of(n[3], n[4], n[5]);
	out.knobs = { n[6], n[7], DIRECTION, n[8], n[9], n[10], n[11], n[12], n[13] };
	out.soft = soft_of(n[14]);
	out.after = soft_of(n[15]);
	return out;
}

double shown(double intensity, double strongest) {
	return std::clamp(intensity / std::max(ROOM_LEVEL, strongest), 0.0, 1.0);
}

double pulse(double t) {
	const double s = (t - PULSE_S * std::floor(t / PULSE_S)) / PULSE_UP_S;
	return s < 1.0 ? 0.5 * (1.0 - chem::cos(2.0 * std::numbers::pi * s)) : 0.0;
}

const char *level_word(double intensity) { // (about a threshold's own, ten and a hundred and some thousands of it)
	return intensity < 0.06 ? "barely there" : intensity < 0.2 ? "faint" : intensity < ROOM_LEVEL ? "clear" : intensity < 0.6 ? "strong" : "overpowering";
}

const char *pleasant_word(double p) {
	return p < -0.6 ? "foul" : p < -0.15 ? "unpleasant" : p <= 0.15 ? "" : p <= 0.6 ? "pleasant" : "lovely";
}

Words words_of(const Point &p, std::span<const Part> parts, size_t most) {
	Words out;
	out.stings = p.irritant;
	struct Said {
		const std::string *word;
		double by; // how much of the smell says it
	};
	std::vector<Said> all;
	double heaviest = 0.0;
	for (size_t k = 0; k < parts.size() && k < p.weights.size(); ++k) {
		const Smell *row = parts[k].row;
		if (row == nullptr || !(p.weights[k] > 0.0)) {
			continue;
		}
		if (p.weights[k] > heaviest) {
			heaviest = p.weights[k];
			out.like = row->words.empty() && !row->like.empty() ? row->like.front() : std::string{};
		}
		for (size_t n = 0; n < row->words.size(); ++n) {
			if (of_strength(row->words[n])) {
				continue;
			}
			const double by = p.weights[k] / static_cast<double>(n + 1);
			const auto had = std::find_if(all.begin(), all.end(), [&](const Said &s) { return *s.word == row->words[n]; });
			if (had == all.end()) {
				all.push_back(Said{ &row->words[n], by });
			} else {
				had->by += by;
			}
		}
	}
	std::stable_sort(all.begin(), all.end(), [](const Said &a, const Said &b) { return a.by > b.by; });
	for (size_t k = 0; k < all.size() && k < most; ++k) {
		out.words.push_back(*all[k].word);
	}
	return out;
}

std::string Words::line() const {
	std::string out;
	for (const std::string &w : words) {
		out += (out.empty() ? "" : ", ") + w;
	}
	if (!like.empty()) {
		out += (out.empty() ? "like " : "; like ") + like;
	}
	return out.empty() ? "no words for it" : out;
}

} // namespace lab::smell
