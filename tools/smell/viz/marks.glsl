// The pleasantness marks (docs/roadmap/SMELL.md §5): one input, h in [-1, 1], read at a glance.
//
//   vec4 smell_mark(vec2 p, float h, float phase)      p in [-1, 1]^2; an sRGB colour and its coverage
//
// MARK chooses one: 1 a face, 2 a nose, 3 a face whose nose wrinkles; 0 none (the floor: h is then folded into the
// look's lightness by the mapping). Drawn in ink on a pale ground with a dark rim, so it reads over any picture and
// by shape alone: no hue carries h.

const vec3 MARK_GROUND = vec3(0.98, 0.95, 0.86);
const vec3 MARK_INK = vec3(0.13, 0.11, 0.10);

float seg(vec2 p, vec2 a, vec2 b) {
	vec2 pa = p - a;
	vec2 ba = b - a;
	return length(pa - ba * clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0));
}

// the distance to the curve y = f(x) over |x| < w, f a parabola through (-w, ends), (0, ends - sag), (w, ends)
float curve(vec2 p, float w, float ends, float sag, float wobble) {
	float x = clamp(p.x, -w, w);
	float u = x / w;
	float y = ends - sag * (1.0 - u * u) + wobble * sin(x * 16.0);
	float slope = 2.0 * sag * u / w + wobble * 16.0 * cos(x * 16.0);
	return length(vec2(p.x - x, (p.y - y) / sqrt(1.0 + slope * slope)));
}

// an eye: a dot when neutral, an arch (closed in delight) as h rises, a slanted squint as it falls
float eye(vec2 p, float side, float h) {
	float glad = smoothstep(0.35, 0.85, h);
	float sour = smoothstep(-0.3, -0.85, h);
	float dot_d = length(p) - 0.085;
	float arch = curve(vec2(p.x, -p.y), 0.13, -0.05, -0.11, 0.0) - 0.035;
	float squint = seg(p, vec2(-0.13 * side, 0.07), vec2(0.11 * side, -0.05)) - 0.04;
	return mix(mix(dot_d, arch, glad), squint, sour);
}

float brow(vec2 p, float side, float h) {
	float sour = smoothstep(-0.25, -0.9, h);
	// lowered and drawn together as h falls
	vec2 a = vec2(-0.15 * side, 0.20 - 0.10 * sour);
	vec2 b = vec2(0.14 * side, 0.20 + 0.06 * sour);
	return mix(1.0, seg(p, a, b) - 0.03, sour);
}

// wrinkles across a nose's bridge: three short curves, appearing as h falls
float wrinkles(vec2 p, float h, float width, float gap) {
	float sour = smoothstep(-0.15, -0.8, h);
	float d = 1.0;
	for (int i = 0; i < 3; i++) {
		float y = gap * float(i - 1);
		d = min(d, curve(vec2(p.x, p.y - y), width * (1.0 - 0.15 * float(i)), 0.0, 0.25 * width, 0.0) - 0.022);
	}
	return mix(1.0, d, sour);
}

vec4 face(vec2 p, float h, float phase, bool nose) {
	float head = length(p) - 0.9;
	float ink = 1.0;
	float sour = smoothstep(-0.2, -0.9, h);
	float glad = smoothstep(0.2, 0.9, h);
	ink = min(ink, eye(p - vec2(-0.32, 0.24), -1.0, h));
	ink = min(ink, eye(p - vec2(0.32, 0.24), 1.0, h));
	ink = min(ink, brow(p - vec2(-0.32, 0.30), -1.0, h));
	ink = min(ink, brow(p - vec2(0.32, 0.30), 1.0, h));
	// the mouth: its corners rise with h; in disgust it wavers and its upper lip lifts; in delight it opens
	float w = 0.42 - 0.08 * sour;
	float ends = -0.36 + 0.17 * h + (nose ? 0.05 * sour : 0.0);
	float sag = 0.30 * h;
	float mouth = curve(p, w, ends, sag, 0.035 * sour) - 0.04;
	if (glad > 0.0 && abs(p.x) < w) {
		float u = p.x / w;
		float lower = ends - sag * (1.0 - u * u);
		float open = max(lower - p.y, p.y - ends);
		mouth = min(mouth, mix(1.0, open, glad));
	}
	ink = min(ink, mouth);
	if (nose) {
		vec2 q = p - vec2(0.0, -0.02 + 0.06 * sour);
		float n = curve(q, 0.11 + 0.03 * glad, -0.05, 0.07, 0.0) - 0.028;
		ink = min(ink, n);
		ink = min(ink, wrinkles(q - vec2(0.0, 0.13), h, 0.085, 0.075));
	}
	float rim = abs(head) - 0.045;
	vec3 col = mix(MARK_GROUND, MARK_INK, fill(min(ink, rim), 0.02));
	return vec4(col, fill(head - 0.045, 0.02));
}

