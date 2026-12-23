shader_type spatial;
// One soft shadow on the ground under a character.
render_mode unshaded, blend_mix, depth_draw_never, shadows_disabled, cull_disabled;
instance uniform float strength : instance_index(0) = 1.0;

void fragment() {
	vec2 p = UV * 2.0 - 1.0;
	float d = length(p);
	ALBEDO = vec3(0.03, 0.03, 0.09);
	// Lies on the ground: fades quickly above the ground line, slowly down the front of the grass.
	ALPHA = 0.62 * strength * smoothstep(1.0, 0.1, d) * smoothstep(-0.75, -0.2, p.y);
}
