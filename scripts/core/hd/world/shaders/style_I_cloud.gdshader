shader_type spatial;
// Clay cloud: rolled balls and snails pressed together, on a flat rectangle with a shadow behind it (alpha).
// UV 0..1, COLOR: r = random, g = strength, b = far away. Rectangle is 1.3 times the size of the cloud.
render_mode unshaded, shadows_disabled, depth_draw_never;
#include "style_kit.gdshaderinc"
#include "style_I_clay.gdshaderinc"
uniform vec4 light_colour : source_color = vec4(1.0, 0.98, 0.94, 1.0);
uniform vec4 shade : source_color = vec4(0.60, 0.70, 0.86, 1.0);
uniform vec4 far : source_color = vec4(0.45, 0.72, 0.94, 1.0);
varying vec4 info;
varying vec2 size;

void vertex() { info = COLOR; size = abs(VERTEX.xy) * 2.0; }

// height in pixels (below 0: outside)
float body(vec2 p, vec2 half_size) {
	float best = -9.0;
	for (int i = 0; i < 6; i++) {
		float r1 = rnd1(float(i) + info.r * 31.0), r2 = rnd1(float(i) * 3.0 + info.r * 17.0);
		float f = (float(i) + 0.5) / 6.0 * 2.0 - 1.0;
		float hump = sqrt(1.0 - f * f);
		float r = half_size.y * (0.40 + 0.40 * hump) * (0.85 + 0.3 * r1);
		vec2 c = vec2(f * (half_size.x - half_size.y * 0.55), -half_size.y + r + half_size.y * 0.42 * hump * r2);
		vec2 d = (p - c) / r;
		float l = length(d * vec2(0.95, 1.0));
		float h = l < 1.0 ? sqrt(1.0 - l * l) * r * 0.55 + 0.01 : (1.0 - l) * r;
		if (l < 1.0) {  // rolled up like a snail
			float turn = atan(d.y, d.x) / 6.2832 * (r2 > 0.5 ? 1.0 : -1.0);
			float q = fract(l * 2.3 + turn + r1) - 0.5;
			h -= 1.4 * smoothstep(0.14, 0.0, abs(q)) * smoothstep(1.0, 0.75, l) * smoothstep(0.05, 0.25, l);
		}
		best = max(best, h);
	}
	return best;
}

void fragment() {
	vec2 half_size = size / 2.6;
	vec2 p = (UV - 0.5) * size * vec2(1.0, -1.0);
	float h = body(p, half_size);
	float e = 0.3;
	vec2 g = vec2(body(p + vec2(e, 0.0), half_size), body(p + vec2(0.0, e), half_size)) - h;
	vec2 m = p + info.r * 90.0;
	float k = clay(m, 0.0);
	g += (vec2(clay(m + vec2(e, 0.0), 0.0), clay(m + vec2(0.0, e), 0.0)) - k) * 0.8;
	vec3 n = normalize(vec3(-g / e, 1.0));
	vec3 l = normalize(vec3(-0.45, 0.62, 0.62));
	float d = smoothstep(-0.45, 1.0, dot(n, l));
	vec3 c = mix(shade.rgb, light_colour.rgb, d);
	c += pow(clamp(dot(n, normalize(l + vec3(0.0, 0.0, 1.0))), 0.0, 1.0), 24.0) * 0.10;
	c = mix(c, far.rgb, info.b * 1.5);
	float on = smoothstep(0.0, fwidth(h) + 0.02, h);
	float drop = smoothstep(-3.5, 1.0, body(p + vec2(-2.2, 3.0), half_size)) * 0.42 * info.g;  // on the sky behind
	ALBEDO = mix(vec3(0.03, 0.10, 0.28), c, on);
	ALPHA = mix(drop, 1.0, on);
}
