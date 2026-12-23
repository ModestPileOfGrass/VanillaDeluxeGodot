shader_type spatial;
// Lava that falls or lies. UV in pixels. flow: pixels per second.
render_mode unshaded, shadows_disabled, fog_disabled;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform vec4 hot : source_color = vec4(1.0, 0.86, 0.36, 1.0);
uniform vec4 warm : source_color = vec4(1.0, 0.38, 0.07, 1.0);
uniform vec4 dark : source_color = vec4(0.55, 0.06, 0.02, 1.0);
uniform vec2 flow = vec2(0.0, 34.0);
uniform float haze = 0.0;
uniform vec4 haze_colour : source_color = vec4(0.2, 0.05, 0.04, 1.0);
uniform float power = 1.1;
void fragment() {
	vec2 p = UV - flow * TIME;
	float a = texture(noise, p / vec2(70.0, 190.0)).r;
	float b = texture(noise, (UV - flow * TIME * 1.5) / vec2(34.0, 90.0) + 0.3).r;
	float k = a * 0.65 + b * 0.35;
	vec3 c = mix(dark.rgb, warm.rgb, smoothstep(0.34, 0.50, k));
	c = mix(c, hot.rgb, smoothstep(0.54, 0.68, k));
	float side = abs(dot(NORMAL, VIEW));
	c *= mix(0.45, 1.0, smoothstep(0.05, 0.55, side));
	ALBEDO = mix(c * power, haze_colour.rgb, haze);
}
