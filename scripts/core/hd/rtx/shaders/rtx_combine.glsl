#[compute]
#version 450
// Surface colour times light, plus what is mirrored.
layout(local_size_x = 8, local_size_y = 8) in;
#include "rtx_common.glslinc"
layout(set = 1, binding = 0) uniform sampler2D light_picture;
layout(set = 1, binding = 1) uniform sampler2D gloss_picture;
layout(set = 1, binding = 2, rgba16f) uniform restrict image2D colour;

void main() {
	ivec2 px = ivec2(gl_GlobalInvocationID.xy);
	if (any(greaterThanEqual(px, s.size.xy))) return;
	vec4 l = texelFetch(light_picture, px, 0);
	if (l.a == 0.0) return;
	vec4 c = imageLoad(colour, px);
	c.rgb = c.rgb * l.rgb + texelFetch(gloss_picture, px, 0).rgb;
	if (s.how.w == 1) c.rgb = l.rgb * 0.5;
	imageStore(colour, px, c);
}
