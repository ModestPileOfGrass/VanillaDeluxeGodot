#[compute]
#version 450
// Writes the triangles of one mesh into the big list that the ray tracing structures are built from, posed exactly as the
// engine's vertex shaders do it.
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, std430) readonly buffer A { float points[]; };
layout(set = 0, binding = 1, std430) readonly buffer B { uint order[]; };
layout(set = 0, binding = 2, std430) readonly buffer C { uint looks[]; };      // the engine's attribute buffer
layout(set = 0, binding = 3, std430) readonly buffer D { float places[]; };    // rows of a 3x4 matrix, then maybe a colour
layout(set = 0, binding = 4, std430) writeonly buffer E { float corners[]; };
layout(set = 0, binding = 5, std430) writeonly buffer F { uint colours[]; };
layout(set = 0, binding = 6) uniform sampler2DArray pose;
layout(push_constant, std430) uniform P {
	int count, many, stride, first;
	int kind, look_stride, colour_at, custom_at;     // kind: 0 still or coin, 1 character, 2 DS model, 9 nothing
	int index, hidden, by_vertex, a_;                // index: 0 none, 1 short, 2 long
	vec4 colour;
	vec4 a;                                          // character: hd_a. DS model: place now, w = moment 0..1
	vec4 b;                                          // character: hd_b. DS model: place one step ago
	float shown_row;                                 // character: hd_m.x
	int point0, order0, look0;                       // first number of this mesh in shared buffers
};
const int SKIN = 1, PIECES = 2, NOTHING = 9;

vec4 cell(int x, int row) { return texelFetch(pose, ivec3(x, row & 255, row >> 8), 0); }

// The same as hd_bone() in ../../wii/shaders/hd_char.gdshaderinc
void bone_of(int bone, out mat3 basis, out vec3 joint) {
	int x = bone * 3;
	vec4 r0 = cell(x, int(a.x)), r1 = cell(x + 1, int(a.x)), r2 = cell(x + 2, int(a.x));
	basis = transpose(mat3(r0.xyz, r1.xyz, r2.xyz));
	joint = vec3(r0.w, r1.w, r2.w);
	vec3 size = vec3(length(basis[0]), length(basis[1]), length(basis[2]));
	bool mixed = false;
	if (a.z > 0.0) {
		r0 = cell(x, int(a.y)); r1 = cell(x + 1, int(a.y)); r2 = cell(x + 2, int(a.y));
		mat3 m = transpose(mat3(r0.xyz, r1.xyz, r2.xyz));
		size = mix(size, vec3(length(m[0]), length(m[1]), length(m[2])), a.z);
		basis = basis * (1.0 - a.z) + m * a.z;
		joint = mix(joint, vec3(r0.w, r1.w, r2.w), a.z);
		mixed = true;
	}
	if (b.w > 0.0) {
		vec4 s0 = cell(x, int(b.x)), s1 = cell(x + 1, int(b.x)), s2 = cell(x + 2, int(b.x));
		if (b.z > 0.0) {
			s0 = mix(s0, cell(x, int(b.y)), b.z);
			s1 = mix(s1, cell(x + 1, int(b.y)), b.z);
			s2 = mix(s2, cell(x + 2, int(b.y)), b.z);
		}
		mat3 m = transpose(mat3(s0.xyz, s1.xyz, s2.xyz));
		size = mix(size, vec3(length(m[0]), length(m[1]), length(m[2])), b.w);
		basis = basis * (1.0 - b.w) + m * b.w;
		joint = mix(joint, vec3(s0.w, s1.w, s2.w), b.w);
		mixed = true;
	}
	if (mixed) for (int i = 0; i < 3; i++) {
		float l = length(basis[i]);
		if (l > 0.02 * size[i]) basis[i] *= size[i] / l;
	}
}

vec3 skin(vec3 v, uint look) {
	uvec4 bones = (uvec4(looks[look + uint(custom_at)]) >> uvec4(0, 8, 16, 24)) & 255u;
	vec4 weights = unpackUnorm4x8(looks[look + uint(custom_at) + 1u]);
	vec3 at = vec3(0.0);
	for (int i = 0; i < 4; i++) {
		if (weights[i] <= 0.0) continue;
		mat3 basis; vec3 joint;
		bone_of(int(bones[i]), basis, joint);
		at += weights[i] * (basis * (v - cell(int(bones[i]), 1).xyz) + joint);
	}
	return at;
}

void main() {
	int i = int(gl_WorkGroupID.x * 4096 + gl_WorkGroupID.y * 64 + gl_LocalInvocationID.x);
	if (i >= count * many) return;
	int t = i % count, o = i / count * stride, out_at = (first + i) * 9;
	if (kind == NOTHING || (kind == SKIN && hidden >= 0 && cell(hidden, int(shown_row)).x < 0.5)) {
		float none = uintBitsToFloat(0x7fc00000u);   // a triangle that is not a number does not take part
		for (int k = 0; k < 9; k++) corners[out_at + k] = none;
		colours[first + i] = 0u;
		return;
	}
	vec4 r0 = vec4(places[o], places[o + 1], places[o + 2], places[o + 3]);
	vec4 r1 = vec4(places[o + 4], places[o + 5], places[o + 6], places[o + 7]);
	vec4 r2 = vec4(places[o + 8], places[o + 9], places[o + 10], places[o + 11]);
	vec3 sum = vec3(0.0);
	for (int k = 0; k < 3; k++) {
		int n = order0 + t * 3 + k;
		uint v = index == 0 ? uint(n) : index == 2 ? order[n] : (order[n >> 1] >> ((n & 1) * 16)) & 0xffffu;
		int q = point0 + int(v) * 3;
		uint look = uint(look0) + v * uint(look_stride);
		vec3 p = vec3(points[q], points[q + 1], points[q + 2]);
		if (kind == SKIN) p = skin(p, look);
		else if (kind == PIECES) {
			vec3 before = vec3(uintBitsToFloat(looks[look + uint(custom_at)]), uintBitsToFloat(looks[look + uint(custom_at) + 1u]), uintBitsToFloat(looks[look + uint(custom_at) + 2u]));
			p = mix(before + b.xyz, p + a.xyz, a.w);
		} else p = vec3(dot(r0, vec4(p, 1.0)), dot(r1, vec4(p, 1.0)), dot(r2, vec4(p, 1.0)));
		corners[out_at + k * 3] = p.x;
		corners[out_at + k * 3 + 1] = p.y;
		corners[out_at + k * 3 + 2] = p.z;
		sum += colour_at >= 0 ? pow(unpackUnorm4x8(looks[look + uint(colour_at)]).rgb, vec3(2.2)) / 3.0 : vec3(1.0 / 3.0);
	}
	vec3 c = by_vertex != 0 ? colour.rgb * sum : colour.rgb;
	colours[first + i] = packUnorm4x8(vec4(sqrt(clamp(c, 0.0, 1.0)), 1.0));
}
