#[compute]
#version 450
// The network: ArtCNN C4F16 DN, MIT licence, Copyright (c) 2024 Joao Chrisostomo, Kacper Michajlow. It doubles the
// brightness picture; it runs twice, so its result has 4 times the size. Every changed block of 16 x 16 pixels gets a
// small square of its own with enough surroundings.
//   step 0  brightness of the block and 11 pixels around it          38 x 38
//   step 1  first layer      step 2  middle layers      step 3  last layer and doubling
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0) uniform sampler2D source;
layout(set = 0, binding = 1, std430) readonly buffer List { uint item[]; };
layout(set = 0, binding = 2, std430) readonly buffer Weights { vec4 w[]; };
layout(set = 0, binding = 3, std430) buffer Light { float light[]; };     // brightness squares, MAX_SIDE^2 each
layout(set = 0, binding = 4, std430) buffer Features { uvec4 f[]; };      // 3 sets of squares, 16 half numbers per pixel
layout(push_constant) uniform Push { ivec2 size; int step; int side; int from; int to; int at; int most; } p;  // step: + 8 = cut off below 0
const int MAX_LIGHT = 68 * 68, MAX_SIDE = 48 * 48;
const vec3 LUMA = vec3(.299, .587, .114);

vec4 T(ivec2 q) { return texelFetch(source, (q + p.size) % p.size, 0); }
int cell(int set, ivec2 q) {
	q = clamp(q, ivec2(0), ivec2(p.side - 1));
	return ((set * p.most + int(gl_WorkGroupID.y)) * MAX_SIDE + q.y * p.side + q.x) * 2;
}
void load(int set, ivec2 q, out vec4 a[4]) {
	int i = cell(set, q);
	uvec4 u = f[i], v = f[i + 1];
	a[0] = vec4(unpackHalf2x16(u.x), unpackHalf2x16(u.y)), a[1] = vec4(unpackHalf2x16(u.z), unpackHalf2x16(u.w));
	a[2] = vec4(unpackHalf2x16(v.x), unpackHalf2x16(v.y)), a[3] = vec4(unpackHalf2x16(v.z), unpackHalf2x16(v.w));
}
void store(int set, ivec2 q, vec4 a[4]) {
	int i = cell(set, q);
	f[i] = uvec4(packHalf2x16(a[0].xy), packHalf2x16(a[0].zw), packHalf2x16(a[1].xy), packHalf2x16(a[1].zw));
	f[i + 1] = uvec4(packHalf2x16(a[2].xy), packHalf2x16(a[2].zw), packHalf2x16(a[3].xy), packHalf2x16(a[3].zw));
}

void main() {
	int groups = (p.side + 7) / 8, tile = int(gl_WorkGroupID.y), base = tile * MAX_LIGHT;
	ivec2 q = ivec2(int(gl_WorkGroupID.x) % groups, int(gl_WorkGroupID.x) / groups) * 8 + ivec2(gl_LocalInvocationID.xy);
	if (any(greaterThanEqual(q, ivec2(p.side)))) return;
	if (p.step == 0) {
		ivec2 at = ivec2(item[tile] & 0xffffu, item[tile] >> 16) * 16 + q - 11;
		vec4 c = T(at);
		if (c.a < 1.) {  // where nothing is, the colours of the neighbours go on: no dark rims
			c *= 4.;
			for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) c += T(at + ivec2(x, y)) / float(1 + x * x + y * y);
		}
		light[base + q.y * p.side + q.x] = c.a > 0. ? dot(c.rgb, LUMA) / c.a : 0.;
		return;
	}
	if (p.step == 1) {
		float l[9];
		for (int k = 0; k < 9; k++) {
			ivec2 n = clamp(q + ivec2(k % 3 - 1, k / 3 - 1), ivec2(0), ivec2(p.side - 1));
			l[k] = light[base + n.y * p.side + n.x];
		}
		vec4 r[4];
		for (int o = 0; o < 4; o++) {
			int a = p.at + o * 10;
			r[o] = w[a];
			for (int k = 0; k < 9; k++) r[o] += w[a + 1 + k] * l[k];
		}
		store(p.to, q, r);
		return;
	}
	int step = p.step & 7;
	vec4 n[36];
	for (int k = 0; k < 9; k++) {
		vec4 a[4];
		load(p.from, q + ivec2(k % 3 - 1, k / 3 - 1), a);
		if (step == 3) {
			vec4 s[4];
			load(2, q + ivec2(k % 3 - 1, k / 3 - 1), s);  // the first layer once more
			for (int i = 0; i < 4; i++) a[i] += s[i];
		}
		for (int i = 0; i < 4; i++) n[k * 4 + i] = a[i];
	}
	if (step == 2) {
		vec4 r[4];
		for (int o = 0; o < 4; o++) {
			int a = p.at + o * 145;
			vec4 s = w[a++];
			for (int k = 0; k < 36; k++, a += 4) s += mat4(w[a], w[a + 1], w[a + 2], w[a + 3]) * n[k];
			r[o] = p.step > 8 ? max(s, 0.) : s;
		}
		store(p.to, q, r);
		return;
	}
	vec4 s = w[p.at];
	int a = p.at + 1;
	for (int k = 0; k < 36; k++, a += 4) s += mat4(w[a], w[a + 1], w[a + 2], w[a + 3]) * n[k];
	// Only the middle is right: 7 pixels at the border have seen the end of the square
	ivec2 m = (q - 7) * 2;
	int side = (p.side - 14) * 2;
	if (any(lessThan(m, ivec2(0))) || any(greaterThanEqual(m, ivec2(side)))) return;
	for (int k = 0; k < 4; k++) light[base + (m.y + k / 2) * side + m.x + k % 2] = clamp(s[k], 0., 1.);
}
