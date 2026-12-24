shader_type spatial;
// A finished picture on a card with relief: far hills and bushes of the world map, see hd_map_cards.gd. The colours are multiplied
// with their alpha. UV2 = place of this corner in the relief picture, CUSTOM0.x = how large this copy is.
render_mode unshaded, cull_disabled, shadows_disabled, fog_disabled, alpha_to_coverage;
uniform sampler2D store : source_color, filter_linear, repeat_disable;
uniform sampler2D relief : filter_nearest, repeat_disable;
uniform vec3 back;        // towards the camera
uniform float wind = 0.0;

void vertex() {
	VERTEX += back * CUSTOM0.x * texelFetch(relief, ivec2(UV2), 0).r;
	VERTEX.x += (sin(TIME * 1.4 + VERTEX.x * 0.04) + sin(TIME * 2.7 + VERTEX.x * 0.3 + VERTEX.y * 0.4) * 0.6) * wind;
}

void fragment() {
	vec4 c = textureLod(store, UV, 0.0);
	ALBEDO = c.rgb / max(c.a, 0.02);
	ALPHA = clamp((c.a - 0.5) / max(fwidth(c.a), 0.001) + 0.5, 0.0, 1.0);
	ALPHA_SCISSOR_THRESHOLD = 0.5;
}
