// What an art direction changes on every surface: how light falls and what the surface is made of. Only compiled into the
// shaders when the style asks for it ("surface" in a style file), see HdTheme.material().
//   STYLE(colour) goes at the end of fragment().
#ifdef STYLED
uniform sampler2D style_noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform float s_wrap = 0.35;        // light reaches around round things
uniform float s_cel = 0.0;          // 1: light and shadow with a clear border
uniform float s_edge = 0.05;        // softness of that border
uniform float s_shine = 1.0;        // strength of highlights
uniform vec4 s_shadow : source_color = vec4(0.0, 0.0, 0.0, 1.0);  // colour in the shadow
uniform float s_clay = 0.0;         // finger marks and dents
uniform float s_paper = 0.0;        // fibres
uniform float s_brush = 0.0;        // strokes of paint
uniform float s_flock = 0.0;        // fine coloured crumbs
uniform float s_wet = 0.0;          // wet patches
uniform float s_shade_min = 0.0;    // shadows never get darker than this part of the light
uniform float s_rim = 0.0;          // light along the outline
uniform vec4 s_rim_colour : source_color = vec4(1.0, 0.8, 0.5, 1.0);

vec2 style_rnd(vec2 p) { return fract(sin(vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)))) * 43758.5453); }

float style_clay(vec2 p) {
	float h = (texture(style_noise, p / 130.0).r - 0.5) * 5.0 + (texture(style_noise, p / 45.0).r - 0.5) * 1.2;
	vec2 g = p / 9.0;
	vec2 c = floor(g);
	vec2 a = style_rnd(c);
	if (a.x < 0.45) {  // a finger print
		vec2 q = (g - c - 0.5) * vec2(1.0, 0.75);
		float t = a.y * 6.28;
		q = mat2(vec2(cos(t), sin(t)), vec2(-sin(t), cos(t))) * q;
		float d = length(q - vec2(0.0, 0.25));
		h += (sin(d * 62.0 + texture(style_noise, p / 30.0).r * 5.0) * 0.055 - 0.35) * smoothstep(0.42, 0.18, length(q));
	}
	return h;
}

float style_strokes(vec2 p) {
	float t = (texture(style_noise, p / 260.0).r - 0.5) * 5.0;
	vec2 q = mat2(vec2(cos(t), sin(t)), vec2(-sin(t), cos(t))) * p;
	return texture(style_noise, q * vec2(1.0, 0.16) / 34.0).b * 0.65 + texture(style_noise, q * vec2(1.0, 0.12) / 13.0).b * 0.35;
}

void style_surface(vec3 at, mat4 to_world, mat4 to_view, inout vec3 normal, inout vec3 c, inout float rough) {
	vec3 w = (to_world * vec4(at, 1.0)).xyz;
	vec2 p = w.xy * (700.0 / -at.z) + vec2(0.0, w.z * 0.7);  // the same size on far things
	vec3 right = to_view[0].xyz, up = to_view[1].xyz;
	float e = 0.25;
	if (s_clay > 0.0) {
		float h = style_clay(p);
		vec2 g = vec2(style_clay(p + vec2(e, 0.0)) - h, style_clay(p + vec2(0.0, e)) - h) / e;
		normal = normalize(normal - (right * g.x + up * g.y) * s_clay);
		c *= 1.0 + h * 0.03 * s_clay;
	}
	if (s_paper > 0.0) {
		float f = texture(style_noise, p * vec2(1.0, 0.35) / 22.0).b + texture(style_noise, p.yx * vec2(1.0, 0.4) / 17.0).b - 1.0;
		float f2 = texture(style_noise, (p + vec2(0.4, -0.4)) * vec2(1.0, 0.35) / 22.0).b + texture(style_noise, (p + vec2(0.4, -0.4)).yx * vec2(1.0, 0.4) / 17.0).b - 1.0;
		normal = normalize(normal + (right - up) * (f - f2) * 0.5 * s_paper);
		c *= 1.0 + f * 0.16 * s_paper;
	}
	if (s_brush > 0.0) {
		float s = style_strokes(p) - 0.5;
		float s2 = style_strokes(p + vec2(0.35, -0.35)) - 0.5;
		normal = normalize(normal + (right - up) * (s - s2) * 1.6 * s_brush);
		c *= 1.0 + s * 0.75 * s_brush;
		c = mix(c, c * vec3(1.12, 1.0, 0.82), clamp(s * 2.0, 0.0, 1.0) * s_brush);
		c = mix(c, c * vec3(0.82, 0.95, 1.18), clamp(-s * 2.0, 0.0, 1.0) * s_brush);
	}
	if (s_flock > 0.0) {
		vec2 q = floor(p * 2.6);
		vec2 a = style_rnd(q);
		c *= 1.0 + (a.x - 0.5) * 0.55 * s_flock;
		normal = normalize(normal + (right * (a.x - 0.5) + up * (a.y - 0.5)) * 0.7 * s_flock);
	}
	if (s_wet > 0.0) {
		float k = smoothstep(0.42, 0.62, texture(style_noise, p / 90.0).r) * s_wet;
		c *= 1.0 - 0.30 * k;
		rough = mix(rough, 0.16, k);
	}
}

vec3 style_rim(vec3 normal, vec3 view) {
	return s_rim_colour.rgb * s_rim * pow(1.0 - clamp(dot(normal, view), 0.0, 1.0), 2.5);
}

void light() {
	float n = dot(NORMAL, LIGHT);
	float shade = mix(s_shade_min, 1.0, ATTENUATION);
	float lit = clamp((n + s_wrap) / (1.0 + s_wrap), 0.0, 1.0);
	float cut = smoothstep(0.42 - s_edge, 0.42 + s_edge, lit * shade) * 0.78 + smoothstep(0.80 - s_edge, 0.80 + s_edge, lit * shade) * 0.22;
	lit = mix(lit * shade, cut, s_cel);
	DIFFUSE_LIGHT += (LIGHT_IS_DIRECTIONAL ? mix(s_shadow.rgb, vec3(1.0), lit) : vec3(clamp((n + s_wrap) / (1.0 + s_wrap), 0.0, 1.0) * ATTENUATION)) * LIGHT_COLOR / PI;
	DIFFUSE_LIGHT += BACKLIGHT * clamp(-n * 0.6 + 0.4, 0.0, 1.0) * ATTENUATION * LIGHT_COLOR / PI;
	float nh = clamp(dot(NORMAL, normalize(LIGHT + VIEW)), 0.0, 1.0);
	float a = max(ROUGHNESS * ROUGHNESS, 0.004);
	float d = nh * nh * (a * a - 1.0) + 1.0;
	float s = a * a / (d * d) * 0.022 * SPECULAR_AMOUNT;
	s = mix(s, smoothstep(0.25, 0.32, s) * 0.45, s_cel);
	SPECULAR_LIGHT += LIGHT_COLOR / PI * min(s, 6.0) * s_shine * clamp(n * 4.0, 0.0, 1.0) * ATTENUATION;
}
#define STYLE(c) { vec3 _c = ALBEDO; float _r = ROUGHNESS; vec3 _n = NORMAL; style_surface(VERTEX, INV_VIEW_MATRIX, VIEW_MATRIX, _n, _c, _r); ALBEDO = _c; ROUGHNESS = _r; NORMAL = _n; EMISSION += style_rim(NORMAL, VIEW) * _c; }
#else
#define STYLE(c)
#endif
