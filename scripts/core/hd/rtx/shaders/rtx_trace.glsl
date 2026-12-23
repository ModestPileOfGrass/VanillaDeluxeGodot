#[compute]
#version 460
#extension GL_EXT_ray_query : require
// Light for every pixel, by rays. The engine has drawn the scene in plain white light, so the picture holds the pure
// surface colour, exactly as every shader makes it. Here: how much light arrives there (light), and what a glossy
// surface mirrors (gloss). No surface shader has to be written twice.
layout(local_size_x = 8, local_size_y = 8) in;
#include "rtx_common.glslinc"
layout(set = 1, binding = 0) uniform accelerationStructureEXT scene;
struct Part { uint first; uint flags; float rough; float own_tint; vec4 colour; float haze; uint old_first; float b, c; vec4 old_place[3]; };
layout(set = 1, binding = 1, std430) readonly buffer T { Part parts[]; };
layout(set = 1, binding = 2, std430) readonly buffer E { float corners[]; };
layout(set = 1, binding = 3, std430) readonly buffer F { uint colours[]; };
struct Lamp { vec3 at; float reach; vec3 colour; float size; float fade, a, b, c; };
layout(set = 1, binding = 4, std430) readonly buffer L { Lamp lamps[]; };
layout(set = 2, binding = 0) uniform sampler2D depth_picture;
layout(set = 2, binding = 1) uniform sampler2D normal_picture;
layout(set = 2, binding = 2) uniform sampler2D surface_picture;
layout(set = 2, binding = 3) uniform sampler2D motion_picture;
layout(set = 2, binding = 4, rgba16f) uniform restrict writeonly image2D light_out;   // a = 0: leave this pixel alone
layout(set = 2, binding = 5, rgba16f) uniform restrict writeonly image2D gloss_out;
layout(set = 2, binding = 6, rgba16f) uniform restrict writeonly image2D motion_out;  // from now to before, parts of the picture

const uint THIN = 1u, GLOWS = 2u, SHINY = 4u, MOVES = 8u, GRASS = 16u, FIGURE = 32u;
const uint EVERYTHING = 0xffu, NO_BLADES = 0xfdu;
const float FAR = 30000.0;

uint seed;
float rnd() {
	seed = seed * 747796405u + 2891336453u;
	uint w = ((seed >> ((seed >> 28u) + 4u)) ^ seed) * 277803737u;
	return float((w >> 22u) ^ w) / 4294967296.0;
}
void basis(vec3 n, out vec3 a, out vec3 b) {
	float g = n.z >= 0.0 ? 1.0 : -1.0, k = -1.0 / (g + n.z), m = n.x * n.y * k;
	a = vec3(1.0 + g * n.x * n.x * k, g * m, -g * n.x);
	b = vec3(m, g + n.y * n.y * k, -n.y);
}
vec3 around(vec3 n) {                       // more often where light counts more
	float u = rnd(), v = rnd() * 6.2831853;
	vec3 a, b; basis(n, a, b);
	return normalize(sqrt(u) * (cos(v) * a + sin(v) * b) + sqrt(max(0.0, 1.0 - u)) * n);
}
vec3 to_sun() {
	float c = mix(s.sun_to.w, 1.0, rnd()), v = rnd() * 6.2831853, q = sqrt(max(0.0, 1.0 - c * c));
	vec3 a, b; basis(s.sun_to.xyz, a, b);
	return q * (cos(v) * a + sin(v) * b) + c * s.sun_to.xyz;
}
vec3 sky(vec3 d) {
	if (s.extra.y != 0) return s.sky_middle.rgb * s.sky_high.w * (0.75 + 0.25 * d.y);      // a hall: light from everywhere
	vec3 c = mix(s.sky_horizon.rgb, s.sky_middle.rgb, smoothstep(0.0, 0.35, d.y));
	c = mix(c, s.sky_high.rgb, smoothstep(0.2, 0.9, d.y));
	c += s.sky_sun.rgb * exp((dot(d, s.sun_to.xyz) - 1.0) / max(s.sky_sun.w, 0.01));
	return mix(s.below.rgb, c, smoothstep(-0.12, 0.04, d.y)) * s.sky_high.w;
}

