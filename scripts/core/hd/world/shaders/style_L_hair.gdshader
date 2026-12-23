shader_type spatial;
// Loose hairs that stand off from the wool and catch the light. Colour = tone of the wool (sRGB).
render_mode unshaded, cull_disabled, shadows_disabled;
varying vec3 tone;

void vertex() { tone = pow(max(COLOR.rgb, vec3(0.0)), vec3(2.2)); }
void fragment() {
	ALBEDO = mix(tone, vec3(1.0, 0.98, 0.94), 0.30);
	ALPHA = 0.62;
}
