// Light for characters, for every shader that draws one (DS models, sprites, Wii models).
// Use it with render_mode ambient_light_disabled: the sky light of the scenery is coloured, and characters must keep the
// clean colours they were painted with. In fragment(), after ALBEDO, NORMAL are final:
//     EMISSION += character_light(NORMAL, VIEW, ALBEDO);
// Together with the key and fill light of HdLight a surface that faces the camera shows exactly its own colour.
const vec3 CHARACTER_BASE = vec3(0.44, 0.43, 0.43);
const vec3 CHARACTER_RIM = vec3(1.0, 0.66, 0.32);

vec3 character_light(vec3 normal, vec3 view, vec3 albedo) {
	// Thin warm light along the upper and the sunny edge, so a character stands out from any background.
	float edge = pow(1.0 - clamp(dot(normal, view), 0.0, 1.0), 4.0);
	float side = clamp(0.2 + dot(normal, normalize(vec3(-0.75, 0.65, 0.1))), 0.0, 1.0);
	return albedo * CHARACTER_BASE + CHARACTER_RIM * (0.25 + 0.75 * albedo) * (edge * side * 0.8);
}
