// Where a place of a sheet (its own units, 1 = 1 DS pixel) lies in the store of HdTiles. x < 0: not there.
uniform sampler2D table : filter_nearest, repeat_enable;
uniform vec4 grid = vec4(1.0);
vec2 place_of(vec2 at) {
	vec2 cell = floor(at / 64.0);
	float n = texelFetch(table, ivec2(mod(cell, vec2(64.0, 32.0))), 0).r - 1.0;
	if (n < -0.5) return vec2(-1.0);
	vec2 inside = at / 64.0 - cell;
	vec2 slot = vec2(mod(n, grid.x), floor((n + 0.5) / grid.x));
	return (slot + 0.5 + (vec2(inside.x, 1.0 - inside.y) - 0.5) * grid.zw) / grid.xy;
}
