shader_type spatial;
render_mode cull_disabled, diffuse_lambert, ambient_light_disabled;
#include "hd_piece.gdshaderinc"

void fragment() {
	float alpha;
	shade(ALBEDO, alpha, UV, COLOR);
	if (!FRONT_FACING) NORMAL = -NORMAL;   // the normals are the model's own, whatever way the triangle runs
	ROUGHNESS = rough;
	SPECULAR = shine;
	EMISSION = ALBEDO * (1.0 - lit) + character_light(NORMAL, VIEW, ALBEDO) * lit;
	ALBEDO *= lit;
}
