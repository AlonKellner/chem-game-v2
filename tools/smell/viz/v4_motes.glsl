// V4, drifting motes. params[3] a mote from round to shard, params[4] its size (large to small, octaves blended).
const int P = 5;

float motes(vec2 p, float phase, float shard, float salt) {
	vec2 q = p + vec2(0.0, -phase * 0.4);
	vec2 id = floor(q);
	float cover = 0.0;
	for (int j = -1; j <= 1; j++) {
		for (int i = -1; i <= 1; i++) {
			vec2 cell = id + vec2(float(i), float(j));
			vec2 h = hash22(cell + salt);
			vec2 centre = cell + 0.2 + 0.6 * h + 0.08 * vec2(sin(phase * 0.9 + h.x * TAU), cos(phase * 0.7 + h.y * TAU));
			vec2 d = (q - centre) * rot(h.x * TAU + phase * 0.3 * (h.y - 0.5));
			// round: a disc; shard: a thin diamond
			d = vec2(d.x * mix(1.0, 2.6, shard), d.y * mix(1.0, 0.75, shard));
			float e = mix(2.0, 1.0, shard);
			float r = pow(pow(abs(d.x), e) + pow(abs(d.y), e), 1.0 / e);
			cover = max(cover, fill(r - 0.22 * (0.7 + 0.6 * h.y), 0.03));
		}
	}
	return cover;
}

vec4 smell_look(vec2 p, float phase, float presence, float params[8]) {
	vec3 col = smell_colour(params[0], params[1], params[2]);
	vec3 w = octave_weights(params[4]);
	float cover = 0.0;
	if (w.x > 0.0) cover += w.x * motes(p * 1.5, phase, params[3], 1.0);
	if (w.y > 0.0) cover += w.y * motes(p * 3.0, phase, params[3], 2.0);
	if (w.z > 0.0) cover += w.z * motes(p * 6.0, phase, params[3], 3.0);
	return vec4(col, clamp(cover, 0.0, 1.0) * presence);
}
