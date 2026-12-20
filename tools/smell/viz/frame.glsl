// The picture a look is shown in, for the research's frames and for the page (one text for both).
//
// u_mode 0  the look alone over the whole frame (what an encoder is shown): the plane out to u_extent
// u_mode 1  the cursor's glyph: the look in a disc of radius 1, the pleasantness mark beside it, the gauge about it
// u_mode 2  a field, as the overlay draws: the parameters and the presence run from u_params and u_presence at the
//           left edge to u_params_b and u_presence_b at the right

uniform vec2 u_size;
uniform float u_phase;
uniform float u_presence;
uniform float u_params[8];
uniform float u_h;
uniform int u_mark;
uniform int u_gauge;
uniform int u_mode;
uniform vec3 u_bg;
uniform float u_extent;
uniform float u_params_b[8];
uniform float u_presence_b;

out vec4 frag;

void main() {
	float q[8];
	for (int i = 0; i < 8; i++) q[i] = u_params[i];
	vec2 uv = (gl_FragCoord.xy * 2.0 - u_size) / min(u_size.x, u_size.y);
	vec3 col = u_bg;
	if (u_mode == 0) {
		vec4 c = smell_look(uv * u_extent, u_phase, u_presence, q);
		col = mix(col, c.rgb, c.a);
	} else if (u_mode == 2) {
		float t = gl_FragCoord.x / u_size.x;
		for (int i = 0; i < 8; i++) q[i] = mix(u_params[i], u_params_b[i], t);
		vec4 c = smell_look(uv * u_extent, u_phase, mix(u_presence, u_presence_b, t), q);
		col = mix(col, c.rgb, c.a);
	} else {
		vec2 p = uv * 1.3;
		vec2 disc = u_mark == 0 ? vec2(0.0) : vec2(-1.15, 0.0);
		vec2 d = p - disc;
		vec4 c = smell_look(d, u_phase, u_presence, q);
		float window = fill(length(d) - 1.0, 0.015);
		col = mix(col, c.rgb, c.a * window);
		// the disc's own rim, faint, so an empty disc is still a place
		col = mix(col, vec3(0.5), 0.35 * stroke(length(d) - 1.0, 0.008, 0.008));
		if (u_gauge == 1) {
			float g = smell_gauge(d, u_presence);
			// dark on a pale ground, pale on a dark one
			vec3 ink = mix(vec3(0.96), vec3(0.10), step(0.5, dot(u_bg, vec3(0.3333))));
			col = mix(col, ink, g * 0.9);
		}
		if (u_mark != 0) {
			vec4 m = smell_mark((p - vec2(1.45, 0.0)) / 0.8, u_h, u_phase, u_mark);
			col = mix(col, m.rgb, m.a);
		}
	}
	frag = vec4(col, 1.0);
}
