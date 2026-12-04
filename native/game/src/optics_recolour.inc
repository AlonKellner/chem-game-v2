// (Stage 167, T-REN-3's Phase 0: docs/TDD_167_RECOLOUR.md) What a pixel that bends light would lose if it kept the
// geometry of its correction rays as a few representative rays and coloured them anew for each spectrum, in place of
// keeping their light. Included inside namespace shader by optics_reference.cpp, after the per-pixel source: it calls
// the source's own ray_met and ray_shade, so a sample is a correction's ray exactly as beam_correction traces it.
//
// For each bending pixel of the geometry's scene: `bands` bands of equal energy, `per_band` rays in each, at places of
// the pixel and wavelengths within the band laid as a correction's are. Each ray's RayMet is its geometry (the bodies
// and kinds it met, each one's pass, chord, where it met it, its glass's take and its mirror; where it landed).
// Then, for each colour's scene (its rows, table and lights read; the geometry kept):
//   exact     each ray coloured anew (ray_shade under the colour, times the wall where it landed): the limit a
//             history of these rays would come to under the new colour
//   samples K the rays of each band grouped by route, cut into K bins by their summed chord, each bin one ray of the
//             bin's mean geometry coloured at each of its rays' wavelengths: what binning alone loses
//   kept K    the rays of the whole pixel by route and K bins, each bin's chords and weight a line in the spectral
//             place (map_place), coloured at `bands` fixed points of the bands: what a pixel would store and read
// and the eye metric between exact and each, as shown (8-bit sRGB), over the bending pixels.

// (Stage 169) a later branch's legs by how many bodies they met (0 to 4), over a study's rays
inline std::atomic<int64_t> study_leg_counts[5];
inline std::atomic<int64_t> study_leg_own_later{ 0 }; // (its own body met past the first meeting)
inline std::atomic<int64_t> study_leg_own[2]; // [its first body the one whose surface turned it]

struct StudyRay {
	RayMet m;
	real nm = 0.0; // its wavelength
	real g = 0.0; // its place in the spectrum (map_place)
	real wall = 0.0; // the wall where it landed
	real light0 = 0.0; // (Stage 170) its light under the geometry's own colours
	int band = 0;
	// (Stage 169) its reflections' legs: what each brought, by leg (1 the mirror, 2 a later branch) and whether it met
	// any body on its way (one that met none brings the room alone: no colour of the lab's changes it)
	double brought[2][2] = { { 0.0, 0.0 }, { 0.0, 0.0 } }; // [leg - 1][met a body]
	int legs[2][2] = { { 0, 0 }, { 0, 0 } };
};

inline uint64_t study_route(const RayMet &m) {
	uint64_t h = 1469598103934665603ull;
	const auto mix_in = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
	mix_in(static_cast<uint64_t>(m.count));
	mix_in(static_cast<uint64_t>(m.route));
	mix_in(static_cast<uint64_t>(m.t0));
	mix_in(static_cast<uint64_t>(m.t1));
	mix_in(static_cast<uint64_t>(m.ways));
	for (int k = 0; k < m.count && k < 4; ++k) {
		const vec4 slot = met_slot(m, k);
		mix_in(static_cast<uint64_t>(std::llround(to_double(slot.x))));
		mix_in(static_cast<uint64_t>(std::llround(to_double(slot.y) * 4.0)));
	}
	return h;
}

inline real study_chord(const RayMet &m) {
	real sum = 0.0;
	for (int k = 0; k < m.count && k < 4; ++k) {
		sum = sum + met_slot(m, k).w;
	}
	return sum;
}

inline real study_light(const RayMet &m, real nm, real wall) {
	const vec2 v = ray_shade(m, nm);
	return v.x * wall + v.y;
}

// A ray of a group's mean geometry: its route and slots' bodies and kinds are the group's (one route), the rest the
// means; each slot's chord (and the group's weight, outside) a line in the spectral place where `slope` is asked.
struct StudyMean {
	RayMet m; // the means, chords at the group's mean place
	vec4 chord_slope = vec4(0.0); // d chord / d place, by slot
	real g = 0.0; // the group's mean place
	real wall = 0.0;
	real n = 0.0;
};

