shader_type spatial;
// Paper: cut and folded card. Vertex or instance colour (sRGB). print 0: plain, 1: dots, 2: stripes, 3: checks.
// kind 0: thing, 1: round hill with glued strips, 2: hill sheet with a path, 3: sky sheet
render_mode diffuse_lambert_wrap, specular_schlick_ggx;
#include "style_kit.gdshaderinc"
uniform int kind = 0;
uniform vec4 colour : source_color = vec4(0.5, 0.7, 0.3, 1.0);
uniform vec4 second : source_color = vec4(0.8, 0.5, 0.3, 1.0);
uniform float period = 15.0;
uniform float thick = 5.5;
uniform float fibre = 1.0;       // visible fibres
uniform float folds = 0.0;       // light worn folds on boxes
uniform float ribs = 0.0;        // corrugated card, distance of the ribs
uniform float foil = 0.0;        // metal paper
uniform float rough = 0.85;
uniform vec2 joints = vec2(0.0);
uniform int print = 0;
uniform vec3 points[10];
uniform int point_count = 0;
uniform float through = 0.25;    // light shines through
varying vec3 at;
varying vec3 place;
varying vec3 face;
varying mat3 to_view;

varying vec3 spot;

void vertex() {
	at = VERTEX;
	face = NORMAL;
	place = own_place(VERTEX, MODEL_MATRIX);
	spot = VERTEX;
	spin_thing(VERTEX, NORMAL);
	to_view = mat3(normalize(MODELVIEW_MATRIX[0].xyz), normalize(MODELVIEW_MATRIX[1].xyz), normalize(MODELVIEW_MATRIX[2].xyz));
}

float pulp(vec2 p) {
	return texture(noise, p * vec2(0.25, 1.0) / 40.0).b * 0.4 + texture(noise, p.yx * vec2(0.3, 1.0) / 33.0 + 0.3).b * 0.35 + texture(noise, p / 14.0).b * 0.25;
}

// lower border of strip number i on a hill, cut in waves
float strip(float x, float i) {
	float w = abs(sin((x / 5.6 + i * 0.37) * 3.14159));
	return i * period + w * w * 2.8 + (texture(noise, vec2(x / 300.0, i * 0.3)).r - 0.5) * 4.0;
}

void fragment() {
	vec3 n = normalize(face);
	vec3 a = abs(n);
	vec2 p = a.z > a.x && a.z > a.y ? place.xy : (a.x > a.y ? place.zy : place.xz);
	vec3 c = paint(COLOR.rgb);
	float shade = 1.0;
	float lift = 0.0;
	if (kind == 1) {
		c = colour.rgb;
		float y = -at.y;
		for (float i = 0.0; i < 8.0; i++) {
			float top = strip(at.x, i) + 4.5, low = strip(at.x + 2.8, i) + 4.5 + thick;
			if (y > top - 0.45 && y < low) { c = y < top ? second.rgb * 1.5 + 0.12 : second.rgb; shade = 1.0; }
			else if (y >= low) {
				float d = y - (strip(at.x + 1.7, i) + 4.5 + thick);
				shade = min(shade, 1.0 - 0.42 * exp(-max(d, 0.0) / 1.3));
			}
		}
	} else if (kind == 2) {
		c = colour.rgb;
		float d = 99.0;
		for (int i = 0; i < point_count - 1; i++) {
			vec2 s = points[i].xy, e = points[i + 1].xy;
			float t = clamp(dot(at.xy - s, e - s) / dot(e - s, e - s), 0.0, 1.0);
			vec2 l = at.xy - mix(s, e, t);
			l.y *= 1.5;
			d = min(d, length(l) - mix(points[i].z, points[i + 1].z, t));
		}
		c = d < 0.0 ? (d > -0.4 ? second.rgb * 1.3 + 0.1 : second.rgb) : c;
		shade = d > 0.0 ? 1.0 - 0.4 * exp(-d / 1.2) : 1.0;
	}
	if (print == 1) { vec2 g = place.xy / 6.0; g.x += 0.5 * mod(floor(g.y), 2.0); c = mix(c, second.rgb, smoothstep(0.24, 0.20, length(fract(g) - 0.5))); }
	if (print == 2) c = mix(c, second.rgb, smoothstep(0.30, 0.26, abs(fract((place.x + place.y) / 7.0) - 0.5)));
	if (print == 3) c = mix(c, second.rgb, 0.5 * (step(0.5, fract(place.x / 9.0)) + step(0.5, fract(place.y / 9.0))));
	if (joints.x > 0.0) {
		vec2 id;
		float d = wall_joint(UV, joints, id);
		c *= 1.0 + (rnd(id) - 0.5) * 0.30 * COLOR.a;
		c = mix(c, c * 0.45, smoothstep(0.5, 0.3, d) * COLOR.a);
	}
	float h = pulp(p);
	float hx = pulp(p + vec2(0.35, 0.0)), hy = pulp(p + vec2(0.0, 0.35));
	vec3 right = a.x > a.z && a.x > a.y ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
	vec3 up = a.y > a.x && a.y > a.z ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0);
	vec3 lean = (right * (h - hx) + up * (h - hy)) * 0.9 * fibre;
	if (ribs > 0.0) {
		float r = length(at.xz);
		float w = atan(at.x, at.z) * r / ribs * 6.2831853;
		vec3 side = normalize(vec3(at.z, 0.0, -at.x) + vec3(1e-4));
		lean += side * cos(w) * 0.55 * step(a.y, 0.5);
		shade *= mix(1.0, 0.80 + 0.20 * sin(w), step(a.y, 0.5));
	}
	if (foil > 0.0) {
		vec4 k = texture(noise, p / 60.0);
		lean += (right * (k.r - 0.5) + up * (texture(noise, p / 60.0 + 0.4).r - 0.5)) * 1.4;
	}
	NORMAL = normalize(NORMAL + to_view * lean);
	c *= 1.0 + (h - 0.5) * 0.30 * fibre;
	c = mix(c, c * 1.2 + 0.05, step(0.78, texture(noise, p / 19.0).b) * 0.35 * fibre);
	float edge = smoothstep(0.97, 0.80, max(a.x, max(a.y, a.z)));
	c = mix(c, c * 0.6 + 0.42, edge * folds);
	ALBEDO = c * shade;
	ROUGHNESS = mix(rough, 0.35, foil);
	SPECULAR = 0.25;
	BACKLIGHT = c * through * 0.5;
	if (foil > 0.0) {
		vec3 m = (INV_VIEW_MATRIX * vec4(reflect(-VIEW, NORMAL), 0.0)).xyz;
		float s = smoothstep(-0.1, 0.9, m.y + m.x * 0.35) + 0.9 * smoothstep(0.28, 0.12, abs(atan(m.x, m.z) + 0.5 + m.y * 0.6));
		ALBEDO = c * 0.8;
		EMISSION = c * s * foil * 0.7;
	}
	EMISSION += glint(spot);
}
