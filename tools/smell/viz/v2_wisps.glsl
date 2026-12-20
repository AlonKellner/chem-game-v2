// V2, wisps: a plume of warped noise. params[3] its turbulence, params[4] its grain (coarse to fine, octaves blended).
const int P = 5;

float wisp(vec2 p, float phase, float turb) {
	vec2 drift = vec2(0.0, -phase * 0.35);
	vec2 warp = vec2(fbm(p * 1.3 + drift + vec2(3.1, 0.0)), fbm(p * 1.3 + drift + vec2(0.0, 5.7))) - 0.5;
	return fbm(p + drift + warp * mix(0.2, 3.2, turb));
}

vec4 smell_look(vec2 p, float phase, float presence, float params[8]) {
	vec3 col = smell_colour(params[0], params[1], params[2]);
	vec3 w = octave_weights(params[4]);
	float n = 0.0;
	if (w.x > 0.0) n += w.x * wisp(p * 1.1, phase, params[3]);
	if (w.y > 0.0) n += w.y * wisp(p * 2.2 + vec2(9.0, 2.0), phase, params[3]);
	if (w.z > 0.0) n += w.z * wisp(p * 4.4 + vec2(4.0, 11.0), phase, params[3]);
	float cover = smoothstep(0.42, 0.68, n);
	return vec4(col, cover * presence);
}
