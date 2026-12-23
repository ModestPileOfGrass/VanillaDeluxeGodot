shader_type spatial;
// The open water behind everything, seen from below the surface: a rippling, shining surface at the top, deep blue below.
render_mode unshaded, shadows_disabled, fog_disabled;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform vec4 surface : source_color = vec4(0.62, 0.93, 0.80, 1.0);
uniform vec4 gold : source_color = vec4(1.0, 0.80, 0.42, 1.0);
uniform vec4 middle : source_color = vec4(0.10, 0.52, 0.62, 1.0);
uniform vec4 deep : source_color = vec4(0.03, 0.20, 0.42, 1.0);
uniform float level = 0.30;      // how far the surface reaches down, part of the screen
uniform vec2 sun_at = vec2(0.36, 0.0);

float ripple(vec2 p) {
	float a = texture(noise, p + vec2(TIME * 0.021, TIME * 0.013)).r - 0.5;
	float b = texture(noise, p * 1.7 - vec2(TIME * 0.017, -TIME * 0.019) + 0.37).r - 0.5;
	return 1.0 - smoothstep(0.0, 0.085, abs(a + b * 0.8));    // thin bright lines
}

void fragment() {
	float aspect = VIEWPORT_SIZE.x / VIEWPORT_SIZE.y;
	vec2 uv = SCREEN_UV;
	vec2 cam = CAMERA_POSITION_WORLD.xy * 0.00022;
	vec3 c = mix(surface.rgb, middle.rgb, smoothstep(0.0, 0.42, uv.y));
	c = mix(c, deep.rgb, smoothstep(0.30, 1.0, uv.y));
	float near_sun = exp(-length((uv - sun_at) * vec2(aspect, 1.0)) * 2.1);
	// the surface in perspective: far ripples are flat and small
	float far = max(level * 1.05 - uv.y, 0.0) / level;
	vec2 p = vec2((uv.x - 0.5) * aspect / (far * 1.6 + 0.10) + cam.x * 6.0, 1.0 / (far * 1.6 + 0.10)) * 0.085;
	float r = (ripple(p) + 0.6 * ripple(p * 1.9 + 0.21)) * smoothstep(0.0, 0.30, far);
	c = mix(c, surface.rgb * 1.05, smoothstep(0.0, 0.8, far) * 0.45);
	c += (gold.rgb * (0.35 + 1.5 * near_sun) + surface.rgb * 0.18) * r * 1.1;
	c += gold.rgb * near_sun * 0.55;
	// rays from the sun through the surface
	vec2 d = (uv - sun_at + vec2(0.0, 0.25)) * vec2(aspect, 1.0);
	float angle = atan(d.x, d.y);
	float ray = texture(noise, vec2(angle * 0.55 + cam.x, TIME * 0.006)).r * texture(noise, vec2(angle * 1.3 + 0.4, 0.5 - TIME * 0.008)).r * 4.0;
	c += gold.rgb * smoothstep(0.75, 1.7, ray) * 0.20 * smoothstep(1.05, 0.1, uv.y);
	ALBEDO = c;
}
