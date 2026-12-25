#[compute]
#version 450
// Puts backgrounds, sprites and the 3D picture together at the output's size, with the DS rules for order, windows,
// blending and brightness. Every part keeps its soft edges.
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0, std430) readonly buffer Block { uint b[]; };
layout(set = 0, binding = 1, std140) uniform View {
	vec4 screen;         // width, height, output pixels per DS pixel, origin (DS pixels left of the original corner)
	vec4 time;           // moment, clean pixels, 1 = not wider than the DS
	ivec4 at;            // lines, backdrop colour
	vec4 layer_pos[4];   // picture position at the original corner (already snapped), 1 / size
	vec4 layer_mat[4];
	ivec4 layer_info[4]; // 0 off, 1 3D, 2 picture; priority; line table; wrap
	ivec4 layer_size[4]; // stored w, h, picture w, h
	vec4 slide;          // per layer: scenery that follows the camera only in part moves less at the end of a zone
	vec4 edge;           // first and last DS column that shows something, black cover of a screen change, exact DS picture
	uvec4 have;          // bits: which sprite pictures exist (priority | see-through << 2), bit 8 mask
} v;
layout(set = 0, binding = 2) uniform sampler2D drawn[4];
layout(set = 0, binding = 3) uniform sampler2D source[4];
layout(set = 0, binding = 4) uniform sampler2D poly;
layout(set = 0, binding = 5) uniform sampler2D sprites[9];
layout(set = 0, binding = 6, rgba8) uniform writeonly image2D result;
layout(set = 0, binding = 7, std430) readonly buffer Exact { uint exact[]; };  // the DS picture, 256 x 192

vec2 line_pos(int table, int l) {  // picture position at the left end of a DS line
	int i = table + l * 4;
	return mix(vec2(uintBitsToFloat(b[i + 2]), uintBitsToFloat(b[i + 3])), vec2(uintBitsToFloat(b[i]), uintBitsToFloat(b[i + 1])), v.time.x);
}

vec4 background(int n, vec2 ds, float up) {  // up: so many times finer than the pixels, for the distance
	ds.x += v.slide[n];
	vec2 at;
	vec4 m = v.layer_mat[n];
	int table = v.layer_info[n].z;
	if (table > 0) {
		float y = clamp(ds.y, 0., 191.999);
		int l = int(y);
		at = line_pos(table, l);
		if (v.time.y > 0. && m.x == 1. && (int(v.time.w) >> n & 1) == 0) at = floor(at + 1e-4);
		at += vec2(m.x * ds.x, y - float(l) + m.z * ds.x);
		if (v.time.y == 0.) {  // waves are smooth between two lines; bands that move at different speeds stay apart
			int o = int(clamp(y - .5, 0., 190.));
			vec2 p0 = line_pos(table, o), p1 = line_pos(table, o + 1);
			if (abs(p0.x - p1.x) < 1.6 && abs(p1.y - p0.y - 1.) < 1.6) at = mix(p0, p1, y - .5 - float(o)) + vec2(m.x * ds.x, .5 + m.z * ds.x);
		}
	} else at = v.layer_pos[n].xy + vec2(m.x * ds.x + m.y * ds.y, m.z * ds.x + m.w * ds.y);
	if (v.layer_info[n].w == 0 && (any(lessThan(at, vec2(0))) || any(greaterThanEqual(at, vec2(v.layer_size[n].zw))))) return vec4(0);
	if (v.time.y > 0.) {
		float k = v.screen.z * up / max(length(m.xz), 1e-3);
		vec2 e = at - .5, f = fract(e);
		e = floor(e) + clamp((f - .5) * k + .5, 0., 1.) + .5;
		return textureLod(source[n], e * v.layer_pos[n].zw, 0.);
	}
	return textureLod(drawn[n], at * v.layer_pos[n].zw, 0.);
}

bool in_window(uint w0, uint w1, float x) {
	return x >= float(w0 & 0xffffu) && x < float(w0 >> 16) || x >= float(w1 & 0xffffu) && x < float(w1 >> 16);
}

