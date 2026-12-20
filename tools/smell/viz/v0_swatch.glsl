// V0, a flat swatch: what colour alone buys. The floor every other look is measured against.
const int P = 3;

vec4 smell_look(vec2 p, float phase, float presence, float params[8]) {
	return vec4(smell_colour(params[0], params[1], params[2]), presence);
}
