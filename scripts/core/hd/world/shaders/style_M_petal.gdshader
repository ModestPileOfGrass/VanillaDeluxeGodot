shader_type spatial;
// Petals that the wind carries through the picture. Instance colour: rgb = tone, a = random. They wrap around the view.
render_mode cull_disabled, unshaded, shadows_disabled;
uniform vec2 view = vec2(400.0, 230.0);
uniform vec3 camera = vec3(0.0);
varying vec3 tone;
varying float side;

void vertex() {
	tone = pow(max(COLOR.rgb, vec3(0.0)), vec3(2.2));
	float r = COLOR.a;
	vec3 o = MODEL_MATRIX[3].xyz;
	float t = TIME * (0.8 + 0.5 * r);
	vec3 p = o + vec3(t * 34.0 + 9.0 * sin(t * 1.3 + r * 40.0), -t * 9.0 + 6.0 * sin(t * 1.9 + r * 17.0), 0.0);
	p.xy = mod(p.xy - camera.xy + view * 0.5, view) - view * 0.5 + camera.xy;
	float a = t * 3.1 + r * 30.0, b = t * 2.3 + r * 11.0;
	mat3 turn = mat3(vec3(cos(a), sin(a), 0.0), vec3(-sin(a) * cos(b), cos(a) * cos(b), sin(b)), vec3(sin(a) * sin(b), -cos(a) * sin(b), cos(b)));
	side = abs(turn[2].z);
	VERTEX = (inverse(MODEL_MATRIX) * vec4(p + turn * VERTEX * 1.9, 1.0)).xyz;
}

void fragment() { ALBEDO = tone * (0.75 + 0.35 * side); }
