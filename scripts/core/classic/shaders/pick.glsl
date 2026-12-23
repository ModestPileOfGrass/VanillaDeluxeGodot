#[compute]
#version 450
// Lists the blocks that must be drawn again: changed ones and their neighbours (the filters look over the edge).
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0, std430) readonly buffer Dirty { uint dirty[]; };
layout(set = 0, binding = 1, std430) buffer Args { uint args[8]; };  // two indirect dispatches
layout(set = 0, binding = 2, std430) writeonly buffer List { uint item[]; };
layout(set = 0, binding = 3, std430) buffer Todo { uint todo[]; };                  // the same for the network, see net_pick.glsl
layout(push_constant) uniform Push { ivec2 blocks; int pad0; int pad1; } p;
void main() {
	ivec2 q = ivec2(gl_GlobalInvocationID.xy);
	if (any(greaterThanEqual(q, p.blocks))) return;
	uint any_dirty = 0u;
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		ivec2 n = (q + ivec2(x, y) + p.blocks) % p.blocks;
		any_dirty |= dirty[n.y * p.blocks.x + n.x];
	}
	if (any_dirty == 0u) return;
	uint at = atomicAdd(args[1], 1u);
	atomicAdd(args[5], 1u);
	todo[q.y * p.blocks.x + q.x] = 1u;
	item[at] = uint(q.x) | uint(q.y) << 16;
}
