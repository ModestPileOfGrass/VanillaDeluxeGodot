shader_type spatial;
// Soft sand that slowly runs down. UV = level x, pixels below the surface (-1: upper side). The front is always drawn before
// everything else, see HdWorld._build_sand.
uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec4 light : source_color = vec4(1.0, 0.80, 0.45, 1.0);
uniform vec4 body : source_color = vec4(0.88, 0.46, 0.20, 1.0);
uniform vec4 deep : source_color = vec4(0.62, 0.24, 0.12, 1.0);
render_mode diffuse_lambert_wrap;

void vertex() {
	POSITION = PROJECTION_MATRIX * (MODELVIEW_MATRIX * vec4(VERTEX, 1.0));
	if (UV.y > -0.5) POSITION.z = POSITION.w * 0.985;
}

float height(vec2 p) {
	float n = texture(noise, p / vec2(210.0, 150.0)).r;
	float wave = p.y * 0.42 + sin(p.x * 0.055 + n * 5.0) * 1.6 + n * 9.0 - TIME * 0.35;
	return abs(fract(wave / 6.2832) - 0.5) * 2.6 + texture(noise, p / 60.0).b * 0.5;
}

void fragment() {
	vec2 p = UV;
	float h = height(p);
	float e = 0.5;
	vec2 g = vec2(height(p + vec2(e, 0.0)) - h, height(p + vec2(0.0, e)) - h) / e;
	NORMAL = normalize(NORMAL - (VIEW_MATRIX[0].xyz * g.x - VIEW_MATRIX[1].xyz * g.y) * 0.7);
	vec3 c = mix(body.rgb, deep.rgb, smoothstep(4.0, 46.0, p.y));
	c = mix(c, light.rgb, smoothstep(6.5, 1.0, p.y + sin(p.x * 0.21) * 1.2));
	c *= 0.86 + 0.26 * texture(noise, p / 90.0).r + 0.10 * (h - 1.0);
	ALBEDO = c;
	ROUGHNESS = 0.95;
	SPECULAR = 0.1;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
}
