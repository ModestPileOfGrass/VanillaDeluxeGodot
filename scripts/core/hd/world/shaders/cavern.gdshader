shader_type spatial;
// Air in a deep cave: dark, with slow clouds of mist and light. UV = place in pixels.
render_mode unshaded, fog_disabled, shadows_disabled;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform vec4 low : source_color = vec4(0.05, 0.10, 0.16, 1.0);
uniform vec4 high : source_color = vec4(0.16, 0.30, 0.40, 1.0);

void fragment() {
	vec2 p = UV;
	float a = texture(noise, p / 420.0 + vec2(TIME * 0.0012, 0.0)).r;
	float b = texture(noise, p / 170.0 - vec2(TIME * 0.0025, 0.1)).r;
	ALBEDO = mix(low.rgb, high.rgb, smoothstep(0.30, 0.72, a * 0.7 + b * 0.3));
}
