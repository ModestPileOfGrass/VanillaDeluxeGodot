shader_type spatial;
// Anime cloud: heaps of round puffs with three flat tones and a bright rim. COLOR.rgb = direction inside the heap (0..1),
// COLOR.a = height inside the cloud 0..1.
render_mode unshaded, shadows_disabled, fog_disabled;
#include "style_kit.gdshaderinc"
uniform vec4 bright : source_color = vec4(1.0, 1.0, 0.99, 1.0);
uniform vec4 half_tone : source_color = vec4(0.76, 0.88, 1.0, 1.0);
uniform vec4 shade : source_color = vec4(0.48, 0.68, 0.95, 1.0);
uniform vec4 foot : source_color = vec4(0.58, 0.86, 1.0, 1.0);  // the lower part melts into the sky
uniform float melt = 0.35;       // height of that part
uniform float haze = 0.0;
uniform float grain = 11.0;      // size of the smallest puffs
varying vec3 body;
varying float high;
varying vec3 at;

void vertex() {
	body = COLOR.rgb * 2.0 - 1.0;
	high = COLOR.a;
	at = VERTEX;
	float n = sin(VERTEX.x * 0.55 + VERTEX.z) * sin(VERTEX.y * 0.62 + VERTEX.x * 0.2) + 0.6 * sin(VERTEX.x * 1.3 + VERTEX.y * 1.1);
	VERTEX += NORMAL * n * 0.25;
}

// round bumps all over, so that every puff is made of smaller ones: x, y = lean, only the lower left border is drawn hard
vec2 bumps(vec2 p, float size) {
	vec2 g = p / size, c = floor(g);
	float best = -9.0;
	vec2 lean = vec2(0.0);
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		vec2 q = c + vec2(float(x), float(y));
		vec2 a = rnd2(q);
		vec2 d = (g - q - 0.2 - 0.6 * a) / (0.60 + 0.35 * a.y);
		float h = 1.0 - dot(d, d) + a.x * 0.5;
		if (h > best) { best = h; lean = d; }
	}
	return lean / max(1.0, length(lean));
}

void fragment() {
	vec3 n = normalize((INV_VIEW_MATRIX * vec4(NORMAL, 0.0)).xyz);
	vec2 p = at.xy + vec2(at.z * 0.5, 0.0);
	p += (vec2(texture(noise, p / 60.0).r, texture(noise, p / 60.0 + 0.4).r) - 0.5) * 5.0;
	vec2 l = bumps(p, grain) * vec2(0.55, 0.75);
	n = normalize(mix(n, normalize(body + vec3(0.0, 0.0, 0.25)), 0.55) + vec3(l * 0.30, 0.0));
	float d = dot(n, normalize(vec3(-0.55, 0.72, 0.42)));
	float e = 0.05;
	vec3 c = mix(shade.rgb, half_tone.rgb, smoothstep(0.06 - e, 0.06 + e, d + high * 0.22 - 0.08));
	c = mix(c, bright.rgb, smoothstep(0.47 - e, 0.47 + e, d + high * 0.14));
	float edge = 1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0);
	c = mix(c, bright.rgb, smoothstep(0.62, 0.70, edge) * smoothstep(0.0, 0.3, n.y - n.x * 0.5));
	c = mix(foot.rgb, c, smoothstep(0.0, melt, high + (texture(noise, at.xy / 90.0).r - 0.5) * 0.15));
	ALBEDO = mix(c, foot.rgb, haze);
}
