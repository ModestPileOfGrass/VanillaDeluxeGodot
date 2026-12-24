#[compute]
#version 450
// Glow and light shafts of the Deluxe picture, worked out small. See hd_air.gd.
// step 0: the picture, a quarter as wide. 1: an eighth, a = how much light it sends. 2: shafts. 3: what is laid over the picture.
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0) uniform sampler2D big;
layout(set = 0, binding = 1) uniform sampler2D small;
layout(set = 0, binding = 2) uniform sampler2D shafts;
layout(set = 0, binding = 3) uniform sampler2D noise;
layout(set = 0, binding = 4, rgba16f) uniform restrict writeonly image2D to;
layout(push_constant) uniform Values {
	vec4 grade;        // contrast, saturation, exposure, vignette
	vec4 low;          // rgb
	vec4 high;
	vec4 shaft;        // colour, strength
	vec4 sun;          // x, y, from, time
	vec4 glow;         // intensity, bloom, level 2, level 3
	ivec4 what;        // step, width, height
};

vec3 to_srgb(vec3 c) { c = clamp(c, 0.0, 1.0); return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)); }
vec3 graded(vec3 c) {
	c *= grade.z;
	float l = dot(c, vec3(0.3, 0.59, 0.11));
	c = mix(vec3(l), c, grade.y);
	c = mix(c, c * c * (3.0 - 2.0 * c), grade.x - 1.0);
	return c + low.rgb * (1.0 - smoothstep(0.0, 0.6, l)) * 0.35 + high.rgb * smoothstep(0.4, 1.0, l) * 0.35;
}
vec3 shine(vec3 c) { return min(c * max(smoothstep(1.0, 3.0, max(c.r, max(c.g, c.b))), glow.y), 12.0); }

void main() {
	ivec2 p = ivec2(gl_GlobalInvocationID.xy);
	if (p.x >= what.y || p.y >= what.z) return;
	vec2 size = vec2(what.yz);
	vec2 uv = (vec2(p) + 0.5) / size;
	vec4 r = vec4(0.0);
	if (what.x == 0) {
		vec2 d = 1.0 / vec2(textureSize(big, 0));
		for (int i = 0; i < 4; i++) r.rgb += textureLod(big, uv + (vec2(i & 1, i >> 1) * 2.0 - 1.0) * d, 0.0).rgb * 0.25;
	} else if (what.x == 1) {
		r.rgb = textureLod(big, uv, 0.0).rgb;
		r.a = smoothstep(sun.z, sun.z + 0.25, dot(to_srgb(r.rgb), vec3(0.3, 0.55, 0.15)));
	} else if (what.x == 2) {
		vec2 go = (sun.xy - uv) / 28.0;
		vec2 q = uv + go * 0.5;
		float sum = 0.0, weight = 1.0;
		for (int i = 0; i < 28; i++) {
			sum += textureLod(small, clamp(q, vec2(0.0), vec2(1.0)), 0.0).a * weight;
			weight *= 0.955;
			q += go;
		}
		r = vec4(sum / 28.0);
	} else {
		vec3 c = textureLod(big, uv, 0.0).rgb;
		vec3 more = c;
		if (glow.x > 0.0) {
			vec3 near = vec3(0.0), wide = vec3(0.0);
			float a = 0.0;
			for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
				float w = exp(-float(x * x + y * y) * 0.30);
				near += shine(textureLod(big, uv + vec2(x, y) / size, 0.0).rgb) * w;
				a += w;
				if (abs(x) < 2 && abs(y) < 2) wide += shine(textureLod(small, uv + vec2(x, y) * 3.2 / size, 0.0).rgb) * w;
			}
			vec3 g = clamp((near * glow.z + wide * glow.w * 1.8) / a * glow.x, 0.0, 1.0);
			more = max(c + g - c * g, c);
		}
		vec3 s = to_srgb(more);
		if (shaft.a > 0.0) {
			float aspect = size.x / size.y;
			vec2 away = (uv - sun.xy) * vec2(aspect, 1.0);
			float angle = atan(away.y, away.x);
			float rays = 0.55 + 0.9 * textureLod(noise, vec2(angle * 0.9 + sun.w * 0.002, 0.3), 0.0).r * textureLod(noise, vec2(angle * 2.3 - sun.w * 0.003, 0.7), 0.0).r * 2.0;
			s += shaft.rgb * shaft.a * textureLod(shafts, uv, 0.0).r * rays * exp(-length(away) * 0.9);
		}
		vec2 v = (uv - 0.5) * vec2(1.0, 0.85);
		float dark = grade.w * smoothstep(0.25, 0.75, length(v));
		r = vec4(max(clamp(graded(s) * (1.0 - dark), 0.0, 1.0) - clamp(graded(to_srgb(c)), 0.0, 1.0) * (1.0 - dark), 0.0), dark);   // the table ends at white, the look does not
	}
	imageStore(to, p, r);
}
