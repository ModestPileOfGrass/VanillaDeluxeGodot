shader_type spatial;
render_mode cull_disabled, diffuse_lambert_wrap;
#include "hd_piece.gdshaderinc"

void fragment() {
	float alpha;
	shade(ALBEDO, alpha, UV, COLOR);
	if (!FRONT_FACING) NORMAL = -NORMAL;   // the normals are the model's own, whatever way the triangle runs
	ROUGHNESS = rough;
	SPECULAR = shine;
	EMISSION = ALBEDO * ((1.0 - lit) + rim * lit * pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 3.0));
	ALBEDO *= lit;
}
