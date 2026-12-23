shader_type canvas_item;
// Miniature: the photograph. Corners fall off, warm light and cool shadows, a little grain.
uniform sampler2D screen : hint_screen_texture, filter_linear, repeat_disable;
uniform float corners = 0.34;
uniform float grain = 0.018;

void fragment() {
	vec3 c = texture(screen, SCREEN_UV).rgb;
	vec2 p = (SCREEN_UV - 0.5) * vec2(1.0, 0.9);
	float l = dot(c, vec3(0.3, 0.6, 0.1));
	c = mix(c, c * vec3(1.05, 1.0, 0.94), smoothstep(0.25, 0.9, l));
	c = mix(c, c * vec3(0.92, 0.98, 1.10), smoothstep(0.35, 0.0, l));
	c = mix(vec3(l), c, 1.20);
	c *= 1.0 - corners * smoothstep(0.30, 0.85, length(p));
	c += (fract(sin(dot(SCREEN_UV * 917.0 + fract(TIME), vec2(12.98, 78.23))) * 43758.5) - 0.5) * grain;
	COLOR = vec4(c, 1.0);
}
