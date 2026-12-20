// V1, rising wavy lines: the comic strip's smell. params[3] the waves' amplitude, params[4] sine to zigzag.
const int P = 5;

vec4 smell_look(vec2 p, float phase, float presence, float params[8]) {
	vec3 col = smell_colour(params[0], params[1], params[2]);
	float amp = mix(0.03, 0.26, params[3]);
	float zig = params[4];
	float cell = 0.66; // three lines across the cursor's disc
	float k = floor(p.x / cell + 0.5);
	float cover = 0.0;
	for (int i = -1; i <= 1; i++) {
		float line = k + float(i);
		float shift = hash21(vec2(line, 7.0)) * TAU;
		float arg = p.y * 5.0 - phase * 2.0 + shift;
		float wave = mix(sin(arg), tri(arg), zig);
		float x = line * cell + amp * wave;
		// a line thins towards the ends of each rising stretch, as a wisp does
		float along = 0.75 + 0.25 * sin(p.y * 1.3 - phase * 0.5 + shift * 2.0);
		cover = max(cover, stroke(p.x - x, 0.045 * along, 0.02));
	}
	return vec4(col, cover * presence);
}