struct Hit { bool any; float far; vec3 at; vec3 normal; vec3 colour; uint part; uint triangle; vec2 bary; };
Hit find(vec3 from, vec3 to, float near, float far, uint mask) {
	rayQueryEXT q;
	rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, mask, from, near, to, far);
	while (rayQueryProceedEXT(q)) {}
	Hit h;
	h.any = rayQueryGetIntersectionTypeEXT(q, true) != gl_RayQueryCommittedIntersectionNoneEXT;
	if (!h.any) return h;
	h.far = rayQueryGetIntersectionTEXT(q, true);
	h.part = rayQueryGetIntersectionInstanceCustomIndexEXT(q, true);
	h.triangle = rayQueryGetIntersectionPrimitiveIndexEXT(q, true);
	h.bary = rayQueryGetIntersectionBarycentricsEXT(q, true);
	uint t = parts[h.part].first + h.triangle, i = t * 9;
	mat4x3 m = rayQueryGetIntersectionObjectToWorldEXT(q, true);
	vec3 a = vec3(corners[i], corners[i + 1], corners[i + 2]);
	vec3 b = vec3(corners[i + 3], corners[i + 4], corners[i + 5]);
	vec3 c = vec3(corners[i + 6], corners[i + 7], corners[i + 8]);
	h.normal = normalize(cross(mat3(m) * (b - a), mat3(m) * (c - a)));
	if (dot(h.normal, to) > 0.0) h.normal = -h.normal;
	h.at = from + to * h.far;
	vec3 k = unpackUnorm4x8(colours[t]).rgb;
	h.colour = k * k;
	// The exact colour when this place is on the screen.
	vec4 p = s.to_screen * (s.from_level * vec4(h.at, 1.0));
	vec2 uv = p.xy / p.w * 0.5 + 0.5;
	if (p.w > 0.0 && all(greaterThan(uv, vec2(0.0))) && all(lessThan(uv, vec2(1.0)))) {
		float d = textureLod(depth_picture, uv, 0.0).r;
		if (abs(view_place(uv, d).z + p.w) < 1.0) h.colour = min(textureLod(surface_picture, uv, 0.0).rgb, vec3(1.0));
	}
	return h;
}
bool blocked(vec3 from, vec3 to, float far, uint mask) {
	rayQueryEXT q;
	rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, mask, from, 0.02, to, far);
	while (rayQueryProceedEXT(q)) {}
	return rayQueryGetIntersectionTypeEXT(q, true) != gl_RayQueryCommittedIntersectionNoneEXT;
}
// Lamps, torches and everything else that shines from one place. One of them per path, chosen by how much it does here.
// The same falloff as the engine's OmniLight3D, so a lamp is as bright as its maker meant it.
vec3 lamps_at(vec3 at, vec3 n, uint flags, uint mask) {
	float sum = 0.0;
	int chosen = -1;
	vec3 light = vec3(0.0);
	for (int i = 0; i < s.extra.x; i++) {
		vec3 to = lamps[i].at - at;
		float d = max(length(to), 0.5);
		if (d >= lamps[i].reach) continue;
		float c = dot(n, to / d);
		c = c > 0.0 ? c : -c * ((flags & THIN) != 0u ? s.more.x : 0.0);
		float q = d / lamps[i].reach;
		q = max(1.0 - q * q * q * q, 0.0);
		vec3 l = lamps[i].colour * c * q * q * pow(d, -lamps[i].fade);
		float w = bright(l);
		if (w <= 0.0) continue;
		sum += w;
		if (rnd() * sum < w) { chosen = i; light = l / w; }
	}
	if (chosen < 0) return vec3(0.0);
	vec3 a = around(vec3(0.0, 0.0, 1.0)) * (rnd() < 0.5 ? 1.0 : -1.0);
	vec3 to = lamps[chosen].at + a * lamps[chosen].size - at;
	float d = length(to);
	if (blocked(at + n * (dot(n, to) > 0.0 ? 0.06 : -0.06), to / d, d - 0.1, mask)) return vec3(0.0);
	return light * sum;
}
vec3 sun_at(vec3 at, vec3 n, uint flags, uint mask) {
	vec3 d = to_sun();
	float c = dot(n, d);
	float through = (flags & THIN) != 0u ? s.more.x : 0.0;
	float k = c > 0.0 ? c : -c * through;
	if (k <= 0.0 || blocked(at + n * (c > 0.0 ? 0.06 : -0.06), d, FAR, mask)) return vec3(0.0);
	return s.sun.rgb * k;
}
// Light that comes along a ray, with everything it touched on its way.
vec3 follow(vec3 from, vec3 to, int bounces, uint mask, out float first) {
	vec3 sum = vec3(0.0), left = vec3(1.0);
	first = FAR;
	for (int i = 0; i <= bounces; i++) {
		Hit h = find(from, to, 0.02, FAR, i == 0 ? mask : EVERYTHING);
		if (!h.any) return sum + left * sky(to);
		if (i == 0) first = h.far;
		uint f = parts[h.part].flags;
		if ((f & GLOWS) != 0u) return sum + left * h.colour * parts[h.part].colour.a;
		left *= h.colour;
		sum += left * (sun_at(h.at, h.normal, f, EVERYTHING) + lamps_at(h.at, h.normal, f, EVERYTHING));
		if (i == bounces) return sum + left * s.sky_middle.rgb * s.sky_high.w * 0.35;   // the rest of the way: a guess
		from = h.at + h.normal * 0.06;
		to = around(h.normal);
	}
	return sum;
}

