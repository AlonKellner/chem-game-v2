#pragma once
// (Stage 716, GAME_SPEC §13.4) what the play reads of the plumes' table beside its runs (lab/drop_plume.hpp: runs(),
// nearest()): kept apart from that header, whose text is each run's key (chem_plumegen), so that what only the play
// reads solves nothing again
// (Stage 1146) A run's buoyant Reynolds number, and nearest()'s, carry g's sign: under nought a lighter drop's run (its
// numbers over sqrt(|g'| a)), taken for a lighter drop alone (said here: the run's header is in each run's key)
namespace lab::drop_plume {

// a drop's ring's start over its landing speed (data/drop_plume.json: Peck and Sigurdson's)
double ring_of_landing();

} // namespace lab::drop_plume
