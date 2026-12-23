#[compute]
#version 450
// Inputs for DLSS from the engine's pictures: depth as a plain number, and the movement of every point since the last
// picture. Where nothing was drawn (sky) the engine has no movement, so it is worked out from the camera's movement.
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0) uniform sampler2D depth_in;
layout(set = 0, binding = 1) uniform sampler2D motion_in;
layout(set = 0, binding = 2, r32f) uniform writeonly image2D depth_out;
layout(set = 0, binding = 3, rg16f) uniform writeonly image2D motion_out;
layout(push_constant) uniform Push { mat4 now_to_before; vec2 size; float pad0; float pad1; } p;
void main() {
	ivec2 q = ivec2(gl_GlobalInvocationID.xy);
	if (any(greaterThanEqual(vec2(q), p.size))) return;
	float d = texelFetch(depth_in, q, 0).r;
	vec2 m = texelFetch(motion_in, q, 0).rg;
	if (d <= 0. || m.x <= -1.) {
		vec2 uv = (vec2(q) + .5) / p.size;
		vec4 b = p.now_to_before * vec4(uv * 2. - 1., d, 1.);
		m = b.w != 0. ? b.xy / b.w * .5 + .5 - uv : vec2(0);
	}
	imageStore(depth_out, q, vec4(d));
	imageStore(motion_out, q, vec4(m, 0, 0));
}
