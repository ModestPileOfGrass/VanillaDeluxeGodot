shader_type spatial;
// Storybook cloud: paper left white inside a wet blue border, shaded with thin violet and warm washes.
// UV 0..1 on a rectangle 1.3 times the cloud, COLOR: r = random, g = strength, b = far away.
render_mode unshaded, shadows_disabled, fog_disabled, depth_draw_never;
#include "style_kit.gdshaderinc"
uniform vec4 white : source_color = vec4(1.0, 0.99, 0.95, 1.0);
uniform vec4 shade : source_color = vec4(0.58, 0.64, 0.84, 1.0);
uniform vec4 warm : source_color = vec4(1.0, 0.86, 0.72, 1.0);
uniform vec4 border : source_color = vec4(0.12, 0.34, 0.72, 1.0);
uniform vec4 far : source_color = vec4(0.70, 0.86, 0.94, 1.0);
varying vec4 info;
varying vec2 size;

void vertex() { info = COLOR; size = abs(VERTEX.xy) * 2.0; }

float body(vec2 p, vec2 h) {
	float best = -9.0;
	for (int i = 0; i < 8; i++) {
		float r1 = rnd1(float(i) + info.r * 31.0), r2 = rnd1(float(i) * 3.0 + info.r * 17.0);
		float f = (float(i) + 0.5) / 8.0 * 2.0 - 1.0;
		float hump = sqrt(1.0 - f * f);
		float r = h.y * (0.28 + 0.38 * hump) * (0.75 + 0.5 * r1);
		vec2 c = vec2(f * (h.x - h.y * 0.45), -h.y * 0.75 + r + h.y * 0.55 * hump * r2);
		best = max(best, r - length((p - c) * vec2(0.9, 1.0)));
	}
	return min(best, p.y + h.y * 0.80 + 2.0 * sin(p.x * 0.23 + info.r * 9.0));
}

void fragment() {
	vec2 h = size / 2.6;
	vec2 p = (UV - 0.5) * size * vec2(1.0, -1.0);
	vec2 m = p + info.r * 170.0;
	vec2 wob = (vec2(texture(noise, m / 90.0).r, texture(noise, m / 90.0 + 0.4).r) - 0.5) * 9.0 + (texture(noise, m / 42.0).b - 0.5) * 1.3;
	float d = body(p + wob, h);
	float over = body(p + wob * 1.4 + vec2(-2.4, 3.6), h);        // what lies towards the light
	float soft = mix(0.35, 3.0, smoothstep(0.45, 0.62, texture(noise, m / 140.0).r));  // here a hard border, there a wet one
	float on = smoothstep(-soft, soft, d);
	float low = smoothstep(0.1, -0.75, p.y / h.y);
	float shadow = smoothstep(0.5, 5.0, over) * 0.65 + low * 0.55;
	shadow *= 0.65 + 0.7 * texture(noise, m / 70.0).r;
	vec3 c = mix(white.rgb, warm.rgb, 0.55 * smoothstep(0.2, 0.5, shadow) * smoothstep(0.9, 0.5, shadow));
	c = mix(c, shade.rgb, smoothstep(0.30, 1.0, shadow) * 0.85);
	c *= 1.0 - 0.10 * (texture(noise, m / 50.0).b - 0.3);
	c = mix(c, far.rgb, info.b * 1.7);
	float ring = smoothstep(-3.2, -0.4, d) * (1.0 - on) * 0.45 * info.g;
	ALBEDO = mix(border.rgb, c, on);
	ALPHA = max(on, ring);
}
