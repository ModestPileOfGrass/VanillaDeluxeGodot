// Wool: rows of knitted stitches, twisted yarn, soft light that reaches around things and a fuzzy bright border.
uniform vec2 stitch = vec2(2.5, 2.0);   // size of one stitch in pixels
uniform float depth_ = 0.75;     // how deep the stitches are
uniform float fuzz = 0.55;       // hairs that catch the light along the border
uniform float melange = 0.5;     // tones in the yarn

// One knitted stitch: two strands that meet in a V. x = height 0..1, y = place across the strand -1..1, z = along it.
vec3 knit(vec2 p) {
	vec2 g = p / stitch;
	float side = fract(g.x) - 0.5;
	float a = abs(side) * 2.0;                       // 0 in the middle of the V, 1 between two stitches
	float row = g.y + a * 0.85;
	float f = fract(row) - 0.5;
	float across = f * 2.0;
	float h = sqrt(max(0.0, 1.0 - across * across)) * (1.0 - 0.75 * pow(abs(a * 2.0 - 1.0), 5.0));
	return vec3(h, across, a * sign(side));
}

vec2 knit_id(vec2 p) {
	vec2 g = p / stitch;
	return vec2(floor(g.x), floor(g.y + abs(fract(g.x) - 0.5) * 1.7));
}

// Middle of the stitch at p, in pixels. Patterns ask here, so that every stitch has one colour.
vec2 knit_centre(vec2 p) { return (knit_id(p) + vec2(0.5, 0.0)) * stitch; }

float wool(vec2 p) {
	vec3 k = knit(p);
	float ply = sin((k.y * 1.1 + abs(k.z) * 2.6 + p.y * 0.2) * 7.0) * 0.10 * smoothstep(0.7, 0.3, fwidth(p.x) * 2.0);
	float hair = (texture(noise, p / 26.0).b - 0.5) * 0.45;
	return k.x * (1.0 + ply) + hair * 0.45 + (texture(noise, p / 170.0).r - 0.5) * 1.6;
}

vec3 yarn(vec3 c, vec2 p, float h) {
	vec2 id = knit_id(p);
	c *= 1.0 + (rnd(id) - 0.5) * 0.20 * melange + (texture(noise, p / 30.0).b - 0.5) * 0.45 * melange;
	return c * mix(0.42, 1.06, smoothstep(0.0, 0.75, h));
}

void light() {
	float n = dot(NORMAL, LIGHT);
	float lit = smoothstep(-0.55, 1.0, n) * 1.10 * mix(1.0, ATTENUATION, smoothstep(-0.1, 0.4, n));
	DIFFUSE_LIGHT += lit * LIGHT_COLOR / PI;
	float e = 1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0);
	DIFFUSE_LIGHT += vec3(1.0) * e * e * fuzz * (0.25 + 0.75 * ATTENUATION) * LIGHT_COLOR / PI;
}
