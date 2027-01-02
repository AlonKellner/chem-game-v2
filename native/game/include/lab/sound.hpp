#pragma once
// The lab's sounds (GAME_SPEC §13.22, Stage 715): made at runtime from the bench's state, each frame's, pure and
// deterministic. A vessel's bubbles ring at Minnaert's pitch, damped by heat, radiation and viscosity (Devin, as
// Leighton gives it), their pitch rising as they near the surface (van den Doel); a steam bubble that leaves the hot
// floor into a bulk under its boiling point collapses, in Rayleigh's time for the pressure that crushes it, and
// clicks: the kettle's song, quieter as the bulk nears its boiling point. Each is a pressure at the listener, in Pa,
// written as samples by the full scale's pressure; the player's volume and mute over it. Nothing is said by sound
// alone: each sound has its picture (§11's bubbles). The data: data/sound.json (docs/DATA_SOURCES.md, "The lab's
// sounds (Stage 715)").
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace lab::sound {

// data/sound.json, read once
struct Data {
	double gamma = 1.4; // the bubbles' gas's ratio of heat capacities
	double gas_diffusivity = 2.25e-5; // its thermal diffusivity, m^2/s
	double liquid_sound = 1482.0; // the liquid's speed of sound, m/s
	double rise = 0.1; // the pitch's rise: f(t) = f0 (1 + rise beta t)
	double radius_spread = 0.25; // a bubble's radius about the vessel's departure size, +- this share
	double attack_cycles = 1.0; // a bubble's ring swells over so many of its periods (its neck's pinching: no click)
	double excitation_least = 0.01, excitation_most = 0.1, excitation_exponent = 2.0; // a bubble's wall's first swing, a share of its radius
	double rayleigh = 0.915; // a cavity's collapse time, R sqrt(rho / dp) times this
	double slowing = 3.0; // a condensing steam bubble's collapse, slower than an empty cavity's by this
	double cushion = 0.005; // the share of an empty cavity's pulse (at its slowed time) a condensing steam bubble gives
	double steam_excitation = 0.125; // a steam bubble leaving the floor swings less than a gas's pinched off, by this
	double listener_m = 0.5; // the player's distance from the bench
	double full_scale_pa = 0.1; // the pressure written as a sample of 1, at full volume (74 dB SPL)
	// (Stage 948) two ears: head_m apart, ears_m in front of the bench at the cursor (each source's level as listener_m
	// over its distance to each ear, its delay its distance over the speed of sound), the far ear shadowed by a sphere
	// (Brown and Duda 1998: its high shelf least shadow_least, at shadow_deg from the ear's axis); the room's
	// reverberation reverb_s to 60 dB down, reverb_wet of the ears' sound into it. (Stage 1102) head_m the head's
	// diameter too: a sphere between the ears, a far ear's path round it
	// (Stage 978; the inbox's q670 A, request 672) ears_m at the experiment's opening view; zoomed from it, as a camera of
	// a fixed angle would stand to show what is shown (ears_m times the opening zoom over the zoom), between near_m and far_m
	double near_m = 0.5, far_m = 4.0;
	double knock_cos = 0.57735; // (Stage 980) a knock's direction to the listener: every direction's rms cosine
	double head_m = 0.175, ears_m = 2.0, shadow_least = 0.1, shadow_deg = 150.0, reverb_s = 0.6, reverb_wet = 0.12;
	double glide_s = 0.1; // a vessel's rates move to the frame's over this
	double events_speed_most = 60.0; // (Stage 1182) the clock's speed its events are heard at, at the most (q1104 B, Stage 1189)
	double gain_glide_s = 0.03; // the volume moves to the player's over this
	// (Stage 1359; the user, 2026-12-25) the clock's speed heard: the lab's sound a tape played at the speed (its pitch and
	// its pace the speed's), its gain 1 - |log speed| / log silent_x (none at silent_x and at its inverse); the speed
	// moving over speed_glide_s, by its logarithm. A cue of it, of no event, in its place: soft pink noise in a band of
	// cue_hz times the speed to cue_power above 1x, deep brown noise under a corner of brown_hz times it below; cue_pa
	// times one less the lab's gain, cue_fall_db a decade softer past silent_x and its inverse
	double speed_silent_x = 10.0, speed_glide_s = 0.4, cue_pa = 0.003, cue_hz = 600.0, cue_power = 0.5, cue_fall_db = 3.0, brown_hz = 400.0;
	// (Stage 725) a vessel's open air column over its liquid: a quarter-wave resonator, f = c / 4 (L + end a), its Q
	// pi / (k a)^2 by what its mouth radiates, held within [least_q, most_q]; what it rings added at `column_gain`
	double air_kg_m3 = 1.204; // (Stage 725) air at 20 C
	double air_sound = 343.0, column_end = 0.6133, column_gain = 2.0, least_q = 0.5, most_q = 30.0;
	// a plunging jet's air (Bin 1993): Qa / Qw = k Fr^fr (h / d)^hd; its bubbles' radii by a power law on [least, most]
	double bin_k = 0.04, bin_fr = 0.28, bin_hd = 0.4, inception_m_s = 0.5; // (none under its inception speed)
	// its splash: a share of the stream's kinetic power heard as noise under splash_hz (what rings the column)
	double splash_efficiency = 1e-5, splash_hz = 4000.0;
	// (Stage 733) a boil: a subcooled steam bubble's size where it collapses, its floor's departure size times
	// collapse_subcooling_k over the bulk's subcooling (none larger); the steam's buoyant power as it rises heard at
	// burble_efficiency, as noise under burble_hz; the bubbly liquid's own quarter wave over its depth (Wood's speed)
	// at cloud_q, added at cloud_gain
	// a vessel's wall's own modes, rung by what sounds in it (Aljishi and Tatarkiewicz 1991) and struck (Stage 745): their
	// Q empty and full (a liquid damps them), each added at mode_gain
	double mode_q_dry = 300.0, mode_q_wet = 30.0, mode_gain = 4.0;
	// (Stage 733) the glass's Young's modulus, density and Poisson's ratio: its modes' table is solved with them (Stage 745)
	double glass_e_pa = 63e9, glass_kg_m3 = 2230.0, glass_poisson = 0.2;
	// (Stage 745) a blow on glass: its impulse at the listener (Pa s) for a vessel set down (a fall of about 1 cm), and how
	// long the contact lasts against each thing (s): the impulse the same, the shorter the brighter
	// (Stage 812) strike_pa_s is the set-down's blow of a vessel of set_down_g (the palette's empty 250 mL beaker, whose
	// blow Stage 745 was heard by): another's is as its momentum, its mass (its wall and what is in it) over that, set
	// down as fast
	double set_down_g = 100.0;
	// (Stage 959) a stopper's grip in a vessel's neck (m: how far it must move to let the gas go; a design number), and the
	// share of a release's physical pressure heard (the inbox's question 634)
	double stopper_grip_m = 0.015, release_share = 1.0;
	// (Stage 1820, AU2) what an account is paid with where the lab keeps no figure of it: a gas tap's pressure over the
	// room's (Pa), a match struck (J)
	double cap_g = 5.0; // (Stage 1820) a screw cap, g
	double supply_pa = 2000.0, match_j = 10.0;
	double pull_m_s = 0.2; // (Stage 1011) a hand's pull on a stopper (a design number)
	// (Stage 959; the inbox's q634 B) a peak limiter before the output's soft clip: down at once to what comes out at
	// limit_dbfs, back up over limit_release_s
	double limit_dbfs = -1.0, limit_release_s = 0.08;
	double set_down_cm = 1.0; // (Stage 956) the fall strike_pa_s was heard from (Stage 745's "about 1 cm"): its speed
	// (Stage 1810) how fast a hand sets glass down (m/s), and what Hertz's contact needs: its foot's rounding (m), steel's
	// Young's modulus (Pa) and Poisson's ratio (a burner's stand)
	double hand_m_s = 0.1, foot_m = 2e-3, steel_e_pa = 210e9, steel_poisson = 0.3;
	// (Stage 832) a blow rings each mode by its swing where it lands over its modal mass, as the modal mass of
	// modes_kind's (of modes_ml) lowest mode of modes_n, whose ring Stage 745 was heard by; set down level, the foot's
	// whole ring at once, only its axisymmetric modes (n 0); as it leans by tilt_rad, one point of it first, the rest
	double tilt_rad = 0.1;
	std::string modes_kind = "beaker";
	double modes_ml = 250.0;
	int modes_n = 2;
	double strike_pa_s = 2.05e-3, contact_wood_s = 5e-4, contact_glass_s = 5e-5, contact_soft_s = 2e-3;
	double burst_pa_s = 8e-3; // (Stage 745) a vessel's glass bursting: one hard blow over its whole wall
	// (Stage 894) its glass cracking: a burst's blow as the root of its crack's share of its wall's round where it
	// cracked, its click crack_click_pa of noise dying in crack_click_s; as it grows, crack_ticks ticks each crack_tick
	// of its blow
	double crack_click_pa = 0.05, crack_click_s = 5e-4, crack_tick = 0.3;
	int crack_ticks = 4;
	// (Stage 769) a burner's flame: its roar a share `roar_efficiency` of its heat release radiated as sound, the more
	// as it premixes (roar_premix of it with its air shut, all of it at its air open, as the opening to roar_air_power),
	// band noise peaked where roar_m_s over its flame's height falls (a shorter, premixed flame higher), at roar_q, with
	// an octave under it at roar_below; a yellow flame's flicker swinging it by flicker_depth (none at its air open);
	// its gas's hiss hiss_pa at hiss_at_mol_s, growing as the flow's square, band noise at hiss_hz; struck back, its
	// flame's roar rung in its barrel's quarter wave at barrel_q; its pops: a thump at pop_hz dying in pop_s, with a
	// crack of noise dying in crack_s, pop_pa lit, strike_back of it struck back, blow_out of it blown out, a match's
	// strike match_pa of noise over match_s
	// (Stage 842) a gas burner's heat release roars as a Bunsen's wide open releasing roar_at_w would, scaled by Smith
	// and Kilham's law (`jet_power`)
	double roar_at_w = 950.6;
	double roar_efficiency = 5e-10, roar_premix = 0.4, roar_air_power = 1.5, roar_m_s = 18.0, roar_q = 0.8, roar_below = 0.5;
	double flicker_depth = 0.45;
	double hiss_pa = 0.0008, hiss_at_mol_s = 1.2e-3, hiss_hz = 3000.0, hiss_q = 0.5;
	double barrel_q = 3.0;
	double pop_pa = 0.15, pop_hz = 70.0, pop_s = 0.012, crack_s = 0.002, strike_back = 0.7, blow_out = 0.3, match_pa = 0.004, match_s = 0.25;
	// an open boil's surface: one in `merge` of its steam bubbles bursts there grown, its radius the departure's times a
	// power law's draw on [burst_least, burst_most]: a ring of that size swung at burst_excitation (the cavity it leaves),
	// and a click of its film, click_s long, click_pa at 1 mm of radius growing as its area
	// steam bubbles leave the floor scattered about their departure radius: each drawn evenly in its logarithm over
	// [r / steam_spread, r * steam_spread] (one size would ring as one line)
	double steam_spread = 1.6;
	// (the user, request 279: "some of the bubbles make sounds which are wayyy too long") a burst's cavity is open to the
	// air: it rings out within burst_cycles of its periods, and is no wider than burst_depth of the liquid's depth
	double burst_cycles = 3.0, burst_depth = 0.25;
	// (request 279: "the rolling bubble sounds ... louder than expected") a steam bubble that rises whole to an open
	// surface swings rising_excitation of a gas bubble's (one crushed on its way, steam_excitation)
	double rising_excitation = 0.012;
	double merge = 300.0, burst_least = 2.0, burst_most = 10.0, burst_exponent = 2.5, burst_excitation = 0.1, click_s = 0.001, click_pa = 2e-4;
	double collapse_subcooling_k = 10.0, burble_efficiency = 1e-4, burble_hz = 2000.0, cloud_q = 4.0, cloud_gain = 8.0;
	double jet_least_m = 0.25e-3, jet_most_m = 2.5e-3, jet_exponent = 2.5;
	// a drop landing: a bubble of this share of its radius, swinging by drop_swing of it at drop_at_m_s, as its speed
	double drop_bubble = 0.5, drop_swing = 0.03, drop_at_m_s = 1.4;
};
const Data &data();

// One bubble's ring (GAME_SPEC §13.22): its pitch, Hz, and its decay, 1/s, of its radius (m) in a liquid of a density
// (kg/m^3) and a kinematic viscosity (m^2/s) under a pressure (Pa)
struct Ring {
	double hz = 0.0, decay = 0.0;
	double thermal = 0.0, radiation = 0.0, viscous = 0.0; // the damping's parts (delta: decay = pi hz delta)
};
Ring ring(double radius_m, double rho, double nu, double pressure_pa);
// the pressure a bubble's ring starts at, at the listener, Pa (Longuet-Higgins, as Moss et al. give it):
// 4 pi^2 excitation r^3 f^2 / l
double ring_pa(double radius_m, double hz, double excitation);
// a steam bubble's collapse: its time (s) and its pulse at the listener (Pa), crushed by dp (Pa)
struct Collapse {
	double seconds = 0.0, pa = 0.0;
};
Collapse collapse(double radius_m, double rho, double dp_pa);

// (Stage 1820, GAME_SPEC §18 AU2; the user, 2026-12-31: "If sounds are produced without enough energy spent to make
// them, the invariant should fail") what a sound comes of, each paid by one body: what fell into a vessel (a stream, its
// drops, a solid's grains), a body set down (its own motion, stopped), a stopper pushed in, steam's bubbles, a gas's, a
// flame, the gas that feeds it, a vessel's gas let out, glass breaking
enum class Cause { Landing, Motion, Push, Steam, Gas, Flame, Flow, Release, Break };
constexpr int CAUSES = 9;
const char *name(Cause c);
// what a body lost by a cause since the last frame (J), by what the lab says moved, not by what the sound was told
struct Spent {
	std::string id;
	Cause cause = Cause::Landing;
	double joules = 0.0;
};
// a body's account of a cause: what it lost and what was heard of it, all told (J); what was heard past what it had,
// and when first (a second of the sound's own; below 0: never)
struct Share {
	std::string id;
	Cause cause = Cause::Landing;
	double spent_j = 0.0, heard_j = 0.0, over_j = 0.0, over_at_s = -1.0;
};
// what a body has lost is heard within this (s): what of it was not falls away by e in each (longer than any ring of the
// lab's lasts, so a stream that is no more does not sound on a real one's account)
constexpr double ACCOUNT_S = 0.5;

// What one vessel sounds by, this frame (from its view: §11's bubbles)
struct Source {
	std::string id; // its item's: a vessel's voice from frame to frame
	double pan = 0.0; // -1 the bench's left end, 1 its right
	std::array<double, 3> at{}; // (Stage 948) where it sounds, m: across the bench, up from it, toward the ears
	double steam_per_s = 0.0, steam_radius_m = 0.0; // steam bubbles leaving the floor
	double steam_surface = 0.0; // the share of them that reach the surface (the rest collapse in the bulk)
	double subcooled_pa = 0.0; // the pressure over the liquid less the bulk's vapour pressure: what crushes them
	double gas_per_s = 0.0, gas_radius_m = 0.0; // a reaction's gas's bubbles
	double rho = 1000.0, nu = 1e-6, pressure_pa = 101325.0; // the liquid's density and kinematic viscosity, the pressure over it
	// (Stage 725) its open air column over the liquid (m; 0, or shut: none) and its mouth's radius: what rings in it
	double column_m = 0.0, mouth_m = 0.0;
	// a stream plunging into it: its flow (mL/s), its speed at the surface (m/s), how far it fell (m)
	double jet_ml_s = 0.0, jet_m_s = 0.0, jet_fall_m = 0.0;
	// (Stage 733) its boil: the bulk's subcooling (K), how high its steam bubbles rise (m), the steam's share of the
	// liquid over its depth, and that depth (m)
	double subcooled_k = 0.0, steam_rise_m = 0.0, steam_void = 0.0, depth_m = 0.0;
	// (Stage 745) its glass wall's modes (Hz, n 2 to 5: data/glass_modes.json at its fill; 0: none) and how full it is
	std::array<double, 6> wall_hz{}; // (Stage 832: six)
	double wall_fill = 0.0;
	// (Stage 769) a burner's flame: its heat release (W; none: no flame; Stage 842: a gas burner's, the heat a Bunsen
	// wide open would roar as loud at), its air's opening (0 to 1), its roar's peak and
	// its flicker (Hz), its gas (mol/s), and struck back its barrel's quarter wave (Hz; 0: on its mouth)
	double flame_w = 0.0, flame_air = 0.0, roar_hz = 0.0, flicker_hz = 0.0, gas_mol_s = 0.0, barrel_hz = 0.0;
	// (Stage 956) a solid's grains landing in it: a second on its glass (each a blow at the listener, Pa s, on its modes by
	// `grain_weight`), and into its liquid (mL/s, at m/s, of kg/m3: their splash)
	double grains_per_s = 0.0, grain_pa_s = 0.0;
	double grain_tick_pa_s = 0.0; // (Stage 965) each grain's own tick: the glass's near field, at the listener (Pa s)
	std::array<double, 6> grain_weight{};
	double grains_ml_s = 0.0, grains_m_s = 0.0, grains_kg_m3 = 0.0;
	// (Stage 1182) its events (bubbles, drops, grains: the rates above are a lab second's) heard as often as the clock
	// makes them: lab seconds a second heard; its steady sounds (a splash, a boil's burble, a roar, a hiss) as they are
	double events_x = 1.0;
};

// (Stage 956) a grain's blow on glass at the listener (Pa s): a set-down's (strike_pa_s) as its momentum over the set-down's
double grain_pa_s(double grain_g, double m_s);
// (Stage 965) a blow's own tick on glass at the listener (Pa s): a point force on a thin plate under its coincidence
// radiates as the force itself, p = rho0 F / (2 pi r m''), m'' the glass's mass a square metre (Heckl's infinite plate,
// Cremer and Heckl, Structure-Borne Sound): in the hearing's band, so short a contact (under a sample: a grain's some
// microseconds) is the impulse rho0 J / (2 pi r m''), J the blow's momentum (g m/s), whatever the contact's time
double tick_pa_s(double grain_g, double m_s, double glass_mm);
// (Stage 980) a body stopped from m_s over contact_s heard at listener_m by its acceleration noise: a rigid sphere of its
// volume, the dipole's far field rho0 a^3 cos(theta) U''(t) / (2 r c) (Koss and Alfredson 1973), its stop a half sine of
// force (U'' half a cosine's cycle, its peak pi^2 v / (2 tau^2)), cos(theta) knock_cos (every direction's rms); its time
// no shorter than the sphere's own 2a/c (past ka of 1 its radiation no longer grows). Returns its peak, and its time.
double knock_pa(double volume_m3, double m_s, double contact_s, double *knock_s);
// (Stage 1810) how long a glass vessel of `kg` set down at m_s touches glass, steel or the bench's wood: Hertz's impact of a rounded foot on a
// flat, 2.8683 (m^2 / (R E*^2 v))^(1/5), 1/E* = (1 - nu1^2)/E1 + (1 - nu2^2)/E2 (He and Wettlaufer 2014, eq. 1a);
// on wood, whose give is not known, by the same law from contact_wood_s, a vessel's of set_down_g at hand_m_s
enum class Ground { wood, glass, steel };
double touch_s(double kg, double m_s, Ground on);

// (Stage 769) the roar's pressure at the listener, Pa (root mean square), of a flame releasing `w` with its air open `air`
double roar_pa(double w, double air);
// (Stage 842, Smith and Kilham, J. Acoust. Soc. Am. 35, 1963) a premixed flame's sound power goes as rho U^2 D^2 S_L^2
// / c (their rho U^4 D^2 / c (S_L / U)^2, a monopole's), each of its ports heard apart: `ports` ports `port_m` across,
// each `area_m2` open, `mix_mol_s` of its gas and air through them all, burning at `burning_m_s`; up to a constant
// (a share over another's, their mixtures alike)
struct Jet {
	double mix_mol_s = 0.0, port_m = 0.0, area_m2 = 0.0, burning_m_s = 0.0;
	int ports = 1;
};
double jet_power(const Jet &j);
// its roar's peak, Hz, of its flame's height (m)
double roar_hz(double flame_m);
// a struck-back flame's barrel's quarter wave, Hz, of its length (m) and its gas's temperature (K)
double barrel_hz(double length_m, double kelvin);

// (Stage 769) a burner's pop this frame: its burner (a source of the same scene), its thump's pressure at the listener
// (Pa) and, for a match's strike, its noise's length (s; 0: a pop)
struct Pop {
	std::string id;
	double pa = 0.0, noise_s = 0.0;
	Cause cause = Cause::Flame; // (Stage 1820) what its body pays it by
};

// (Stage 959) a vessel's gas let out at once (a stopper popped): its flow out of its mouth rising and falling over
// `seconds`, a monopole: one cycle of a sine, its peak `pa` at the listener, into its vessel's sound (its column rings)
struct Release {
	std::string id;
	double pa = 0.0, seconds = 0.0;
};

// (Stage 959) the gas a sealed vessel lets out as it opens: its own (m3, at p_pa) expanded adiabatically to the room's
// pressure, less what stays; how long a stopper takes to clear its grip, pushed by the gas's excess over the room's on
// its mouth; and the peak at the listener of a release of m3 over seconds (rho m3 / (2 r seconds^2))
double released_m3(double gas_m3, double p_pa, double room_pa);
double stopper_out_s(double stopper_kg, double over_pa, double mouth_m);
double release_pa(double m3, double seconds);
// (Stage 1011) a stopper pulled out by hand: the air its neck lets in as it clears, through the gap it opens at pull_m_s
// round the mouth's rim, driven by the pressure under it (over_pa below the room's, or above): m3 = pi r v sqrt(2 dP /
// rho0) t^2 gives the time it takes (s)
double pulled_s(double m3, double over_pa, double mouth_m);

// (Stage 725) the bubbles a second a stream plunging into a liquid takes down (Bin's correlation), of its flow (mL/s),
// its speed at the surface (m/s) and how far it fell (m); and a jet bubble's mean volume (m^3)
double jet_bubbles_per_s(double ml_s, double m_s, double fall_m);
double jet_bubble_m3();
// the root mean square pressure a stream's splash gives at the listener (Pa), of its flow (mL/s), its speed (m/s)
// and the liquid's density: its kinetic power's share, radiated over a half space
double splash_pa(double ml_s, double m_s, double rho);
// the quarter-wave resonance of an open column of air L over a liquid, its mouth of radius a (m): its pitch and Q
struct Column {
	double hz = 0.0, q = 0.0;
};
Column column(double length_m, double mouth_m);
// (Stage 733) the speed of sound in a liquid holding a share `void_share` of gas by volume at `pressure_pa` (Wood's
// equation, the gas isothermal), m/s; and the bubbly liquid's quarter wave over its depth (its floor rigid, its
// surface free), Hz
double wood_m_s(double void_share, double rho, double liquid_m_s, double pressure_pa);
double cloud_hz(double void_share, double depth_m, double rho, double pressure_pa);
// a subcooled steam bubble's radius where it collapses, of its departure radius and the bulk's subcooling (K)
double collapse_radius(double departure_m, double subcooled_k);
// the root mean square pressure at the listener of the steam's buoyant power: its bubbles a second of radius r rising
// `rise_m` through a liquid of density rho
double burble_pa(double per_s, double radius_m, double rise_m, double rho);

// (Stage 745) a blow on a vessel's glass this frame: its vessel (a source of the same scene), its impulse at the
// listener (Pa s), how long the contact lasts (s), and how much it strikes each of its modes (their swing where it
// lands). A mode rings from it as a mass on a spring struck: the same blow, the same swing whatever the mode's damping
struct Strike {
	std::string id;
	double pa_s = 0.0, contact_s = 5e-4;
	// (Stage 980) the vessel's own stop, heard straight (its acceleration noise): its peak at listener_m (Pa) and its time
	double knock_pa = 0.0, knock_s = 0.0;
	std::array<double, 6> weight{};
	// (Stage 1820) the blow's energy is the body's that moved: whose ("": its own), and by what. Its knock is its own stop's,
	// paid by itself whoever struck it: one that stood still had nothing to lose
	std::string by{};
	Cause cause = Cause::Motion;
};

// (Stage 1796, GAME_SPEC §13.22 "Pouring") a drop landing in a vessel's liquid since the last frame: the vessel, the drop's
// own radius (m) and speed as it lands (m/s), and how far into what is heard next it lands (s). One sound each
struct Drop {
	std::string id;
	double radius_m = 0.0, m_s = 0.0, in_s = 0.0;
};

// Every vessel that sounds, this frame (none: the bench is silent), and the blows on glass since the last
struct Scene {
	std::vector<Source> sources;
	std::vector<Strike> strikes;
	std::vector<Pop> pops; // (Stage 769)
	std::vector<Release> releases; // (Stage 959)
	std::vector<Drop> drops{}; // (Stage 1796)
	std::vector<Spent> spent{}; // (Stage 1820) where the sound is audited
};

// (Stage 948) the listener's two ears, m (as `Source::at`); off: each source panned by its `pan`
struct Ears {
	bool on = false;
	std::array<double, 3> left{}, right{};
};

// The sound's own state between frames: each vessel's rates gliding to the frame's, the rings and pulses still
// sounding, the volume's gain gliding to the player's; its random numbers seeded once (the same scenes, the same
// samples, however the host asks for them)
class Mixer {
public:
	explicit Mixer(uint64_t seed = 715);
	// the frame's scene: each vessel's rates move to it over glide_s (SM1: nothing changes at once); a vessel gone
	// glides to nothing, its rings ringing out
	void set_scene(const Scene &scene);
	// (Stage 948) where the ears are: each source heard by each at its distance and direction (they glide there)
	void set_ears(const Ears &ears);
	// the player's volume (0 to 1; the gain its square) and mute; the gain moves over gain_glide_s
	void set_volume(double volume, bool mute);
	// (Stage 1359) the clock's speed it is heard at (1: as the lab makes it; the scene's events_x as often as before)
	void set_speed(double speed);
	// `frames` stereo frames (left, right) at `rate` Hz, in [-1, 1]; exactly 0 where nothing sounds
	void render(float *lr, int frames, int rate);
	// nothing sounds and nothing will until a scene says so: every sample it writes is 0
	bool silent() const;
	// what it has made: bubbles rung and collapses (a test's counts)
	uint64_t rings_made() const { return rings_made_; }
	uint64_t collapses_made() const { return collapses_made_; }
	uint64_t drops_made() const { return drops_made_; } // (Stage 1796) drops that have landed
	// (Stage 1820, AU2) from now, each body's account of each cause is kept: the same samples, each cause's own share of
	// them beside (the filters are linear: their parts add up to what is heard). A test's: it costs each filter again
	void audit() { auditing_ = true; }
	bool auditing() const { return auditing_; }
	std::vector<Share> account() const;
	size_t voices() const { return rings_.size() + pulses_.size() + blows_.size() + bursts_.size(); }

private:
	struct Resonator { // a two-pole band-pass, its peak 0 dB (RBJ), what it rings added at `gain`
		double z1 = 0.0, z2 = 0.0, b0 = 0.0, a1 = 0.0, a2 = 0.0, gain = 0.0;
		void tune(double hz, double q, double gain_at, int rate);
		bool rung() const { return gain > 0.0 || ringing(); }
		bool ringing() const { return z1 != 0.0 || z2 != 0.0; }
		double run(double x); // what it adds to x
	};
	// (Stage 1820) one cause's share of a track's sound, audited: its sample's sums as the track's, its filters' states
	struct Part {
		std::string by;
		Cause cause = Cause::Landing;
		double sum = 0.0, pops = 0.0, squares = 0.0; // (Pa^2 since the last block)
		std::array<double, 6> struck{};
		std::array<std::array<double, 2>, 8> rung{}; // its column's, its cloud's, its wall's
	};
	struct Tally {
		double has = 0.0;
		Share share;
	};
	struct Track { // a vessel's slot: its voices add into it, its column rings it, it is panned
		std::string id;
		Source now, to; // what it sounds by, and the frame's
		double steam_due = 0.0, gas_due = 0.0, jet_due = 0.0; // time left to the next of each
		double grain_due = 1.0; // (Stage 956) its grains' (few a sample)
		bool gone = false, used = true;
		int voices = 0;
		double sum = 0.0, left = 0.0, right = 0.0; // a sample's sum; its pan's gains
		// (Stage 948) heard by two ears: its sound's last samples (a ring), each ear's gain, delay (samples) and shadow's
		// shelf as they are and as they glide to, and each ear's shadow filter's last in and out
		std::vector<float> line;
		size_t line_at = 0;
		std::array<double, 2> gain{}, delay{}, shade{ 1.0, 1.0 }, gain_to{}, delay_to{}, shade_to{ 1.0, 1.0 }, last_in{}, last_out{};
		bool placed = false;
		int quiet_for = 0; // samples since it last sounded
		double splash = 0.0, burble = 0.0; // its splash's and its boil's noise, low-passed
		Resonator column, cloud; // its open column's, and its bubbly liquid's
		std::array<Resonator, 6> modes; // its wall's
		std::array<double, 6> struck{}; // what blows give each mode this sample
		Resonator roar, roar_low, hiss, barrel; // (Stage 769) its flame's
		double flicker = 0.0; // its flicker's phase, turns
		std::vector<Part> parts; // (Stage 1820) audited alone
		double flame_in = 0.0, hiss_in = 0.0, pops = 0.0; // this sample's noise into its flame's bands, and its pops
	};
	struct Voice {
		double re = 0.0, im = 0.0; // a ring as a rotating phasor: its sample im
		double step_re = 0.0, step_im = 0.0; // a sample's turn and decay
		double chirp_re = 0.0, chirp_im = 0.0; // the turn's own turn every TUNE samples: its pitch rising linearly in time
		double swell_re = 1.0, swell_im = 0.0, swell_step_re = 1.0, swell_step_im = 0.0; // its swell's half turn
		size_t slot = 0; // its vessel's
		int until_tune = 0;
		int n = 0, attack = 1; // its samples made, and its swell's
		int part = -1; // (Stage 1820) audited, its cause's in its track
	};
	struct Knock { // (Stage 980) a vessel stopped: half a cosine's cycle over its stop (no mean), straight to the ears
		size_t slot = 0;
		double pa = 0.0, at = 0.0, length = 0.0;
		int part = -1;
	};
	struct Pulse { // a collapse: one cycle of a sine over its time (no mean: the liquid rests after it)
		double pa = 0.0;
		size_t slot = 0;
		double re = 1.0, im = 0.0, step_re = 1.0, step_im = 0.0; // its cycle as a turning phasor (no sine a sample)
		double at = 0.0, length = 0.0; // samples, fractional: each collapse its own (no comb of equal pulses)
		int part = -1;
	};
	struct Blow { // a strike: half a sine over its contact, into its vessel's modes
		double pa = 0.0, at = 0.0, length = 1.0;
		std::array<double, 6> weight{};
		size_t slot = 0;
		int part = -1;
	};
	struct Burst { // (Stage 769) a burner's pop: a thump at pop_hz and a crack of noise, or a match's strike
		double pa = 0.0, at = 0.0, noise_s = 0.0;
		size_t slot = 0;
		int part = -1;
	};
	struct Click { // a bubble's film bursting at the surface: noise, falling away over its time
		double pa = 0.0, fall = 0.0;
		size_t slot = 0;
		int left = 0;
		int part = -1;
	};
	int part_of(size_t slot, const std::string &by, Cause cause); // (Stage 1820) -1: not audited
	void hear_parts(Track &t) const; // a sample of each cause's share
	void settle(double seconds); // a block's shares charged to their bodies
	double uniform();
	double exponential();
	void spawn_ring(size_t slot, double radius, int rate, Cause cause, double excitation = 1.0, double cycles = 0.0);
	void start_ring(size_t slot, double r, const Ring &g, double swing, int rate, Cause cause); // a bubble of this very size and swing
	void spawn_collapse(size_t slot, double radius, int rate);
	void tune(Track &t, int rate) const;

	uint64_t state_;
	uint64_t sample_ = 0; // the samples made: the rates glide on its blocks, however the host asks
	std::vector<Track> tracks_;
	// (Stage 948) the ears, and the room's reverberation: Schroeder's four combs and two all-passes a channel, made for
	// the rate they were made at
	Ears ears_;
	std::array<std::vector<float>, 8> combs_;
	std::array<std::vector<float>, 4> passes_;
	std::array<size_t, 8> comb_at_{};
	std::array<size_t, 4> pass_at_{};
	std::array<double, 8> comb_g_{};
	int reverb_rate_ = 0;
	double reverb_peak_ = 0.0; // its loudest lately, falling as it should: none, its state set to exact zero
	std::vector<Voice> rings_;
	std::vector<Pulse> pulses_;
	std::vector<Knock> knocks_; // (Stage 980)
	std::vector<Burst> bursts_;
	std::vector<Pop> pops_due_;
	std::vector<Release> releases_due_; // (Stage 959)
	std::vector<Drop> drops_due_; // (Stage 1796) the scene's, and those of them on their way: samples till each lands
	struct Falling {
		size_t slot = 0;
		double radius_m = 0.0, m_s = 0.0, samples = 0.0;
	};
	std::vector<Falling> falling_;
	uint64_t drops_made_ = 0;
	double limit_ = 1.0; // (Stage 959) the limiter's gain
	std::vector<Blow> blows_;
	std::vector<Strike> strikes_due_; // (the scene's, set off as the next render starts)
	std::vector<Click> clicks_;
	double gain_ = 0.0, gain_to_ = 0.25;
	// (Stage 1359) the speed it is heard at: the lab's sound made on its own clock (render_lab) into a tape, read at the
	// speed (Catmull and Rom's cubic), what a faster reading would fold back held under its Nyquist first (Butterworth's
	// fourth order); and the speed's cue
	void render_lab(float *lr, int frames, int rate);
	double speed_to_ = 1.0, speed_mid_ = 0.0, speed_log_ = 0.0, events_scale_ = 1.0;
	std::vector<float> tape_;
	double tape_at_ = 0.0;
	std::array<double, 16> fold_{}; // (two sections, two channels: x1, x2, y1, y2)
	uint64_t cue_noise_ = 0x2545F4914F6CDD1DULL;
	std::array<double, 3> pink_{};
	double brown_ = 0.0, brown_lp_ = 0.0;
	std::array<double, 4> cue_bp_{}; // (x1, x2, y1, y2)
	uint64_t rings_made_ = 0, collapses_made_ = 0;
	bool auditing_ = false; // (Stage 1820)
	double audited_s_ = 0.0;
	std::vector<Spent> spent_due_;
	std::map<std::pair<std::string, int>, Tally> tallies_;
};

// AU1 (GAME_SPEC §18): the sound is bounded and a silent bench silent: every sample finite and in [-1, 1], and from
// `silent_from` (a frame index) on, every sample exactly 0; "" when it holds
std::string check_AU1(const float *lr, int frames, int silent_from);

// AU2 (GAME_SPEC §18, Stage 1820): every sound is charged to a body that lost the energy for it: in no account was more
// heard (its pressure over a sphere at the listener's distance, before the volume and the limiter) than the body had
// lost by that cause within ACCOUNT_S; "" when it holds
std::string check_AU2(const std::vector<Share> &account);

} // namespace lab::sound
