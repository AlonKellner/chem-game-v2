// V5, a flow of two colours. params[0..2] colour A, params[3..5] colour B, params[6] the bands' scale (wide to
// narrow, octaves blended), params[7] their edges (soft to hard).
const int P = 8;

float bands(vec2 p, float phase) {
	vec2 warp = vec2(fbm(p * 0.9 + vec2(0.0, phase * 0.15)), fbm(p * 0.9 + vec2(5.2, -phase * 0.12))) - 0.5;
	return sin((p.x + p.y * 0.6) * 3.0 + warp.x * 6.0 + warp.y * 3.0 + phase * 0.6);
}

vec4 smell_look(vec2 p, float phase, float presence, float params[8]) {
	vec3 a = colour_lab(params[0], params[1], params[2]);
	vec3 b = colour_lab(params[3], params[4], params[5]);
	vec3 w = octave_weights(params[6]);
	float s = 0.0;
	if (w.x > 0.0) s += w.x * bands(p * 0.8, phase);
	if (w.y > 0.0) s += w.y * bands(p * 1.6 + vec2(3.0, 1.0), phase);
	if (w.z > 0.0) s += w.z * bands(p * 3.2 + vec2(7.0, 5.0), phase);
	float soft = mix(0.9, 0.04, params[7]);
	float t = smoothstep(-soft, soft, s);
	// mixed in OKLab, so the middle of two colours is a colour between them, not a grey
	return vec4(oklab_to_srgb(mix(a, b, t)), presence);
}
