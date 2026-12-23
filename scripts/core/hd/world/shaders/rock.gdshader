shader_type spatial;
// Stones with flat faces and worn edges, see hd_rock.gd. UV.x = closeness of an edge, UV.y = a number for each face.
// COLOR.rgb = colour of the stone, COLOR.a = how much may grow on it.
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"
uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec4 edge_colour : source_color = vec4(1.0, 0.93, 0.80, 1.0);
uniform float edge = 0.35;       // light worn edges
uniform float faces = 0.16;      // difference between the faces
uniform float mottle = 0.14;     // large soft spots
uniform float spot = 60.0;       // their size
uniform vec4 moss : source_color = vec4(0.25, 0.42, 0.22, 1.0);
uniform float growth = 0.0;      // moss on upper sides
uniform float wet = 0.5;         // moist places
uniform float rough = 0.72;
uniform float gloss = 0.45;
uniform float foot = 0.0;        // darker where the stone sinks into the wall at this z
uniform float foot_size = 0.0;   // 0 = off
uniform float dents = 0.0;      // soft hollows on large stones
uniform float haze = 0.0;
uniform vec4 haze_colour : source_color = vec4(0.5, 0.6, 0.8, 1.0);
uniform float fill = 0.0;
#include "caustic.gdshaderinc"
varying vec3 world;
varying vec3 up_side;

void vertex() {
	world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	up_side = MODEL_NORMAL_MATRIX * NORMAL;
}

void fragment() {
	vec2 p = world.xy + vec2(0.0, world.z * 0.8);
	float up = normalize(up_side).y;
	vec3 c = pow(max(COLOR.rgb, vec3(0.0)), vec3(2.2));
	c *= 1.0 + (UV.y - 0.5) * 2.0 * faces;
	float big = texture(noise, p / (spot * 3.0)).r;
	float small = texture(noise, p / spot + 0.37).r;
	c *= 1.0 + (smoothstep(0.42, 0.50, small) - 0.5) * mottle + (big - 0.5) * mottle * 2.0;
	float e = smoothstep(0.22, 0.75, UV.x);
	c = mix(c, c * 1.25 + edge_colour.rgb * 0.10, e * edge * clamp(0.55 + 0.6 * up, 0.0, 1.0));
	float damp = smoothstep(0.50, 0.62, texture(noise, p / 130.0 + 0.71).r) * wet;
	c *= 1.0 - 0.25 * damp;
	float r = mix(rough, 0.22, damp);
	if (growth > 0.0) {
		float m = smoothstep(0.18, 0.55, up + (small - 0.5) * 1.3 + (texture(noise, p / 19.0).b - 0.5) * 0.35) * clamp(smoothstep(0.36, 0.54, texture(noise, p / 210.0 + 0.13).r) * COLOR.a * growth, 0.0, 1.0);
		c = mix(c, moss.rgb * (0.75 + 0.5 * texture(noise, p / 9.0).b), m);
		r = mix(r, 0.95, m);
	}
	if (dents > 0.0) {
		float s1 = spot * 2.2;
		vec2 g = vec2(texture(noise, (p + vec2(3.0, 0.0)) / s1).r - texture(noise, (p - vec2(3.0, 0.0)) / s1).r, texture(noise, (p + vec2(0.0, 3.0)) / s1).r - texture(noise, (p - vec2(0.0, 3.0)) / s1).r) * s1 * 0.17;
		NORMAL = normalize(NORMAL - (VIEW_MATRIX[0].xyz * g.x + VIEW_MATRIX[1].xyz * g.y) * dents);
	}
	if (foot_size > 0.0) c *= mix(0.45, 1.0, smoothstep(0.0, 1.0, (world.z - foot) / foot_size));
	if (caustic > 0.0) c += caustics(world.xy, c, up);
	ALBEDO = mix(c, haze_colour.rgb, haze);
	ROUGHNESS = r;
	SPECULAR = gloss * (1.0 - haze);
	EMISSION = ALBEDO * fill;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
	STYLE(ALBEDO)
}
