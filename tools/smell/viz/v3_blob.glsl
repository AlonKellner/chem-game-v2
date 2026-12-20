// V3, a blob from round to spiky (bouba to kiki). params[3] its spikiness, params[4] how many lobes (3 to 11, two
// neighbouring counts blended). One blob a cell of the plane; it breathes with the phase.
const int P = 5;

float lobed(vec2 q, float lobes, float spike, float phase, float seed) {
	float ang = atan(q.y, q.x) + seed * TAU + 0.15 * sin(phase * 0.7 + seed * 9.0);
	float arg = ang * lobes;
	// round: a gentle sine; spiky: a sharpened triangle whose points reach out
	float soft = 0.5 + 0.5 * sin(arg);
	float sharp = pow(0.5 + 0.5 * tri(arg), 2.5);
	float r = 0.50 * (1.0 + 0.05 * sin(phase + seed * 5.0)) * (1.0 + mix(0.10 * soft, 0.85 * sharp - 0.15, spike));
	return length(q) - r;
}

vec4 smell_look(vec2 p, float phase, float presence, float params[8]) {
	vec3 col = smell_colour(params[0], params[1], params[2]);
	float cell = 2.0;
	vec2 id = floor(p / cell + 0.5);
	vec2 q = p - id * cell;
	float seed = hash21(id + 3.0);
	float count = mix(3.0, 11.0, params[4]);
	float lo = floor(count);
	float t = count - lo;
	float d = mix(lobed(q, lo, params[3], phase, seed), lobed(q, lo + 1.0, params[3], phase, seed), t);
	return vec4(col, fill(d, 0.025) * presence);
}
