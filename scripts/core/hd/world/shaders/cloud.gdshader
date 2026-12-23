shader_type spatial;
// A cloud of soft balls on one flat rectangle. UV 0..1, size = pixels of the rectangle. Instance colour: r = random,
// g = strength, b = haze.
render_mode unshaded, shadows_disabled, fog_disabled, depth_draw_never;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform vec4 light : source_color = vec4(1.0, 1.0, 1.0, 1.0);
uniform vec4 shade : source_color = vec4(0.62, 0.80, 0.98, 1.0);
uniform vec4 far : source_color = vec4(0.45, 0.75, 1.0, 1.0);
uniform float fluff = 0.5;    // broken edge
uniform float soft = 0.12;    // soft edge
uniform float flat_base = 0.75;
uniform int balls : hint_range(4, 24) = 16;
uniform float drift = 0.0;
varying vec4 info;
varying vec2 size;

float rnd(float a) { return fract(sin(a * 12.9898 + info.r * 78.233) * 43758.5453); }

void vertex() {
	info = COLOR;
	size = vec2(length(MODEL_MATRIX[0].xyz), length(MODEL_MATRIX[1].xyz));
}

void fragment() {
	float aspect = size.x / size.y;
	vec2 p = vec2((UV.x - 0.5) * aspect, 0.5 - UV.y) * 2.0;    // height -1..1
	float half_w = aspect;
	vec2 wob = vec2(texture(noise, p * 0.11 + info.r * 7.0).r, texture(noise, p * 0.11 + 0.37 + info.r * 3.0).r) - 0.5;
	vec2 fine = vec2(texture(noise, p * 0.32 + info.r).r, texture(noise, p * 0.32 + 0.71).r) - 0.5;
	vec2 q = p + (wob * 0.7 + fine * 0.35) * fluff;
	float best = 0.0;
	float sum = 0.0;
	vec3 nor = vec3(0.0);
	for (int i = 0; i < balls; i++) {
		float f = (float(i) + 0.5) / float(balls);
		float x = (f * 2.0 - 1.0);
		float hump = sqrt(max(0.0, 1.0 - x * x));
		float r = (0.22 + 0.36 * hump) * (0.75 + 0.5 * rnd(float(i)));
		vec2 c = vec2(x * (half_w - 0.45), -0.62 + r * 0.6 + hump * 0.42 * rnd(float(i) + 31.0));
		vec2 d = (q - c) / r;
		float h = 1.0 - dot(d, d);
		if (h > 0.0) {
			float w = h * h * (0.6 + 0.8 * rnd(float(i) + 7.0));
			nor += vec3(d, sqrt(h)) * w;
			sum += w;
			best = max(best, h);
		}
	}
	float a = smoothstep(0.0, soft * 4.0, best);
	a *= smoothstep(-0.98, -0.98 + 0.45 * flat_base + 0.05, p.y + (wob.y + fine.y) * 0.5);
	vec3 n = sum > 0.0 ? normalize(nor / sum + vec3(fine * 0.8, 0.0)) : vec3(0.0, 0.0, 1.0);
	float l = clamp(dot(n, normalize(vec3(-0.45, 0.8, 0.35))) * 0.6 + 0.45, 0.0, 1.0);
	l = clamp(l * 0.7 + (p.y + 0.6) * 0.42, 0.0, 1.0);
	vec3 c = mix(shade.rgb, light.rgb, smoothstep(0.12, 0.85, l));
	ALBEDO = mix(c, far.rgb, info.b);
	ALPHA = a * info.g;
}
