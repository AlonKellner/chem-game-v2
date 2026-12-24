extends GutTest

# (Stage 1240, GAME_SPEC §13.24 Text in runs; §18 TX1) The 1 px gate: the screen lays text out by the bundled font's
# advances, measured natively (cg_text_width); the host draws it with the same files, kerning off. Each sample line, in
# each face and size the screen draws, is as wide natively as Godot's get_string_size says, within a pixel.

const SIZES := [11, 12, 13, 14, 15, 16, 18, 20, 21, 22, 24, 28, 36]
# the game's own kinds of text: words, numbers and units, formulas with subscripts and charges, Greek and signs, and
# the pairs a kerning or a ligature would move (Open Sans has no arrows nor ⁻: those are another font's, not held here)
const SAMPLES := [
	"Pour the hydrochloric acid onto the chalk.",
	"calcium carbonate CaCO₃, water H₂O, NH₄⁺, Cu²⁺",
	"Temperature 25.0 °C, pH 7.00 ± 0.05; 0.100 mol/L",
	"ΔH° = −178 kJ/mol · 4.18 J/(g·K) × 2 µL",
	"AVATAR Toffee WAVE To Ty Yo LT office fifty affluent",
	"the quick brown fox jumps over the lazy dog 0123456789",
	"Größe, café, naïve; αβγ λ ρ ω Ω Σ",
	"{name}",
]

var _lab: ChemLab

func before_each() -> void:
	_lab = autofree(ChemLab.new())

func test_the_native_widths_are_the_hosts_within_a_pixel() -> void:
	var worst := 0.0
	for face in [0, 1]:
		for size in SIZES:
			for s in SAMPLES:
				var native := _lab.text_width(s, size, face)
				var drawn := _lab.drawn_width(s, size, face)
				worst = maxf(worst, absf(native - drawn))
				assert_almost_eq(native, drawn, 1.0, "face %d, %d px: \"%s\"" % [face, size, s])
	gut.p("the widest difference: %.3f px" % worst)

func test_the_faces_are_the_bundled_files() -> void:
	# the bold face is its own file (a fallback would draw both alike), wider than the regular
	for size in [12, 18, 28]:
		assert_gt(_lab.drawn_width("calcium carbonate", size, 1), _lab.drawn_width("calcium carbonate", size, 0))
		assert_gt(_lab.text_width("calcium carbonate", size, 1), _lab.text_width("calcium carbonate", size, 0))

func test_kerning_is_off() -> void:
	# a pair's width is its two characters' (a kerned pair, "AV" or "To", would be narrower)
	for size in [16, 24, 48]:
		for pair in ["AV", "To", "Ty", "LT"]:
			var whole := _lab.drawn_width(pair.repeat(8), size, 0)
			var apart := 8.0 * (_lab.text_width(pair[0], size, 0) + _lab.text_width(pair[1], size, 0))
			assert_almost_eq(whole, apart, 1.0, "%s at %d px" % [pair, size])
