// Over the brim (GAME_SPEC §11, Stage 264): a vessel's brim's hold, its coat, and its rivulet's run down its outside
// to where it ends.
#include "lab_impl.hpp"
#include "chem/math.hpp"

#include "lab/drops.hpp"
#include "lab/rivulet.hpp"
#include "lab/surface.hpp"
#include "lab/tubing.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace lab {

using namespace chem;

namespace {

// what of a length has come to its end by `t`: each bit of it its run after it went over
double arrived(const Air::Aloft &a, int64_t t) {
	const int64_t first = a.began + a.falls, last = a.ended + a.falls;
	if (last > first) {
		return std::clamp(static_cast<double>(t - first) / static_cast<double>(last - first), 0.0, 1.0);
	}
	return t >= first ? 1.0 : 0.0;
}

} // namespace

auto Lab::Impl::coat_end(size_t index) const -> CoatEnd {
	const Item &x = items[index];
	CoatEnd out;
	out.into = world().spill(); // (on the bench, or nowhere it could run to: the tray's)
	if (x.place == Place::In && x.stands_in >= 0) {
		// stood in a bath: into its liquid, where its surface meets the wall (the bath's level, the inner's displacing
		// it, over the inner's base on the bath's floor)
		const Item &o = items[static_cast<size_t>(x.stands_in)];
		const glass::Vessel *go = glass::find(o.glassware, o.nominal_ml);
		out.into = o.cell;
		if (go != nullptr) {
			const Fill f = fill(o);
			const double level = shape_with(x.stands_in, go).level(f.defined ? f.condensed * 1e6 : 0.0);
			out.stop_cm = std::max(level - go->floor, 0.0);
		}
		return out;
	}
	if (x.place == Place::On && x.on >= 0) {
		out.into = items[static_cast<size_t>(x.on)].cell; // stood on another's mouth: into it
		return out;
	}
	if (x.place == Place::Bench) {
		double lift = 0.0; // held up as the screen draws it (tubing.hpp: over a burner, on a balance's pan, in a well)
		for (const Item &o : items) {
			if (!o.retired && o.under == static_cast<int>(index)) {
				lift = o.kind == Kind::Burner ? tubing::OVER_BURNER_CM : lift_on(o.kind, lift);
			}
		}
		// (Stage 265, the user: "the rivulet ... stops near the bottom of the vessel, without falling further") and as high
		// as its footprint stands over the floor (the plate's top the bench's last row's top): what reaches its foot falls
		// from it to the floor, as from a foot held up
		if (x.row >= 0) {
			lift += std::max(static_cast<double>(rows - x.row - x.h), 0.0) * glass::square_cm();
		}
		out.lift_cm = lift > 0.0 ? lift : -1.0;
		// (Stage 265) on the floor, under where its way ends: its right silhouette's foot
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		const std::vector<rivulet::Place> way = g != nullptr ? rivulet::down(*g) : std::vector<rivulet::Place>{};
		out.floor_cm = item_x_cm(x) + (way.empty() ? 0.0 : way.back().r);
	}
	return out;
}

