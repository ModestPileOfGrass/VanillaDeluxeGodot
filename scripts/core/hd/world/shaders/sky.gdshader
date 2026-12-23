shader_type spatial;
// Sky picture behind everything. UV.y = 0 at the top of the screen .. 1 at the bottom, also when the window is wide.
render_mode unshaded, shadows_disabled, fog_disabled;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform vec4 high : source_color = vec4(0.05, 0.42, 0.98, 1.0);
uniform vec4 middle : source_color = vec4(0.25, 0.66, 1.0, 1.0);
uniform vec4 horizon : source_color = vec4(0.86, 0.96, 1.0, 1.0);
uniform vec4 sun : source_color = vec4(1.0, 0.95, 0.80, 1.0);
uniform vec2 sun_at = vec2(0.12, 0.06);
uniform float sun_size = 0.5;
uniform float sun_power = 0.25;
uniform float veil = 0.10;      // thin high clouds
uniform float horizon_at = 0.66;

void fragment() {
	float y = SCREEN_UV.y;
	vec3 c = mix(high.rgb, middle.rgb, smoothstep(0.0, horizon_at * 0.75, y));
	c = mix(c, horizon.rgb, smoothstep(horizon_at * 0.45, horizon_at, y));
	vec2 a = SCREEN_UV * vec2(VIEWPORT_SIZE.x / VIEWPORT_SIZE.y, 1.0);
	float n = texture(noise, vec2(a.x * 0.35 + TIME * 0.0006, a.y * 1.3)).r;
	n += (texture(noise, vec2(a.x * 1.1, a.y * 4.0)).r - 0.5) * 0.5;
	c = mix(c, vec3(1.0), veil * smoothstep(0.45, 0.9, n) * smoothstep(0.7, 0.2, y));
	c += sun.rgb * sun_power * exp(-length(a - sun_at) / sun_size * 3.0);
	ALBEDO = c;
}
