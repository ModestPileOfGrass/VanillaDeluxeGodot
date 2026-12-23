// Shared part of all character shaders (scripts/core/hd/wii). The part that differs per material is written by tev.gd,
// gx2_material.gd or plain_material.gd.
//
// Poses come from one table per model, a float texture shared by all instances. A row is one frame: 3 texels per bone,
// xyz = rows of the turned basis, w = place of the joint. Row 0 is the pose without animation, row 1 has the joints'
// places in the bind pose. An instance only says which rows it wants, so hundreds of them cost nothing on the CPU.
uniform sampler2DArray hd_pose : filter_nearest, repeat_disable;
instance uniform vec4 hd_a : instance_index(0) = vec4(0.0);      // row, next row, how far between them
instance uniform vec4 hd_b : instance_index(1) = vec4(0.0);      // the same for a second animation, w = its share 0..1
instance uniform vec4 hd_m : instance_index(2) = vec4(2.0, 2.0, 0.0, 0.0);  // rows of the material values, w: alpha - 1
instance uniform vec4 hd_tint : instance_index(3) = vec4(1.0);   // colour factor, a = extra own light
instance uniform vec4 hd_flash : instance_index(4) = vec4(0.0);  // mixed over everything, a = how much
instance uniform vec4 hd_fx : instance_index(5) = vec4(0.0);     // x star power 0..1, y frozen 0..1, z melt from below 0..1

uniform float hd_rough = 0.62;
uniform float hd_shine = 0.35;
uniform float hd_metal = 0.0;
uniform float hd_rim = 0.25;
uniform float hd_wrap_light = 0.0;
uniform float hd_glow = 0.0;       // 1 = shows its own colour without light
uniform float hd_crisp = 1.0;      // 0 = plain filtering, 1 = clean edges when a picture is shown larger than it is

vec4 hd_cell(int x, int row) {
	return texelFetch(hd_pose, ivec3(x, row & 255, row >> 8), 0);
}

// One bone: basis columns and joint place. Lengths are kept while blending, so limbs do not shrink in between.
void hd_bone(int bone, out mat3 basis, out vec3 joint) {
	int x = bone * 3;
	vec4 r0 = hd_cell(x, int(hd_a.x)), r1 = hd_cell(x + 1, int(hd_a.x)), r2 = hd_cell(x + 2, int(hd_a.x));
	basis = transpose(mat3(r0.xyz, r1.xyz, r2.xyz));
	joint = vec3(r0.w, r1.w, r2.w);
	vec3 size = vec3(length(basis[0]), length(basis[1]), length(basis[2]));
	bool mixed = false;
	if (hd_a.z > 0.0) {
		r0 = hd_cell(x, int(hd_a.y)); r1 = hd_cell(x + 1, int(hd_a.y)); r2 = hd_cell(x + 2, int(hd_a.y));
		mat3 m = transpose(mat3(r0.xyz, r1.xyz, r2.xyz));
		size = mix(size, vec3(length(m[0]), length(m[1]), length(m[2])), hd_a.z);
		basis = basis * (1.0 - hd_a.z) + m * hd_a.z;
		joint = mix(joint, vec3(r0.w, r1.w, r2.w), hd_a.z);
		mixed = true;
	}
	if (hd_b.w > 0.0) {
		vec4 s0 = hd_cell(x, int(hd_b.x)), s1 = hd_cell(x + 1, int(hd_b.x)), s2 = hd_cell(x + 2, int(hd_b.x));
		if (hd_b.z > 0.0) {
			s0 = mix(s0, hd_cell(x, int(hd_b.y)), hd_b.z);
			s1 = mix(s1, hd_cell(x + 1, int(hd_b.y)), hd_b.z);
			s2 = mix(s2, hd_cell(x + 2, int(hd_b.y)), hd_b.z);
		}
		mat3 m = transpose(mat3(s0.xyz, s1.xyz, s2.xyz));
		size = mix(size, vec3(length(m[0]), length(m[1]), length(m[2])), hd_b.w);
		basis = basis * (1.0 - hd_b.w) + m * hd_b.w;
		joint = mix(joint, vec3(s0.w, s1.w, s2.w), hd_b.w);
		mixed = true;
	}
	if (mixed) {
		for (int i = 0; i < 3; i++) {
			float l = length(basis[i]);
			if (l > 0.02 * size[i]) basis[i] *= size[i] / l;
		}
	}
}

