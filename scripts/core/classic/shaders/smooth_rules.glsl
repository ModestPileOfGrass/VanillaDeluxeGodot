#[compute]
#version 450
// Step 1 of the Smooth look: for every original pixel, which neighbour reaches into which of its corners, and how far.
// The rules are those of xBR level 2 (with transparency as part of the colour), MIT licence, Copyright (c) 2011-2022 Hyllian.
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
// permit persons to whom the Software is furnished to do so, subject to the following conditions:
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of
// the Software.
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
// THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
// TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
layout(local_size_x = 16, local_size_y = 16) in;
layout(set = 0, binding = 0) uniform sampler2D source;
layout(set = 0, binding = 1, r32ui) uniform writeonly uimage2D rules;
layout(set = 0, binding = 2, std430) readonly buffer List { uint item[]; };
layout(push_constant) uniform Push { ivec2 size; float equal; float pad; } p;

vec4 T(ivec2 q) { return texelFetch(source, (q + p.size) % p.size, 0); }
float dist(vec4 a, vec4 b) { return dot(abs(a - b), vec4(.30, .55, .15, 1.)); }
vec4 d4(mat4 a, mat4 b) { return vec4(dist(a[0], b[0]), dist(a[1], b[1]), dist(a[2], b[2]), dist(a[3], b[3])); }
vec4 eq(mat4 a, mat4 b) { return step(d4(a, b), vec4(p.equal)); }
vec4 ne(mat4 a, mat4 b) { return 1. - eq(a, b); }
vec4 df(mat4 a, mat4 b) { return vec4(a[0] != b[0], a[1] != b[1], a[2] != b[2], a[3] != b[3]); }
uint bits(vec4 v) { return (v.x > 0. ? 1u : 0u) | (v.y > 0. ? 2u : 0u) | (v.z > 0. ? 4u : 0u) | (v.w > 0. ? 8u : 0u); }

void main() {
	uint it = item[gl_WorkGroupID.y];
	ivec2 q = ivec2(it & 0xffffu, it >> 16) * 16 + ivec2(gl_LocalInvocationID.xy);
	vec4 A = T(q + ivec2(-1, -1)), B = T(q + ivec2(0, -1)), C = T(q + ivec2(1, -1)), D = T(q + ivec2(-1, 0)), E = T(q), F = T(q + ivec2(1, 0));
	vec4 G = T(q + ivec2(-1, 1)), H = T(q + ivec2(0, 1)), I = T(q + ivec2(1, 1));
	if (B == E && D == E && F == E && H == E) {
		imageStore(rules, q, uvec4(0u));
		return;
	}
	vec4 A1 = T(q + ivec2(-1, -2)), B1 = T(q + ivec2(0, -2)), C1 = T(q + ivec2(1, -2)), G5 = T(q + ivec2(-1, 2)), H5 = T(q + ivec2(0, 2)), I5 = T(q + ivec2(1, 2));
	vec4 A0 = T(q + ivec2(-2, -1)), D0 = T(q + ivec2(-2, 0)), G0 = T(q + ivec2(-2, 1)), C4 = T(q + ivec2(2, -1)), F4 = T(q + ivec2(2, 0)), I4 = T(q + ivec2(2, 1));
	mat4 b = mat4(B, D, H, F), c = mat4(C, A, G, I), d = mat4(D, H, F, B), e = mat4(E, E, E, E), f = mat4(F, B, D, H), g = mat4(G, I, C, A), h = mat4(H, F, B, D), i = mat4(I, C, A, G);
	mat4 i4 = mat4(I4, C1, A0, G5), i5 = mat4(I5, C4, A1, G0), h5 = mat4(H5, F4, B1, D0), f4 = mat4(F4, B1, D0, H5);
	vec4 r0 = df(e, f) * df(e, h);
	vec4 r1 = clamp(r0 * (ne(f, b) * ne(f, c) + ne(h, d) * ne(h, g) + eq(e, i) * (ne(f, f4) * ne(f, i4) + ne(h, h5) * ne(h, i5)) + eq(e, g) + eq(e, c)), 0., 1.);
	vec4 w1 = d4(e, c) + d4(e, g) + d4(i, h5) + d4(i, f4) + 4. * d4(h, f), w2 = d4(h, d) + d4(h, i5) + d4(f, i4) + d4(f, b) + 4. * d4(e, i);
	vec4 fg = d4(f, g), hc = d4(h, c);
	vec4 e45i = step(w1, w2) * r0;
	vec4 e45 = vec4(lessThan(w1, w2)) * r1 * (1. - e45i.yzwx * e45i.wxyz);
	vec4 e30 = step(2.3 * fg, hc) * df(e, g) * df(d, g) * e45 * (1. - e45i.yzwx) * eq(e, c);
	vec4 e60 = step(2.3 * hc, fg) * df(e, c) * df(b, c) * e45 * (1. - e45i.wxyz) * eq(e, g);
	vec4 px = step(d4(e, f), d4(e, h));
	imageStore(rules, q, uvec4(bits(e45i) | bits(e45) << 4 | bits(e30) << 8 | bits(e60) << 12 | bits(px) << 16 | 1u << 20));
}
