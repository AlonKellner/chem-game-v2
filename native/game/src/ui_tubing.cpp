// the tubing gesture (Stage 97): laying a tube, its menu, its paint (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_impl.hpp"
#include "chem/math.hpp"

namespace lab {

auto Ui::Impl::vessel_holding(double x, double z, double *brim) const -> int {
	for (int i = 0; i < static_cast<int>(view.items.size()) && i < supply_base; ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const glass::Vessel *g = v.kind == "vessel" && v.place == "bench" && !v.syringe && !v.inverted && !v.glassware.empty() ? glass::find(v.glassware, v.nominal_ml) : nullptr;
		if (g == nullptr) {
			continue;
		}
		const Rect r = rect(i);
		const double y = z - bench_cm_z(r.y + r.h);
		if (y >= g->floor && y <= g->height && std::fabs(x - bench_cm_x(r.cx())) <= g->radius_inside(y)) {
			if (brim != nullptr) {
				*brim = bench_cm_z(r.y);
			}
			return i;
		}
	}
	return -1;
}

auto Ui::Impl::laying_point(float x, float y) const -> tubing::Point {
	const double half = 0.5 * glass::square_cm();
	tubing::Point p{ std::round(bench_cm_x(x) / half) * half, bench_cm_z(y) };
	if (vessel_holding(p.x, p.z) < 0) {
		p.z = std::round(p.z / half) * half;
	}
	return p;
}

auto Ui::Impl::free_tubing_name() const -> std::string {
	for (int n = 1;; ++n) {
		const std::string name = n == 1 ? std::string("tubing") : "tubing" + std::to_string(n);
		bool taken = item_index(name) >= 0;
		for (const TubingView &t : view.tubings) {
			taken = taken || t.id == name;
		}
		if (!taken) {
			return name;
		}
	}
}

auto Ui::Impl::lay_end(bool lay) -> void {
	laying = false;
	if (lay && laying_points.size() >= 2) {
		json path = json::array();
		for (const tubing::Point &p : laying_points) {
			path.push_back({ p.x, p.z });
		}
		json command{ { "do", "tubing" }, { "id", free_tubing_name() }, { "path", path } };
		if (laying_bore > 0.0) {
			command["bore_mm"] = 10.0 * laying_bore; // (Stage 98: the wide one)
		}
		act(command);
	}
	laying_points.clear();
}

auto Ui::Impl::lay_press(float x, float y) -> void {
	if ((mods & Ui::ModRight) != 0) {
		lay_end(false); // the other button: given up
		return;
	}
	if (!BENCH.has(x, y)) {
		lay_end(true); // a click off the bench: laid as it is
		return;
	}
	const tubing::Point p = laying_point(x, y);
	if (!laying_points.empty()) {
		const tubing::Point last = laying_points.back();
		if (std::fabs(p.x - last.x) < 0.3 && std::fabs(p.z - last.z) < 0.6) {
			lay_end(true); // its last point again: laid
			return;
		}
		if (std::fabs(p.x - last.x) > 1e-6 && std::fabs(p.z - last.z) > 1e-6) {
			// not level with the last point nor over it: two runs at a right angle. Out of a vessel upward first (into
			// another: up over both brims, across, down); else across first
			double brim_from = 0.0, brim_to = 0.0;
			const bool leaves = laying_points.size() == 1 && vessel_holding(last.x, last.z, &brim_from) >= 0, enters = vessel_holding(p.x, p.z, &brim_to) >= 0;
			const double half = 0.5 * glass::square_cm();
			if (leaves && enters) {
				const double top = std::ceil((std::max(brim_from, brim_to) + glass::square_cm()) / half - 1e-9) * half;
				laying_points.push_back(tubing::Point{ last.x, top });
				laying_points.push_back(tubing::Point{ p.x, top });
			} else if (leaves) {
				laying_points.push_back(tubing::Point{ last.x, p.z });
			} else {
				laying_points.push_back(tubing::Point{ p.x, last.z });
			}
		}
	}
	laying_points.push_back(p);
}

auto Ui::Impl::tubing_at(float x, float y) const -> std::string {
	for (const TubingView &t : view.tubings) {
		if (t.stem) {
			continue; // (Stage 100) a thermometer's stem is its thermometer's: pointed at, that is what is chosen
		}
		std::vector<tubing::Point> points;
		for (const std::array<double, 2> &p : t.path) {
			points.push_back(tubing::Point{ p[0], p[1] });
		}
		const chem::Path path = tubing::plane_path(points, 0.1 * t.bend_mm);
		for (double s = 0.0; path.good() && s <= path.length(); s += 0.002) {
			const chem::Point3 at = path.point(s);
			if (chem::portable::hypot(bench_px_x(at.x * 100.0) - x, bench_px_y(at.z * 100.0) - y) < 6.0f) {
				return t.id;
			}
		}
	}
	return std::string();
}

auto Ui::Impl::tubing_press(float x, float y) -> bool {
	const std::optional<Rect> button = tubing_button(); // (Stage 241: its box in the cabinet)
	if (laying && laying_points.empty() && button && button->has(x, y)) {
		// (Stage 98) its button again before a point is laid: the wide bore; (Stage 100) then capillary tubing, each bore
		// in turn, then the stock's again
		const std::vector<double> offered = glass::tubing_bores_offered();
		size_t next = 0;
		for (size_t k = 0; k < offered.size(); ++k) {
			next = laying_bore > 0.0 && std::fabs(offered[k] - laying_bore) < 1e-9 ? k + 1 : next;
		}
		laying_bore = laying_bore > 0.0 && next >= offered.size() ? 0.0 : offered.empty() ? 0.0 : offered[next];
		return true;
	}
	if (laying) {
		lay_press(x, y);
		return true;
	}
	if (button && button->has(x, y)) {
		if (allowed_click("tubing:new")) {
			laying = true;
			laying_points.clear();
			laying_bore = 0.0;
			tubing_chosen.clear();
		}
		return true;
	}
	if (!tubing_chosen.empty()) {
		const std::string chosen = tubing_chosen;
		tubing_chosen.clear();
		if (tubing_menu.has(x, y)) {
			if (allowed_click("tubing:" + chosen + ":off")) {
				act({ { "do", "untube" }, { "tubing", chosen } });
			}
			return true;
		}
	}
	return false;
}

auto Ui::Impl::type_tubing(Ui::Key key) -> bool {
	if (!laying) {
		return false;
	}
	if (key == Ui::KeyEnter) {
		lay_end(true);
	} else if (key == Ui::KeyEscape) {
		lay_end(false);
	} else if (key == Ui::KeyBackspace && !laying_points.empty()) {
		laying_points.pop_back();
	}
	return true;
}

auto Ui::Impl::paint_tubing() -> void {
	const uint32_t ink = rgba(40, 110, 150, 220);
	if (laying) { // what the clicks do, while one is laid
		text(BENCH.x + 10, BENCH.y + 22, "glass tubing: click where it starts, where it turns, and its end twice", WALL_INK, 15);
		text(BENCH.x + 10, BENCH.y + 42, "Enter lays it, Backspace takes a point back, Escape gives it up", WALL_INK, 13);
		if (laying_points.empty()) {
			text(BENCH.x + 10, BENCH.y + 60, "its button again: wide tubing, 12 mm of bore", WALL_INK, 13);
		}
	}
	for (size_t k = 0; k + 1 < laying_points.size(); ++k) {
		line(bench_px_x(laying_points[k].x), bench_px_y(laying_points[k].z), bench_px_x(laying_points[k + 1].x), bench_px_y(laying_points[k + 1].z), ink, 3);
	}
	if (laying && !laying_points.empty() && BENCH.has(px, py)) {
		const tubing::Point last = laying_points.back(), p = laying_point(px, py);
		line(bench_px_x(last.x), bench_px_y(last.z), bench_px_x(p.x), bench_px_y(p.z), rgba(40, 110, 150, 120), 2);
	}
	for (const tubing::Point &p : laying_points) {
		rect_fill(Rect{ bench_px_x(p.x) - 3, bench_px_y(p.z) - 3, 6, 6 }, ink);
	}
	if (!tubing_chosen.empty()) {
		button(tubing_menu, "take off", false, 15);
	}
}

} // namespace lab
