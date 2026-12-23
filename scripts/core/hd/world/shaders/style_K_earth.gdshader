shader_type spatial;
// Storybook: earth as layered washes with scalloped borders, a few drawn stones and pencil hatching. UV = level position,
// COLOR as in StyleGround.
render_mode specular_disabled;
#include "style_kit.gdshaderinc"
#include "style_K_wash.gdshaderinc"
uniform vec4 light_tone : source_color = vec4(0.93, 0.70, 0.36, 1.0);
uniform vec4 band : source_color = vec4(0.82, 0.42, 0.20, 1.0);
uniform vec4 pencil : source_color = vec4(0.30, 0.16, 0.12, 1.0);

// drawn stones: x = distance to the border (below 0 inside), y = number
vec2 stone(vec2 p) {
	vec2 g = p / vec2(17.0, 13.0);
	vec2 c = floor(g);
	vec2 best = vec2(9.0, 0.0);
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		vec2 q = c + vec2(float(x), float(y));
		vec2 a = rnd2(q + 4.0), b = rnd2(q + 30.0);
		if (b.x > 0.34) continue;
		vec2 d = p - (q + 0.25 + 0.5 * a) * vec2(17.0, 13.0);
		float r = 1.8 + 2.2 * b.y;
		float l = length(d * vec2(0.75, 1.05)) - r;
		if (l < best.x) best = vec2(l, a.x);
	}
	return best;
}

void fragment() {
	vec2 wob = (vec2(texture(noise, UV / 110.0).r, texture(noise, UV / 110.0 + 0.4).r) - 0.5);
	vec2 p = UV + wob * 5.0;
	float bow = 1.0 - abs(sin(p.x / 16.0 * 3.14159265));
	float l = (p.y - 3.6 * (1.0 - bow * bow)) / 16.0 + 0.18 + wob.x * 0.2;
	float f = fract(l);
	float on = smoothstep(0.60, 0.64, f);
	vec3 c = mix(light_tone.rgb, band.rgb, on);
	c *= 0.90 + 0.2 * rnd1(floor(l) + 3.0);
	float tide = smoothstep(0.06, 0.0, abs(f - 0.62)) * 0.25 + smoothstep(0.90, 1.0, f) * 0.45;
	c = mix(c, c * c * 0.8, tide);
	vec2 s = stone(UV + wob * 2.0);
	c = mix(c, paper.rgb * mix(vec3(0.86, 0.74, 0.58), vec3(0.72, 0.68, 0.66), s.y), smoothstep(0.3, -0.3, s.x) * 0.85);
	float border;
	c = wash(c, UV, 0.0, border);
	wet = border;
	float lead = texture(noise, UV / 24.0).b;
	c = mix(c, pencil.rgb, smoothstep(0.42, 0.10, abs(s.x)) * 0.75 * smoothstep(0.25, 0.5, lead));
	float hatch = abs(fract((UV.x + UV.y * 0.9 + wob.x * 5.0) / 1.9) - 0.5);
	float under = COLOR.r * 128.0;
	float where = max(smoothstep(0.68, 0.78, f) * smoothstep(0.45, 0.62, texture(noise, UV / 210.0).r), smoothstep(15.0, 9.0, under));
	c = mix(c, pencil.rgb, smoothstep(0.14, 0.05, hatch) * where * 0.42 * smoothstep(0.2, 0.55, lead));
	c = mix(c, c * vec3(0.55, 0.46, 0.58), 0.8 * exp(-max(under - 7.0, 0.0) / 4.0));
	float rim = COLOR.g * 16.0 + (lead - 0.5) * 0.5;
	c = mix(c, pencil.rgb, smoothstep(0.85, 0.45, rim) * 0.85);
	c *= mix(1.0, 0.5, COLOR.b);
	ALBEDO = c;
}
