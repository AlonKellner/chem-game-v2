// (Stage 525) A table many times another's size: chemdata/padded.hpp.
#include "chemdata/padded.hpp"

#include "chem/optics.hpp"

#include <deque>

namespace chemdata {

std::shared_ptr<const Padded> padded(const chem::SpeciesTable &table, std::span<const chem::Reaction> reactions, int times, std::string &why, Copies copies) {
	using namespace chem;
	if (times < 1) {
		why = "a table is padded to one or more times its size";
		return nullptr;
	}
	std::vector<ElementDef> elements;
	for (int e = 0; e < table.element_count(); ++e) {
		elements.push_back(table.element(e));
	}
	const auto n = static_cast<int32_t>(table.species_count());
	std::vector<SpeciesDef> species(table.all_species().begin(), table.all_species().end());
	std::deque<std::string> names; // (the table takes its own copies when it is made)
	const bool own = copies == Copies::Own;
	SolutionDef solution = table.solution();
	const SolutionDef &first = table.solution();
	const auto ions = static_cast<int32_t>(first.ions.size());
	for (int k = 1; k < times; ++k) {
		const auto copied = [&](std::string_view id) -> std::string_view { return names.emplace_back(std::string(id) + "~" + std::to_string(k + 1)); };
		for (const SpeciesDef &s : table.all_species()) {
			SpeciesDef copy = s;
			copy.id = copied(s.id);
			for (BasisCount &b : copy.basis) {
				b.species += b.count != 0 ? k * n : 0;
			}
			for (IonCount &i : copy.ions) {
				i.ion += own && i.count != 0 ? k * ions : 0;
			}
			species.push_back(copy);
		}
		if (!own) {
			continue;
		}
		// (Stage 575) its particles, the first's pairs, triples and volumes among them, and its liquids
		for (const IonDef &i : first.ions) {
			IonDef copy = i;
			copy.name = copied(i.name);
			solution.ions.push_back(copy);
		}
		const auto ion = [&](int32_t i) { return i >= 0 ? i + k * ions : i; };
		const auto of = [&](int32_t s) { return s >= 0 ? s + k * n : s; };
		for (PairDef p : first.pairs) {
			p.cation = ion(p.cation), p.anion = ion(p.anion);
			solution.pairs.push_back(p);
		}
		for (ThetaDef t : first.thetas) {
			t.a = ion(t.a), t.b = ion(t.b);
			solution.thetas.push_back(t);
		}
		for (NeutralDef d : first.neutrals) { // (Stage 850)
			d.particle = ion(d.particle);
			solution.neutrals.push_back(d);
		}
		for (PsiDef p : first.psis) {
			p.a = ion(p.a), p.b = ion(p.b), p.c = ion(p.c);
			solution.psis.push_back(p);
		}
		for (VolumePairDef p : first.volume_pairs) {
			p.cation = ion(p.cation), p.anion = ion(p.anion);
			solution.volume_pairs.push_back(p);
		}
		for (LiquidDef l : first.liquids) {
			l.species = of(l.species);
			solution.liquids.push_back(l);
		}
		for (LiquidPairDef p : first.liquid_pairs) {
			p.a = of(p.a), p.b = of(p.b);
			solution.liquid_pairs.push_back(p);
		}
		for (LiquidVolumeDef v : first.liquid_volumes) {
			v.a = of(v.a), v.b = of(v.b);
			solution.liquid_volumes.push_back(v);
		}
	}
	auto out = std::make_shared<Padded>();
	out->made = SpeciesTable::make(std::move(elements), std::move(species), &why, std::move(solution));
	if (!out->made) {
		return nullptr;
	}
	optics::MediaDef media = table.media().def();
	media.species.resize(static_cast<size_t>(n));
	const std::vector<optics::MediaDef::Species> seen = media.species;
	for (int k = 1; k < times; ++k) {
		media.species.insert(media.species.end(), seen.begin(), seen.end());
	}
	out->made->attach(std::make_shared<const optics::Media>(std::move(media)));
	// (its electrodes: the same materials, whose species are the first copy's)
	std::vector<HalfReaction> halves(table.electrodes().halves().begin(), table.electrodes().halves().end());
	std::vector<Electrodes::Material> materials;
	for (const ElectrodeMaterial &m : table.electrodes().materials()) {
		Electrodes::Material row{ std::string(m.id), m.metal, {} };
		for (const CoupleKinetics &c : m.couples) {
			row.couples.push_back(Electrodes::Couple{ c.half, c.alpha_c, c.alpha_a, std::vector<CouplePath>(c.paths.begin(), c.paths.end()) });
		}
		materials.push_back(std::move(row));
	}
	out->made->attach(std::make_shared<const Electrodes>(std::move(halves), std::move(materials), table.electrodes().convection()));
	for (int k = 0; k < times; ++k) {
		const auto moved = [&](SpeciesId s) { return s.index >= 0 ? SpeciesId{ s.index + k * n } : s; };
		for (const Reaction &r : reactions) {
			std::vector<Term> terms(r.terms().begin(), r.terms().end());
			for (Term &t : terms) {
				t.species = moved(t.species);
			}
			Kinetics kinetics = r.kinetics();
			kinetics.in = moved(kinetics.in);
			kinetics.driver = moved(kinetics.driver);
			for (int32_t o = 0; o < kinetics.order_count; ++o) {
				kinetics.orders[static_cast<size_t>(o)].species = moved(kinetics.orders[static_cast<size_t>(o)].species);
			}
			std::optional<Reaction> made = Reaction::make(*out->made, k == 0 ? std::string(r.id()) : std::string(r.id()) + "~" + std::to_string(k + 1), terms, &why, kinetics);
			if (!made) {
				return nullptr;
			}
			made->attach(r.texts());
			out->reactions.push_back(std::move(*made));
		}
	}
	return out;
}

} // namespace chemdata
