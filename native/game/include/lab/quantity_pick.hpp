// The report's quantity picker (Stage 240, GAME_SPEC §13.11; §18 D21): a quantity's name for a truth or a results line
// built in steps from a bench as it stands: its item (or a tubing), the item's kind (a material, the vessel, other),
// the kind's quantity (a material: a species it holds, or any species of the table a search finds), a material's
// measure. What a bench comes to hold later is offered too: a vessel's pH, conductivity and bubbles whatever it holds
// now, a solid's count and size whether or not it has formed. The name made, `item.what` or `item.what.measure`, is a
// report expression's quantity (notebook.hpp's evaluate).
#pragma once

#include "lab/lab.hpp"

#include <chem/species.hpp>

#include <string>
#include <vector>

namespace lab {

// the bench's items (not those in the trash), then its supplies by the id their first copy takes, then its tubings
// laid with a name
std::vector<std::string> pick_items(const LabView &view);
// a name's kinds, in order: "material" for anything that holds matter (a vessel, a balloon: what forms later too),
// or anything holding a species (a spirit burner's fuel), then "vessel" and "other" where it has such quantities (a tubing: "other")
std::vector<std::string> pick_kinds(const LabView &view, const std::string &name);
// a kind's quantities; a material's the species it holds, then at most `most` more of the table that `search` finds
// (none without one), the nearest first
std::vector<std::string> pick_whats(const LabView &view, const std::string &name, const std::string &kind, const chem::SpeciesTable &table, const std::string &search, size_t most = 12);
// a material's measures (none for another kind: its quantity is the whole name); a solid's count and size
std::vector<std::string> pick_measures(const LabView &view, const std::string &name, const std::string &kind, const std::string &what, const chem::SpeciesTable &table);
// the name: "flask.celsius", "dish.copper_sulfate_pentahydrate.g"
std::string pick_name(const std::string &item, const std::string &what, const std::string &measure);

} // namespace lab
