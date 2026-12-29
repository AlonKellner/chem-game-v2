// The fast frame (Stage 1747, the rendering guard's phase 1: a prototype for its cost): every pixel read straight
// through, no ray bent. GLSL ES 3.00, a fragment shader over the whole screen (WebGL 2, Godot's Compatibility
// renderer); the host prepends the #version line and the bands' count (#define K, 4 to 16, a multiple of 4).
//
// Its table (u_table, RGBA32F, one row a body, back to front; row 0 its head: bodies, 0, 0, 0):
//   texel 0       the rectangle that holds all of it as it lies (x, y, w, h), pixels
//   texel 1       its axis stood upright (x, pixels), its pixels per cm, its kind (0 a vessel seen through, 1 opaque), its layers
//   texel 2..9    its outline: how far from its axis it reaches in each of 32 bands of its height (pixels)
//   texel 10..13  its glass: absorbance per cm of its wall at each band, and (texel 13's w) its wall's thickness, cm
//   texel 14      how it is turned: its pivot (x, y, pixels), the turn's cosine and sine (1, 0: upright)
//   texel 15      the room's up in its own frame (x, y), its floor's height and its bottom stood upright (pixels)
//   texel 16      its top stood upright, its height (pixels)
//   texel 17..    its layers, each 1 + K/4 texels: (where it begins and ends along the room's up in its frame, pixels from
//                 its bottom; its haze; its glow), its liquid's absorbance per cm at each band (an opaque body: its first
//                 layer's bands are its own light)
// The wall behind (u_wall: K/4 texels across a pixel of the screen, its light at each band, a share of the room's)
// and the bands' weights (u_weight: K vec3s, what each band's light adds to the colour, linear sRGB).
precision highp float;
precision highp int;
uniform highp sampler2D u_table;
uniform highp sampler2D u_wall;
uniform vec3 u_weight[K];
uniform float u_exposure;
out vec4 colour;

const int OUTLINE = 2;
const int GLASS = 10;
const int TURN = 14;
const int UP = 15;
const int TALL = 16;
const int LAYERS = 17;
const int LAYER_TEXELS = 1 + K / 4;

vec4 at(int body, int texel) {
	return texelFetch(u_table, ivec2(texel, body + 1), 0);
}

float reach(int body, float band) {
	int b = int(clamp(band, 0.0, 31.0));
	vec4 four = at(body, OUTLINE + b / 4);
	int k = b - 4 * (b / 4);
	return k == 0 ? four.x : (k == 1 ? four.y : (k == 2 ? four.z : four.w));
}

float encode(float v) {
	v = clamp(v, 0.0, 1.0);
	return v <= 0.0031308 ? 12.92 * v : 1.055 * pow(v, 1.0 / 2.4) - 0.055;
}

void main() {
	ivec2 p = ivec2(gl_FragCoord.xy);
	vec2 q = gl_FragCoord.xy;
	vec4 light[K / 4];
	for (int j = 0; j < K / 4; j++) {
		light[j] = texelFetch(u_wall, ivec2(p.x * (K / 4) + j, p.y), 0);
	}
	int bodies = int(texelFetch(u_table, ivec2(0, 0), 0).x);
	for (int b = 0; b < 64; b++) {
		if (b >= bodies) {
			break;
		}
		vec4 rect = at(b, 0);
		if (q.x < rect.x || q.x >= rect.x + rect.z || q.y < rect.y || q.y >= rect.y + rect.w) {
			continue;
		}
		vec4 form = at(b, 1);
		vec4 turn = at(b, TURN);
		vec4 up = at(b, UP);
		vec4 tall = at(b, TALL);
		// the place as the body stands upright, turned back about its pivot
		vec2 back = vec2(turn.x + (q.x - turn.x) * turn.z + (q.y - turn.y) * turn.w, turn.y - (q.x - turn.x) * turn.w + (q.y - turn.y) * turn.z);
		if (back.y < tall.x || back.y >= tall.x + tall.y) {
			continue;
		}
		float height = up.w - back.y;
		float half_width = reach(b, height / tall.y * 32.0);
		float dx = back.x - form.x;
		if (abs(dx) >= half_width) {
			continue;
		}
		int layers = int(form.w);
		if (form.z > 0.5) {
			// opaque: its own light, over what is behind it
			for (int j = 0; j < K / 4; j++) {
				light[j] = at(b, LAYERS + 1 + j);
			}
			continue;
		}
		// the straight chord across it at this height, cm, and its wall crossed twice, aslant by as much
		float chord = 2.0 * sqrt(half_width * half_width - dx * dx) / form.y;
		float slant = half_width / max(sqrt(half_width * half_width - dx * dx), 0.1 * half_width);
		float wall_cm = 2.0 * at(b, GLASS + 3).w * slant;
		// its two surfaces turn back of what is behind (Schlick's, n = 1.5) as much as they pass less
		float cosine = 1.0 / slant;
		float turned_back = min(2.0 * (0.04 + 0.96 * pow(1.0 - cosine, 5.0)), 1.0);
		vec4 behind[K / 4];
		for (int j = 0; j < K / 4; j++) {
			behind[j] = light[j];
			vec4 glass = at(b, GLASS + j);
			light[j] = light[j] * exp(-glass * wall_cm);
		}
		if (height < up.z) {
			continue; // (its floor: glass all through, its wall's absorbance taken)
		}
		float level = up.x * dx + up.y * height;
		for (int l = 0; l < 8; l++) {
			if (l >= layers) {
				break;
			}
			vec4 head = at(b, LAYERS + l * LAYER_TEXELS);
			if (level < head.x || level >= head.y) {
				continue;
			}
			for (int j = 0; j < K / 4; j++) {
				vec4 a = at(b, LAYERS + l * LAYER_TEXELS + 1 + j);
				vec4 through = exp(-a * chord);
				// what its haze turns back of the room's light, one term; what glows adds its own
				light[j] = light[j] * through * (1.0 - head.z) + head.z * (1.0 - through) + head.w;
			}
			break;
		}
		for (int j = 0; j < K / 4; j++) {
			light[j] = mix(light[j], behind[j], turned_back);
		}
	}
	vec3 sum = vec3(0.0);
	for (int j = 0; j < K / 4; j++) {
		sum += light[j].x * u_weight[4 * j] + light[j].y * u_weight[4 * j + 1] + light[j].z * u_weight[4 * j + 2] + light[j].w * u_weight[4 * j + 3];
	}
	sum *= u_exposure;
	colour = vec4(encode(sum.x), encode(sum.y), encode(sum.z), 1.0);
}