// hidden: number of a cell in the material rows that says whether this part is drawn, -1 = always
void hd_skin(vec4 bones, vec4 weights, int hidden, inout vec3 v, inout vec3 n) {
	ivec4 b = ivec4(round(bones * 255.0));
	vec3 at = vec3(0.0);
	mat3 turn = mat3(0.0);
	for (int i = 0; i < 4; i++) {
		if (weights[i] <= 0.0) continue;
		mat3 basis; vec3 joint;
		hd_bone(b[i], basis, joint);
		at += weights[i] * (basis * (v - hd_cell(b[i], 1).xyz) + joint);
		turn += weights[i] * basis;
	}
	v = at;
	vec3 up = mat3(cross(turn[1], turn[2]), cross(turn[2], turn[0]), cross(turn[0], turn[1])) * n;
	n = dot(up, up) > 1e-12 ? normalize(up) : vec3(0.0, 0.0, 1.0);
	if (hidden >= 0 && hd_cell(hidden, int(hd_m.x)).x < 0.5) v = vec3(0.0);
}

vec4 hd_value(int cell) {
	return mix(hd_cell(cell, int(hd_m.x)), hd_cell(cell, int(hd_m.y)), hd_m.z);
}

vec2 hd_wrap(vec2 uv, ivec2 mode, vec2 size) {   // 0 stop at the edge, 1 repeat, 2 mirror
	vec2 edge = 0.5 / size;
	vec2 m = 1.0 - abs(1.0 - mod(uv, 2.0));
	return vec2(mode.x == 0 ? clamp(uv.x, edge.x, 1.0 - edge.x) : mode.x == 2 ? clamp(m.x, edge.x, 1.0 - edge.x) : uv.x,
		mode.y == 0 ? clamp(uv.y, edge.y, 1.0 - edge.y) : mode.y == 2 ? clamp(m.y, edge.y, 1.0 - edge.y) : uv.y);
}

// Picture lookup. Shown smaller than it is: normal filtering. Shown larger: smooth curve through the texels, and where
// two colours meet the step is drawn as narrow as the screen allows, so drawn eyes and letters stay clean at any size.
vec4 hd_tex(sampler2D t, vec2 uv, ivec2 mode) {
	vec2 size = vec2(textureSize(t, 0));
	vec2 dx = dFdx(uv), dy = dFdy(uv);
	float texels = max(length(dx * size), length(dy * size));   // texels per screen pixel
	vec4 plain = textureGrad(t, hd_wrap(uv, mode, size), dx, dy);
	float big = clamp((1.0 - texels) * 2.0, 0.0, 1.0) * hd_crisp;
	if (big <= 0.0) return plain;
	vec2 p = uv * size - 0.5;
	vec2 f = fract(p);
	vec2 c = floor(p) + 0.5;
	vec2 w0 = (1.0 - f) * (1.0 - f) * (1.0 - f) / 6.0, w3 = f * f * f / 6.0;
	vec2 w1 = 2.0 / 3.0 - 0.5 * f * f * (2.0 - f), w2 = 1.0 - w0 - w1 - w3;
	vec4 sum = vec4(0.0);
	vec4 lo = vec4(10.0), hi = vec4(-10.0);
	float low = 10.0, high = -10.0;
	for (int y = -1; y <= 2; y++) {
		float wy = y == -1 ? w0.y : y == 0 ? w1.y : y == 1 ? w2.y : w3.y;
		for (int x = -1; x <= 2; x++) {
			float wx = x == -1 ? w0.x : x == 0 ? w1.x : x == 1 ? w2.x : w3.x;
			vec4 s = textureLod(t, hd_wrap((c + vec2(float(x), float(y))) / size, mode, size), 0.0);
			sum += s * (wx * wy);
			float l = dot(s, vec4(0.3, 0.55, 0.15, 0.5));
			if (l < low) { low = l; lo = s; }
			if (l > high) { high = l; hi = s; }
		}
	}
	vec4 axis = hi - lo;
	float len = dot(axis, axis);
	if (len > 0.0025) {
		float at = clamp(dot(sum - lo, axis) / len, 0.0, 1.0);
		float wide = clamp(texels * 0.75, 0.06, 0.5);
		float sharp = smoothstep(0.5 - wide, 0.5 + wide, at);
		float edge = smoothstep(0.0025, 0.12, len);          // soft shading stays soft
		sum += axis * (sharp - at) * edge * 0.85;
	}
	return mix(plain, sum, big);
}

vec3 hd_linear(vec3 c) {
	c = clamp(c, 0.0, 1.0);
	return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
}

vec3 hd_star(float t) {   // colours running through while star power is on
	return 0.5 + 0.5 * cos(6.2832 * (t + vec3(0.0, 0.33, 0.67)));
}

bool hd_faded(vec2 pixel) {   // solid parts fade as a fine pattern, so they keep their depth and shadow
	if (hd_m.w >= 0.0) return false;
	int x = int(pixel.x) & 3, y = int(pixel.y) & 3;
	return 1.0 + hd_m.w < (float((x * 2 + y * 3 + (x ^ y)) & 7) + 0.5) / 8.0;
}
