shader_type spatial;
// A meadow hill in the distance with a path painted on it. Model space x, y in background pixels.
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"
uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec4 light : source_color = vec4(0.45, 0.95, 0.35, 1.0);
uniform vec4 dark : source_color = vec4(0.08, 0.70, 0.30, 1.0);
uniform vec4 path : source_color = vec4(1.0, 0.88, 0.55, 1.0);
uniform vec4 path_dark : source_color = vec4(0.85, 0.65, 0.35, 1.0);
uniform vec3 points[10];       // x, y, half width
uniform int point_count = 0;
uniform float haze = 0.1;
uniform vec4 haze_colour : source_color = vec4(0.80, 0.93, 1.0, 1.0);
uniform float fill = 0.08;
varying vec3 at;

void vertex() { at = VERTEX; }

void fragment() {
	vec2 p = at.xy;
	float n = texture(noise, p / 90.0).r - 0.5;
	float blades = texture(noise, p * vec2(1.0, 0.45) / 22.0).b - 0.5;
	vec3 c = mix(dark.rgb, light.rgb, clamp(0.55 + n * 1.3 + 0.35 * sin(p.y * 0.21 + p.x * 0.02 + n * 3.0), 0.0, 1.0));
	c *= 1.0 + blades * 0.45;
	float d = 99.0;
	for (int i = 0; i < point_count - 1; i++) {
		vec2 a = points[i].xy, b = points[i + 1].xy;
		float t = clamp(dot(p - a, b - a) / dot(b - a, b - a), 0.0, 1.0);
		vec2 q = p - mix(a, b, t);
		q.y *= 1.5;
		d = min(d, length(q) - mix(points[i].z, points[i + 1].z, t));
	}
	d += (texture(noise, p / 14.0).b - 0.5) * 1.1;
	vec3 way = mix(path_dark.rgb, path.rgb, smoothstep(0.2, -1.6, d)) * (1.0 + (texture(noise, p / 26.0).b - 0.5) * 0.25);
	c = mix(c, c * 0.72, smoothstep(1.6, 0.0, d));
	c = mix(c, way, smoothstep(0.25, -0.25, d));
	ALBEDO = mix(c, haze_colour.rgb, haze);
	ROUGHNESS = 0.9;
	SPECULAR = 0.1;
	EMISSION = ALBEDO * fill;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);  // no reflections of the scene, see mirror.gdshaderinc
	STYLE(ALBEDO)
}
