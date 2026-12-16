// The limits study's build of the per-pixel source (Stage 465; GAME_SPEC §12.3; docs/TDD_465_ZOOM_MEASURED.md): the
// single-precision build over again (game/src/optics_single.cpp, the same text and arithmetic) in a namespace of its
// own, with each of the source's study limits taken from the environment as the Godot host takes them
// (LAB_TRACE_MOST, LAB_TRACE_TURNS, LAB_BENT_MOST, LAB_MEMBERS_BENT, LAB_LEGS, LAB_NODES: optics_pixel_host.inc). So
// what a limit does to the pass's rays, its work and its picture is counted where no GPU runs (`chem_tool study pass
// --limits`), beside the lab's own builds, which no limit reaches: this build is the headless host's alone, and
// with no limit asked it is the single-precision build's, bit for bit.
#define OPTICS_LIMITS_HOST 1
#define shader32 shader32_limits
#define optics_frames_single optics_frames_limits
#define optics_passage_single optics_passage_limits
#include "../../game/src/optics_single.cpp"

namespace lab {

// (Stage 484) The five limits the picture's level sets, between two frames (no frame is being made), and the lifts' tag
// (Stage 521: and how much of the screen has taken the last lift up):
// `study pass --lift MARK` lifts them as lab::Detail's last level does.
void optics_limits_set(int legs, int nodes, int turns, int meetings, int one_way, int tag, double share) {
	shader32_limits::limit_legs = legs;
	shader32_limits::limit_nodes = nodes;
	shader32_limits::limit_trace_turns = turns;
	shader32_limits::limit_trace_most = meetings;
	shader32_limits::limit_one_way = one_way;
	shader32_limits::limit_tag = tag;
	shader32_limits::limit_share = static_cast<float>(share);
}

} // namespace lab
