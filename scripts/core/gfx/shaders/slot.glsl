#[compute]
#version 450
// Placeholder for native work at this place of the frame, see core/ext/nv/vk_hook.h. Our Vulkan layer never lets it reach
// the card; without the layer it does nothing. The bindings make the engine prepare the pictures.
layout(local_size_x = 1) in;
layout(set = 0, binding = 0) uniform sampler2D in0;
layout(set = 0, binding = 1) uniform sampler2D in1;
layout(set = 0, binding = 2) uniform sampler2D in2;
layout(set = 0, binding = 3) uniform sampler2D in3;
layout(set = 0, binding = 4) uniform sampler2D in4;
layout(set = 0, binding = 5) uniform sampler2D in5;
layout(set = 0, binding = 6) uniform sampler2D in6;
layout(set = 0, binding = 7) uniform sampler2D in7;
layout(set = 0, binding = 8, rgba16f) uniform image2D result;
layout(push_constant) uniform Push { int magic; int slot; int values; int pad; } p;
void main() {
	if (p.magic != 0) return;
	vec2 at = vec2(0);
	imageStore(result, ivec2(0), textureLod(in0, at, 0.) + textureLod(in1, at, 0.) + textureLod(in2, at, 0.) + textureLod(in3, at, 0.)
		+ textureLod(in4, at, 0.) + textureLod(in5, at, 0.) + textureLod(in6, at, 0.) + textureLod(in7, at, 0.) + imageLoad(result, ivec2(0)));
}
