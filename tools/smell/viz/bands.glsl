// The bands (Stage 658): `smell/procedural.py`'s formula as a fragment shader, held to it by a test. What the review
// page draws, and the first text of the game's own (the overlay's layer, the cursor's glyph).
// The noise's waves (W1, W2, W3) are written above this text by `smell/shader.py`, from the numbers the Python sums.

uniform vec2 u_res;       // the picture's pixels
uniform vec2 u_centre;    // the look's point at the picture's middle
uniform float u_unit;     // pixels a unit of the look (a glyph is 2 units across): the zoom
uniform int u_mode;       // 0: the glyph; 1: a field of one look (a swirl a cell); 2: a field of two plumes
uniform int u_sharp;      // 1: an edge a pixel wide at any zoom; 0: the research's soft edge
uniform float u_a[9];     // a look's nine knobs
uniform float u_b[9];     // the second plume's
uniform vec3 u_a_bg;
uniform vec3 u_a_fg;
uniform vec3 u_b_bg;
uniform vec3 u_b_fg;
uniform vec2 u_shift;     // how far the pattern has moved, across its bands and along them
uniform float u_pleasant; // -1 to 1
uniform float u_pleasant_b;
uniform float u_level;    // the tint's pulse, 0 to 1
uniform float u_peak;     // how much of the tint at a pulse's top
uniform float u_face;     // the flashing face's radius, in the look's units (0: none)
uniform float u_dir;      // a field's one direction
uniform float u_cell;     // a field's cell
uniform vec4 u_plume_a;   // mode 2: where (the look's units), how wide, how strong at its middle
uniform vec4 u_plume_b;
uniform float u_gain;     // mode 2: opacity a unit of strength
uniform float u_alpha;    // modes 0 and 1: the layer's opacity; mode 2: the most
uniform float u_soft;     // (Stage 659) an edge's softness set before the morph, in the field's units (wider where bands are stretched)
uniform float u_after;    // and laid on after it, as wide everywhere (the same units on an unbent band); the edge is never under the pixel
out vec4 colour;

const float PI = 3.14159265358979;
const float TAU = 6.28318530717959;
const vec3 FOUL = vec3(0.62, 0.32, 0.06);
const vec3 FAIR = vec3(0.60, 0.84, 1.00);
const vec3 NEUTRAL = vec3(0.62, 0.62, 0.60);
const vec3 INK = vec3(0.12, 0.10, 0.09);

float wave(vec4 w[10], vec2 p) {
	float s = 0.0;
	for (int i = 0; i < 10; i++) s += w[i].w * sin(w[i].x * p.x + w[i].y * p.y + w[i].z);
	return s;
}

float sg(float x) {
	return 1.0 / (1.0 + exp(-x));
}

// a line's swing over t cycles: blocks, waves, zigzag, thorns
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

// how far a wave of so many cycles a pixel is too thin to draw: `procedural.thin`
float thin(float cycles) {
	return u_sharp == 1 ? clamp((cycles - 0.25) / 0.25, 0.0, 1.0) : 0.0;
}

// the glyph's field less its level (0 at an edge), and how far its bands are too thin to draw: `procedural.bands_at`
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

// a field's: `procedural.bands_field` (scale and teeth between their doublings, one direction, a swirl a cell)
float field_raw(vec2 p, float k[9], out float gone) {
	vec2 mid = (floor(p / u_cell) + 0.5) * u_cell;
	vec2 d = p - mid;
	float t = max(1.0 - dot(d, d) / (0.25 * u_cell * u_cell), 0.0);
	float turn = 2.5 * PI * k[3] * t * t;
	float c = cos(turn), s = sin(turn);
	vec2 r = mid + vec2(d.x * c - d.y * s, d.x * s + d.y * c) + 0.3 * k[7] * vec2(wave(W1, p), wave(W2, p));
	float th = PI * u_dir;
	float u = r.x * cos(th) + r.y * sin(th) + u_shift.x;
	float v = r.y * cos(th) - r.x * sin(th) + u_shift.y;
	float es = 4.0 * k[0], et = 4.0 * k[1];
	float ks = clamp(floor(es), 0.0, 3.0), kt = clamp(floor(et), 0.0, 3.0);
	float ws = clamp(es - ks, 0.0, 1.0), wt = clamp(et - kt, 0.0, 1.0);
	float g0 = 0.75 * exp2(kt), g1 = 1.5 * exp2(kt);
	float some = 1.0 - ((1.0 - wt) * thin(g0 / u_unit) + wt * thin(g1 / u_unit));
	float wiggle = k[4] * some, breakup = k[6] * some;
	float swung = 1.2 * wiggle * ((1.0 - wt) * swing(g0 * v, k[5]) / g0 + wt * swing(g1 * v, k[5]) / g1);
	float across = (1.0 - wt) * cos(TAU * g0 * v) + wt * cos(TAU * g1 * v);
	float f0 = 0.5 * exp2(ks);
	float stripes = (1.0 - ws) * cos(TAU * f0 * (u + swung)) + ws * cos(TAU * 2.0 * f0 * (u + swung));
	float field = stripes + breakup * across + 0.8 * k[7] * wave(W3, p);
	gone = (1.0 - ws) * thin(f0 / u_unit) + ws * thin(2.0 * f0 / u_unit);
	return field - (1.0 - 2.0 * k[8]) * (1.0 + 0.6 * breakup);
}

