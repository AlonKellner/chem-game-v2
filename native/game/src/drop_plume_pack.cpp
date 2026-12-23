// A drop's plume's runs as built, packed (GAME_SPEC §13.4; Stage 716, lab/drop_plume.hpp): what chem_plumegen keeps in
// its cache and the build embeds, and what the lab reads back. Little-endian, its numbers' bits as they are.
#include "lab/drop_plume.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace lab::drop_plume {

namespace {

constexpr uint32_t MAGIC = 0x314d4c50u; // "PLM1"

void put(std::vector<uint8_t> &o, const void *p, size_t n) {
	const auto *b = static_cast<const uint8_t *>(p);
	o.insert(o.end(), b, b + n);
}
template <class T> void put(std::vector<uint8_t> &o, T v) { put(o, &v, sizeof v); }

struct Reader {
	const uint8_t *p;
	size_t left;
	bool ok = true;
	template <class T> T get() {
		T v{};
		if (left < sizeof v) {
			ok = false;
			return v;
		}
		std::memcpy(&v, p, sizeof v);
		p += sizeof v;
		left -= sizeof v;
		return v;
	}
};

} // namespace

std::vector<uint8_t> pack(const Run &r) {
	std::vector<uint8_t> o;
	put(o, MAGIC);
	for (double v : { r.reynolds, r.ring, r.floor_radii, r.half_width_radii, r.height_radii }) {
		put(o, v);
	}
	put(o, static_cast<int32_t>(r.grid_x));
	put(o, static_cast<int32_t>(r.grid_z));
	put(o, static_cast<int32_t>(r.ages.size()));
	for (double a : r.ages) {
		put(o, a);
	}
	for (float m : r.most) {
		put(o, m);
	}
	// each level; a run of zeros a zero and how many (1 to 255)
	for (size_t i = 0; i < r.levels.size();) {
		if (r.levels[i] != 0) {
			o.push_back(r.levels[i++]);
			continue;
		}
		size_t n = 0;
		while (i < r.levels.size() && r.levels[i] == 0 && n < 255) {
			++i;
			++n;
		}
		o.push_back(0);
		o.push_back(static_cast<uint8_t>(n));
	}
	return o;
}

bool unpack(const uint8_t *bytes, size_t size, Run &r) {
	Reader in{ bytes, size };
	if (in.get<uint32_t>() != MAGIC) {
		return false;
	}
	r.reynolds = in.get<double>();
	r.ring = in.get<double>();
	r.floor_radii = in.get<double>();
	r.half_width_radii = in.get<double>();
	r.height_radii = in.get<double>();
	r.grid_x = in.get<int32_t>();
	r.grid_z = in.get<int32_t>();
	const int32_t ages = in.get<int32_t>();
	if (!in.ok || r.grid_x <= 0 || r.grid_z <= 0 || ages <= 0 || ages > 4096 || r.grid_x > 4096 || r.grid_z > 4096) {
		return false;
	}
	r.ages.resize(static_cast<size_t>(ages));
	for (double &a : r.ages) {
		a = in.get<double>();
	}
	for (float &m : r.most) {
		m = in.get<float>();
	}
	const size_t n = static_cast<size_t>(ages) * static_cast<size_t>(r.grid_z) * static_cast<size_t>(r.grid_x) * BANDS;
	r.levels.assign(n, 0);
	size_t i = 0;
	while (in.ok && i < n && in.left > 0) {
		const uint8_t v = in.get<uint8_t>();
		if (v != 0) {
			r.levels[i++] = v;
			continue;
		}
		i += in.get<uint8_t>();
	}
	return in.ok && i == n && in.left == 0;
}

Run run_of(const Frames &f, double radius_m, double unit_s, double reynolds, double ring, double floor_radii) {
	Run r;
	r.reynolds = reynolds;
	r.ring = ring;
	r.floor_radii = floor_radii;
	r.half_width_radii = f.half_width_m / radius_m;
	r.height_radii = f.height_m / radius_m;
	r.grid_x = f.grid_x;
	r.grid_z = f.grid_z;
	for (double a : f.ages_s) {
		r.ages.push_back(a / unit_s);
	}
	for (const std::vector<float> &frame : f.frames) {
		for (size_t i = 0; i < frame.size(); ++i) {
			float &m = r.most[i % BANDS];
			m = std::max(m, static_cast<float>(static_cast<double>(frame[i]) / radius_m));
		}
	}
	r.levels.reserve(f.frames.size() * f.frames.front().size());
	for (const std::vector<float> &frame : f.frames) {
		for (size_t i = 0; i < frame.size(); ++i) {
			const double most = static_cast<double>(r.most[i % BANDS]);
			const double v = most > 0.0 ? std::max(0.0, static_cast<double>(frame[i]) / radius_m / most) : 0.0;
			r.levels.push_back(static_cast<uint8_t>(std::min(255.0, std::floor(255.0 * std::sqrt(v) + 0.5))));
		}
	}
	return r;
}

} // namespace lab::drop_plume