inline StudyMean study_mean(const std::vector<const StudyRay *> &group, bool slope) {
	StudyMean out;
	out.m = group.front()->m;
	const real n = real(static_cast<double>(group.size()));
	out.n = n;
	vec4 s[4] = { vec4(0.0), vec4(0.0), vec4(0.0), vec4(0.0) };
	vec4 w01 = vec4(0.0), w23 = vec4(0.0), absorb = vec4(0.0), mshare = vec4(0.0), mlit = vec4(0.0);
	real x = 0.0, y = 0.0, g = 0.0, wall = 0.0;
	for (const StudyRay *r : group) {
		s[0] = s[0] + r->m.s0;
		s[1] = s[1] + r->m.s1;
		s[2] = s[2] + r->m.s2;
		s[3] = s[3] + r->m.s3;
		w01 = w01 + r->m.w01;
		w23 = w23 + r->m.w23;
		absorb = absorb + r->m.absorb;
		mshare = mshare + r->m.mshare;
		mlit = mlit + r->m.mlit;
		x = x + r->m.x;
		y = y + r->m.y;
		g = g + r->g;
		wall = wall + r->wall;
	}
	const real inv = 1.0 / n;
	// (a slot's body and kind are the route's: kept as the first ray's, the pass and chord the means)
	const vec4 first[4] = { out.m.s0, out.m.s1, out.m.s2, out.m.s3 };
	vec4 mean[4];
	for (int k = 0; k < 4; ++k) {
		mean[k] = vec4(first[k].x, first[k].y, s[k].z * inv, s[k].w * inv);
	}
	out.m.s0 = mean[0];
	out.m.s1 = mean[1];
	out.m.s2 = mean[2];
	out.m.s3 = mean[3];
	out.m.w01 = w01 * inv;
	out.m.w23 = w23 * inv;
	out.m.absorb = absorb * inv;
	out.m.mshare = mshare * inv;
	out.m.mlit = mlit * inv;
	out.m.x = x * inv;
	out.m.y = y * inv;
	out.g = g * inv;
	out.wall = wall * inv;
	if (slope && group.size() > 2) {
		real gg = 0.0;
		vec4 gc = vec4(0.0);
		for (const StudyRay *r : group) {
			const real d = r->g - out.g;
			gg = gg + d * d;
			const vec4 c = vec4(r->m.s0.w - mean[0].w, r->m.s1.w - mean[1].w, r->m.s2.w - mean[2].w, r->m.s3.w - mean[3].w);
			gc = gc + c * d;
		}
		if (gg > 1.0e-12) {
			out.chord_slope = gc * (1.0 / gg);
		}
	}
	return out;
}

inline RayMet study_at(const StudyMean &mean, real g) {
	RayMet m = mean.m;
	const real d = g - mean.g;
	m.s0.w = max(m.s0.w + mean.chord_slope.x * d, 0.0);
	m.s1.w = max(m.s1.w + mean.chord_slope.y * d, 0.0);
	m.s2.w = max(m.s2.w + mean.chord_slope.z * d, 0.0);
	m.s3.w = max(m.s3.w + mean.chord_slope.w * d, 0.0);
	return m;
}

// (Stage 170) A ray's geometry as numbers to average (its route, bodies, kinds and branch slot are its route's): each
// slot's pass and chord, where it met it, its glass's take, its mirror's share and light; its branch's share, pass, chord,
// what it brings from beyond, where and how it took, and whether it met its body first.
constexpr int STUDY_FIELDS = 36;
inline std::array<real, STUDY_FIELDS> study_pack(const RayMet &m) {
	const vec4 sl[4] = { m.s0, m.s1, m.s2, m.s3 };
	std::array<real, STUDY_FIELDS> f{};
	for (int k = 0; k < 4; ++k) {
		f[static_cast<size_t>(2 * k)] = sl[k].z;
		f[static_cast<size_t>(2 * k + 1)] = sl[k].w;
	}
	const vec4 v[6] = { m.w01, m.w23, m.absorb, m.mshare, m.mlit, m.bgeo };
	for (int i = 0; i < 6; ++i) {
		f[static_cast<size_t>(8 + 4 * i)] = v[i].x;
		f[static_cast<size_t>(9 + 4 * i)] = v[i].y;
		f[static_cast<size_t>(10 + 4 * i)] = v[i].z;
		f[static_cast<size_t>(11 + 4 * i)] = v[i].w;
	}
	f[32] = m.bat.x;
	f[33] = m.bat.y;
	f[34] = m.bat.z;
	f[35] = m.bown;
	return f;
}
inline RayMet study_unpack(RayMet m, const std::array<real, STUDY_FIELDS> &f) {
	m.s0 = vec4(m.s0.x, m.s0.y, max(f[0], 0.0), max(f[1], 0.0));
	m.s1 = vec4(m.s1.x, m.s1.y, max(f[2], 0.0), max(f[3], 0.0));
	m.s2 = vec4(m.s2.x, m.s2.y, max(f[4], 0.0), max(f[5], 0.0));
	m.s3 = vec4(m.s3.x, m.s3.y, max(f[6], 0.0), max(f[7], 0.0));
	vec4 *v[6] = { &m.w01, &m.w23, &m.absorb, &m.mshare, &m.mlit, &m.bgeo };
	for (int i = 0; i < 6; ++i) {
		*v[i] = vec4(f[static_cast<size_t>(8 + 4 * i)], f[static_cast<size_t>(9 + 4 * i)], f[static_cast<size_t>(10 + 4 * i)], f[static_cast<size_t>(11 + 4 * i)]);
	}
	m.bat = vec4(f[32], f[33], f[34], m.bat.w);
	m.bown = f[35];
	return m;
}
// (Stage 170) a route as the pass would keep it: also its branch's slot and how it met the branch's body
inline uint64_t study_route_kept(const RayMet &m) {
	return study_route(m) * 31ull + static_cast<uint64_t>(m.bslot + 1) * 7ull + static_cast<uint64_t>(std::llround(to_double(m.bat.w) * 4.0));
}

