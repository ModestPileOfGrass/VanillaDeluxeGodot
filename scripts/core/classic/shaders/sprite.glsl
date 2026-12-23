#[vertex]
#version 450
// Sprites as squares, back to front, into a picture of the output's size.
layout(set = 0, binding = 0, std430) readonly buffer Block { uint b[]; };
layout(push_constant) uniform Push { vec2 to_clip; float k; float t; vec2 cam; float zoom; float origin; vec2 snap; int at; uint pick; vec2 atlas_size; float pixels; float no_counters; } p;
layout(location = 0) out vec2 uv;
layout(location = 1) flat out vec4 rect;
layout(location = 2) flat out float alpha;
int I(int n) { return int(b[p.at + gl_InstanceIndex * 24 + n]); }
float F(int n) { return uintBitsToFloat(b[p.at + gl_InstanceIndex * 24 + n]); }
void main() {
	uint flags = uint(I(10));
	uint kind = (uint(I(11)) & 3u) | ((flags & 4u) != 0u ? 4u : 0u);  // priority, see-through
	bool mask = (flags & 8u) != 0u;
	if (p.pick == 8u ? !mask : mask || kind != p.pick) { gl_Position = vec4(2, 2, 0, 1); return; }
	vec2 now = vec2(I(4), I(5)) / 4096., before = vec2(I(6), I(7)) / 4096., at = mix(before, now, p.t);
	bool screen = (flags & 1u) != 0u;
	// Coins and time of the game, when the player's own counters stand at the borders of the wide picture
	if (p.no_counters > 0. && screen && now.y + float(I(9)) <= 24. && abs(now.x + float(I(8)) * .5 - 128.) > 32.) { gl_Position = vec4(2, 2, 0, 1); return; }
	float zoom = screen ? 1. : p.zoom;
	at = screen ? at : (at - p.cam) / p.zoom;
	at.x += p.origin;
	vec2 box = vec2(I(8), I(9)), size = vec2(I(2), I(3));
	vec2 o = at * p.k + (screen ? vec2(0) : p.snap);
	bool affine = (flags & 2u) != 0u;
	if (!affine) o = floor(o + .5);  // whole output pixels: always equally sharp
	vec2 c = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
	float grow = affine ? 0. : .5;   // DS pixels around it, for the soft rim
	vec2 e = c * (box + 2. * grow) - grow;
	uv = e;
	if (affine) {
		vec4 m = mix(vec4(F(16), F(17), F(18), F(19)), vec4(F(12), F(13), F(14), F(15)), p.t);  // pa pb pc pd
		vec2 d = e - box * .5;
		uv = vec2(m.x * d.x + m.y * d.y, m.z * d.x + m.w * d.y) + size * .5;
	}
	uv += vec2(I(0), I(1));
	rect = vec4(vec2(I(0), I(1)) - .5, vec2(I(0), I(1)) + size + .5);
	alpha = F(20);
	gl_Position = vec4((o + e * p.k / zoom) * p.to_clip - 1., 0, 1);
}
#[fragment]
#version 450
layout(set = 0, binding = 1) uniform sampler2D atlas;
layout(set = 0, binding = 2) uniform sampler2D pixels;
layout(push_constant) uniform Push { vec2 to_clip; float k; float t; vec2 cam; float zoom; float origin; vec2 snap; int at; uint pick; vec2 atlas_size; float pixels_on; float pad; } p;
layout(location = 0) in vec2 uv;
layout(location = 1) flat in vec4 rect;
layout(location = 2) flat in float alpha;
layout(location = 0) out vec4 result;
void main() {
	if (any(lessThan(uv, rect.xy)) || any(greaterThan(uv, rect.zw))) discard;
	if (p.pixels_on > 0.) {
		vec2 e = uv - .5, f = fract(e), w = max(fwidth(uv), 1e-4);
		e = floor(e) + clamp((f - .5) / w + .5, 0., 1.) + .5;
		result = texture(pixels, e / p.atlas_size) * alpha;
	} else result = texture(atlas, uv / p.atlas_size) * alpha;
}
