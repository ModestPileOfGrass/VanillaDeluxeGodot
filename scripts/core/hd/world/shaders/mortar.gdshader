shader_type spatial;
// What is seen between cut stones: dark and quiet. COLOR.b = 1 at the back of the ground.
render_mode diffuse_lambert_wrap;
uniform vec4 colour : source_color = vec4(0.10, 0.09, 0.14, 1.0);
void fragment() {
	ALBEDO = colour.rgb * mix(1.0, 0.6, COLOR.b);
	ROUGHNESS = 0.95;
	SPECULAR = 0.1;
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
}
