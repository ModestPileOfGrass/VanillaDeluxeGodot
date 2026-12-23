shader_type spatial;
// Clay sky: pieces of blue clay smeared together with the thumb. UV.x, UV.y = place in screen pixels (y down).
#include "style_kit.gdshaderinc"
#include "style_I_clay.gdshaderinc"
uniform vec4 high : source_color = vec4(0.10, 0.36, 0.80, 1.0);
uniform vec4 middle : source_color = vec4(0.24, 0.60, 0.92, 1.0);
uniform vec4 low : source_color = vec4(0.72, 0.90, 0.94, 1.0);

// smears: thumb wide strokes that follow a slow curve
vec3 smear(vec2 p) {
	p.y += 14.0 * sin(p.x * 0.013 + 0.6) + 7.0 * sin(p.x * 0.031 + p.y * 0.02);
	float row = floor(p.y / 13.0);
	float x = p.x + rnd1(row) * 200.0;
	float col = floor(x / 74.0);
	float id = rnd(vec2(col, row));
	vec2 q = vec2(fract(x / 74.0), fract(p.y / 13.0));
	float h = sin(q.y * 3.14159) * 1.1;
	h += (texture(noise, vec2(x / 900.0, p.y / 46.0)).b - 0.5) * 1.5;
	return vec3(h, id, q.x);
}

void fragment() {
	vec2 p = UV;
	float e = 0.5;
	vec3 s = smear(p);
	float h = s.x + clay(p * 0.6, 0.0) * 0.8;
	vec2 g = vec2(smear(p + vec2(e, 0.0)).x + clay((p + vec2(e, 0.0)) * 0.6, 0.0) * 0.8, smear(p + vec2(0.0, e)).x + clay((p + vec2(0.0, e)) * 0.6, 0.0) * 0.8) - h;
	g /= e;
	g /= max(1.0, length(g) / 0.6);
	NORMAL = normalize(NORMAL - vec3(g.x, -g.y, 0.0) * 0.5);
	float y = p.y / 192.0 + (s.y - 0.5) * 0.05 * sin(s.z * 3.14159);
	vec3 c = mix(high.rgb, middle.rgb, smoothstep(0.0, 0.42, y));
	c = mix(c, low.rgb, smoothstep(0.35, 0.82, y));
	c *= 1.0 + 0.10 * (s.y - 0.5) * sin(s.z * 3.14159);
	ALBEDO = c;
	ROUGHNESS = 0.6;
	SPECULAR = 0.0;
}
