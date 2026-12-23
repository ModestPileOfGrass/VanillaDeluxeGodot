#[vertex]
#version 450
// The DS 3D picture, drawn by the graphics card at full size from the polygons of the frame block.
layout(set = 0, binding = 0, std430) readonly buffer Block { uint b[]; };
layout(set = 0, binding = 1, std140) uniform View { vec4 place; vec4 time; ivec4 at; vec4 fog_color; vec4 fog_range; vec4 fog_table[9]; uvec4 toon[8]; } v;
layout(push_constant) uniform Push { int first; uint flags; uint mode; float alpha; ivec4 tex; int wrap_s; int wrap_t; float samples; float pad1; } p;
layout(location = 0) out vec4 color;
layout(location = 1) out vec2 uv;
layout(location = 2) flat out vec4 rect;
layout(location = 3) out float depth;
vec4 f4(uint a) { return uintBitsToFloat(uvec4(b[a], b[a + 1u], b[a + 2u], b[a + 3u])); }
void main() {
	uint i = b[v.at.y + p.first + gl_VertexIndex], a = uint(v.at.x) + i * 16u;
	float t = v.time.x;
	vec4 clip = mix(f4(a + 4u), f4(a), t);
	vec4 q = f4(a + 8u);
	uv = mix(q.zw, q.xy, t);
	color = mix(unpackUnorm4x8(b[a + 13u]), unpackUnorm4x8(b[a + 12u]), t);
	rect = vec4(b[a + 14u] & 0xffffu, b[a + 14u] >> 16, b[a + 15u] & 0xffffu, b[a + 15u] >> 16);
	depth = v.fog_range.w > 0. ? clip.w / 4096. : clip.z / clip.w;
	// place: scale and shift of the picture on the screen
	gl_Position = vec4(clip.x * v.place.x + clip.w * v.place.z, -clip.y * v.place.y + clip.w * v.place.w, clip.z, clip.w);
}
#[fragment]
#version 450
layout(set = 0, binding = 1, std140) uniform View { vec4 place; vec4 time; ivec4 at; vec4 fog_color; vec4 fog_range; vec4 fog_table[9]; uvec4 toon[8]; } v;
layout(set = 0, binding = 2) uniform sampler2D atlas;   // drawn textures, colour already times alpha
layout(set = 0, binding = 3) uniform sampler2D pixels;  // the original texels
layout(push_constant) uniform Push { int first; uint flags; uint mode; float alpha; ivec4 tex; int wrap_s; int wrap_t; float samples; float pad1; } p;
layout(location = 0) in vec4 color;
layout(location = 1) in vec2 uv;
layout(location = 2) flat in vec4 rect;
layout(location = 3) in float depth;
layout(location = 0) out vec4 result;
float wrap(float x, float size, int how) {
	if (how == 0) return clamp(x, 0., size);
	if (how == 1) return x - floor(x / size) * size;
	x -= floor(x / (2. * size)) * 2. * size;
	return x > size ? 2. * size - x : x;
}
void main() {
	vec4 c = vec4(color.rgb, 1.);
	if (p.tex.z > 0) {
		vec2 q = uv;
		if ((p.flags & 16u) != 0u) q = clamp(q, rect.xy + .25, rect.zw - .25);
		q = vec2(wrap(q.x, float(p.tex.z), p.wrap_s), wrap(q.y, float(p.tex.w), p.wrap_t)) + vec2(p.tex.xy);
		vec4 t;
		if (v.time.y > 0.) {  // clean pixels: one soft output pixel between two texels
			vec2 w = max(fwidth(uv), 1e-4), e = q - .5, f = fract(e);
			e = floor(e) + clamp((f - .5) / w + .5, 0., 1.) + .5;
			t = texture(pixels, e / vec2(textureSize(pixels, 0)));
		} else t = texture(atlas, q / vec2(textureSize(pixels, 0)));
		if (p.mode == 1u) c.rgb = c.rgb * (1. - t.a) + t.rgb;                       // decal
		else if (p.mode == 2u || p.mode == 3u) {                                     // toon, highlight
			uint k = uint(color.r * 31. + .5);
			vec3 m = unpackUnorm4x8(v.toon[k / 4u][k % 4u]).rgb;
			c = p.mode == 2u ? vec4(t.rgb * m, t.a) : vec4(min(t.rgb * color.r + m * t.a, vec3(t.a)), t.a);
		} else c = vec4(t.rgb * color.rgb, t.a);
	}
	c *= p.alpha;
	if (v.fog_range.y > 0. && (p.flags & 2u) != 0u) {
		float s = clamp((depth - v.fog_range.x) / v.fog_range.y, 0., 32.);
		int i = int(s), j = min(i + 1, 32);
		float d = mix(v.fog_table[i / 4][i % 4], v.fog_table[j / 4][j % 4], s - float(i));
		vec4 f = vec4(v.fog_color.rgb * v.fog_color.a, v.fog_color.a);
		c = v.fog_range.z > 0. ? c * mix(1., v.fog_color.a, d) : mix(c, f * c.a, d);
	}
	if (c.a <= .004) discard;
	// Cut-out pictures: alpha decides how many samples are covered, a covered sample gets the full colour
	if (p.samples > 1.) c.rgb /= c.a;
	result = c;
}
