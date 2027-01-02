shader_type canvas_item;
render_mode unshaded;
// A smell's bands in a disc (Stage 1992, T-SMELL-7). Written by tools/smell_shader.py from tools/smell/viz/bands.glsl, the
// text the user reviewed: never edited by hand (ctest smell_shader). The host gives its numbers by CG_DRAW_SMELL (chem_api.h).

uniform float u_a[9];
uniform vec3 u_a_bg;
uniform vec3 u_a_fg;
uniform float u_soft;
uniform float u_after;
uniform float u_pleasant;
uniform float u_level;
uniform vec2 u_shift;
uniform float u_unit = 42.0; // the screen's own pixels a unit of the look: the disc's radius
const int u_sharp = 1;
const float u_peak = 0.4;
const float u_face = 0.45;

const vec3 FOUL = vec3(0.62, 0.32, 0.06);
const vec3 FAIR = vec3(0.60, 0.84, 1.00);
const vec3 NEUTRAL = vec3(0.62, 0.62, 0.60);
const vec3 INK = vec3(0.12, 0.10, 0.09);

const vec4 W1[10] = {
	vec4(0.158027992, -7.15800545, 4.71468029, 0.36061737),
	vec4(-14.0897019, -3.44293089, 1.76186019, 0.178011882),
	vec4(-1.90284688, 3.47512876, 3.0485448, 0.651675449),
	vec4(3.45807835, -14.0424427, 6.16215356, 0.178532422),
	vec4(-1.70232982, 4.90215733, 6.04227035, 0.497546612),
	vec4(-5.94613253, 1.78853701, 4.55398951, 0.41581688),
	vec4(7.92580998, 8.88168332, 3.40062863, 0.216897886),
	vec4(-4.97933518, 3.47096179, 1.73975874, 0.425379624),
	vec4(2.19352033, 7.28545323, 1.00940634, 0.339347851),
	vec4(-0.253825517, 3.27424972, 6.09422111, 0.786197415)
};
const vec4 W2[10] = {
	vec4(-4.42474829, -1.82516268, 2.17373497, 0.476961052),
	vec4(2.98380865, 4.11024077, 3.21112222, 0.449475056),
	vec4(-10.6203981, 4.78479055, 5.59963387, 0.195984886),
	vec4(-1.76885066, -3.18414478, 4.87301197, 0.626751619),
	vec4(-7.3004504, 3.84868663, 1.99897405, 0.27662389),
	vec4(-6.79756949, -7.53527338, 5.80702602, 0.224957251),
	vec4(4.16229041, -0.863715885, 2.95881407, 0.537037654),
	vec4(-1.40168671, -3.13399943, 4.35901536, 0.664960905),
	vec4(-3.79975279, 3.07863319, 0.673603385, 0.466816944),
	vec4(3.47649761, 8.35623978, 0.65686655, 0.252241183)
};
const vec4 W3[10] = {
	vec4(-5.59212702, 4.55398153, 0.00936247081, 0.61290816),
	vec4(-9.14737591, -0.965700138, 6.1164313, 0.480549535),
	vec4(-20.6830484, 9.6332014, 1.87491018, 0.193729067),
	vec4(-13.7096567, -8.3184008, 1.97283223, 0.275643529),
	vec4(-0.558139373, -7.28959955, 5.6027859, 0.604600504),
	vec4(12.1427324, -3.42318359, 3.67668719, 0.350363505),
	vec4(-2.89664601, 13.2713971, 2.96132596, 0.325401173),
	vec4(-4.83565975, -6.52953439, 4.85864275, 0.544012517),
	vec4(-6.79457804, -19.3349107, 0.190669589, 0.215682152),
	vec4(-2.00089431, 7.27438106, 4.4419927, 0.585879456)
};

float wave(vec4 w[10], vec2 p) {
	float s = 0.0;
	for (int i = 0; i < 10; i++) s += w[i].w * sin(w[i].x * p.x + w[i].y * p.y + w[i].z);
	return s;
}

float sg(float x) {
	return 1.0 / (1.0 + exp(-x));
}

float swing(float t, float point) {
	float sine = sin(TAU * t);
	float tri = 1.0 - 4.0 * abs(mod(t + 0.25, 1.0) - 0.5);
	float flat_ = 0.08 + 0.92 * clamp(3.0 * point, 0.0, 1.0);
	float block = sign(sine) * pow(abs(sine) + 1e-3, flat_) / pow(1.0 + 1e-3, flat_);
	float a = clamp(3.0 * point - 1.0, 0.0, 1.0);
	float power = 1.0 + 5.0 * clamp(3.0 * point - 2.0, 0.0, 1.0);
	float thorn = sign(tri) * pow(abs(tri) + 1e-6, power);
	return (1.0 - a) * block + a * thorn;
}