// the rays cut into `k` bins of nearly equal count within each route, by their summed chord less the route's own line
// in the spectral place (a chord moves with the wavelength where the glass disperses: a bin is of the chord's spread
// across the pixel, not of the spectrum)
inline std::vector<std::vector<const StudyRay *>> study_bins(const std::vector<const StudyRay *> &rays, int k) {
	std::map<uint64_t, std::vector<const StudyRay *>> routes;
	for (const StudyRay *r : rays) {
		routes[study_route(r->m)].push_back(r);
	}
	std::vector<std::vector<const StudyRay *>> out;
	for (auto &[route, group] : routes) {
		real g = 0.0, c = 0.0;
		for (const StudyRay *r : group) {
			g = g + r->g;
			c = c + study_chord(r->m);
		}
		const real n = real(static_cast<double>(group.size()));
		g = g / n;
		c = c / n;
		real gg = 0.0, gc = 0.0;
		for (const StudyRay *r : group) {
			gg = gg + (r->g - g) * (r->g - g);
			gc = gc + (r->g - g) * (study_chord(r->m) - c);
		}
		const real slope = gg > 1.0e-12 ? gc / gg : 0.0;
		const auto left = [&](const StudyRay *r) { return study_chord(r->m) - slope * (r->g - g); };
		std::sort(group.begin(), group.end(), [&](const StudyRay *a, const StudyRay *b) { return left(a) < left(b); });
		const int bins = k <= 0 ? static_cast<int>(group.size()) : std::min(k, static_cast<int>(group.size()));
		for (int b = 0; b < bins; ++b) {
			const size_t from = group.size() * static_cast<size_t>(b) / static_cast<size_t>(bins), to = group.size() * static_cast<size_t>(b + 1) / static_cast<size_t>(bins);
			if (to > from) {
				out.emplace_back(group.begin() + static_cast<std::ptrdiff_t>(from), group.begin() + static_cast<std::ptrdiff_t>(to));
			}
		}
	}
	return out;
}

inline CieLab study_seen(const real xyz[3]) {
	const vec3 lin = to_linear_srgb(vec3(xyz[0], xyz[1], xyz[2])) * display_exposure();
	const double c[3] = { to_double(lin.x), to_double(lin.y), to_double(lin.z) };
	return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2], 0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
}

