shader_type canvas_item;
// Anime: strong clean colours, light from the upper left spilling over the picture.
uniform sampler2D screen : hint_screen_texture, filter_linear, repeat_disable;
uniform vec4 sun : source_color = vec4(1.0, 0.92, 0.74, 1.0);

void fragment() {
	vec3 c = texture(screen, SCREEN_UV).rgb;
	float l = dot(c, vec3(0.3, 0.6, 0.1));
	c = mix(vec3(l), c, 1.10);
	vec2 p = SCREEN_UV * vec2(SCREEN_PIXEL_SIZE.y / SCREEN_PIXEL_SIZE.x, 1.0) - vec2(0.05, -0.08);
	float a = atan(p.y, p.x);
	float ray = smoothstep(0.2, 1.0, 0.5 + 0.5 * sin(a * 19.0 + sin(a * 5.0) * 3.0 + TIME * 0.04));
	c += sun.rgb * (0.16 * exp(-length(p) * 1.9) + 0.05 * ray * exp(-length(p) * 1.0)) * (1.0 - c * 0.6);
	COLOR = vec4(c, 1.0);
}
