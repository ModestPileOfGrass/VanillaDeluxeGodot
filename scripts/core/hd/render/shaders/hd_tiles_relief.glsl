#[compute]
#version 450
// How far in front of its card everything on a finished tile stands, at 9 x 9 places. See hd_tiles.gd.
layout(local_size_x = 9, local_size_y = 9) in;
layout(set = 0, binding = 0) uniform sampler2D depth;
layout(set = 0, binding = 1, r16f) uniform restrict writeonly image2D to;
layout(push_constant) uniform Values {
	vec2 from;     // upper left dot of the tile in the shot
	vec2 dots;     // of a tile
	ivec2 place;
	float deep;    // the shot reaches so far to both sides
	float none;
};
void main() {
	ivec2 p = ivec2(gl_LocalInvocationID.xy);
	vec2 cell = dots / 8.0;
	vec2 middle = from + vec2(p) * cell;
	float sum = 0.0, n = 0.0;
	for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
		ivec2 q = ivec2(middle + (vec2(x, y) - 3.5) / 8.0 * cell);
		float d = texelFetch(depth, q, 0).r;
		// not at an outline: there the depth is mixed with that of nothing
		float least = min(min(texelFetch(depth, q + ivec2(2, 0), 0).r, texelFetch(depth, q - ivec2(2, 0), 0).r), min(texelFetch(depth, q + ivec2(0, 2), 0).r, texelFetch(depth, q - ivec2(0, 2), 0).r));
		if (d > 0.0 && least > 0.0) { sum += d; n += 1.0; }
	}
	imageStore(to, place * 9 + p, vec4(n > 0.0 ? deep * (2.0 * sum / n - 1.0) : 0.0));
}
