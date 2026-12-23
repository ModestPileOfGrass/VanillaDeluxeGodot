#[compute]
#version 450
// Last step of the Redrawn look: the network's brightness on the colours and outlines of the Smooth look.
layout(local_size_x = 16, local_size_y = 16) in;
layout(set = 0, binding = 0, std430) readonly buffer List { uint item[]; };
layout(set = 0, binding = 1, std430) readonly buffer Light { float light[]; };
layout(set = 0, binding = 2, rgba8) uniform image2D result;
layout(push_constant) uniform Push { int scale; float strength; int pad0; int pad1; } p;
vec4 weights(float t) {  // Catmull-Rom
	float a = t * t, b = a * t;
	return vec4(-.5 * b + a - .5 * t, 1.5 * b - 2.5 * a + 1., -1.5 * b + 2. * a + .5 * t, .5 * b - .5 * a);
}
void main() {
	uint it = item[gl_WorkGroupID.y];
	ivec2 q = ivec2(int(gl_WorkGroupID.x) % p.scale, int(gl_WorkGroupID.x) / p.scale) * 16 + ivec2(gl_LocalInvocationID.xy);
	ivec2 o = ivec2(it & 0xffffu, it >> 16) * 16 * p.scale + q;
	vec4 c = imageLoad(result, o);
	if (c.a == 0.) return;
	vec2 at = (vec2(q) + .5) * 4. / float(p.scale) + 1.5;  // 68 x 68 values, 2 of them outside on every side
	ivec2 i = ivec2(floor(at));
	vec4 wx = weights(at.x - float(i.x)), wy = weights(at.y - float(i.y));
	int base = int(gl_WorkGroupID.y) * 68 * 68;
	float l = 0., low = 1., high = 0.;
	for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
		ivec2 n = clamp(i + ivec2(x - 1, y - 1), ivec2(0), ivec2(67));
		float v = light[base + n.y * 68 + n.x];
		l += wx[x] * wy[y] * v;
		if (x > 0 && x < 3 && y > 0 && y < 3) low = min(low, v), high = max(high, v);
	}
	l = clamp(l, low, high);
	vec3 own = c.rgb / c.a;
	own = clamp(own + (l - dot(own, vec3(.299, .587, .114))) * p.strength, 0., 1.);
	imageStore(result, o, vec4(own * c.a, c.a));
}
