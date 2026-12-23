shader_type spatial;
// Glowing crystal: flat sides, brighter towards the point. UV.x = height, UV.y = 1 at the point.
render_mode diffuse_lambert_wrap;
uniform float glow = 0.9;
void fragment() {
	float rim = pow(1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0), 2.0);
	vec3 c = pow(max(COLOR.rgb, vec3(0.0)), vec3(2.2));
	ALBEDO = c * 0.7;
	EMISSION = c * glow * (0.35 + 0.5 * UV.x + 0.3 * UV.y + rim * 0.6) * (0.92 + 0.08 * sin(TIME * 1.1 + UV.x));
	ROUGHNESS = 0.12;
	SPECULAR = 0.8;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
}
