#[compute]
#version 450
// Takes the noise out. step 0: add up the pictures of the last moments, following what moved. step 1, 2, 4, 8: smooth
// inside surfaces, never across an edge. Used where DLSS Ray Reconstruction is not.
layout(local_size_x = 8, local_size_y = 8) in;
#include "rtx_common.glslinc"
layout(set = 1, binding = 0) uniform sampler2D depth_picture;
layout(set = 1, binding = 1) uniform sampler2D normal_picture;
layout(set = 1, binding = 2) uniform sampler2D motion_picture;
layout(set = 1, binding = 3) uniform sampler2D now_light;
layout(set = 1, binding = 4) uniform sampler2D now_gloss;
layout(set = 1, binding = 5) uniform sampler2D old_light;       // a = pictures added up so far
layout(set = 1, binding = 6) uniform sampler2D old_gloss;       // a = depth of that time
layout(set = 1, binding = 7, rgba16f) uniform restrict writeonly image2D light_out;
layout(set = 1, binding = 8, rgba16f) uniform restrict writeonly image2D gloss_out;
layout(push_constant, std430) uniform P { int width; int a, b, c; } p;

void add_up(ivec2 px) {
	vec4 l = texelFetch(now_light, px, 0), g = texelFetch(now_gloss, px, 0);
	float z = -view_place((vec2(px) + 0.5) / vec2(s.size.xy), texelFetch(depth_picture, px, 0).r).z;
	if (l.a == 0.0) { imageStore(light_out, px, vec4(l.rgb, 0.0)); imageStore(gloss_out, px, vec4(0.0, 0.0, 0.0, z)); return; }
	vec2 uv = (vec2(px) + 0.5) / vec2(s.size.xy) + texelFetch(motion_picture, px, 0).rg;
	float n = 0.0;
	vec3 ol = l.rgb, og = g.rgb;
	if (s.size.w > 1 && all(greaterThan(uv, vec2(0.0))) && all(lessThan(uv, vec2(1.0)))) {
		vec4 a = textureLod(old_light, uv, 0.0), b = textureLod(old_gloss, uv, 0.0);
		if (a.a > 0.0 && abs(b.a - z) < 2.0 + z * 0.0005) { n = a.a; ol = a.rgb; og = b.rgb; }
	}
	n = min(n + 1.0, float(s.size.w));
	imageStore(light_out, px, vec4(mix(ol, l.rgb, 1.0 / n), n));
	imageStore(gloss_out, px, vec4(mix(og, g.rgb, 1.0 / n), z));
}

void main() {
	ivec2 px = ivec2(gl_GlobalInvocationID.xy);
	if (any(greaterThanEqual(px, s.size.xy))) return;
	if (p.width == 0) { add_up(px); return; }
	vec4 l = texelFetch(now_light, px, 0), g = texelFetch(now_gloss, px, 0);
	if (l.a == 0.0) { imageStore(light_out, px, l); imageStore(gloss_out, px, g); return; }
	vec4 n = unpack_normal_rough(texelFetch(normal_picture, px, 0));
	const float K[3] = float[](0.375, 0.25, 0.0625);
	vec3 sum = vec3(0.0), sum_g = vec3(0.0);
	float all_w = 0.0, all_g = 0.0, own = bright(l.rgb), loose = 0.5 + 3.0 / sqrt(l.a);
	for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
		ivec2 q = px + ivec2(x, y) * p.width;
		if (any(lessThan(q, ivec2(0))) || any(greaterThanEqual(q, s.size.xy))) continue;
		vec4 lq = texelFetch(now_light, q, 0), gq = texelFetch(now_gloss, q, 0);
		if (lq.a == 0.0) continue;
		vec3 nq = unpack_normal_rough(texelFetch(normal_picture, q, 0)).xyz;
		float w = K[abs(x)] * K[abs(y)] * pow(max(dot(n.xyz, nq), 0.0), 48.0) * exp(-abs(gq.a - g.a) / (1.0 + float(p.width)));
		float wl = w * exp(-abs(bright(lq.rgb) - own) / (loose * (0.15 + own * 0.5)));
		sum += lq.rgb * wl; all_w += wl;
		float wg = w * (p.width <= 2 ? 1.0 : 0.0);
		sum_g += gq.rgb * wg; all_g += wg;
	}
	imageStore(light_out, px, vec4(sum / max(all_w, 1e-5), l.a));
	imageStore(gloss_out, px, vec4(all_g > 0.0 ? sum_g / all_g : g.rgb, g.a));
}
