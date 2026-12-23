shader_type spatial;
// Miniature: parts painted by hand. Dry brushed edges, a dark wash, chips down to the primer, dust on top.
render_mode diffuse_burley, specular_schlick_ggx;
#include "style_kit.gdshaderinc"
uniform float rough = 0.45;
uniform float gloss = 0.5;
uniform float varnish = 0.0;
uniform float metal = 0.0;
uniform float edges = 0.0;       // bright worn edges of boxes
uniform float chips = 0.0;       // paint is gone
uniform vec4 primer : source_color = vec4(0.45, 0.42, 0.40, 1.0);
uniform float brush = 0.4;       // strokes of the brush
uniform float wash = 0.35;       // dark paint in the hollows
uniform float dust = 0.25;
uniform float streaks = 0.0;     // weather runs down
uniform float grain_along = 0.0; // wood
uniform vec2 joints = vec2(0.0);
uniform vec4 lit_from : source_color = vec4(0.0);  // things of this colour glow (windows)
uniform vec4 lit : source_color = vec4(1.0, 0.6, 0.2, 1.0);
uniform float lit_power = 0.0;
uniform float turn_dark = 0.0;
uniform float haze = 0.0;        // far away and pale
uniform vec4 haze_colour : source_color = vec4(0.72, 0.86, 0.92, 1.0);
varying vec3 place;
varying vec3 face;
varying mat3 to_view;

varying vec3 spot;

void vertex() {
	spot = VERTEX;
	spin_thing(VERTEX, NORMAL);
	place = own_place(VERTEX, MODEL_MATRIX);
	face = NORMAL;
	to_view = mat3(VIEW_MATRIX) * mat3(normalize(MODEL_MATRIX[0].xyz), normalize(MODEL_MATRIX[1].xyz), normalize(MODEL_MATRIX[2].xyz));
}

float bumps(vec3 p) {
	p.y *= mix(1.0, 0.12, grain_along);
	return around(p, face, 60.0).b * 0.7 + around(p * vec3(1.0, 0.25, 1.0), face, 22.0).b * 0.5 * brush;
}

void fragment() {
	vec3 c = paint(COLOR.rgb);
	vec4 a = around(place, face, 90.0);
	vec4 f = around(place, face, 26.0);
	float h = bumps(place);
	vec3 g = vec3(bumps(place + vec3(0.25, 0.0, 0.0)), bumps(place + vec3(0.0, 0.25, 0.0)), bumps(place + vec3(0.0, 0.0, 0.25))) - h;
	g -= face * dot(g, face);
	NORMAL = normalize(NORMAL - to_view * g * (0.35 + grain_along));
	vec3 n = abs(face);
	float edge = smoothstep(0.985, 0.80, max(n.x, max(n.y, n.z)));
	float r = rough + (f.b - 0.5) * 0.3;
	c *= 1.0 + (h - 0.6) * 0.5 * brush + (a.r - 0.5) * 0.25;
	c *= mix(1.0, 0.35, wash * smoothstep(0.62, 0.40, a.r * 0.6 + f.r * 0.4));
	c = mix(c, c * 1.25 + 0.10, edge * edges * smoothstep(0.25, 0.6, f.b));
	float chip = chips * edge * smoothstep(0.54, 0.60, f.b * 0.6 + a.g * 0.4);
	c = mix(c, primer.rgb, chip);
	r = mix(r, 0.35, chip);
	float run = streaks * smoothstep(0.5, 0.8, texture(noise, vec2(place.x + place.z, place.y * 0.06) / 34.0).b);
	c = mix(c, c * vec3(0.55, 0.42, 0.32), run);
	if (joints.x > 0.0) {
		vec2 id;
		float d = wall_joint(UV, joints, id);
		c *= 1.0 + (rnd(id) - 0.5) * 0.35 * COLOR.a;
		c = mix(c, c * 0.25, smoothstep(0.7, 0.2, d) * COLOR.a);
		c = mix(c, c * 1.3 + 0.05, smoothstep(0.7, 1.0, d) * smoothstep(1.8, 1.0, d) * COLOR.a * 0.5);
	}
	float up = smoothstep(0.3, 0.95, (INV_VIEW_MATRIX * vec4(NORMAL, 0.0)).y);
	c = mix(c, vec3(0.62, 0.56, 0.46), up * dust * smoothstep(0.3, 0.7, f.r));
	c *= 1.0 - turn_dark * smoothstep(0.7, 0.05, dot(NORMAL, VIEW));
	ALBEDO = c;
	ROUGHNESS = clamp(mix(r, 0.9, up * dust), 0.08, 1.0);
	SPECULAR = gloss;
	METALLIC = metal * (1.0 - chip);
	CLEARCOAT = varnish;
	CLEARCOAT_ROUGHNESS = 0.18;
	// the lamp and the bright room in polished parts
	vec3 m = (INV_VIEW_MATRIX * vec4(reflect(-VIEW, NORMAL), 0.0)).xyz;
	float rim = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 4.0);
	float window = smoothstep(0.30, 0.18, abs(atan(m.x, m.z) + 0.95)) * smoothstep(-0.4, 0.2, m.y) + 0.35 * smoothstep(0.0, 0.6, m.y);
	vec3 room = mix(vec3(0.05, 0.035, 0.025), vec3(1.0, 0.86, 0.68), window);
	EMISSION = room * (varnish * (0.10 + 0.6 * rim)) + room * c * metal * 0.9;
	if (lit_power > 0.0 && distance(COLOR.rgb, pow(lit_from.rgb, vec3(1.0 / 2.2))) < 0.03) { ALBEDO = c * 0.2; EMISSION = lit.rgb * lit_power * (0.75 + 0.5 * a.r); }
	ALBEDO = mix(ALBEDO, haze_colour.rgb, haze);
	EMISSION *= 1.0 - haze;
	EMISSION += glint(spot);
}
