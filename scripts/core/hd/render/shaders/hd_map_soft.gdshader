shader_type spatial;
render_mode cull_disabled, blend_mix, depth_draw_never, shadows_disabled, unshaded;
#include "hd_map.gdshaderinc"

void fragment() {
	vec4 t = wrap.z > 0.5 ? smooth_picture(UV) : vec4(1.0);
	ALBEDO = t.rgb * COLOR.rgb * vec3(1.0, 0.94, 0.86);
	ALPHA = t.a * COLOR.a;
}