float thin(float cycles) {
	return u_sharp == 1 ? clamp((cycles - 0.25) / 0.25, 0.0, 1.0) : 0.0;
}

float glyph_raw(vec2 p, float k[9], out float gone) {
	float turn = 2.5 * PI * k[3] * exp(-dot(p, p) / 0.6);
	float c = cos(turn), s = sin(turn);
	vec2 r = vec2(p.x * c - p.y * s, p.x * s + p.y * c) + 0.3 * k[7] * vec2(wave(W1, p), wave(W2, p));
	float th = PI * k[2];
	float u = r.x * cos(th) + r.y * sin(th) + u_shift.x;
	float v = r.y * cos(th) - r.x * sin(th) + u_shift.y;
	float f = 0.5 * exp2(4.0 * k[0]);
	float g = 0.75 * exp2(4.0 * k[1]);
	float some = 1.0 - thin(g / u_unit);
	float wiggle = k[4] * some, breakup = k[6] * some;
	float phi = f * (u + 1.2 * wiggle / g * swing(g * v, k[5]));
	float field = cos(TAU * phi) + breakup * cos(TAU * g * v) + 0.8 * k[7] * wave(W3, p);
	gone = thin(f / u_unit);
	return field - (1.0 - 2.0 * k[8]) * (1.0 + 0.6 * breakup);
}

vec2 face(vec2 q, float p, float crisp) {
	float foul = max(-p, 0.0);
	float r = length(q);
	float head = sg(crisp * (1.0 - r));
	float rim = sg(crisp * (r - 0.90)) * head;
	float tall = 0.17 * (1.0 - 0.6 * foul);
	float eyes = 0.0;
	for (int i = 0; i < 2; i++) {
		float side = i == 0 ? -1.0 : 1.0;
		vec2 e = vec2((q.x - side * 0.36) / 0.12, (q.y - 0.28) / tall);
		eyes += sg(crisp * (1.0 - length(e)) * 0.12);
	}
	float x2 = q.x / 0.5;
	float bend = -0.40 + 0.10 * p - 0.26 * p * (1.0 - x2 * x2) + 0.06 * foul * sin(4.0 * PI * x2);
	float mouth = sg(crisp * (0.055 - abs(q.y - bend))) * sg(crisp * (0.5 - abs(q.x)));
	return vec2(head, max(max(rim, clamp(eyes, 0.0, 1.0)), mouth));
}

void fragment() {
	vec2 p = UV * 2.0 - 1.0;
	float k[9];
	for (int i = 0; i < 9; i++) { k[i] = u_a[i]; }
	float gone;
	float f = glyph_raw(p, k, gone);
	// (bands.glsl's main, its glyph)
	float slope = length(vec2(dFdx(f), dFdy(f))) + 1e-6;
	float m = sg(10.0 * f);
	if (u_sharp == 1) {
		float after = u_after * slope * u_unit / (PI * exp2(4.0 * k[0]));  // `procedural.edge`'s `after` over `plain`
		float wide = 1.5 * slope + u_soft + after;
		float e = clamp(0.5 + f / wide, 0.0, 1.0);
		m = mix(e * e * (3.0 - 2.0 * e), k[8], max(clamp((slope - 0.8) / 1.2, 0.0, 1.0), gone));  // too thin to draw: the pattern's mean
	}
	vec3 rgb = mix(u_a_bg, u_a_fg, m);
	// pleasantness: every colour shifted the same way at a pulse (`procedural.tinted`), the face at its top
	float pc = clamp(u_pleasant, -1.0, 1.0);
	vec3 end = pc > 0.0 ? FAIR : FOUL;
	rgb = clamp(rgb + (end - NEUTRAL) * (u_peak * sqrt(abs(pc)) * u_level), 0.0, 1.0);
	float some = clamp(abs(pc) / 0.15, 0.0, 1.0);
	float shown = u_level * u_level * some * some * (3.0 - 2.0 * some);
	if (u_face > 0.0 && shown > 0.0) {
		float crisp = u_sharp == 1 ? max(60.0, 2.0 * u_unit * u_face) : 60.0;
		vec2 hl = face(vec2(p.x, -p.y) / u_face, pc, crisp);
		rgb = mix(rgb, NEUTRAL * (1.0 - abs(pc)) + end * abs(pc), shown * hl.x);
		rgb = mix(rgb, INK, shown * hl.y);
	}
	COLOR = vec4(rgb, COLOR.a * clamp((1.0 - length(p)) * u_unit, 0.0, 1.0));
}
