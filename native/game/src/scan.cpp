// An analytical ultracentrifuge's scan (GAME_SPEC §13; Stage 546): its scanner's data and a boundary read of a scan.
#include "lab/scan.hpp"

#include "lab/centrifuges_data.hpp"
#include "lab/colour.hpp"
#include "chem/math.hpp"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <cmath>

namespace lab::scan {

const Model &model() {
	static const Model m = [] {
		const nlohmann::json j = nlohmann::json::parse(CENTRIFUGES_JSON).at("analytical_ultracentrifuge").at("scan");
		Model o;
		o.first_nm = j.at("nm").at(0).get<double>();
		o.last_nm = j.at("nm").at(1).get<double>();
		o.path_cm = j.at("path_mm").get<double>() * 0.1;
		o.inner_mm = j.at("radii_mm").at(0).get<double>();
		o.outer_mm = j.at("radii_mm").at(1).get<double>();
		o.step_mm = j.at("step_mm").get<double>();
		o.resolution = j.at("resolution").get<double>();
		o.most = j.at("most").get<double>();
		o.radius_mm = j.at("radius_resolution_mm").get<double>();
		return o;
	}();
	return m;
}

const std::vector<double> &radii() {
	static const std::vector<double> r = [] {
		const Model &m = model();
		std::vector<double> out;
		const int n = static_cast<int>(std::lround((m.outer_mm - m.inner_mm) / m.step_mm));
		for (int k = 0; k <= n; ++k) {
			out.push_back(m.inner_mm + m.step_mm * k);
		}
		return out;
	}();
	return r;
}

std::optional<Boundary> boundary(const std::vector<double> &mm, const std::vector<double> &a) {
	const size_t n = std::min(mm.size(), a.size());
	size_t first = 0;
	while (first < n && !(a[first] >= 0.0)) {
		++first; // (over the meniscus: no liquid there, none read)
	}
	if (n < first + 8) {
		return std::nullopt;
	}
	// the plateau: past the middle of the rise, where the scan is flattest; the rise's steepest place is searched short of
	// the foot's own pile: the first place the absorbance stops rising by a part in a hundred a step
	double top = 0.0;
	size_t flat = n;
	for (size_t i = first + 1; i + 1 < n; ++i) {
		const double step = a[i + 1] - a[i];
		top = std::max(top, a[i]);
		if (a[i] > 0.02 && a[first] < 0.1 * a[i] && step < 0.005 * a[i]) {
			flat = i;
			break;
		}
	}
	if (flat >= n) {
		return std::nullopt;
	}
	// (its plateau: the level it comes to before the foot's pile, the flattest of what follows)
	double least = 1e300, plateau = a[flat];
	for (size_t i = flat; i + 1 < n; ++i) {
		const double step = std::fabs(a[i + 1] - a[i]);
		if (a[i] > 1.2 * a[flat]) {
			break;
		}
		if (step < least) {
			least = step;
			plateau = a[i];
		}
	}
	const auto at = [&](double part) {
		for (size_t i = first + 1; i < n; ++i) {
			if (a[i] >= part * plateau && a[i] > a[i - 1]) {
				return mm[i - 1] + (part * plateau - a[i - 1]) / (a[i] - a[i - 1]) * (mm[i] - mm[i - 1]);
			}
		}
		return mm[first];
	};
	return Boundary{ at(0.5), (at(0.75) - at(0.25)) / (2.0 * 0.67448975019608171), plateau };
}

uint32_t seen_through(const chem::optics::Spectrum &a) {
	const chem::optics::Spectrum &light = chem::optics::d65(), &x = chem::optics::xbar(), &y = chem::optics::ybar(), &z = chem::optics::zbar();
	chem::optics::Xyz seen{};
	double white = 0.0;
	for (size_t i = 0; i < a.size(); ++i) {
		const double through = light[i] * chem::portable::exp(-a[i] * 2.302585092994046);
		white += light[i] * y[i];
		seen.x += through * x[i];
		seen.y += through * y[i];
		seen.z += through * z[i];
	}
	seen.x /= white;
	seen.y /= white;
	seen.z /= white;
	double rgb[3];
	to_linear_srgb(seen, rgb);
	gamut_map(rgb);
	uint32_t out = 0;
	for (const double c : rgb) {
		out = (out << 8) | static_cast<uint32_t>(std::lround(255.0 * std::clamp(srgb_encode(std::clamp(c, 0.0, 1.0)), 0.0, 1.0)));
	}
	return (out << 8) | 0xFFu;
}

} // namespace lab::scan