void main() {
	ivec2 px = ivec2(gl_GlobalInvocationID.xy);
	if (any(greaterThanEqual(px, s.size.xy))) return;
	vec2 uv = (vec2(px) + 0.5) / vec2(s.size.xy);
	seed = uint(px.x) * 1973u + uint(px.y) * 9277u + uint(s.size.z) * 26699u;
	rnd();
	float depth = texelFetch(depth_picture, px, 0).r;
	vec3 seen = view_place(uv, depth);
	vec3 at = (s.camera * vec4(seen, 1.0)).xyz, eye = s.camera[3].xyz, look = normalize(at - eye);
	Hit me = find(eye, look, 10.0, FAR, EVERYTHING);
	vec2 motion = texelFetch(motion_picture, px, 0).rg;
	if (depth <= 0.0 || !me.any) {           // sky and clouds
		imageStore(light_out, px, vec4(1.0, 1.0, 1.0, 0.0));
		imageStore(gloss_out, px, vec4(0.0));
		imageStore(motion_out, px, vec4(motion, 0.0, 0.0));
		return;
	}
	vec4 nr = unpack_normal_rough(texelFetch(normal_picture, px, 0));
	vec3 n = nr.xyz;
	if (dot(n, look) > -0.02) n = normalize(n - look * (dot(n, look) + 0.02));
	bool mine = abs(me.far - length(at - eye)) < 3.0;       // else something that is not in the ray scene yet
	uint flags = mine ? parts[me.part].flags : FIGURE;
	if (mine && (flags & MOVES) != 0u) {      // where exactly this spot of the figure was in the last picture
		uint i = (parts[me.part].old_first + me.triangle) * 9;
		vec3 b = vec3(1.0 - me.bary.x - me.bary.y, me.bary);
		vec4 o = vec4(b.x * vec3(corners[i], corners[i + 1], corners[i + 2]) + b.y * vec3(corners[i + 3], corners[i + 4], corners[i + 5])
			+ b.z * vec3(corners[i + 6], corners[i + 7], corners[i + 8]), 1.0);
		vec4 q = s.old_screen * vec4(dot(parts[me.part].old_place[0], o), dot(parts[me.part].old_place[1], o), dot(parts[me.part].old_place[2], o), 1.0);
		vec2 was = q.xy / q.w * 0.5 + 0.5 - uv;
		if (!any(isnan(was)) && !any(isinf(was))) motion = was;
	}
	imageStore(motion_out, px, vec4(motion, 0.0, 0.0));
	// Blades do not darken each other: hundreds of tiny shadows look like dirt. Everything else throws shadows on them.
	uint mask = (flags & GRASS) != 0u ? NO_BLADES : EVERYTHING;
	vec3 geo = mine ? me.normal : n;
	vec3 start = (mine ? me.at : at) + geo * 0.08;
	if (dot(geo, n) < 0.0) geo = n;
	int paths = max(s.how.x, 1);
	vec3 light = vec3(0.0), gloss = vec3(0.0);
	float reach = 0.0, first;
	for (int i = 0; i < paths; i++) {
		light += sun_at(start - geo * 0.02, n, flags, mask) + lamps_at(start - geo * 0.02, n, flags, mask);
		vec3 d = around(n);
		if (dot(d, geo) < 0.0) d = reflect(d, geo);
		light += follow(start, d, s.how.y, mask, first);
		reach += 1.0 / max(first, 0.01);
	}
	light /= float(paths);
	if ((flags & SHINY) != 0u && s.how.z != 0) {
		float a = max(parts[me.part].rough * parts[me.part].rough, 0.002);
		float u = rnd(), v = rnd() * 6.2831853, c = sqrt((1.0 - u) / (1.0 + (a * a - 1.0) * u));
		vec3 x, y; basis(n, x, y);
		vec3 h = normalize(sqrt(max(0.0, 1.0 - c * c)) * (cos(v) * x + sin(v) * y) + c * n);
		vec3 d = reflect(look, h);
		if (dot(d, geo) > 0.0) {
			vec3 own = texelFetch(surface_picture, px, 0).rgb;
			vec3 f0 = mix(vec3(0.045), own, parts[me.part].own_tint * 0.6);
			vec3 f = f0 + (1.0 - f0) * pow(1.0 - max(dot(d, h), 0.0), 5.0);
			// The sky and its bright windows are painted into the material already. Rays add what stands around.
			vec3 seen_there = follow(start, d, min(s.how.y, 1), mask, first);
			if (first < FAR) gloss = f * min(seen_there, vec3(8.0));
		}
		// The sun itself in the lacquer. Too small and bright to be found by chance, so it is worked out.
		vec3 l = to_sun(), m = normalize(l - look);
		float nl = dot(n, l), nv = max(-dot(n, look), 0.05), nm = max(dot(n, m), 0.0), b = max(a, 0.012);
		if (nl > 0.0 && !blocked(start, l, FAR, mask)) {
			vec3 own = texelFetch(surface_picture, px, 0).rgb;
			vec3 f0 = mix(vec3(0.045), own, parts[me.part].own_tint * 0.6);
			vec3 f = f0 + (1.0 - f0) * pow(1.0 - max(dot(l, m), 0.0), 5.0);
			float q = nm * nm * (b * b - 1.0) + 1.0;
			float v = 0.5 / (nl * sqrt(nv * nv * (1.0 - b * b) + b * b) + nv * sqrt(nl * nl * (1.0 - b * b) + b * b));
			gloss += min(s.sun.rgb * f * (b * b / (q * q)) * v * nl, vec3(6.0));
		}
	}
	// Air between here and there: the haze in the surface colour shines by itself, it is not lit like the thing behind it.
	if (mine && parts[me.part].haze > 0.0) light = mix(light, vec3(s.more.z * s.sky_high.w), clamp(parts[me.part].haze * 1.35, 0.0, 1.0));
	// Players, enemies and items stay easy to see everywhere: part of their light is a soft neutral one from the front.
	if ((flags & FIGURE) != 0u) light = light * 0.7 + s.more.w * (0.55 + 0.45 * dot(n, vec3(-0.42, 0.62, 0.66)));
	light = min(light, vec3(12.0));
	light = max(light, s.more.yyy);
	imageStore(light_out, px, vec4(light, 1.0 / max(reach / float(paths), 1e-4)));
	imageStore(gloss_out, px, vec4(gloss, 1.0));
}
