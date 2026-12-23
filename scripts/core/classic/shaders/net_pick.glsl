#[compute]
#version 450
// The network's share of the changed blocks: at most `most` now, the others stay noted for the next game frame (until
// then they show the Smooth look).
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0, std430) buffer Todo { uint todo[]; };
layout(set = 0, binding = 1, std430) buffer Args { uint args[12]; };  // 3 indirect dispatches: x, y, 1, unused
layout(set = 0, binding = 2, std430) writeonly buffer List { uint item[]; };
layout(push_constant) uniform Push { ivec2 blocks; uint most; uint pad; } p;
void main() {
	ivec2 q = ivec2(gl_GlobalInvocationID.xy);
	if (any(greaterThanEqual(q, p.blocks))) return;
	int i = q.y * p.blocks.x + q.x;
	if (todo[i] == 0u) return;
	uint at = atomicAdd(args[3], 1u);
	if (at >= p.most) return;
	for (int k = 0; k < 3; k++) atomicAdd(args[k * 4 + 1], 1u);
	item[at] = uint(q.x) | uint(q.y) << 16;
	todo[i] = 0u;
}
