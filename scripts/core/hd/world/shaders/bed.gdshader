shader_type spatial;
// Rock wall of fitted boulders: every stone has flat sides that fall towards its neighbours and a tilted face, no fine
// pattern. UV = place in pixels (y down). On the level's own ground: COLOR.g = distance to the outline / 16, b = 1 at the
// back, a = distance to the outline / 56. far = 1 (background): COLOR.r = brightness.
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"
uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec4 colour : source_color = vec4(0.30, 0.35, 0.52, 1.0);     // near the outline
uniform vec4 colour_b : source_color = vec4(0.36, 0.36, 0.46, 1.0);   // some stones
uniform vec4 deep : source_color = vec4(0.13, 0.15, 0.28, 1.0);       // far inside
uniform vec4 gap_colour : source_color = vec4(0.04, 0.045, 0.09, 1.0);
uniform vec4 edge_colour : source_color = vec4(0.75, 0.80, 1.0, 1.0);
uniform vec2 cell = vec2(34.0, 25.0);  // size of a stone
uniform float uneven = 0.40;     // differences in size
uniform float slope = 0.85;      // how steep the sides are
uniform float high = 7.0;        // height of a stone
uniform float gap = 1.1;
uniform float edge = 0.25;
uniform float vary = 0.22;
uniform float mottle = 0.12;
uniform float calm = 0.55;       // flatter far inside
uniform float edge_dark = 0.6;   // shadow behind the stones of the outline
uniform float far = 0.0;
uniform float wet = 0.6;
uniform float rough = 0.7;
uniform float gloss = 0.4;
uniform float haze = 0.0;
uniform vec4 haze_colour : source_color = vec4(0.5, 0.6, 0.8, 1.0);
#include "caustic.gdshaderinc"
varying mat3 frame;

void vertex() {
	vec3 along = abs(NORMAL.x) > 0.95 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
	frame = mat3(normalize((MODELVIEW_MATRIX * vec4(along, 0.0)).xyz), normalize((MODELVIEW_MATRIX * vec4(0.0, -1.0, 0.0, 0.0)).xyz), NORMAL);
}

uniform vec2 wrap = vec2(0.0);   // cells after which the pattern repeats, 0 = never

vec3 rnd3(vec2 p) {
	if (wrap.x > 0.0) p = mod(p + 0.001, wrap);
	p = floor(p * 100.0 + 0.5) * 0.01;
	return fract(sin(vec3(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)), dot(p, vec2(419.2, 371.9)))) * 43758.5453);
}

void fragment() {
	vec2 p = UV;
	vec2 g = p / cell;
	vec2 c0 = floor(g);
	float best = 99.0;
	vec2 mine = vec2(0.0), off = vec2(0.0);
	float weight = 0.0;
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		vec2 q = c0 + vec2(float(x), float(y));
		vec3 a = rnd3(q);
		vec2 d = q + 0.14 + 0.72 * a.xy - g;
		float l = dot(d, d) - a.z * uneven;
		if (l < best) { best = l; mine = q; off = d; weight = a.z * uneven; }
	}
	vec3 id = rnd3(mine + 0.37);  // wrap keeps the part behind the point
	vec3 id2 = rnd3(mine + 5.11);
	off *= cell;
	// the sides: planes that rise from the borders. The face: a tilted plane, and a second one that cuts a corner off
	float top = high * (0.45 + 0.75 * id.x);
	vec2 tilt = (id.yz - 0.5) * 0.55;
	float k = 2.2;                       // sharpness of the edges between the planes
	float h1 = top - dot(off, tilt);
	float w = exp(-k * h1);
	float sum = w;
	float most = w;
	vec2 grad = tilt * w;
	float turn = id2.x * 6.2832;
	vec2 cut = vec2(cos(turn), sin(turn));
	float h2 = top + 2.0 * id2.y - 0.55 * dot(-off, cut);
	w = exp(-k * h2);
	sum += w; most = max(most, w);
	grad += cut * 0.55 * -w;
	float border = 99.0;
	for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
		if (abs(x) + abs(y) > 2 || (x == 0 && y == 0)) continue;
		vec2 q = mine + vec2(float(x), float(y));
		vec3 a = rnd3(q);
		vec2 d = (q + 0.14 + 0.72 * a.xy - g) * cell;
		vec2 to = d - off;
		float len = length(to);
		vec2 dir = to / len;
		// border between two weighted cells is a straight line, measured in the grid's own scale
		vec2 gd = d / cell, go = off / cell;
		float f = (dot(gd, gd) - a.z * uneven) - (dot(go, go) - weight);
		vec2 gg = 2.0 * (gd - go) / cell;
		float dist = f / length(gg);
		vec2 nd = gg / length(gg);
		border = min(border, dist);
		float s = slope * (0.7 + 0.9 * fract(id2.z * 7.0 + a.z * 3.0));
		w = exp(-k * dist * s);
		sum += w; most = max(most, w);
		grad += nd * -s * w * -1.0;
	}
	grad /= sum;
	float inside = far > 0.5 ? 1.0 - COLOR.r : smoothstep(0.05, 0.85, COLOR.a);
	float flat_ = 1.0 - calm * inside;
	float seam = 1.0 - smoothstep(0.0, gap, border);
	float ridge = clamp((1.0 - most / sum) * 2.0, 0.0, 1.0) * (1.0 - seam);
	// grad points down the slope of the height: the normal leans that way
	NORMAL = normalize(NORMAL + (frame[0] * grad.x + frame[1] * grad.y) * flat_);
	vec3 near = mix(colour.rgb, colour_b.rgb, step(0.68, id2.y));
	vec3 c = mix(near, deep.rgb, inside);
	c *= 1.0 + (id.z - 0.5) * 2.0 * vary;
	c *= 0.72 + 0.38 * id.x;             // low stones lie in the shade
	c *= 1.0 + (smoothstep(0.43, 0.50, texture(noise, p / 75.0).r) - 0.5) * mottle;
	c = mix(c, c * (1.4 + edge_colour.rgb), ridge * edge * flat_);
	float shade = 1.0 - exp(-border * 0.55);   // light does not reach the bottom of the gaps
	c = mix(gap_colour.rgb * mix(1.0, 0.6, inside), c, clamp(shade * 0.75 + 0.25, 0.0, 1.0) * (1.0 - seam * 0.8));
	if (far < 0.5) {
		c *= 1.0 - edge_dark * (1.0 - smoothstep(0.35, 1.0, COLOR.g));
		c *= mix(1.0, 0.35, COLOR.b);
	} else c *= COLOR.r;
	float damp = smoothstep(0.45, 0.65, texture(noise, p / 140.0 + 0.71).r) * wet;
	c *= 1.0 - 0.2 * damp;
	if (caustic > 0.0) c += caustics(p * vec2(1.0, -1.0), c, 0.1);
	ALBEDO = mix(c, haze_colour.rgb, haze);
	ROUGHNESS = mix(rough, 0.25, damp);
	SPECULAR = gloss;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
	STYLE(ALBEDO)
}
