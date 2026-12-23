shader_type spatial;
// Miniature: a piece of cotton wool. UV 0..1, COLOR: r = random, g = strength, b = far away.
render_mode unshaded, shadows_disabled, fog_disabled, depth_draw_never;
#include "style_kit.gdshaderinc"
uniform vec4 light : source_color = vec4(1.0, 0.97, 0.90, 1.0);
uniform vec4 shade : source_color = vec4(0.62, 0.66, 0.74, 1.0);
uniform vec4 far : source_color = vec4(0.72, 0.82, 0.88, 1.0);
varying vec4 info;
varying vec2 size;

void vertex() {
	info = COLOR;
	size = abs(VERTEX.xy) * 2.0;
}

float body(vec2 p, float half_w) {
	float best = -1.0;
	for (int i = 0; i < 7; i++) {
		float f = (float(i) + 0.5) / 7.0 * 2.0 - 1.0;
		float hump = sqrt(1.0 - f * f);
		float r = (0.34 + 0.34 * hump) * (0.8 + 0.4 * rnd1(float(i) + info.r * 31.0));
		vec2 c = vec2(f * (half_w - 0.6), -0.42 + r * 0.5 + 0.28 * hump * rnd1(float(i) * 3.0 + info.r * 17.0));
		best = max(best, 1.0 - length((p - c) / vec2(1.25, 1.0)) / r);
	}
	return best;
}

void fragment() {
	float half_w = size.x / size.y;
	vec2 p = vec2((UV.x - 0.5) * half_w, 0.5 - UV.y) * 2.0;
	vec2 curl = vec2(texture(noise, p * 0.10 + info.r).r, texture(noise, p * 0.10 + info.r + 0.4).r) - 0.5;
	vec2 hair = vec2(texture(noise, (p + curl * 2.0) * vec2(0.03, 0.16) + info.r * 3.0).b, texture(noise, (p.yx + curl) * vec2(0.03, 0.14) + info.r * 5.0).b) - 0.5;
	vec2 bend = curl * 0.5 + hair * 0.10;
	float h = body(p + bend, half_w);
	float over = body(p + vec2(-0.14, 0.26) + bend, half_w);
	float wisps = texture(noise, (p + curl * 1.5) * vec2(0.08, 0.22) + info.r).b;
	float l = clamp(0.62 + (h - over) * 1.1 + p.y * 0.22 + (wisps - 0.5) * 0.45, 0.0, 1.0);
	vec3 c = mix(shade.rgb, light.rgb, smoothstep(0.15, 0.85, l));
	ALBEDO = mix(c, far.rgb, info.b * 1.6) * 1.2;
	ALPHA = smoothstep(-0.10, 0.30, h + (wisps - 0.5) * 0.35) * info.g;
}
