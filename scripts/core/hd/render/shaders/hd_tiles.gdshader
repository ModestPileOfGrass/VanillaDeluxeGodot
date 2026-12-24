shader_type spatial;
// Finished pictures of standing things, see hd_tiles.gd. The colours are multiplied with their alpha already.
render_mode unshaded, blend_premul_alpha, depth_draw_never, shadows_disabled, fog_disabled, cull_disabled;
uniform sampler2D store : source_color, filter_linear, repeat_disable;
uniform vec4 grid = vec4(1.0);      // columns, rows, part of a place that is picture (x, y)
uniform sampler2D relief : filter_nearest, repeat_disable;   // 9 x 9 places for every tile: how far in front of the card
uniform float deep = 1.0;        // 0: the card is flat, for things close to it with sharp edges
uniform float behind = 0.0;      // in the depth of the picture it counts as this much farther away
varying vec2 at;

void vertex() {
	float n = INSTANCE_CUSTOM.x;
	vec2 place = vec2(mod(n, grid.x), floor((n + 0.5) / grid.x));
	VERTEX.z += deep * texelFetch(relief, ivec2(place) * 9 + ivec2(round(UV * 8.0)), 0).r;
	vec4 eye = MODELVIEW_MATRIX * vec4(VERTEX, 1.0);
	POSITION = PROJECTION_MATRIX * eye;
	eye.z -= behind;
	vec4 back = PROJECTION_MATRIX * eye;
	POSITION.z = back.z / back.w * POSITION.w;
	at = (place + 0.5 + (UV - 0.5) * grid.zw) / grid.xy;
}

void fragment() {
	vec4 c = textureLod(store, at, 0.0);
	ALBEDO = c.rgb;
	ALPHA = c.a;
}