// one pixel's rays, traced in the geometry's scene (current); false where it is not read by its own rays, or meets a
// grating (its ways are drawn, not one route: left out of the study)
inline bool study_trace(int x, int y, int bands, int per_band, std::vector<StudyRay> &out, int &chained) {
	const Path q = at(x, y);
	if (q.cover <= 0.0 || !beamed(q) || q.ways) {
		return false;
	}
	out.clear();
	for (int band = 0; band < bands; ++band) {
		for (int j = 0; j < per_band; ++j) {
			const int i = band * per_band + j + 1;
			const real u = (real(band) + fract(0.6180339887 * real(j) + 0.5 / real(per_band))) / real(bands);
			const real nm = share(u).x + 380.0;
			const vec2 s = vec2(fract(0.7548776662466927 * real(i) + 0.31), fract(0.5698402909980532 * real(i) + 0.17));
			const vec2 p = vec2(q.x - 0.5 * q.size + s.x * q.size, q.y - 0.5 * q.size + s.y * q.size);
			ray_draw = fract(0.7548776662466927 * s.x + 0.5698402909980532 * s.y + 0.0137 * nm);
			StudyRay r;
			ray_chained = false;
			std::vector<BranchSeen> seen;
			branches_seen = &seen;
			r.m = ray_met(p, nm, true);
			branches_seen = nullptr;
			for (const BranchSeen &b : seen) {
				if (b.leg == 2) {
					++study_leg_counts[std::min(std::max(b.count, 0), 4)];
					study_leg_own[b.count > 0 && b.first == b.own ? 1 : 0] += 1;
					study_leg_own_later += b.own == -3 ? 1 : 0;
				}
				const int leg = std::min(std::max(b.leg, 1), 2) - 1, met = b.count > 0 ? 1 : 0;
				r.brought[leg][met] += b.brought;
				++r.legs[leg][met];
			}
			chained += ray_chained ? 1 : 0;
			ray_draw = -1.0;
			if (const char *no = std::getenv("LAB_RECOLOUR_NO_MIRROR"); no != nullptr && std::string(no) == "1") {
				r.m.mlit = vec4(0.0); // (the mirrors' light, which a ray keeps as light at its own wavelength, left out of every side)
			}
			r.nm = nm;
			r.g = map_place(nm);
			r.wall = wall_point(vec2(r.m.x, r.m.y));
			r.light0 = study_light(r.m, nm, r.wall);
			r.band = band;
			out.push_back(r);
		}
	}
	return true;
}

thread_local bool study_debug = false; // (a pixel's bands printed: LAB_RECOLOUR_DEBUG=x,y)

// the study's variants, in the order their results are listed (RecolourStudy::names)
struct StudyVariant {
	const char *name;
	int kind; // 0 exact; 1 samples (bins 0: each ray its own, the study's self-test); 2 kept (bins by chord, weights a line in the place); 3 as coloured under the geometry's own scene (the study's driver); 4 routes at `bins` nodes of the place; (Stage 170) 5, 6, 7 routes by the pass's key, each one's share and wall at `bins` nodes, the rest of its geometry pooled (5), a line in the place (6), or at the nodes too (7), the branches' included; 8: as 5, at most `bins` routes (`points` 1: the first to come, in an order of the rays as the frames take them; 0: the largest), the rest's light as it was under the geometry's colours
	int bins; // (kind 4: the nodes)
	int points; // kept: fixed points a band is read at
};
inline const std::vector<StudyVariant> &study_variants() {
	static const std::vector<StudyVariant> v = {
		{ "each ray its own bin (self-test)", 1, 0, 0 },
		{ "not coloured anew (as it was)", 3, 0, 0 },
		{ "samples K=1", 1, 1, 0 },
		{ "samples K=2", 1, 2, 0 },
		{ "samples K=4", 1, 4, 0 },
		{ "kept, the spectrum pooled (K=1)", 2, 1, 1 },
		{ "kept K=2 (weights a line in place)", 2, 2, 1 },
		{ "routes at 2 nodes", 4, 2, 1 },
		{ "routes at 4 nodes", 4, 4, 1 },
		{ "routes at 8 nodes", 4, 8, 1 },
		{ "routes at 16 nodes", 4, 16, 1 },
		{ "routes at 4 nodes, 4 points a band", 4, 4, 4 },
		{ "share, wall at 8 nodes; the rest pooled", 5, 8, 1 },
		{ "share, wall at 8 nodes; the rest a line", 6, 8, 1 },
		{ "share, wall at 4 nodes; the rest a line", 6, 4, 1 },
		{ "share, wall at 8 nodes; the rest at 8", 7, 8, 1 },
		{ "pooled, 2 routes first come, the rest as it was", 8, 2, 1 },
		{ "pooled, 3 routes first come, the rest as it was", 8, 3, 1 },
		{ "pooled, 4 routes first come, the rest as it was", 8, 4, 1 },
		{ "pooled, 2 routes the largest, the rest as it was", 8, 2, 0 },
	};
	return v;
}

