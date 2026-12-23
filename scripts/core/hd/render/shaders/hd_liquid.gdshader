shader_type spatial;
// Water, lava, poison: see hd_liquids.gd. UV = pixels from the middle, pixels below the surface (-1 at the far edge of the top).
render_mode unshaded, cull_disabled, shadows_disabled, fog_disabled, depth_draw_never;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform int kind = 0;
uniform vec4 light : source_color = vec4(1.0);
uniform vec4 body : source_color = vec4(0.2, 0.6, 0.8, 1.0);
uniform vec4 deep : source_color = vec4(0.1, 0.3, 0.5, 1.0);
uniform float clear = 0.45;
uniform float clock = 0.0;
varying float x;

float wave(float p, float t) {
	return sin(p * 0.131 + t * 1.9) * 1.3 + sin(p * 0.067 - t * 1.3) * 1.0 + sin(p * 0.29 + t * 2.7) * 0.4;
}

void vertex() {
	x = (MODEL_MATRIX * vec4(VERTEX, 1.0)).x;
	float slow = kind == 0 ? 1.0 : 0.6;
	VERTEX.y += wave(x + VERTEX.z * 0.8, clock * slow) * smoothstep(12.0, 0.0, max(UV.y, 0.0));
	POSITION = PROJECTION_MATRIX * (MODELVIEW_MATRIX * vec4(VERTEX, 1.0));
	if (UV.y > -0.5) POSITION.z = POSITION.w * 0.98;   // before every character, however deep his body is
}

void fragment() {
	float d = UV.y;
	float a = texture(noise, vec2(x, d) / vec2(170.0, 90.0) + vec2(clock * 0.011, -clock * 0.013)).r;
	float b = texture(noise, vec2(x, d) / vec2(90.0, 48.0) - vec2(clock * 0.017, clock * 0.009)).r;
	vec3 c = mix(body.rgb, deep.rgb, smoothstep(0.0, 110.0, d));
	float alpha = clear;
	if (kind == 0) {
		float net = 1.0 - smoothstep(0.0, 0.07, abs(a + b - 1.0));
		c += light.rgb * net * 0.16 * smoothstep(90.0, 4.0, d);
		alpha = mix(clear * 0.8, clear * 1.5, smoothstep(0.0, 120.0, d));
	} else if (kind == 1) {
		float k = a * 0.6 + b * 0.4;
		c = mix(deep.rgb, body.rgb, smoothstep(0.34, 0.48, k + 0.14 * smoothstep(60.0, 0.0, d)));
		c = mix(c, light.rgb, smoothstep(0.54, 0.66, k + 0.10 * smoothstep(40.0, 0.0, d)));
	} else {
		c = mix(c, light.rgb, 0.35 * smoothstep(0.52, 0.66, a * 0.5 + b * 0.5));
		vec2 q = vec2(x / 22.0, d / 22.0 + clock * 0.25);   // slow bubbles
		vec2 i = floor(q);
		float r = fract(sin(dot(i, vec2(12.9898, 78.233))) * 43758.5453);
		float l = length(fract(q) - 0.5);
		c += light.rgb * 0.35 * step(0.72, r) * smoothstep(0.05, 0.0, abs(l - 0.10 - 0.14 * fract(r * 7.0)));
	}
	if (d < 0.0) {   // the upper side
		c = mix(light.rgb, body.rgb, 0.35 - 0.6 * d * 0.5);
		alpha = kind == 0 ? 0.62 : 1.0;
	}
	float line = smoothstep(3.2, 0.6, abs(d - 0.6));
	c = mix(c, light.rgb * (kind == 1 ? 1.25 : 1.05), line * 0.8);
	alpha = max(alpha, line * 0.85);
	ALBEDO = c;
	ALPHA = clamp(alpha, 0.0, 1.0);
}
