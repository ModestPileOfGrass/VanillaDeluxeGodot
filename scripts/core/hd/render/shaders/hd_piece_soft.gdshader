shader_type spatial;
render_mode cull_disabled, blend_mix, depth_draw_never, shadows_disabled, unshaded;
#include "hd_piece.gdshaderinc"

void fragment() {
	shade(ALBEDO, ALPHA, UV, COLOR);
}
