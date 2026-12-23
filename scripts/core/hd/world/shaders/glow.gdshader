shader_type spatial;
// Light you can see: kind 0 flame, 1 beam from a window or an opening, 2 soft ball around a lamp.
render_mode unshaded, blend_add, shadows_disabled, fog_disabled, depth_draw_never, cull_disabled;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform int kind : hint_range(0, 2) = 0;
uniform vec4 inner : source_color = vec4(1.0, 0.93, 0.55, 1.0);
uniform vec4 outer : source_color = vec4(1.0, 0.42, 0.10, 1.0);
uniform float power = 1.0;
uniform float speed = 1.0;
uniform float fade_in = 0.05;    // of a beam at its upper end
varying float salt;

void vertex() {
	vec3 o = (MODEL_MATRIX * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
	salt = fract(dot(o, vec3(0.0137, 0.0291, 0.0)));
}

void fragment() {
	vec2 p = UV;
	float a = 0.0;
	vec3 c = outer.rgb;
	if (kind == 0) {
		float y = 1.0 - p.y;
		float w = (texture(noise, vec2(p.x * 0.25 + salt, p.y * 0.35 + TIME * speed * 0.9 + salt * 9.0)).r - 0.5) * 0.55 * y;
		float body = (0.62 * sqrt(max(y, 0.0)) + 0.12) * pow(max(1.0 - y, 0.0), 0.75) * 1.7;
		float d = body - abs((p.x - 0.5 + w) * 2.0);
		a = smoothstep(0.0, 0.28, d) * smoothstep(0.0, 0.08, y);
		c = mix(outer.rgb, inner.rgb, smoothstep(0.15, 0.55, d));
	} else if (kind == 1) {
		float n = texture(noise, vec2(p.x * 0.9 + TIME * 0.012 * speed + salt, 0.2)).r;
		a = smoothstep(0.0, 0.25, p.x) * smoothstep(1.0, 0.75, p.x) * pow(max(1.0 - p.y, 0.0), 1.3) * smoothstep(0.0, fade_in, p.y) * (0.35 + n * 1.1);
		c = mix(outer.rgb, inner.rgb, 1.0 - p.y);
	} else {
		a = pow(max(1.0 - length(p - 0.5) * 2.0, 0.0), 2.2) * (0.92 + 0.08 * sin(TIME * 7.0 * speed + salt * 40.0));
		c = mix(outer.rgb, inner.rgb, a);
	}
	ALBEDO = c * power;
	ALPHA = clamp(a, 0.0, 1.0);
}
