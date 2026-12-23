shader_type spatial;
// A sheet of ground mist. UV 0..1, place = level position in pixels for the slow drift.
render_mode unshaded, shadows_disabled, fog_disabled, depth_draw_never;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform vec4 colour : source_color = vec4(0.93, 0.96, 0.98, 1.0);
uniform float strength = 0.6;
uniform float speed = 3.0;
varying vec2 place;

void vertex() { place = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xy; }

void fragment() {
	vec2 p = vec2(place.x + TIME * speed, UV.y * 90.0);
	float n = texture(noise, p / vec2(620.0, 260.0)).r * 0.65 + texture(noise, (p + vec2(TIME * speed, 40.0)) / vec2(250.0, 120.0)).r * 0.35;
	float a = smoothstep(0.0, 0.55, UV.y) * smoothstep(1.0, 0.75, UV.y);
	ALBEDO = colour.rgb;
	ALPHA = clamp(a * smoothstep(0.22, 0.75, n) * strength, 0.0, 1.0);
}
