shader_type spatial;
// Fallback for tiles without an own shape: the original small picture with smooth, clean edges instead of steps.
render_mode cull_disabled, diffuse_lambert_wrap;
#include "style.gdshaderinc"
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform sampler2D picture : source_color, filter_nearest, repeat_disable;
uniform sampler2D swell : filter_linear, repeat_disable, hint_default_black;   // how far the front comes out, 30 = 1 pixel
uniform float crisp = 0.22;   // half width of an edge, in pixels
uniform float fill = 0.10;
uniform float relief = 1.0;

void fragment() {
	vec2 size = vec2(textureSize(picture, 0));
	vec2 p = UV * size - 0.5;
	vec2 b = floor(p);
	vec2 f = p - b;
	vec3 sum = vec3(0.0), low = vec3(9.0), high = vec3(-9.0);
	float weight = 0.0, cover = 0.0, all = 0.0;
	for (int y = -1; y <= 2; y++) for (int x = -1; x <= 2; x++) {
		vec4 t = texelFetch(picture, ivec2(clamp(b + vec2(float(x), float(y)), vec2(0.0), size - 1.0)), 0);
		vec2 d = vec2(float(x), float(y)) - f;
		float w = exp(-dot(d, d) * 1.15);
		all += w;
		cover += w * t.a;
		if (t.a > 0.5) {
			sum += t.rgb * w;
			weight += w;
			if (dot(d, d) < 1.7) { low = min(low, t.rgb); high = max(high, t.rgb); }
		}
	}
	float a = cover / all;
	if (a < 0.40 || weight <= 0.0) discard;
	vec3 c = sum / weight;
	low = min(low, c);
	high = max(high, c);
	vec3 k = (c - low) / max(high - low, vec3(0.004));  // the blur, pulled back to the two colours of the edge
	c = mix(low, high, smoothstep(0.5 - crisp * 1.6, 0.5 + crisp * 1.6, k));
	// a rounded edge: the picture bends away where its outline is near, bright parts lie a little higher
	vec2 lean = vec2(0.0);
	float near = dot(c, vec3(0.3, 0.6, 0.1));
	for (int i = 0; i < 12; i++) {
		float t = float(i) * 0.5236;
		vec2 d = vec2(cos(t), sin(t)) * (i % 2 == 0 ? 2.6 : 1.3);
		vec4 q = texelFetch(picture, ivec2(clamp(b + f + d + 0.5, vec2(0.0), size - 1.0)), 0);
		lean += d * ((1.0 - q.a) * 0.55 + (near - dot(q.rgb, vec3(0.3, 0.6, 0.1))) * q.a * 0.9 * relief);
	}
	if (abs(NORMAL.z) > 0.7) {   // the front: round like the body it stands for
		vec2 s = 1.0 / size;
		vec2 slope = vec2(texture(swell, UV - vec2(s.x * 1.2, 0.0)).r - texture(swell, UV + vec2(s.x * 1.2, 0.0)).r, texture(swell, UV - vec2(0.0, s.y * 1.2)).r - texture(swell, UV + vec2(0.0, s.y * 1.2)).r) * (255.0 / 30.0 / 2.4);
		slope = clamp(slope, vec2(-1.6), vec2(1.6));
		NORMAL = normalize(NORMAL + VIEW_MATRIX[0].xyz * slope.x - VIEW_MATRIX[1].xyz * slope.y);
	}
	NORMAL = normalize(NORMAL + (VIEW_MATRIX[0].xyz * lean.x - VIEW_MATRIX[1].xyz * lean.y) * 0.22);
	ALBEDO = mix(sum / weight, c, 0.75);
	ROUGHNESS = 0.7;
	SPECULAR = 0.2;
	EMISSION = ALBEDO * fill;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
	STYLE(ALBEDO)
}
