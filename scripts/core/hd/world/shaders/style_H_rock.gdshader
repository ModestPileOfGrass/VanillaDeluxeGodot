shader_type spatial;
// Miniature: rock carved in plaster, stained with thin paint and dry brushed. UV = level position, COLOR as in StyleGround.
render_mode diffuse_burley, specular_schlick_ggx;
#include "style_kit.gdshaderinc"
uniform vec4 light : source_color = vec4(0.86, 0.66, 0.40, 1.0);
uniform vec4 band : source_color = vec4(0.72, 0.36, 0.20, 1.0);
uniform vec4 wash : source_color = vec4(0.14, 0.07, 0.04, 1.0);
uniform vec4 dry : source_color = vec4(1.0, 0.90, 0.70, 1.0);
uniform vec4 moss : source_color = vec4(0.30, 0.36, 0.12, 1.0);
uniform float relief = 1.0;
varying vec3 along_view;
varying vec3 down_view;

void vertex() {
	vec3 along = abs(NORMAL.x) > 0.95 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
	along_view = (MODELVIEW_MATRIX * vec4(along, 0.0)).xyz;
	down_view = (MODELVIEW_MATRIX * vec4(0.0, -1.0, 0.0, 0.0)).xyz;
}

// Chiselled facets. Gives the lean of the facet (xy) and the distance to the next one (z), w = number.
vec4 facets(vec2 p, vec2 size) {
	vec2 g = p / size;
	g.x += 0.5 * mod(floor(g.y), 2.0);
	vec2 c = floor(g);
	float a = 9.0, b = 9.0;
	vec2 who = vec2(0.0);
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
		vec2 q = c + vec2(float(x), float(y));
		vec2 d = q + 0.15 + 0.7 * rnd2(q) - g;
		d.y *= 1.25;
		float l = abs(d.x) * 0.55 + abs(d.y) * 0.55 + length(d) * 0.5;
		if (l < a) { b = a; a = l; who = q; } else if (l < b) b = l;
	}
	vec2 t = rnd2(who + 5.0) - 0.5;
	return vec4(t, b - a, rnd(who));
}

void fragment() {
	vec2 p = UV + (vec2(texture(noise, UV / 170.0).r, texture(noise, UV / 170.0 + 0.4).r) - 0.5) * vec2(7.0, 7.0);
	float bow = 1.0 - abs(sin(UV.x / 16.0 * 3.14159265));
	float strata = (p.y - 2.5 * (1.0 - bow * bow)) / 16.0 + 0.16;
	vec4 big = facets(p + 3.0, vec2(17.0, 8.0));
	vec4 mid = facets(p + 40.0, vec2(8.0, 4.2));
	vec4 fine = texture(noise, UV / 110.0);
	vec2 lean = big.xy * vec2(0.9, 1.3) + mid.xy * vec2(0.6, 0.9);
	float crack = max(smoothstep(0.10, 0.0, big.z), 0.30 * smoothstep(0.10, 0.0, mid.z));
	float e = 0.35;
	vec2 grain = vec2(texture(noise, (UV + vec2(e, 0.0)) / 120.0).b, texture(noise, (UV + vec2(0.0, e)) / 120.0).b) - texture(noise, UV / 120.0).b;
	lean += grain * 1.6;
	lean /= max(1.0, length(lean) / 0.5);
	NORMAL = normalize(NORMAL + (normalize(along_view) * lean.x + normalize(down_view) * lean.y) * relief);

	float f = fract(strata + (big.w - 0.5) * 0.10);
	float on = smoothstep(0.60, 0.68, f) * smoothstep(1.0, 0.97, f);
	vec3 c = mix(light.rgb, band.rgb, on);
	c *= 0.88 + 0.24 * big.w + 0.16 * (mid.w - 0.5);
	c *= 0.90 + 0.25 * texture(noise, UV / 190.0).r;
	c = mix(c, wash.rgb, 0.75 * crack);
	c = mix(c, wash.rgb, 0.30 * smoothstep(0.50, 0.25, texture(noise, UV / 150.0).r));
	// dry brush: light paint stays on what sticks out and looks up
	float high = clamp(-lean.y * 0.9 + 0.25, 0.0, 1.0) * smoothstep(0.02, 0.30, big.z);
	c = mix(c, dry.rgb, 0.55 * high * smoothstep(0.35, 0.60, texture(noise, UV * vec2(0.35, 1.0) / 90.0).b));
	float under = COLOR.r * 128.0;
	c = mix(c, moss.rgb * (0.6 + 0.8 * fine.b), 0.6 * smoothstep(0.66, 0.86, texture(noise, UV / vec2(60.0, 90.0)).r + 0.30 * exp(-under / 14.0)));
	c = mix(c, wash.rgb * 0.8, 0.6 * exp(-max(under - 6.0, 0.0) / 4.0));
	c = mix(c, wash.rgb, 0.35 * (1.0 - smoothstep(0.0, 0.35, COLOR.g)));
	c *= mix(1.0, 0.45, COLOR.b);
	ALBEDO = c;
	ROUGHNESS = 0.92;
	SPECULAR = 0.2;
	AO = 1.0 - 0.6 * crack;
	AO_LIGHT_AFFECT = 0.6;
}
