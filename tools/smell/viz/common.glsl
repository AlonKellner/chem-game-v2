// What every smell look shares (docs/roadmap/SMELL.md §3, §5). GLSL ES 3.00's subset: no textures, bounded loops,
// no implicit conversions; the same text is compiled offline (desktop GL) and on a page (WebGL 2).
//
// The contract, one function a look:
//
//   vec4 smell_look(vec2 p, float phase, float presence, float params[8])
//
// p         the plane, in units of the cursor's disc radius; the look is a stationary texture over all of it
// phase     its animation's clock, integrated by the caller (never a speed times the time: a change of tempo never jumps)
// presence  the smell's intensity in [0, 1]: the look's opacity, and nothing else
// params    the learned parameters in [0, 1], the first three a colour; a look reads its first P and ignores the rest
// returns   an sRGB colour and its coverage (straight alpha)
//
// A parameter that sets a spatial frequency blends octaves (octave_weights), never scales the coordinate, so a
// parameter that varies over the screen never shears the picture.

const float PI = 3.14159265358979;
const float TAU = 6.28318530717959;

float hash21(vec2 p) {
	vec3 q = fract(vec3(p.xyx) * 0.1031);
	q += dot(q, q.yzx + 33.33);
	return fract((q.x + q.y) * q.z);
}

vec2 hash22(vec2 p) {
	vec3 q = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));
	q += dot(q, q.yzx + 33.33);
	return fract((q.xx + q.yz) * q.zy);
}

float vnoise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	vec2 u = f * f * (3.0 - 2.0 * f);
	float a = hash21(i);
	float b = hash21(i + vec2(1.0, 0.0));
	float c = hash21(i + vec2(0.0, 1.0));
	float d = hash21(i + vec2(1.0, 1.0));
	return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbm(vec2 p) {
	float amp = 0.5;
	float sum = 0.0;
	for (int i = 0; i < 4; i++) {
		sum += amp * vnoise(p);
		p = p * 2.02 + vec2(17.1, 3.7);
		amp *= 0.5;
	}
	return sum / 0.9375;
}

// a triangle wave of period TAU in [-1, 1], sine's zigzag
float tri(float x) {
	return 1.0 - 4.0 * abs(fract(x / TAU + 0.25) - 0.5);
}

// The weights of three octaves (the scale 1, 2 and 4) for a parameter t in [0, 1]: at 0 the coarsest alone, at 1
// the finest alone, between them two neighbours blended.
vec3 octave_weights(float t) {
	float x = clamp(t, 0.0, 1.0) * 2.0;
	return vec3(clamp(1.0 - x, 0.0, 1.0), 1.0 - abs(x - 1.0), clamp(x - 1.0, 0.0, 1.0));
}

vec3 oklab_to_linear(vec3 c) {
	float l = c.x + 0.3963377774 * c.y + 0.2158037573 * c.z;
	float m = c.x - 0.1055613458 * c.y - 0.0638541728 * c.z;
	float s = c.x - 0.0894841775 * c.y - 1.2914855480 * c.z;
	l = l * l * l;
	m = m * m * m;
	s = s * s * s;
	return vec3(
		4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s,
		-1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s,
		-0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s);
}

vec3 linear_to_srgb(vec3 c) {
	c = clamp(c, 0.0, 1.0);
	vec3 lo = c * 12.92;
	vec3 hi = 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055;
	return mix(lo, hi, step(vec3(0.0031308), c));
}

bool in_gamut(vec3 c) {
	return all(greaterThanEqual(c, vec3(-0.0005))) && all(lessThanEqual(c, vec3(1.0005)));
}

// An OKLab colour as sRGB, its chroma drawn in until the screen can show it (its lightness and hue kept).
vec3 oklab_to_srgb(vec3 lab) {
	float lo = 0.0;
	float hi = 1.0;
	if (!in_gamut(oklab_to_linear(lab))) {
		for (int i = 0; i < 8; i++) {
			float mid = 0.5 * (lo + hi);
			if (in_gamut(oklab_to_linear(vec3(lab.x, lab.yz * mid)))) {
				lo = mid;
			} else {
				hi = mid;
			}
		}
		lab.yz *= lo;
	}
	return linear_to_srgb(oklab_to_linear(lab));
}

// The three colour parameters as an OKLab colour the screen can show: lightness 0.30 to 0.95; green to red and blue
// to yellow as a share of the chroma the screen shows at that lightness and hue, so the parameters' square is the
// gamut's own and no stretch of an axis is flat (Stage 598: as clipped, a quarter of each axis changed nothing).
vec3 colour_lab(float c0, float c1, float c2) {
	float lightness = mix(0.30, 0.95, c0);
	vec2 d = vec2(c1, c2) * 2.0 - 1.0;
	float share = max(abs(d.x), abs(d.y));
	if (share < 1e-4) {
		return vec3(lightness, 0.0, 0.0);
	}
	vec2 dir = normalize(d);
	float lo = 0.0;
	float hi = 0.4;
	for (int i = 0; i < 9; i++) {
		float mid = 0.5 * (lo + hi);
		if (in_gamut(oklab_to_linear(vec3(lightness, dir * mid)))) {
			lo = mid;
		} else {
			hi = mid;
		}
	}
	return vec3(lightness, dir * lo * share);
}

vec3 smell_colour(float c0, float c1, float c2) {
	return oklab_to_srgb(colour_lab(c0, c1, c2));
}

// a soft edge: 1 inside a signed distance d < 0, 0 outside, over a width w
float fill(float d, float w) {
	return 1.0 - smoothstep(-w, w, d);
}

// a line of half-width hw about a signed distance d
float stroke(float d, float hw, float w) {
	return 1.0 - smoothstep(hw - w, hw + w, abs(d));
}

mat2 rot(float a) {
	float c = cos(a);
	float s = sin(a);
	return mat2(c, -s, s, c);
}
