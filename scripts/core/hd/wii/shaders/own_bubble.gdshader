shader_type spatial;
// A bubble of air: clear in the middle, bright at the edge, with one round light.
render_mode unshaded, cull_back, depth_draw_never;
uniform float clock = 0.0;

void vertex() {
	VERTEX += NORMAL * sin(clock * 5.0 + VERTEX.y * 2.6) * 0.022;
}

void fragment() {
	float edge = 1.0 - clamp(dot(NORMAL, VIEW), 0.0, 1.0);
	float ring = pow(edge, 2.6);
	float spot = smoothstep(0.945, 0.965, dot(NORMAL, normalize(vec3(-0.46, 0.50, 0.73))));
	float low = smoothstep(0.90, 0.99, dot(NORMAL, normalize(vec3(0.55, -0.60, 0.58)))) * 0.35;
	ALBEDO = mix(vec3(0.22, 0.60, 0.98), vec3(0.78, 0.96, 1.0), ring);
	ALBEDO = mix(ALBEDO, vec3(1.0), max(spot, low));
	ALPHA = clamp(max(0.13 + 0.80 * ring, max(spot * 0.95, low)), 0.0, 1.0);
}
