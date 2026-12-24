shader_type spatial;
// Ground of the world map with its finished colours, see hd_map_keep.gd. Multiplied with the part of a dot that a face covers.
render_mode unshaded, cull_disabled, shadows_disabled, fog_disabled;
uniform sampler2D store : source_color, filter_linear, repeat_disable;
void fragment() {
	vec4 c = textureLod(store, UV, 0.0);
	if (c.a < 0.5) {   // the very edge of a face: what lies nearest inside it
		vec2 d = 1.5 / vec2(textureSize(store, 0));
		c += textureLod(store, UV + d, 0.0) + textureLod(store, UV - d, 0.0) + textureLod(store, UV + vec2(d.x, -d.y), 0.0) + textureLod(store, UV + vec2(-d.x, d.y), 0.0);
	}
	if (c.a < 0.01) discard;
	ALBEDO = c.rgb / max(c.a, 0.02);
}
