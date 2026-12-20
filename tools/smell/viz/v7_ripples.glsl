// V7, ripples: rings spreading from a source in each cell. params[3] the rings' spacing (wide to close, octaves
// blended), params[4] their irregularity.
const int P = 5;

float rings(vec2 p, float phase, float rough, float freq, float salt) {
	float cell = 2.0;
	vec2 id = floor(p / cell + 0.5);
	float cover = 0.0;
	for (int j = -1; j <= 1; j++) {
		for (int i = -1; i <= 1; i++) {
			vec2 c = id + vec2(float(i), float(j));
			vec2 centre = (c + (hash22(c + salt) - 0.5) * 0.5) * cell;
			vec2 d = p - centre;
			float r = length(d) + rough * 0.45 * (fbm(d * 1.6 + c * 3.0 + salt) - 0.5);
			float fade = 1.0 - smoothstep(0.5, 1.7, r);
			float wave = 0.5 + 0.5 * sin(r * freq - phase * 2.0);
			cover = max(cover, fade * smoothstep(0.62, 0.9, wave));
		}
	}
	return cover;
}

vec4 smell_look(vec2 p, float phase, float presence, float params[8]) {
	vec3 col = smell_colour(params[0], params[1], params[2]);
	vec3 w = octave_weights(params[3]);
	float cover = 0.0;
	if (w.x > 0.0) cover += w.x * rings(p, phase, params[4], 9.0, 1.0);
	if (w.y > 0.0) cover += w.y * rings(p, phase, params[4], 18.0, 1.0);
	if (w.z > 0.0) cover += w.z * rings(p, phase, params[4], 36.0, 1.0);
	return vec4(col, clamp(cover, 0.0, 1.0) * presence);
}
