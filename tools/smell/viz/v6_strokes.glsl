// V6, brush strokes along a field of directions. params[3] the strokes from curved to zigzag, params[4] a stroke's
// length (short to long). A bounded line integral of fine noise along the field.
const int P = 5;

vec2 field(vec2 p, float zig, float phase) {
	float n = fbm(p * 0.55 + vec2(0.0, phase * 0.05));
	float smooth_angle = n * TAU * 1.5;
	// zigzag: the direction snaps between two headings in stripes across the flow
	float stripe = tri((p.x * 0.8 + p.y * 1.7) * 3.0 + n * 4.0);
	float sharp_angle = 0.5 * PI + 0.9 * sign(stripe) * smoothstep(0.0, 0.15, abs(stripe));
	float a = mix(smooth_angle, sharp_angle, zig);
	return vec2(cos(a), sin(a));
}

vec4 smell_look(vec2 p, float phase, float presence, float params[8]) {
	vec3 col = smell_colour(params[0], params[1], params[2]);
	float reach = mix(0.03, 0.16, params[4]);
	float sum = 0.0;
	float weight = 0.0;
	vec2 fwd = p;
	vec2 back = p;
	for (int i = 0; i < 8; i++) {
		float k = 1.0 - float(i) / 8.0;
		sum += k * (vnoise(fwd * 9.0 + vec2(phase * 0.6, 0.0)) + vnoise(back * 9.0 + vec2(phase * 0.6, 0.0)));
		weight += 2.0 * k;
		fwd += field(fwd, params[3], phase) * reach;
		back -= field(back, params[3], phase) * reach;
	}
	float n = sum / weight;
	// the longer the integral, the nearer the noise's mean: the threshold follows so the cover stays alike
	float spread = mix(0.16, 0.07, params[4]);
	float cover = smoothstep(0.5 + 0.1 * spread, 0.5 + spread, n);
	return vec4(col, cover * presence);
}