vec4 nose_mark(vec2 p, float h, float phase) {
	float sour = smoothstep(-0.15, -0.9, h);
	float glad = smoothstep(0.15, 0.9, h);
	float ground = length(p) - 0.9;
	// the nose turns away and scrunches up as h falls, and widens as it rises
	vec2 q = (p - vec2(0.10 * sour, 0.08 * sour)) * rot(-0.22 * sour);
	q.y /= 1.0 - 0.18 * sour;
	float flare = 1.0 + 0.22 * glad + 0.10 * sin(phase * 2.0) * glad;
	float ink = 1.0;
	// the bridge, the tip and the two wings
	ink = min(ink, seg(q, vec2(-0.13, 0.62), vec2(-0.20, -0.10)) - 0.03);
	ink = min(ink, seg(q, vec2(0.13, 0.62), vec2(0.20, -0.10)) - 0.03);
	ink = min(ink, curve(q - vec2(0.0, -0.30), 0.24, 0.0, 0.17, 0.0) - 0.03);
	ink = min(ink, abs(length((q - vec2(-0.36 * flare, -0.26)) / vec2(flare, 1.0)) - 0.17) - 0.03 + step(0.0, q.x + 0.30 * flare) * 1.0);
	ink = min(ink, abs(length((q - vec2(0.36 * flare, -0.26)) / vec2(flare, 1.0)) - 0.17) - 0.03 + step(0.0, -q.x + 0.30 * flare) * 1.0);
	// the nostrils
	ink = min(ink, length((q - vec2(-0.19 * flare, -0.40)) / vec2(1.3 * flare, 0.8)) - 0.06);
	ink = min(ink, length((q - vec2(0.19 * flare, -0.40)) / vec2(1.3 * flare, 0.8)) - 0.06);
	ink = min(ink, wrinkles(q - vec2(0.0, 0.30), h, 0.20, 0.14));
	// a breath drawn in, as h rises: two short rising curves under the nostrils
	if (glad > 0.0) {
		float lift = fract(phase * 0.25) * 0.10;
		float a = seg(q, vec2(-0.22, -0.66 + lift), vec2(-0.20, -0.56 + lift)) - 0.022;
		float b = seg(q, vec2(0.22, -0.66 + lift), vec2(0.20, -0.56 + lift)) - 0.022;
		ink = min(ink, mix(1.0, min(a, b), glad));
	}
	float rim = abs(ground) - 0.045;
	vec3 col = mix(MARK_GROUND, MARK_INK, fill(min(ink, rim), 0.02));
	return vec4(col, fill(ground - 0.045, 0.02));
}

vec4 smell_mark(vec2 p, float h, float phase, int mark) {
	h = clamp(h, -1.0, 1.0);
	if (mark == 1) return face(p, h, phase, false);
	if (mark == 2) return nose_mark(p, h, phase);
	if (mark == 3) return face(p, h, phase, true);
	return vec4(0.0);
}

// D1, a gauge beside the opacity: a ring about the disc, drawn from the top clockwise to presence of a full turn.
// Coverage only; p in the disc's units.
float smell_gauge(vec2 p, float presence) {
	float ring = abs(length(p) - 1.10) - 0.035;
	float turn = fract(atan(-p.x, -p.y) / TAU + 0.5);
	float on = step(turn, clamp(presence, 0.0, 1.0));
	return fill(ring, 0.012) * mix(0.22, 1.0, on);
}
