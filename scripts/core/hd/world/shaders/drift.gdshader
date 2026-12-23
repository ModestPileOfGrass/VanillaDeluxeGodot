shader_type spatial;
// Small things floating around the camera, endless in all directions. kind 0 specks, 1 bubbles, 2 far fish.
// Instance colour: rgb = place in the box (0..1), a = random. All movement happens here, the nodes stand still.
render_mode unshaded, shadows_disabled, fog_disabled, depth_draw_never, cull_disabled;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform int kind : hint_range(0, 2) = 0;
uniform vec3 box = vec3(560.0, 300.0, 200.0);
uniform vec3 middle = vec3(0.0, 0.0, -60.0);   // relative to the camera's view centre on the play plane
uniform vec3 speed = vec3(3.0, 1.5, 0.0);      // pixels per second
uniform vec2 size = vec2(0.8, 1.8);
uniform vec4 colour : source_color = vec4(1.0, 0.95, 0.75, 1.0);
uniform float strength = 0.5;
varying float salt;
varying float fade;

void vertex() {
	salt = COLOR.a;
	vec3 cam = vec3(CAMERA_POSITION_WORLD.xy, 0.0);
	vec3 v = speed * (0.6 + 0.8 * salt);
	vec3 p = fract(COLOR.rgb + (v * TIME - cam) / box) - 0.5;
	fade = smoothstep(0.5, 0.42, max(abs(p.x), abs(p.y)));
	p = p * box + cam + middle;
	float s = mix(size.x, size.y, salt * salt);
	if (kind == 1) p.x += sin(TIME * 2.2 + salt * 40.0) * 2.0;
	if (kind == 2) p.y += sin(TIME * 0.6 + salt * 9.0) * 5.0;
	VERTEX = p + vec3(VERTEX.x, VERTEX.y * (kind == 2 ? 0.5 : 1.0), 0.0) * s;
}

void fragment() {
	vec2 q = (UV - 0.5) * 2.0;
	float a;
	if (kind == 0) a = smoothstep(1.0, 0.1, length(q)) * (0.55 + 0.45 * sin(TIME * 1.3 + salt * 50.0));
	else if (kind == 1) {
		float l = length(q);
		a = smoothstep(1.0, 0.88, l) * (0.10 + 0.75 * smoothstep(0.55, 0.95, l)) + smoothstep(0.30, 0.05, length(q - vec2(-0.38, -0.42)));
	} else {
		float wag = sin(TIME * 7.0 + salt * 30.0 + q.x * 2.0) * 0.12 * (0.5 - q.x);
		float y = q.y + wag;
		float body = 1.0 - length(vec2((q.x - 0.22) / 0.66, y / 0.52));
		float tail = 0.42 * clamp((-0.30 - q.x) * 1.6, 0.0, 1.0) + 0.02 - abs(y);
		a = max(smoothstep(0.0, 0.10, body), smoothstep(0.0, 0.06, tail) * step(-0.98, q.x) * step(q.x, -0.28));
	}
	ALBEDO = colour.rgb;
	ALPHA = clamp(a, 0.0, 1.0) * strength * fade;
}
