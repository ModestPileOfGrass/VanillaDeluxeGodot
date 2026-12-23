shader_type spatial;
// Anime: things in flat clean colours. kind 0: vertex or instance colour, 1: striped round hill, 2: meadow with a path.
#include "style_kit.gdshaderinc"
#include "style_M_cel.gdshaderinc"
uniform int kind = 0;
uniform vec4 colour : source_color = vec4(0.5, 0.7, 0.3, 1.0);
uniform vec4 second : source_color = vec4(0.8, 0.5, 0.3, 1.0);
uniform float period = 15.0;
uniform float thick = 4.5;
uniform float radius = 24.0;
uniform float streak = 0.0;      // bright strips along polished tubes
uniform vec2 joints = vec2(0.0);
uniform vec3 points[10];
uniform int point_count = 0;
varying vec3 at;
varying vec3 place;
varying vec3 face;

varying vec3 spot;

void vertex() {
	at = VERTEX;
	face = NORMAL;
	place = own_place(VERTEX, MODEL_MATRIX);
	spot = VERTEX;
	spin_thing(VERTEX, NORMAL);
}

void fragment() {
	vec3 c = paint(COLOR.rgb);
	if (kind == 1) {
		vec2 p = vec2(atan(at.x, at.z) * radius, -at.y);
		float w = abs(sin(p.x / 6.6 * 3.14159));
		float f = fract((p.y + (1.0 - w * w * w) * 2.6 * smoothstep(0.1, 0.75, length(at.xz) / radius)) / period + 0.3);
		float t = thick / period;
		float e = fwidth(p.y) / period * 0.7;
		c = mix(colour.rgb, second.rgb, smoothstep(1.0 - t - e, 1.0 - t + e, f) * smoothstep(1.0, 1.0 - 2.0 * e, f));
		c = mix(c, c * vec3(0.82, 0.90, 1.05), smoothstep(0.0, 70.0, p.y));
	} else if (kind == 2) {
		float d = 99.0;
		for (int i = 0; i < point_count - 1; i++) {
			vec2 s = points[i].xy, e = points[i + 1].xy;
			float t = clamp(dot(at.xy - s, e - s) / dot(e - s, e - s), 0.0, 1.0);
			vec2 l = at.xy - mix(s, e, t);
			l.y *= 1.5;
			d = min(d, length(l) - mix(points[i].z, points[i + 1].z, t));
		}
		// light runs over the meadow with the wind
		float gust = texture(noise, vec2(at.x * 0.5 - TIME * 5.0, at.y * 1.6) / 130.0).r + (texture(noise, at.xy * vec2(1.0, 2.0) / 40.0).b - 0.5) * 0.25;
		c = mix(colour.rgb, colour.rgb * vec3(1.28, 1.16, 0.85), smoothstep(0.52, 0.55, gust));
		c = mix(c, colour.rgb * vec3(0.72, 0.86, 0.95), smoothstep(0.42, 0.39, gust));
		c = mix(second.rgb, c, smoothstep(-0.15, 0.15, d));
	}
	if (joints.x > 0.0) {
		vec2 id;
		float d = wall_joint(UV, joints, id);
		c *= 1.0 + (floor(rnd(id) * 3.0) - 1.0) * 0.10 * COLOR.a;
		c = mix(c, c * 0.45, smoothstep(0.45, 0.35, d) * COLOR.a);
	}
	vec3 left = normalize((VIEW_MATRIX * vec4(-0.75, 0.62, 0.1, 0.0)).xyz);
	if (streak > 0.0) {
		float x = dot(NORMAL, (VIEW_MATRIX * vec4(1.0, 0.0, 0.0, 0.0)).xyz);
		float s = smoothstep(0.075, 0.06, abs(x + 0.56)) + 0.7 * smoothstep(0.022, 0.012, abs(x + 0.40));
		c = mix(c, vec3(1.0), streak * s * step(abs(normalize(face).y), 0.6));
		c = mix(c, c * vec3(0.55, 0.75, 0.95), streak * smoothstep(0.62, 0.66, x));
	}
	c *= 0.985 + 0.03 * texture(noise, place.xy / 90.0).r;
	ALBEDO = mix(c, haze_colour.rgb, haze);
	EMISSION = sun_rim(NORMAL, VIEW, c, left) * (1.0 - haze);
	ROUGHNESS = 1.0;
	SPECULAR = 0.0;
	EMISSION += glint(spot);
}