auto Lab::Impl::set_brims() -> void {
	const double dt = sim->step_seconds();
	const int64_t now = world().ticks(), step = sim->step_ticks();
	for (size_t k = 0; k < items.size(); ++k) {
		Item &x = items[k];
		if (x.retired || x.kind != Kind::Vessel || x.cell.index < 0 || x.glassware.empty() || syringe_of(x) != nullptr || thermometer_of(x) != nullptr) {
			continue;
		}
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		const CellMeta &meta = world().meta(x.cell);
		if (g == nullptr || !meta.rigid || meta.frozen) {
			continue;
		}
		// its brim's hold, of the liquid it holds as it is; turned, it falls toward the lip's (cos^2 of its turn)
		const bool open = !meta.sealed && !x.inverted && !x.burst && g->outside.size() > 0;
		double hold = 0.0;
		if (open) {
			const surface::Liquid liquid = surface::of(table(), layered(x) ? whole(x) : world().snapshot_cell(x.cell), kelvin(x));
			const double c = chem::portable::cos(std::min(turn_of(x), 0.5 * PI));
			hold = surface::brim(liquid, g->outside.back().b.r).volume * 1e-6 * c * c;
		}
		if (meta.brim != hold) {
			world().set_brim(x.cell, hold);
		}
		// its coat: made when its liquid comes to its brim within the step (what runs into it counted)
		if (open && x.coat.index < 0) {
			const double capacity = meta.column_volume > 0.0 ? meta.column_volume : meta.volume;
			double in = 0.0;
			for (const Edge &e : world().edges()) {
				in += e.open && e.drain && e.b == x.cell && e.rate > 0.0 ? e.rate : 0.0;
			}
			const Fill f = fill(x);
			if (f.defined && f.condensed + in * dt >= capacity * (1.0 - 1e-6)) {
				Refusal why = Refusal::None;
				CellMeta coat = world().open_meta();
				coat.passing = true;
				x.coat = world().add_cell(x.id + "~coat", coat, &why);
				CHEM_ASSERT(why == Refusal::None, refusal_text(why));
				why = world().set_spill_to(x.cell, x.coat);
				CHEM_ASSERT(why == Refusal::None, refusal_text(why));
			}
		}
		if (x.coat.index < 0) {
			continue;
		}
		// what reaches the end of its wall within the step: of what of each length is on the wall still (`m3`), the share
		// of it whose run ends in it (so that what is on the wall is known exactly, however its rate went)
		double due = 0.0;
		const bool had = !x.coat_runs.empty();
		for (size_t i = 0; i < x.coat_runs.size();) {
			Air::Aloft &a = x.coat_runs[i];
			const double was = arrived(a, now), will = arrived(a, now + step);
			const double ends = was < 1.0 ? std::clamp((will - was) / (1.0 - was), 0.0, 1.0) : 1.0;
			due += a.m3 * ends;
			a.m3 -= a.m3 * ends;
			if (will >= 1.0) {
				x.coat_runs.erase(x.coat_runs.begin() + static_cast<std::ptrdiff_t>(i));
			} else {
				++i;
			}
		}
		CoatEnd end = coat_end(k);
		if (end.floor_cm >= 0.0) {
			end.into = puddle_at(end.floor_cm); // (Stage 265) onto the floor: into the puddle there
		}
		const auto off = [&](EdgeId &e) {
			if (e.index >= 0 && world().edges()[static_cast<size_t>(e.index)].open) {
				world().disconnect(e);
			}
			e = EdgeId{};
		};
		if (end.lift_cm >= 0.0 && end.into.index >= 0) {
			// held up: it gathers at its foot and leaves it as drops, or a stream, as a lip's liquid does (its neck its
			// own capillary length), and falls to the bench
			off(x.coat_lands);
			const drops::Liquid of = drops::of(table(), world().snapshot_cell(x.coat), kelvin(x.coat));
			const double neck = of.tension > 0.0 && of.density > 0.0 ? 100.0 * std::sqrt(of.tension / (of.density * 9.80665)) : 0.27;
			Outflow o;
			// (Stage 265) its last arrived, all its coat holds but what hangs at its foot already, to the last of it, as on the
			// bench (a rounding's leftover kept on would be counted over its brim again a step on, and go round for ever)
			const bool last = had && x.coat_runs.empty() && !(x.coat_owed_m3 > 0.0);
			o.law = (last ? std::max(due, liquid_m3(x.coat) - x.foot.owed_m3) : due) / dt;
			o.carried = 1.0;
			o.rim_cm = neck;
			o.bore_cm = 2.0 * neck;
			o.edge = true;
			aired(x.foot, x.id + "~foot", x.coat, o, x.coat, end.into, -1, end.lift_cm);
			continue;
		}
		if (end.into.index < 0) {
			continue;
		}
		// (Stage 265) set down from over something: what hung at its foot runs on with the rest (no longer reckoned apart,
		// lest what comes over its brim later be taken for it)
		due += x.foot.owed_m3;
		x.foot.owed_m3 = 0.0;
		x.foot.owed_began = -1;
		const std::span<const Edge> edges = world().edges();
		const bool as_is = x.coat_lands.index >= 0 && edges[static_cast<size_t>(x.coat_lands.index)].open && edges[static_cast<size_t>(x.coat_lands.index)].b == end.into;
		if (!as_is) {
			off(x.coat_lands);
			const Refusal joined = world().connect_drain(x.coat, end.into, &x.coat_lands);
			CHEM_ASSERT(joined == Refusal::None, refusal_text(joined));
		}
		// its last arrived: all its coat holds, to the last of it (nothing left there by rounding), but what gathers over
		// its brim toward a bead
		const bool last = had && x.coat_runs.empty() && !(x.coat_owed_m3 > 0.0);
		world().set_drain(x.coat_lands, last ? -1.0 : due / dt, 1.0, last ? 1.0e9 : 0.0);
	}
}

