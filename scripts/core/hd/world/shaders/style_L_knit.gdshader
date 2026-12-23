shader_type spatial;
// Knitted wool and felt. kind 0: vertex or instance colour, 1: striped hill like a knitted hat, 2: meadow with a path.
render_mode specular_disabled;
#include "style_kit.gdshaderinc"
#include "style_L_yarn.gdshaderinc"
uniform int kind = 0;
uniform vec4 colour : source_color = vec4(0.5, 0.7, 0.3, 1.0);
uniform vec4 second : source_color = vec4(0.8, 0.5, 0.3, 1.0);
uniform float period = 15.0;
uniform float zigzag = 5.5;     // height of the coloured band
uniform float radius = 24.0;
uniform float felt = 0.0;        // 1: pressed wool without stitches
uniform float ribs = 0.0;        // distance of the ribs of a cuff, for tubes
uniform float gold = 0.0;        // metal thread
uniform float lumps = 0.0;
uniform float haze = 0.0;
uniform vec4 haze_colour : source_color = vec4(0.70, 0.86, 0.98, 1.0);
uniform vec2 joints = vec2(0.0);
uniform vec3 points[10];
uniform int point_count = 0;
varying vec3 at;
varying vec3 place;
varying vec3 face;
varying vec3 spot;
varying mat3 to_view;

void vertex() {
	at = VERTEX;
	face = NORMAL;
	spot = VERTEX;
	place = own_place(VERTEX, MODEL_MATRIX);
	vec3 size = vec3(length(MODEL_MATRIX[0].xyz), length(MODEL_MATRIX[1].xyz), length(MODEL_MATRIX[2].xyz));
	VERTEX += NORMAL / size * lumps * (sin(place.x * 0.41 + place.y * 0.23) + sin(place.y * 0.53 - place.z * 0.3));
	spin_thing(VERTEX, NORMAL);
	to_view = mat3(MODELVIEW_MATRIX[0].xyz / size.x, MODELVIEW_MATRIX[1].xyz / size.y, MODELVIEW_MATRIX[2].xyz / size.z);
}

float surface(vec2 p) {
	float h = mix(wool(p), (texture(noise, p / 24.0).b - 0.5) * 1.1 + (texture(noise, p / 9.0).b - 0.5) * 0.5 + (texture(noise, p / 150.0).r - 0.5) * 1.5, felt);
	if (ribs > 0.0) h += 1.5 * sqrt(max(0.0, 1.0 - pow(abs(fract(p.x / ribs) * 2.0 - 1.0), 2.0)));
	return h;
}

float way(vec2 p) {
	float d = 99.0;
	for (int i = 0; i < point_count - 1; i++) {
		vec2 s = points[i].xy, e = points[i + 1].xy;
		float t = clamp(dot(p - s, e - s) / dot(e - s, e - s), 0.0, 1.0);
		vec2 l = p - mix(s, e, t);
		l.y *= 1.5;
		d = min(d, length(l) - mix(points[i].z, points[i + 1].z, t));
	}
	return d;
}

void fragment() {
	vec3 a = abs(normalize(face));
	bool tube = kind == 1 || ribs > 0.0;
	vec2 p = tube ? vec2(atan(at.x, at.z) * (kind == 1 ? radius : 16.0), -(kind == 1 ? at.y : place.y))
		: (kind == 2 ? vec2(at.x, -at.y) : (a.z > 0.5 ? vec2(place.x, -place.y) : (a.x > a.y ? vec2(place.z, -place.y) : place.xz)));
	vec3 c = paint(COLOR.rgb);
	if (kind == 1) {
		vec2 q = knit_centre(p);
		float w = abs(mod(floor(q.x / stitch.x), 4.0) - 2.0);    // zigzag, stitch by stitch
		float f = fract((q.y + w * stitch.y * 0.9) / period + 0.12);
		c = mix(colour.rgb, second.rgb, step(1.0 - zigzag / period, f));
	} else if (kind == 2) {
		vec2 q = knit_centre(p);
		c = mix(second.rgb, colour.rgb, step(0.0, way(vec2(q.x, -q.y))));
	}
	if (joints.x > 0.0) {
		vec2 id;
		float d = wall_joint(UV, joints, id);
		c *= 1.0 + (rnd(id) - 0.5) * 0.35 * COLOR.a;
		c = mix(c, c * 0.4, smoothstep(0.8, 0.4, d) * COLOR.a);
	}
	float e = 0.22;
	float h = surface(p);
	vec2 g = vec2(surface(p + vec2(e, 0.0)) - h, surface(p + vec2(0.0, e)) - h) / e * depth_;
	g /= max(1.0, length(g) / 1.4);
	vec3 right = tube ? normalize(vec3(at.z, 0.0, -at.x) + vec3(1e-4, 0.0, 0.0)) : (kind != 2 && a.z <= 0.5 && a.x > a.y ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0));
	vec3 down = kind == 0 && !tube && a.z <= 0.5 && a.y >= a.x ? vec3(0.0, 0.0, 1.0) : vec3(0.0, -1.0, 0.0);
	NORMAL = normalize(NORMAL - to_view * (right * g.x + down * g.y) * 0.55);
	vec3 y = yarn(c, p, knit(p).x);
	c = mix(y, c * (0.92 + 0.35 * (texture(noise, p / 22.0).b - 0.4)), felt);
	if (ribs > 0.0) c *= mix(0.5, 1.05, smoothstep(0.0, 0.45, 0.5 - abs(fract(p.x / ribs) - 0.5)));
	ALBEDO = mix(c, haze_colour.rgb, haze);
	if (gold > 0.0) {
		vec3 m = (INV_VIEW_MATRIX * vec4(reflect(-VIEW, NORMAL), 0.0)).xyz;
		EMISSION = c * gold * (smoothstep(-0.2, 0.9, m.y - m.x * 0.4) * 0.55 + 0.9 * smoothstep(0.80, 0.97, dot(m, normalize(vec3(-0.4, 0.6, 0.7)))));
	}
	EMISSION += glint(spot);
	ROUGHNESS = 1.0;
}