// one pixel's colour (XYZ) under the scene now current, by a variant; and the floats a pixel would keep for it
inline void study_colour(const std::vector<StudyRay> &rays, int bands, const StudyVariant &v, real xyz[3], double &floats) {
	xyz[0] = xyz[1] = xyz[2] = 0.0;
	floats = 0.0;
	std::vector<std::vector<const StudyRay *>> by_band(static_cast<size_t>(bands));
	for (const StudyRay &r : rays) {
		by_band[static_cast<size_t>(r.band)].push_back(&r);
	}
	std::vector<real> light(static_cast<size_t>(bands), 0.0);
	if (v.kind == 0 || v.kind == 1) {
		for (int band = 0; band < bands; ++band) {
			const auto &those = by_band[static_cast<size_t>(band)];
			if (those.empty()) {
				continue;
			}
			real sum = 0.0;
			if (v.kind == 0) {
				for (const StudyRay *r : those) {
					sum = sum + study_light(r->m, r->nm, r->wall);
				}
			} else {
				for (const auto &bin : study_bins(those, v.bins)) {
					const StudyMean mean = study_mean(bin, false);
					for (const StudyRay *r : bin) {
						sum = sum + study_light(mean.m, r->nm, mean.wall);
					}
				}
			}
			light[static_cast<size_t>(band)] = sum / real(static_cast<double>(those.size()));
		}
	} else if (v.kind == 4) {
		// Each route's geometry at `bins` nodes evenly over the spectral place (as a beam's nodes, Stage 29): a ray
		// counted into the two nodes about its place by the hat between them; at a band's point, each route's share
		// and mean geometry read between the nodes the same way. No bins by chord: a route's chord spreads by a
		// part in a hundred over a pixel.
		const int nodes = std::max(v.bins, 2);
		const auto hat = [&](real g, int j) { return max(1.0 - abs(g * real(nodes - 1) - real(j)), 0.0); };
		std::map<uint64_t, std::vector<std::vector<const StudyRay *>>> routes; // [route][node]: the rays, weighed below
		std::vector<real> node_total(static_cast<size_t>(nodes), 0.0);
		for (const StudyRay &r : rays) {
			auto &at = routes[study_route(r.m)];
			at.resize(static_cast<size_t>(nodes));
			for (int j = 0; j < nodes; ++j) {
				if (hat(r.g, j) > 0.0) {
					at[static_cast<size_t>(j)].push_back(&r);
					node_total[static_cast<size_t>(j)] = node_total[static_cast<size_t>(j)] + hat(r.g, j);
				}
			}
		}
		for (const auto &[route, at] : routes) {
			// at each node, the route's share and its rays' mean geometry (weighed by the hat)
			std::vector<real> share_at(static_cast<size_t>(nodes), 0.0);
			std::vector<StudyMean> mean_at(static_cast<size_t>(nodes));
			int slots = 0;
			for (int j = 0; j < nodes; ++j) {
				const auto &those = at[static_cast<size_t>(j)];
				if (those.empty()) {
					continue;
				}
				real h = 0.0;
				StudyMean &m = mean_at[static_cast<size_t>(j)];
				m.m = those.front()->m;
				vec4 sl[4] = { vec4(0.0), vec4(0.0), vec4(0.0), vec4(0.0) };
				vec4 w01 = vec4(0.0), w23 = vec4(0.0), absorb = vec4(0.0), mshare = vec4(0.0), mlit = vec4(0.0);
				real wall = 0.0;
				for (const StudyRay *r : those) {
					const real w = hat(r->g, j);
					h = h + w;
					sl[0] = sl[0] + r->m.s0 * w;
					sl[1] = sl[1] + r->m.s1 * w;
					sl[2] = sl[2] + r->m.s2 * w;
					sl[3] = sl[3] + r->m.s3 * w;
					w01 = w01 + r->m.w01 * w;
					w23 = w23 + r->m.w23 * w;
					absorb = absorb + r->m.absorb * w;
					mshare = mshare + r->m.mshare * w;
					mlit = mlit + r->m.mlit * w;
					wall = wall + r->wall * w;
				}
				const real inv = 1.0 / h;
				const vec4 first[4] = { m.m.s0, m.m.s1, m.m.s2, m.m.s3 };
				m.m.s0 = vec4(first[0].x, first[0].y, sl[0].z * inv, sl[0].w * inv);
				m.m.s1 = vec4(first[1].x, first[1].y, sl[1].z * inv, sl[1].w * inv);
				m.m.s2 = vec4(first[2].x, first[2].y, sl[2].z * inv, sl[2].w * inv);
				m.m.s3 = vec4(first[3].x, first[3].y, sl[3].z * inv, sl[3].w * inv);
				m.m.w01 = w01 * inv;
				m.m.w23 = w23 * inv;
				m.m.absorb = absorb * inv;
				m.m.mshare = mshare * inv;
				m.m.mlit = mlit * inv;
				m.wall = wall * inv;
				m.n = h;
				share_at[static_cast<size_t>(j)] = node_total[static_cast<size_t>(j)] > 0.0 ? h / node_total[static_cast<size_t>(j)] : 0.0;
				slots = 0;
				for (int k = 0; k < m.m.count && k < 4; ++k) {
					slots = slots + (met_slot(m.m, k).y > 0.5 ? 1 : 0);
				}
			}
			// a node keeps the route's share and wall, and each bent slot's pass, chord, where, take and mirror; a flat
			// slot's where
			floats += real(nodes) * (2.0 + 7.0 * real(slots));
			for (int band = 0; band < bands; ++band) {
				real sum = 0.0;
				for (int p = 0; p < v.points; ++p) {
					const real nm = share((real(band) + (real(p) + 0.5) / real(v.points)) / real(bands)).x + 380.0;
					const real g = map_place(nm);
					// the route at g: its nodes about g, each by its hat (a node it has no ray at stands out)
					real w = 0.0, h = 0.0;
					StudyMean m;
					bool first = true;
					vec4 sl[4] = { vec4(0.0), vec4(0.0), vec4(0.0), vec4(0.0) };
					vec4 w01 = vec4(0.0), w23 = vec4(0.0), absorb = vec4(0.0), mshare = vec4(0.0), mlit = vec4(0.0);
					real wall = 0.0;
					for (int j = 0; j < nodes; ++j) {
						const real hj = hat(g, j);
						if (hj <= 0.0) {
							continue;
						}
						w = w + hj * share_at[static_cast<size_t>(j)];
						if (at[static_cast<size_t>(j)].empty()) {
							continue;
						}
						const StudyMean &n = mean_at[static_cast<size_t>(j)];
						if (first) {
							m = n;
							first = false;
						}
						h = h + hj;
						sl[0] = sl[0] + n.m.s0 * hj;
						sl[1] = sl[1] + n.m.s1 * hj;
						sl[2] = sl[2] + n.m.s2 * hj;
						sl[3] = sl[3] + n.m.s3 * hj;
						w01 = w01 + n.m.w01 * hj;
						w23 = w23 + n.m.w23 * hj;
						absorb = absorb + n.m.absorb * hj;
						mshare = mshare + n.m.mshare * hj;
						mlit = mlit + n.m.mlit * hj;
						wall = wall + n.wall * hj;
					}
					if (first || w <= 0.0) {
						continue;
					}
					const real inv = 1.0 / h;
					m.m.s0 = vec4(m.m.s0.x, m.m.s0.y, sl[0].z * inv, sl[0].w * inv);
					m.m.s1 = vec4(m.m.s1.x, m.m.s1.y, sl[1].z * inv, sl[1].w * inv);
					m.m.s2 = vec4(m.m.s2.x, m.m.s2.y, sl[2].z * inv, sl[2].w * inv);
					m.m.s3 = vec4(m.m.s3.x, m.m.s3.y, sl[3].z * inv, sl[3].w * inv);
					m.m.w01 = w01 * inv;
					m.m.w23 = w23 * inv;
					m.m.absorb = absorb * inv;
					m.m.mshare = mshare * inv;
					m.m.mlit = mlit * inv;
					sum = sum + w * study_light(m.m, nm, wall * inv);
				}
				light[static_cast<size_t>(band)] = light[static_cast<size_t>(band)] + sum / real(v.points);
			}
		}
	} else if (v.kind >= 5 && v.kind <= 8) {
		// (Stage 170) What the pass keeps: by route (the pass's key), its share and wall at `bins` nodes by the hat; the
		// rest of its geometry pooled over the route, a line in the place by least squares, or at the nodes too.
		const int nodes = std::max(v.bins, 2);
		const auto hat = [&](real g, int j) { return max(1.0 - abs(g * real(nodes - 1) - real(j)), 0.0); };
		std::map<uint64_t, std::vector<const StudyRay *>> routes;
		std::vector<real> node_total(static_cast<size_t>(nodes), 0.0);
		for (const StudyRay &r : rays) {
			routes[study_route_kept(r.m)].push_back(&r);
			for (int j = 0; j < nodes; ++j) {
				node_total[static_cast<size_t>(j)] = node_total[static_cast<size_t>(j)] + hat(r.g, j);
			}
		}
		if (v.kind == 8) {
			// at most `bins` routes kept: the largest, or the first to come with the rays taken in a scattered order (as
			// the frames take them: bands turned, places moving); the others' rays bring their light as it was
			std::vector<std::pair<real, uint64_t>> order;
			for (const auto &[route, group] : routes) {
				real first = 1.0e30;
				for (const StudyRay *r : group) {
					const size_t i = static_cast<size_t>(r - rays.data());
					first = min(first, real(static_cast<double>((i * 2654435761ull) % 1000003ull)));
				}
				order.emplace_back(v.points == 0 ? -real(static_cast<double>(group.size())) : first, route);
			}
			std::sort(order.begin(), order.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
			std::vector<real> stale(static_cast<size_t>(bands), 0.0);
			for (size_t k = static_cast<size_t>(v.bins); k < order.size(); ++k) {
				for (const StudyRay *r : routes[order[k].second]) {
					stale[static_cast<size_t>(r->band)] = stale[static_cast<size_t>(r->band)] + r->light0;
				}
				routes.erase(order[k].second);
			}
			for (int band = 0; band < bands; ++band) {
				const size_t b = static_cast<size_t>(band);
				light[b] = light[b] + (by_band[b].empty() ? 0.0 : stale[b] / real(static_cast<double>(by_band[b].size())));
			}
		}
		using Fields = std::array<real, STUDY_FIELDS>;
		for (const auto &[route, group] : routes) {
			std::vector<real> h(static_cast<size_t>(nodes), 0.0), wall(static_cast<size_t>(nodes), 0.0);
			std::vector<Fields> at(static_cast<size_t>(nodes), Fields{});
			Fields mean{}, slope{};
			real gm = 0.0;
			for (const StudyRay *r : group) {
				const Fields f = study_pack(r->m);
				gm = gm + r->g;
				for (int j = 0; j < nodes; ++j) {
					const real w = hat(r->g, j);
					h[static_cast<size_t>(j)] = h[static_cast<size_t>(j)] + w;
					wall[static_cast<size_t>(j)] = wall[static_cast<size_t>(j)] + w * r->wall;
					for (int i = 0; i < STUDY_FIELDS; ++i) {
						at[static_cast<size_t>(j)][static_cast<size_t>(i)] = at[static_cast<size_t>(j)][static_cast<size_t>(i)] + w * f[static_cast<size_t>(i)];
					}
				}
				for (int i = 0; i < STUDY_FIELDS; ++i) {
					mean[static_cast<size_t>(i)] = mean[static_cast<size_t>(i)] + f[static_cast<size_t>(i)];
				}
			}
			const real n = real(static_cast<double>(group.size()));
			gm = gm / n;
			for (real &f : mean) {
				f = f / n;
			}
			if (v.kind == 6) {
				real gg = 0.0;
				Fields gf{};
				for (const StudyRay *r : group) {
					const Fields f = study_pack(r->m);
					const real d = r->g - gm;
					gg = gg + d * d;
					for (int i = 0; i < STUDY_FIELDS; ++i) {
						gf[static_cast<size_t>(i)] = gf[static_cast<size_t>(i)] + d * (f[static_cast<size_t>(i)] - mean[static_cast<size_t>(i)]);
					}
				}
				for (int i = 0; i < STUDY_FIELDS; ++i) {
					slope[static_cast<size_t>(i)] = gg > 1.0e-12 ? gf[static_cast<size_t>(i)] / gg : 0.0;
				}
			}
			int slots = 0;
			for (int k = 0; k < group.front()->m.count && k < 4; ++k) {
				slots = slots + (met_slot(group.front()->m, k).y > 0.5 ? 1 : 0);
			}
			const real per = v.kind == 5 || v.kind == 8 ? 1.0 : (v.kind == 6 ? 2.0 : real(nodes));
			floats += 2.0 * real(nodes) + per * (5.0 * real(slots) + 2.0 * real(group.front()->m.count - slots) + 2.0 + (group.front()->m.bslot >= 0 ? 8.0 : 0.0));
			for (int band = 0; band < bands; ++band) {
				const real nm = share((real(band) + 0.5) / real(bands)).x + 380.0;
				const real g = map_place(nm);
				real w = 0.0, hh = 0.0, wl = 0.0;
				Fields f{};
				for (int j = 0; j < nodes; ++j) {
					const real hj = hat(g, j);
					const size_t J = static_cast<size_t>(j);
					if (hj <= 0.0) {
						continue;
					}
					w = w + hj * (node_total[J] > 0.0 ? h[J] / node_total[J] : 0.0);
					if (h[J] <= 0.0) {
						continue;
					}
					hh = hh + hj;
					wl = wl + hj * wall[J] / h[J];
					for (int i = 0; i < STUDY_FIELDS; ++i) {
						f[static_cast<size_t>(i)] = f[static_cast<size_t>(i)] + hj * at[J][static_cast<size_t>(i)] / h[J];
					}
				}
				if (hh <= 0.0 || w <= 0.0) {
					continue;
				}
				if (v.kind == 7) {
					for (real &x : f) {
						x = x / hh;
					}
				} else {
					for (int i = 0; i < STUDY_FIELDS; ++i) {
						f[static_cast<size_t>(i)] = mean[static_cast<size_t>(i)] + slope[static_cast<size_t>(i)] * (g - gm);
					}
				}
				const RayMet m = study_unpack(group.front()->m, f);
				light[static_cast<size_t>(band)] = light[static_cast<size_t>(band)] + w * study_light(m, nm, wl / hh);
			}
		}
	} else {
		std::vector<const StudyRay *> all;
		for (const StudyRay &r : rays) {
			all.push_back(&r);
		}
		// each band's fixed points, and their places
		std::vector<real> centre_g(static_cast<size_t>(bands));
		for (int band = 0; band < bands; ++band) {
			centre_g[static_cast<size_t>(band)] = map_place(share((real(band) + 0.5) / real(bands)).x + 380.0);
		}
		for (const auto &bin : study_bins(all, v.bins)) {
			const StudyMean mean = study_mean(bin, true);
			// the bin's share of each band's rays, as a line in the place (least squares over the bands)
			std::vector<real> share_of_band(static_cast<size_t>(bands), 0.0);
			for (const StudyRay *r : bin) {
				share_of_band[static_cast<size_t>(r->band)] = share_of_band[static_cast<size_t>(r->band)] + 1.0;
			}
			real sg = 0.0, sf = 0.0, n = 0.0;
			for (int band = 0; band < bands; ++band) {
				const size_t b = static_cast<size_t>(band);
				share_of_band[b] = by_band[b].empty() ? 0.0 : share_of_band[b] / real(static_cast<double>(by_band[b].size()));
				sg = sg + centre_g[b];
				sf = sf + share_of_band[b];
				n = n + 1.0;
			}
			const real g_mean = sg / n, f_mean = sf / n;
			real gg = 0.0, gf = 0.0;
			for (int band = 0; band < bands; ++band) {
				const size_t b = static_cast<size_t>(band);
				gg = gg + (centre_g[b] - g_mean) * (centre_g[b] - g_mean);
				gf = gf + (centre_g[b] - g_mean) * (share_of_band[b] - f_mean);
			}
			const real slope = gg > 1.0e-12 ? gf / gg : 0.0;
			int slots = 0;
			for (int k = 0; k < mean.m.count && k < 4; ++k) {
				slots = slots + (met_slot(mean.m, k).y > 0.5 ? 1 : 0);
			}
			floats += 3.0 + 8.0 * slots + 3.0 * (mean.m.count - slots); // weight line, wall; a bent slot's pass, chord and slope, where, take, mirror; a flat one's body and where
			for (int band = 0; band < bands; ++band) {
				real sum = 0.0;
				for (int p = 0; p < v.points; ++p) {
					const real nm = share((real(band) + (real(p) + 0.5) / real(v.points)) / real(bands)).x + 380.0;
					const real g = map_place(nm);
					const real w = max(f_mean + slope * (g - g_mean), 0.0);
					sum = sum + w * study_light(study_at(mean, g), nm, mean.wall);
				}
				light[static_cast<size_t>(band)] = light[static_cast<size_t>(band)] + sum / real(v.points);
			}
		}
	}
	if (std::getenv("LAB_RECOLOUR_DEBUG") != nullptr && study_debug) {
		std::printf("  [%s]", v.name);
		for (int band = 0; band < bands; ++band) {
			std::printf(" %.4f", to_double(light[static_cast<size_t>(band)]));
		}
		std::printf("\n");
	}
	for (int band = 0; band < bands; ++band) {
		const vec4 a = share(real(band) / real(bands)), c = share(real(band + 1) / real(bands));
		const real l = light[static_cast<size_t>(band)];
		xyz[0] = xyz[0] + (c.y - a.y) * l;
		xyz[1] = xyz[1] + (c.z - a.z) * l;
		xyz[2] = xyz[2] + (c.w - a.w) * l;
	}
}
