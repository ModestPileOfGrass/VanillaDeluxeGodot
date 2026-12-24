shader_type spatial;
// The same with holes: leaves, fences, marks.
render_mode unshaded, cull_disabled, shadows_disabled, fog_disabled, alpha_to_coverage;
uniform sampler2D store : source_color, filter_linear, repeat_disable;
void fragment() {
	vec4 c = textureLod(store, UV, 0.0);
	ALBEDO = c.rgb / max(c.a, 0.02);
	ALPHA = clamp((c.a - 0.5) / max(fwidth(c.a), 0.001) + 0.5, 0.0, 1.0);
	ALPHA_SCISSOR_THRESHOLD = 0.5;
}
