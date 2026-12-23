// (Stage 839, GAME_SPEC §11 Bumping, The throw) what a bump lifts past its brim is thrown out of its mouth by its steam:
// up and out, half to each side, landing on the floor around it as drops; the matter in the air as a pour's is
// (Stage 174's air between: an air cell, what leaves it and what lands from it)
#include "lab_impl.hpp"
#include "lab/bubbles.hpp"
#include "lab/drops.hpp"
#include "lab/thrown.hpp"

namespace lab {

using namespace chem;

namespace {
constexpr double TRACE_M3 = 1.0e-12; // a microlitre's millionth
} // namespace

auto Lab::Impl::throw_of(const Item &x) const -> thrown::Launch {
	return thrown::Launch{ x.throw_up_cm_s, x.throw_side_cm_s, 100.0 * bubbles::thrown_terminal_m_s(), x.throw_from_cm };
}

auto Lab::Impl::throw_spills() -> void {
	const double dt = sim->step_seconds();
	const int64_t now = world().ticks();
	for (size_t k = 0; k < items.size(); ++k) {
		Item &x = items[k];
		if (x.retired || x.throw_cell.index < 0 || x.cell.index < 0) {
			continue;
		}
		// its overflow into the air while its burst goes on; then back down its outside (its coat's, if it has one)
		const bool throwing = now < x.throw_until;
		const CellId want = throwing ? x.throw_cell : x.coat;
		const int32_t has = world().meta(x.cell).spill_to;
		if (throwing || has == x.throw_cell.index) {
			if (has != want.index) {
				const Refusal why = world().set_spill_to(x.cell, want);
				CHEM_ASSERT(why == Refusal::None, refusal_text(why));
			}
		}
		// (less than a quantum's worth the drains can't take: left in the air's cell, as a pour's last trace is)
		const double in_air = liquid_m3(x.throw_cell) > TRACE_M3 ? liquid_m3(x.throw_cell) : 0.0;
		if (!(in_air > 0.0) && x.throw_l.aloft.empty() && x.throw_r.aloft.empty() && x.throw_l.owed_m3 == 0.0 && x.throw_r.owed_m3 == 0.0) {
			// all landed: its air's drains taken away (made again at its next bump)
			for (Air *a : { &x.throw_l, &x.throw_r }) {
				for (EdgeId *e : { &a->exits, &a->lands }) {
					if (e->index >= 0 && world().edges()[static_cast<size_t>(e->index)].open) {
						world().disconnect(*e);
					}
					*e = EdgeId{};
				}
			}
			continue;
		}
		// how long a drop thrown up and out takes to come down to the floor, and how far out it lands (lab/thrown.hpp)
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		const thrown::Launch launch = throw_of(x);
		const double flight_s = thrown::lands_s(launch);
		const double reach_cm = thrown::at(launch, flight_s).out_cm + (g != nullptr ? g->radius_inside(g->height) : 0.0);
		const drops::Liquid of = drops::of(table(), world().snapshot_cell(x.throw_cell), kelvin(x.throw_cell));
		const double neck = of.tension > 0.0 && of.density > 0.0 ? 100.0 * std::sqrt(of.tension / (of.density * chem::STANDARD_GRAVITY)) : 0.27;
		const double width_cm = static_cast<double>(cols) * glass::square_cm();
		const double centre = item_x_cm(x);
		for (int side = 0; side < 2; ++side) {
			Air &a = side == 0 ? x.throw_l : x.throw_r;
			Outflow o;
			// (what came over its brim leaves it as long as its burst goes on, half each way; after, what is left at once)
			const double left_s = throwing ? std::max(static_cast<double>(x.throw_until - now) / TICKS_PER_SECOND, dt) : dt;
			o.law = 0.5 * in_air / left_s;
			o.carried = 1.0;
			o.rim_cm = neck;
			o.bore_cm = 2.0 * neck;
			o.edge = true;
			const double lands_cm = std::clamp(centre + (side == 0 ? -reach_cm : reach_cm), 0.0, width_cm);
			o.falls_s = flight_s;
			aired(a, x.id + (side == 0 ? "~thrown_l" : "~thrown_r"), x.throw_cell, o, x.throw_cell, puddle_at(lands_cm), -1, -1.0);
		}
	}
}

} // namespace lab