// the face about the origin (its head's radius 1, y up): its head and its line. `procedural.face_at`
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

// two plumes at a point: the second's share of the character, and how strong the two are together
// (`mixture.py`: a part's character weighted by its strength to the power 1.5; together a 3-norm)
void plumes(vec2 p, out float share, out float strong, out float pleasant) {
	vec2 da = p - u_plume_a.xy, db = p - u_plume_b.xy;
	float ia = u_plume_a.w * exp(-dot(da, da) / (u_plume_a.z * u_plume_a.z));
	float ib = u_plume_b.w * exp(-dot(db, db) / (u_plume_b.z * u_plume_b.z));
	float wa = pow(ia, 1.5), wb = pow(ib, 1.5);
	share = wb / max(wa + wb, 1e-12);
	strong = min(pow(ia * ia * ia + ib * ib * ib, 1.0 / 3.0), 1.0);
	pleasant = (ia * u_pleasant + ib * u_pleasant_b) / max(ia + ib, 1e-12);
}

void main() {
	vec2 p = u_centre + vec2(gl_FragCoord.x - 0.5 * u_res.x, 0.5 * u_res.y - gl_FragCoord.y) / u_unit;
	float k[9];
	vec3 bg = u_a_bg, fg = u_a_fg;
	float pleasant = u_pleasant, alpha = u_alpha;
	for (int i = 0; i < 9; i++) k[i] = u_a[i];
	vec2 at = p;  // about the face's middle
	if (u_mode != 0) at = p - (floor(p / u_cell) + 0.5) * u_cell;
	if (u_mode == 2) {
		float share, strong, unused;
		plumes(p, share, strong, unused);
		for (int i = 0; i < 9; i++) k[i] = mix(u_a[i], u_b[i], share);
		bg = mix(u_a_bg, u_b_bg, share);
		fg = mix(u_a_fg, u_b_fg, share);
		alpha = min(u_gain * strong, u_alpha);
		plumes(p - at, share, strong, pleasant);  // a face is of the pleasantness about its own middle
	}
	float gone;
	float f = u_mode == 0 ? glyph_raw(p, k, gone) : field_raw(p, k, gone);
	float slope = length(vec2(dFdx(f), dFdy(f))) + 1e-6;
	float m = sg(10.0 * f);
	if (u_sharp == 1) {
		float after = u_after * slope * u_unit / (PI * exp2(4.0 * k[0]));  // `procedural.edge`'s `after` over `plain`
		float wide = 1.5 * slope + u_soft + after;
		float e = clamp(0.5 + f / wide, 0.0, 1.0);
		m = mix(e * e * (3.0 - 2.0 * e), k[8], max(clamp((slope - 0.8) / 1.2, 0.0, 1.0), gone));  // too thin to draw: the pattern's mean
	}
	vec3 rgb = mix(bg, fg, m);
	// pleasantness: every colour shifted the same way at a pulse (`procedural.tinted`), the face at its top
	float pc = clamp(pleasant, -1.0, 1.0);
	vec3 end = pc > 0.0 ? FAIR : FOUL;
	rgb = clamp(rgb + (end - NEUTRAL) * (u_peak * sqrt(abs(pc)) * u_level), 0.0, 1.0);
	float some = clamp(abs(pc) / 0.15, 0.0, 1.0);
	float shown = u_level * u_level * some * some * (3.0 - 2.0 * some);
	if (u_face > 0.0 && shown > 0.0) {
		float crisp = u_sharp == 1 ? max(60.0, 2.0 * u_unit * u_face) : 60.0;
		vec2 hl = face(vec2(at.x, -at.y) / u_face, pc, crisp);
		rgb = mix(rgb, NEUTRAL * (1.0 - abs(pc)) + end * abs(pc), shown * hl.x);
		rgb = mix(rgb, INK, shown * hl.y);
	}
	colour = vec4(rgb, alpha);
}
