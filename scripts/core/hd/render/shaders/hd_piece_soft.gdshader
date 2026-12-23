shader_type spatial;
render_mode cull_disabled, blend_mix, depth_draw_never, shadows_disabled, unshaded;
#include "hd_piece.gdshaderinc"

void fragment() {
	vec4 c = COLOR;
	c.a = 1.0;
	shade(ALBEDO, ALPHA, UV, c);
	// The DS mixes the brightness one sees, here light is mixed: a thin white veil would come out much too strong, a shadow too weak.
	float bright = pow(dot(ALBEDO, vec3(0.3, 0.6, 0.1)), 0.4545);
	ALPHA *= pow(COLOR.a, mix(0.7, 2.0, smoothstep(0.1, 0.9, bright)));
}