void main() {
	ivec2 full = ivec2(gl_GlobalInvocationID.xy);
	int up = max(int(v.have.y), 1);
	ivec2 q = full / up;
	if (any(greaterThanEqual(vec2(q), v.screen.xy))) return;
	vec2 ds = (vec2(q) + .5) / v.screen.z;
	ds.x -= v.screen.w;
	if (ds.x < v.edge.x || ds.x > v.edge.y) {  // beyond the end of the zone
		imageStore(result, full, vec4(0, 0, 0, 1));
		return;
	}
	if (v.edge.w > 0. && ds.x > 0. && ds.x < 256.) {
		uint e = exact[int(ds.y) * 256 + int(ds.x)];
		if (e >> 24 != 0u) {
			imageStore(result, full, vec4(unpackUnorm4x8(e).rgb, 1.));
			return;
		}
	}
	if (v.time.y == 0. && v.time.z > 0.) ds.x = clamp(ds.x, .5, 255.5);  // the original width: nothing shines in from beyond
	int line = v.at.x + int(clamp(ds.y, 0., 191.)) * 8;
	uint shown = b[line] & 0xffu, windows = b[line] >> 8, targets = b[line + 6], weights = b[line + 7], allowed = 0x3fu;
	if (windows != 0u) {
		uint al = b[line + 1];
		float x = clamp(ds.x, 0., 255.99);  // windows that reach the border go on outside
		allowed = al >> 24;
		if ((windows & 4u) != 0u && (v.have.x & 256u) != 0u && texelFetch(sprites[8], q, 0).a > .5) allowed = al >> 16;
		if ((windows & 2u) != 0u && in_window(b[line + 4], b[line + 5], x)) allowed = al >> 8;
		if ((windows & 1u) != 0u && in_window(b[line + 2], b[line + 3], x)) allowed = al;
	}
	shown &= allowed;
	uint effect = (allowed & 32u) != 0u ? targets & 0xffu : 0u, first = targets >> 8 & 0xffu, second = targets >> 16 & 0xffu;
	float eva = min(float(weights & 0xffu) / 16., 1.), evb = min(float(weights >> 8 & 0xffu) / 16., 1.), evy = min(float(weights >> 16 & 0xffu) / 16., 1.);
	float master = (float(weights >> 24) - 16.) / 16.;

	// Back to front. raw: the colour without blending, which is what the DS blends with; seen: the visible one.
	vec3 raw = unpackUnorm4x8(uint(v.at.y)).rgb, seen = raw;
	uint top = 32u;  // the topmost thing so far
	if ((first & top) != 0u && effect > 1u) seen = effect == 2u ? mix(raw, vec3(1), evy) : raw * (1. - evy);
	for (int prio = 3; prio >= 0; prio--) for (int n = 3; n >= -2; n--) {
		vec4 c;
		uint bit;
		if (n >= 0) {
			if (v.layer_info[n].x == 0 || v.layer_info[n].y != prio) continue;
			bit = 1u << n;
			if ((shown & bit) == 0u) continue;
			if (v.layer_info[n].x == 1) {
				c = texelFetch(poly, q, 0), c.a = 1. - c.a;  // that picture stores how much shines through
				if (v.edge.z > 0. && (ds.x < 0. || ds.x > 256.)) {  // the cover is only as wide as the DS picture: it goes on
					vec4 e = texelFetch(poly, ivec2((v.screen.w + (ds.x < 0. ? .5 : 255.5)) * v.screen.z, q.y), 0);
					if (e.a < .01 && dot(e.rgb, vec3(1)) < .01) c = vec4(0, 0, 0, 1);
				}
			}
			else if (up > 1 && (int(v.time.w) >> n & 1) != 0) c = background(n, vec2((float(full.x) + .5) / (v.screen.z * float(up)) - v.screen.w, ds.y), float(up));
			else c = background(n, ds, 1.);
		} else {
			int k = prio + (n == -2 ? 4 : 0);
			bit = 16u;
			if ((v.have.x >> k & 1u) == 0u || (shown & bit) == 0u) continue;
			c = texelFetch(sprites[k], q, 0);
		}
		if (c.a < .003) continue;
		vec3 own = c.rgb / c.a, now = own;
		bool behind = (second & top) != 0u;
		if (n == -2 && behind) now = min(own * eva + raw * evb, vec3(1));
		else if ((first & bit) != 0u) {
			if (effect == 1u && behind && !(n >= 0 && v.layer_info[max(n, 0)].x == 1)) now = min(own * eva + raw * evb, vec3(1));
			else if (effect == 2u) now = mix(own, vec3(1), evy);
			else if (effect == 3u) now = own * (1. - evy);
		}
		seen = mix(seen, now, c.a);
		raw = mix(raw, own, c.a);
		if (c.a >= .5) top = bit;
	}
	seen = master > 0. ? mix(seen, vec3(1), min(master, 1.)) : seen * (1. + max(master, -1.));
	imageStore(result, full, vec4(seen, 1.));
}
