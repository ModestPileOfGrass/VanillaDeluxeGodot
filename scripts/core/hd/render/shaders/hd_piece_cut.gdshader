shader_type spatial;
render_mode cull_disabled, diffuse_lambert_wrap, alpha_to_coverage;
#include "hd_piece.gdshaderinc"

void fragment() {
	float alpha;
	shade(ALBEDO, alpha, UV, COLOR);
	ALPHA = clamp((alpha - 0.5) / max(fwidth(alpha), 0.001) + 0.5, 0.0, 1.0);
	ALPHA_SCISSOR_THRESHOLD = 0.5;
	if (!FRONT_FACING) NORMAL = -NORMAL;   // the normals are the model's own, whatever way the triangle runs
	ROUGHNESS = rough;
	SPECULAR = shine;
	EMISSION = ALBEDO * ((1.0 - lit) + rim * lit * pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.0));
	ALBEDO *= lit;
}
