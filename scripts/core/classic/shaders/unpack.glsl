#[compute]
#version 450
// Copies one picture of the frame block into its texture and marks the 16 x 16 blocks that changed.
layout(local_size_x = 16, local_size_y = 16) in;
layout(set = 0, binding = 0, std430) readonly buffer Block { uint b[]; };
layout(set = 0, binding = 1, rgba8) uniform image2D source;
layout(set = 0, binding = 2, std430) buffer Dirty { uint dirty[]; };
layout(push_constant) uniform Push { int at; int width; int blocks_x; int force; } p;
shared uint changed;
void main() {
	if (gl_LocalInvocationIndex == 0u) changed = uint(p.force);
	barrier();
	ivec2 q = ivec2(gl_GlobalInvocationID.xy);
	uint c = b[p.at + q.y * p.width + q.x];
	uint old = packUnorm4x8(imageLoad(source, q));
	if (old != c) atomicOr(changed, 1u);
	imageStore(source, q, unpackUnorm4x8(c));
	barrier();
	if (gl_LocalInvocationIndex == 0u) dirty[gl_WorkGroupID.y * uint(p.blocks_x) + gl_WorkGroupID.x] = changed;
}
