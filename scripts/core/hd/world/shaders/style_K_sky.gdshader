shader_type spatial;
// Storybook sky: one wet wash with runs and blooms, paper shines through near the horizon. UV = screen pixels, y down.
render_mode unshaded, shadows_disabled, fog_disabled;
#include "style_kit.gdshaderinc"
uniform vec4 high : source_color = vec4(0.16, 0.42, 0.78, 1.0);
uniform vec4 low : source_color = vec4(0.62, 0.84, 0.92, 1.0);
uniform vec4 glow : source_color = vec4(1.0, 0.88, 0.66, 1.0);
uniform vec4 paper : source_color = vec4(0.98, 0.95, 0.87, 1.0);

void fragment() {
	vec2 p = UV;
	vec2 w = vec2(texture(noise, p / 520.0).r, texture(noise, p / 520.0 + 0.4).r) - 0.5;
	vec2 q = p + w * vec2(60.0, 22.0);
	float run = texture(noise, q * vec2(0.55, 1.0) / 460.0).r + (texture(noise, q / 150.0).r - 0.5) * 0.35;
	float stroke = texture(noise, (p + w * 40.0) * vec2(0.10, 1.0) / 150.0).b;
	float y = p.y / 192.0 + (run - 0.5) * 0.26;
	vec3 c = mix(high.rgb, low.rgb, smoothstep(-0.02, 0.55, y));
	c = mix(c, glow.rgb, smoothstep(0.42, 0.80, y));
	float thick = 1.0 + (0.5 - run) * 0.95 + (0.5 - stroke) * 0.45;
	// a bloom: water pushed the paint to a crinkled border
	float ring = texture(noise, q / 330.0 + 0.17).r + (texture(noise, p / 60.0).r - 0.5) * 0.12;
	thick += smoothstep(0.05, 0.0, abs(ring - 0.56)) * 0.16 - smoothstep(0.56, 0.70, ring) * 0.25;
	thick += (0.5 - texture(noise, p / 55.0).b) * 0.22;
	c = pow(c, vec3(max(thick, 0.3)));
	ALBEDO = mix(c, paper.rgb, 0.06);
}
