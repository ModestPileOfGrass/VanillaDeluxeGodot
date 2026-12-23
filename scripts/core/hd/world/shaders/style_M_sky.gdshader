shader_type spatial;
// Anime sky: deep summer blue, light bands of thin cloud, the sun at the upper left with wide rays. UV = screen pixels, y down.
render_mode unshaded, shadows_disabled, fog_disabled;
#include "style_kit.gdshaderinc"
uniform vec4 high : source_color = vec4(0.02, 0.22, 0.68, 1.0);
uniform vec4 middle : source_color = vec4(0.07, 0.48, 0.93, 1.0);
uniform vec4 low : source_color = vec4(0.55, 0.88, 1.0, 1.0);
uniform vec4 sun : source_color = vec4(1.0, 0.96, 0.82, 1.0);
uniform vec2 sun_at = vec2(-150.0, -14.0);

void fragment() {
	vec2 p = UV;
	float y = p.y / 192.0;
	vec3 c = mix(high.rgb, middle.rgb, smoothstep(-0.05, 0.42, y));
	c = mix(c, low.rgb, smoothstep(0.30, 0.80, y));
	// thin high clouds, drawn with a dry brush
	vec2 q = vec2(p.x + p.y * 0.9, p.y - p.x * 0.10);
	float s = texture(noise, q * vec2(0.22, 1.0) / 300.0).r + (texture(noise, q * vec2(0.05, 1.0) / 90.0).b - 0.5) * 0.35;
	c = mix(c, vec3(0.90, 0.97, 1.0), 0.32 * smoothstep(0.58, 0.80, s) * smoothstep(0.75, 0.15, y));
	vec2 d = p - sun_at;
	float a = atan(d.y, d.x);
	float ray = 0.5 + 0.5 * sin(a * 23.0 + sin(a * 7.0) * 2.0 + TIME * 0.05);
	float l = length(d) / 192.0;
	c += sun.rgb * (0.55 * exp(-l * 3.2) + 0.10 * smoothstep(0.35, 0.9, ray) * exp(-l * 1.3));
	ALBEDO = c;
}