auto Lab::Impl::follow_coats() -> void {
	const int64_t now = world().ticks(), step = sim->step_ticks();
	const double dt = sim->flows_seconds();
	for (size_t k = 0; k < items.size(); ++k) {
		Item &x = items[k];
		if (x.coat.index < 0 || x.retired) {
			continue;
		}
		// what went over its brim in the step: its coat's liquid, less what is on its wall still, what gathers over its brim
		// and what hangs at its foot
		double on_wall = 0.0;
		for (const Air::Aloft &a : x.coat_runs) {
			on_wall += a.m3;
		}
		double over = liquid_m3(x.coat) - on_wall - x.coat_owed_m3 - x.foot.owed_m3;
		if (!(dt > 0.0)) {
			continue;
		}
		// its rate: a mean over the last COAT_RATE_S, each step's weighed down as it goes by (drops landing in it bring it
		// over one at a time, each within a step)
		x.coat_rate = x.coat_rate * chem::portable::exp(-dt / COAT_RATE_S) + std::max(over, 0.0) / COAT_RATE_S;
		// (the user, 2026-12-08) a drop gathering on its brim has been on its way round so long: at RIM_DROP_S it leaves,
		// whatever more comes
		const int64_t rim_ticks = static_cast<int64_t>(RIM_DROP_S * TICKS_PER_SECOND);
		const bool timed = x.coat_owed_m3 > 0.0 && x.coat_owed_began >= 0 && now - x.coat_owed_began >= rim_ticks;
		if (!(x.coat_owed_m3 > 0.0)) {
			x.coat_owed_began = -1;
			x.coat_hangs_along = 0.0;
		}
		if (!(over > 1e-15) && !timed) {
			if (x.coat_owed_began >= 0) {
				x.coat_hangs_along = std::max(x.coat_hangs_along, std::min(static_cast<double>(now - x.coat_owed_began) / static_cast<double>(rim_ticks), 1.0));
			}
			continue;
		}
		over = std::max(over, 0.0);
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		if (g == nullptr) {
			continue;
		}
		const CoatEnd end = coat_end(k);
		const std::vector<rivulet::Place> way = rivulet::down(*g, end.stop_cm);
		const drops::Liquid of = drops::of(table(), world().snapshot_cell(x.coat), kelvin(x.coat));
		const rivulet::Liquid riv = rivulet::of(of.density, of.viscosity, surface::of(table(), world().snapshot_cell(x.coat), kelvin(x.coat)).dry_cos);
		const auto dry_wall = [&]() {
			if (x.coat_runs.empty() && x.foot.aloft.empty()) {
				// (its wall was dry: it begins to run over; one notice for as long as some is on its wall)
				note(Notice::Warning, x.id, x.id + " ran over its brim: what is past it runs down its outside");
			}
		};
		const auto make_room = [&]() {
			if (x.coat_runs.size() >= static_cast<size_t>(ALOFT_MOST)) {
				// (more lengths than are kept: its first two are one from here on)
				Air::Aloft &a = x.coat_runs[0], &b = x.coat_runs[1];
				a.m3 += b.m3;
				a.all_m3 += b.all_m3;
				a.ended = b.ended;
				a.drop = a.drop && b.drop;
				x.coat_runs.erase(x.coat_runs.begin() + 1);
			}
		};
		// (the user, 2026-12-07) Over its brim as over a lip: its liquid's drop there (its neck the liquid's own length,
		// as a lip's: Stage 174) and the rate its drops become a stream at. Slower, what comes over gathers there and
		// leaves a drop at a time, each a bead down its wall at the speed the rivulet of that rate runs at (so a bead is as
		// fast as the slowest rivulet: nothing steps as one becomes the other); faster, a rivulet, and with it what
		// gathered
		double drop = 0.0, jets = 0.0;
		if (of.tension > 0.0 && of.density > 0.0) {
			const double rim = drops::rim_cm(of, 100.0 * std::sqrt(of.tension / (of.density * 9.80665)));
			drop = drops::drop_cm3(of, rim) * 1.0e-6;
			jets = drops::jets_ml_s(of, 2.0 * rim, 2.0 * rim) * 1.0e-6;
		}
		if (drop > 0.0 && x.coat_rate < jets) {
			if (!(x.coat_owed_m3 > 0.0) && over > 0.0) {
				x.coat_owed_began = now; // (a drop begins, where what comes over first gathers, and sets off round the brim)
			}
			x.coat_owed_m3 += over;
			// its way round: the more of its time on the way and of a whole drop (it is at the rivulet's way as it leaves)
			const double along = x.coat_owed_began >= 0 ? std::min(std::max(static_cast<double>(now - x.coat_owed_began) / static_cast<double>(rim_ticks), x.coat_owed_m3 / drop), 1.0) : 0.0;
			x.coat_hangs_along = std::max(x.coat_hangs_along, along);
			const bool due = timed || (x.coat_owed_began >= 0 && now - x.coat_owed_began >= rim_ticks);
			if (x.coat_owed_m3 < drop && !due) {
				continue;
			}
			// whole drops (a long step's several together), or, on the way so long, what it is
			const double left = x.coat_owed_m3 >= drop ? std::floor(x.coat_owed_m3 / drop) * drop : x.coat_owed_m3;
			x.coat_owed_m3 -= left;
			x.coat_owed_began = x.coat_owed_m3 > 0.0 ? now : -1;
			x.coat_hangs_along = 0.0;
			make_room();
			dry_wall();
			Air::Aloft a;
			a.m3 = a.all_m3 = left;
			a.began = a.ended = now;
			a.drop = true;
			a.cm_s = jets;
			a.falls = std::max<int64_t>(std::llround(rivulet::seconds(riv, way, jets) * TICKS_PER_SECOND), 0);
			x.coat_runs.push_back(a);
			continue;
		}
		over += x.coat_owed_m3;
		x.coat_owed_m3 = 0.0;
		x.coat_owed_began = -1;
		x.coat_hangs_along = 0.0;
		const double q = over / dt;
		Air::Aloft *last = x.coat_runs.empty() ? nullptr : &x.coat_runs.back();
		// (one length with the last while it comes over within a few steps of it and as wide, within a tenth, at its rate
		// since the last's end, gaps and all, as the last at its own: a trickle that comes over every other step, as a
		// liquid warming in it lets it, is one length, not one a step; a pour slowing, lengths each of its rate then; a drop
		// after a pour, a length of its own, the pour's running on down before it. Its rate the length's mean)
		const int64_t since = last != nullptr ? now - last->ended : 0;
		const double mean = last != nullptr && now > last->began ? (last->all_m3 + over) / (static_cast<double>(now - last->began) / TICKS_PER_SECOND) : q;
		const double lately = since > 0 ? over / (static_cast<double>(since) / TICKS_PER_SECOND) : q;
		// (a quarter second's gap at most: what a pour lands by, in bursts, leaves)
		if (last != nullptr && !last->drop && since >= step && since <= std::max<int64_t>(4 * step, static_cast<int64_t>(TICKS_PER_SECOND / 4.0)) && last->cm_s > 0.0 &&
				std::fabs(std::sqrt(std::sqrt(lately / last->cm_s)) - 1.0) <= 0.1) {
			last->m3 += over;
			last->all_m3 += over;
			last->ended = now;
			last->cm_s = mean;
			continue;
		}
		make_room();
		dry_wall();
		Air::Aloft a;
		a.m3 = a.all_m3 = over;
		a.began = now - step;
		a.ended = now;
		a.cm_s = q;
		a.open = true;
		a.falls = std::max<int64_t>(std::llround(rivulet::seconds(riv, way, q) * TICKS_PER_SECOND), 0);
		x.coat_runs.push_back(a);
	}
}

} // namespace lab
