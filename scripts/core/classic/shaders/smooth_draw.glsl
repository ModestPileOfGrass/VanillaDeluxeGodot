#[compute]
#version 450
// Step 2 of the Smooth look: draws a picture at `scale` times its size. Strong edges become clean curves (rules from
// step 1), colours that belong together flow into each other: every point is a B-spline of the 16 pixels around it that
// only counts those that look like the side of the edge it lies on.
layout(local_size_x = 16, local_size_y = 16) in;
layout(set = 0, binding = 0) uniform sampler2D source;
layout(set = 0, binding = 1) uniform usampler2D rules;
layout(set = 0, binding = 2, std430) readonly buffer List { uint item[]; };
layout(set = 0, binding = 3, rgba8) uniform writeonly image2D result;
layout(push_constant) uniform Push { ivec2 size; int scale; float softness; } p;

vec4 T(ivec2 q) { return texelFetch(source, (q + p.size) % p.size, 0); }
float dist(vec4 a, vec4 b) { return dot(abs(a - b), vec4(.30, .55, .15, 1.)); }
const vec4 Ao = vec4(1, -1, -1, 1), Bo = vec4(1, 1, -1, -1), Co = vec4(1.5, .5, -.5, .5), Bx = vec4(.5, 2, -.5, -2), Cx = vec4(1, 1, -.5, 0), By = vec4(2, .5, -2, -.5), Cy = vec4(2, 0, -1, .5);
bvec4 four(uint v) { return notEqual(uvec4(v) & uvec4(1, 2, 4, 8), uvec4(0)); }

vec4 side(ivec2 q, vec2 f) {  // colour of the area this point lies in, before the soft part
	vec4 E = T(q);
	uint r = texelFetch(rules, (q + p.size) % p.size, 0).r;
	if ((r & 0xffffu) == 0u) return E;
	vec4 fx = Ao * f.y + Bo * f.x, fl = Ao * f.y + Bx * f.x, fu = Ao * f.y + By * f.x;
	bvec4 e45i = four(r), e45 = four(r >> 4), e30 = four(r >> 8), e60 = four(r >> 12), px = four(r >> 16);
	const ivec2 h[4] = ivec2[](ivec2(0, 1), ivec2(1, 0), ivec2(0, -1), ivec2(-1, 0)), g[4] = ivec2[](ivec2(1, 0), ivec2(0, -1), ivec2(-1, 0), ivec2(0, 1));
	vec4 best = E;
	float far = 0.;
	for (int k = 0; k < 4; k++) {
		if (e45[k] && fx[k] > Co[k] || e45i[k] && fx[k] > Co[k] + .25 || e30[k] && fl[k] > Cx[k] || e60[k] && fu[k] > Cy[k]) {
			vec4 c = T(q + (px[k] ? g[k] : h[k]));
			float d = dist(E, c);
			if (d >= far) far = d, best = c;
		}
	}
	return best;
}

vec4 weights(float w) { float v = 1. - w; return vec4(v * v * v, 4. - 6. * w * w + 3. * w * w * w, 1. + 3. * w + 3. * w * w - 3. * w * w * w, w * w * w) / 6.; }

vec4 soft(vec2 at, vec4 c) {
	vec2 t = at - .5;
	ivec2 q = ivec2(floor(t));
	vec4 wx = weights(t.x - float(q.x)), wy = weights(t.y - float(q.y)), sum = vec4(0);
	float all = 0., k = 1. / (p.softness * p.softness);
	for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
		vec4 n = T(q + ivec2(x - 1, y - 1)), d = (n - c) * vec4(.8, 1., .6, 3.);
		float w = wx[x] * wy[y] * exp(-dot(d, d) * k);
		sum += n * w, all += w;
	}
	return mix(c, sum / max(all, 1e-5), clamp(all * 6., 0., 1.));
}

void main() {
	uint it = item[gl_WorkGroupID.y];
	ivec2 part = ivec2(int(gl_WorkGroupID.x) % p.scale, int(gl_WorkGroupID.x) / p.scale);
	ivec2 o = ivec2(it & 0xffffu, it >> 16) * 16 * p.scale + part * 16 + ivec2(gl_LocalInvocationID.xy);
	float s = 1. / float(p.scale);
	const vec2 at4[4] = vec2[](vec2(.125, .375), vec2(.625, .125), vec2(.875, .625), vec2(.375, .875));
	vec4 c[4];
	for (int k = 0; k < 4; k++) {
		vec2 at = (vec2(o) + at4[k]) * s;
		ivec2 q = ivec2(floor(at));
		c[k] = side(q, at - vec2(q));
	}
	vec4 sum = vec4(0);
	if (c[0] == c[1] && c[1] == c[2] && c[2] == c[3]) sum = soft((vec2(o) + .5) * s, c[0]);
	else for (int k = 0; k < 4; k++) sum += .25 * soft((vec2(o) + at4[k]) * s, c[k]);
	imageStore(result, o, sum);
}
