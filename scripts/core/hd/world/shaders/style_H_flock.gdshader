shader_type spatial;
// Miniature: grass fibres and foam crumbs. Instance colour = paint (sRGB), a = direction help: 1 lit like the mat below.
render_mode cull_disabled, diffuse_lambert_wrap, specular_disabled;
uniform vec4 tint : source_color = vec4(1.0);
uniform float root = 0.45;       // darker towards the root (UV.y = 0)
uniform float up_light = 0.7;
varying vec3 tone;

void vertex() {
	tone = pow(max(COLOR.rgb, vec3(0.0)), vec3(2.2)) * tint.rgb;
	vec3 up = normalize(inverse(mat3(MODEL_MATRIX)) * vec3(0.0, 0.55, 0.85));
	NORMAL = normalize(mix(normalize(NORMAL), up, up_light));
}

void fragment() {
	ALBEDO = tone * mix(root, 1.12, UV.y);
	ROUGHNESS = 1.0;
	if (!FRONT_FACING) NORMAL = -NORMAL;
	NORMAL = normalize(mix(NORMAL, (VIEW_MATRIX * vec4(0.0, 0.45, 0.9, 0.0)).xyz, up_light * 0.6));
	BACKLIGHT = tone * 0.25;
}
