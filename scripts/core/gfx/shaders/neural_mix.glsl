#[compute]
#version 450
// The neural picture washes the clear colours of this game out: gold gets beige, red gets pink. So its light and its detail
// are taken, and most of the colour stays the game's own.
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0) uniform sampler2D neural;
layout(set = 0, binding = 1, rgba16f) uniform restrict image2D picture;
layout(push_constant) uniform Push { vec2 size; float own_colour; float pad; } p;
void main() {
	ivec2 q = ivec2(gl_GlobalInvocationID.xy);
	if (any(greaterThanEqual(vec2(q), p.size))) return;
	const vec3 Y = vec3(0.2126, 0.7152, 0.0722);
	vec3 a = max(imageLoad(picture, q).rgb, vec3(0.0)), n = max(texelFetch(neural, q, 0).rgb, vec3(0.0));
	float ratio = clamp((dot(n, Y) + 0.004) / (dot(a, Y) + 0.004), 0.5, 1.8);
	imageStore(picture, q, vec4(mix(n, a * ratio, p.own_colour), 1.0));
}
