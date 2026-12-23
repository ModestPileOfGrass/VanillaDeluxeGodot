shader_type canvas_item;
// Storybook: the tooth of the paper over the picture, warm lights. scroll = level pixels, so the grain moves with the level.
uniform sampler2D screen : hint_screen_texture, filter_linear, repeat_disable;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform vec2 scroll = vec2(0.0);
uniform float tooth = 0.05;

void fragment() {
	vec3 c = texture(screen, SCREEN_UV).rgb;
	vec2 p = SCREEN_UV * vec2(192.0 * SCREEN_PIXEL_SIZE.y / SCREEN_PIXEL_SIZE.x, 192.0) + scroll;
	float g = texture(noise, p / 34.0).b + texture(noise, p.yx / 21.0 + 0.3).b * 0.6 - 0.8;
	float l = dot(c, vec3(0.3, 0.6, 0.1));
	c *= 1.0 + g * tooth * mix(1.6, 0.6, l) * 2.0;
	c = mix(c, c * vec3(1.03, 1.0, 0.94), smoothstep(0.3, 1.0, l));
	COLOR = vec4(c, 1.0);
}
