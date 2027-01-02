#pragma once
// An optical scene to a file and back (Stage 68): the screen's scene at a command of a play, kept by the case that
// played it (a ctest fixture, fixtures.hpp) for the cases that hold a pixel of it to the truth, which then play
// nothing. Every number of the scene, bit for bit; its glassware by kind and size (glass::find, made once a
// process). The case that writes one reads it back and holds it to the scene it wrote (test_demo_record.cpp).
#include "lab/balloon.hpp"
#include "lab/glassware.hpp"
#include "lab/optics_scene.hpp"

#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

namespace scene_file {

namespace detail {

template <typename T>
void put(std::string &out, const T &v) {
	static_assert(std::is_trivially_copyable_v<T>);
	out.append(reinterpret_cast<const char *>(&v), sizeof v);
}

template <typename T>
void put(std::string &out, const std::vector<T> &v) {
	put(out, static_cast<uint64_t>(v.size()));
	out.append(reinterpret_cast<const char *>(v.data()), v.size() * sizeof(T));
}

struct Reader {
	const std::string &in;
	size_t at = 0;
	bool ok = true;
	template <typename T>
	void get(T &v) {
		static_assert(std::is_trivially_copyable_v<T>);
		if (at + sizeof v > in.size()) {
			ok = false;
			return;
		}
		std::memcpy(&v, in.data() + at, sizeof v);
		at += sizeof v;
	}
	template <typename T>
	void get(std::vector<T> &v) {
		uint64_t n = 0;
		get(n);
		if (!ok || at + n * sizeof(T) > in.size()) {
			ok = false;
			return;
		}
		v.resize(n);
		if (n > 0) { // (Stage 335: an empty vector's data may be null, and memcpy's pointers may never be)
			std::memcpy(v.data(), in.data() + at, n * sizeof(T));
		}
		at += n * sizeof(T);
	}
};

} // namespace detail

inline constexpr uint64_t MAGIC = 0x4b65637332656863ull; // "chem2sceK" (Stage 1962: its films' depth; Stage 1759: its frame; Stage 1429: a balloon's shape, the bodies' outlines; Stage 578: its carries; Stage 441: the coats as drawn; Stage 564: what waits of a slight move; Stage 550: the squares' revision; Stage 549: what the open panels hide; Stage 518: the looks its records stand by; Stage 496: the sets whose colours are held; Stage 431: the bodies that drew a heap; Stage 314's span; Stage 233's phase; Stage 244: each body's slot; Stage 61's wall behind glass; Stage 294: the screen's own wall; Stage 333: the wall past the screen)

// (lab::OpticsScene's size where this was written: a member added there changes it, and this asks for it here)
template <size_t N>
struct SceneSize {
	static_assert(N == 1112, "lab::OpticsScene has changed: write and read its new members here, then set its size");
};
inline constexpr SceneSize<sizeof(lab::OpticsScene)> scene_size{};

// (every member of lab::OpticsScene, in its order: one added there is one to add here, or the scene read back is
// not the scene written, and the case that writes it fails)
inline std::string write(const lab::OpticsScene &s) {
	using detail::put;
	std::string out;
	put(out, MAGIC);
	put(out, s.exposure); // (Stage 90)
	put(out, s.phase); // (Stage 233)
	put(out, s.phase_moved);
	put(out, s.phase_span); // (Stage 314)
	put(out, s.table);
	put(out, s.rows);
	put(out, s.body_slot); // (Stage 244)
	put(out, s.lines);
	put(out, s.lights);
	put(out, s.lights_kelvin);
	put(out, s.lights_level); // (Stage 90)
	put(out, s.revision);
	put(out, s.wall);
	put(out, s.wall_revision);
	put(out, s.wall_key);
	put(out, s.drawn);
	put(out, s.drawn_glass);
	put(out, s.wall_glass_base);
	put(out, s.screen_drawn); // (Stage 294)
	put(out, s.screen_drawn_glass);
	put(out, s.screen_bench);
	put(out, s.screen_wall_base);
	put(out, s.screen_glass_base);
	put(out, s.wall_tiles); // (Stage 333)
	put(out, s.wall_tiles_key);
	put(out, s.wall_tiles_revision);
	put(out, s.far_left);
	put(out, s.far_right);
	put(out, s.wall_beyond);
	put(out, s.rectangles);
	put(out, s.rectangle_bodies);
	put(out, s.rectangle_groups); // (Stage 114)
	put(out, s.covers); // (Stage 549)
	put(out, s.squares_revision); // (Stage 550)
	put(out, s.carry_count); // (Stage 578)
	put(out, s.carry_from);
	put(out, s.frame); // (Stage 1759)
	put(out, s.carries_frame);
	for (const float v : s.carry_box) {
		put(out, v);
	}
	put(out, static_cast<uint64_t>(s.outlines.size())); // (Stage 1429)
	for (const std::vector<float> &v : s.outlines) {
		put(out, v);
	}
	put(out, static_cast<uint64_t>(s.vessels.size()));
	for (const lab::glass::Vessel *v : s.vessels) {
		const std::string kind = v != nullptr ? v->kind : std::string();
		put(out, static_cast<uint64_t>(kind.size()));
		out += kind;
		put(out, v != nullptr ? v->nominal_ml : 0.0);
		double made[3] = { 0.0, 0.0, 0.0 }; // (Stage 1429) a balloon's: what its shape was made of (`shaped`, read back by it)
		if (v != nullptr) {
			lab::balloon::made_of(*v, made[0], made[1], made[2]);
		}
		for (const double x : made) {
			put(out, x);
		}
	}
	put(out, s.shapes);
	put(out, s.shapes_revision);
	put(out, s.shapes_exact);
	put(out, s.lies);
	put(out, s.heaped); // (Stage 431)
	put(out, s.film_cm); // (Stage 1962)
	put(out, static_cast<uint64_t>(s.held.size())); // (Stage 496)
	for (const lab::OpticsScene::Held &held : s.held) {
		put(out, held.id);
		put(out, held.body);
		put(out, held.across_cm);
		put(out, held.sets);
	}
	put(out, s.colour_ids); // (Stage 137)
	put(out, s.colour_tags);
	put(out, static_cast<uint64_t>(s.coats.size())); // (Stage 441)
	for (const std::vector<float> &coat : s.coats) {
		put(out, coat);
	}
	put(out, s.looks); // (Stage 518)
	put(out, s.shape_rest); // (Stage 564)
	put(out, s.bent_waits);
	put(out, s.bent_pace);
	put(out, s.lays); // (Stage 553)
	put(out, s.lay_looks);
	put(out, s.surfaces);
	put(out, static_cast<uint64_t>(s.colour_rows.size()));
	for (const std::vector<float> &rows : s.colour_rows) {
		put(out, rows);
	}
	put(out, s.images);
	put(out, s.images_revision);
	put(out, s.images_key);
	put(out, s.images_told);
	put(out, s.images_told_at); // (Stage 550)
	put(out, s.image_weights);
	put(out, s.relay_pool);
	put(out, s.groups); // (Stage 114)
	// (Stage 96) its tubes' sections: each its body, its bore, wall and stretch, its path's vertices, its slugs
	put(out, static_cast<uint64_t>(s.sections.size()));
	for (const lab::OpticsSection &section : s.sections) {
		put(out, section.body);
		put(out, section.bore);
		put(out, section.wall);
		put(out, section.from);
		put(out, section.to);
		put(out, section.path.vertices());
		put(out, static_cast<uint64_t>(section.slugs.size()));
		for (const auto &[to, liquid] : section.slugs) {
			put(out, to);
			put(out, static_cast<uint8_t>(liquid ? 1 : 0));
		}
	}
	return out;
}

// false when the text is not a scene's
inline bool read(const std::string &in, lab::OpticsScene &s) {
	detail::Reader r{ in };
	uint64_t magic = 0;
	r.get(magic);
	if (magic != MAGIC) {
		return false;
	}
	r.get(s.exposure); // (Stage 90)
	r.get(s.phase); // (Stage 233)
	r.get(s.phase_moved);
	r.get(s.phase_span); // (Stage 314)
	r.get(s.table);
	r.get(s.rows);
	r.get(s.body_slot); // (Stage 244)
	r.get(s.lines);
	r.get(s.lights);
	r.get(s.lights_kelvin);
	r.get(s.lights_level); // (Stage 90)
	r.get(s.revision);
	r.get(s.wall);
	r.get(s.wall_revision);
	r.get(s.wall_key);
	r.get(s.drawn);
	r.get(s.drawn_glass);
	r.get(s.wall_glass_base);
	r.get(s.screen_drawn); // (Stage 294)
	r.get(s.screen_drawn_glass);
	r.get(s.screen_bench);
	r.get(s.screen_wall_base);
	r.get(s.screen_glass_base);
	r.get(s.wall_tiles); // (Stage 333)
	r.get(s.wall_tiles_key);
	r.get(s.wall_tiles_revision);
	r.get(s.far_left);
	r.get(s.far_right);
	r.get(s.wall_beyond);
	r.get(s.rectangles);
	r.get(s.rectangle_bodies);
	r.get(s.rectangle_groups); // (Stage 114)
	r.get(s.covers); // (Stage 549)
	r.get(s.squares_revision); // (Stage 550)
	r.get(s.carry_count); // (Stage 578)
	r.get(s.carry_from);
	r.get(s.frame); // (Stage 1759)
	r.get(s.carries_frame);
	for (float &v : s.carry_box) {
		r.get(v);
	}
	{ // (Stage 1429)
		uint64_t n = 0;
		r.get(n);
		if (!r.ok || n > 4096) {
			return false;
		}
		s.outlines.resize(static_cast<size_t>(n));
		for (std::vector<float> &v : s.outlines) {
			r.get(v);
		}
	}
	uint64_t vessels = 0;
	r.get(vessels);
	s.vessels.clear();
	s.shaped.clear();
	for (uint64_t k = 0; r.ok && k < vessels; ++k) {
		uint64_t n = 0;
		r.get(n);
		if (!r.ok || r.at + n > in.size()) {
			return false;
		}
		const std::string kind = in.substr(r.at, n);
		r.at += n;
		double ml = 0.0;
		r.get(ml);
		double made[3] = { 0.0, 0.0, 0.0 };
		for (double &x : made) {
			r.get(x);
		}
		if (kind == "balloon") { // (Stage 1429) its shape made again of what it was made of, kept with the scene
			s.shaped.push_back(lab::balloon::vessel(made[0], made[1], made[2]));
			s.vessels.push_back(s.shaped.back().get());
		} else {
			s.vessels.push_back(kind.empty() ? nullptr : lab::glass::find(kind, ml));
		}
	}
	r.get(s.shapes);
	r.get(s.shapes_revision);
	r.get(s.shapes_exact);
	r.get(s.lies);
	r.get(s.heaped); // (Stage 431)
	r.get(s.film_cm); // (Stage 1962)
	{ // (Stage 496)
		uint64_t n = 0;
		r.get(n);
		s.held.assign(static_cast<size_t>(r.ok ? n : 0), {});
		for (lab::OpticsScene::Held &held : s.held) {
			r.get(held.id);
			r.get(held.body);
			r.get(held.across_cm);
			r.get(held.sets);
		}
	}
	r.get(s.colour_ids); // (Stage 137)
	r.get(s.colour_tags);
	{ // (Stage 441)
		uint64_t n = 0;
		r.get(n);
		s.coats.assign(static_cast<size_t>(r.ok ? n : 0), std::vector<float>());
		for (std::vector<float> &coat : s.coats) {
			r.get(coat);
		}
	}
	r.get(s.looks); // (Stage 518)
	r.get(s.shape_rest); // (Stage 564)
	r.get(s.bent_waits);
	r.get(s.bent_pace);
	r.get(s.lays); // (Stage 553)
	r.get(s.lay_looks);
	r.get(s.surfaces);
	{
		uint64_t n = 0;
		r.get(n);
		s.colour_rows.assign(static_cast<size_t>(r.ok ? n : 0), std::vector<float>());
		for (std::vector<float> &rows : s.colour_rows) {
			r.get(rows);
		}
	}
	r.get(s.images);
	r.get(s.images_revision);
	r.get(s.images_key);
	r.get(s.images_told);
	r.get(s.images_told_at); // (Stage 550)
	r.get(s.image_weights);
	r.get(s.relay_pool);
	r.get(s.groups); // (Stage 114)
	uint64_t sections = 0;
	r.get(sections);
	s.sections.clear();
	for (uint64_t k = 0; r.ok && k < sections; ++k) {
		lab::OpticsSection section;
		std::vector<chem::PathVertex> vertices;
		uint64_t slugs = 0;
		r.get(section.body);
		r.get(section.bore);
		r.get(section.wall);
		r.get(section.from);
		r.get(section.to);
		r.get(vertices);
		r.get(slugs);
		for (uint64_t j = 0; r.ok && j < slugs; ++j) {
			double to = 0.0;
			uint8_t liquid = 0;
			r.get(to);
			r.get(liquid);
			section.slugs.emplace_back(to, liquid != 0);
		}
		section.path = chem::Path(vertices);
		s.sections.push_back(std::move(section));
	}
	return r.ok && r.at == in.size();
}

} // namespace scene_file
