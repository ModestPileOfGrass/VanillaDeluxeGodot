shader_type spatial;
// Miniature: the painted board behind the layout, lit by a lamp from above. UV 0..1.
render_mode unshaded, shadows_disabled, fog_disabled;
#include "style_kit.gdshaderinc"
uniform vec4 high : source_color = vec4(0.13, 0.42, 0.80, 1.0);
uniform vec4 low : source_color = vec4(0.74, 0.94, 1.0, 1.0);
uniform vec4 lamp : source_color = vec4(1.0, 0.86, 0.62, 1.0);
uniform float horizon = 0.85;

void fragment() {
	vec2 p = (SCREEN_UV - vec2(0.5, 0.0)) * vec2(VIEWPORT_SIZE.x / VIEWPORT_SIZE.y, 1.0);
	vec2 w = p + (texture(noise, p * 0.7).rb - 0.5) * vec2(0.10, 0.05);
	float stroke = texture(noise, w * vec2(0.5, 4.5)).b - 0.5 + (texture(noise, w * vec2(1.6, 9.0)).b - 0.5) * 0.6;
	vec3 c = mix(high.rgb, low.rgb, smoothstep(0.0, horizon, w.y + stroke * 0.07));
	float puff = texture(noise, w * vec2(0.45, 1.1) + 0.2).r + stroke * 0.10;
	c = mix(c, vec3(0.93, 0.92, 0.90), 0.25 * smoothstep(0.50, 0.78, puff) * smoothstep(0.65, 0.2, p.y));
	c *= 0.96 + 0.10 * stroke;
	c = mix(c, c * lamp.rgb * 1.45, 0.8 * exp(-length((p - vec2(-0.6, 0.05)) * vec2(0.8, 1.0)) * 2.2));
	ALBEDO = c * 1.22;
}
