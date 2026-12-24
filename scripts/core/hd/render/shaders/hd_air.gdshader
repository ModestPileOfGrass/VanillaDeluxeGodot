shader_type canvas_item;
// Glow, light shafts and dark corners over the finished picture. Their colours are multiplied with their alpha already.
render_mode unshaded, blend_premul_alpha;
uniform sampler2D over : filter_linear, repeat_disable;
void fragment() { COLOR = textureLod(over, SCREEN_UV, 0.0); }
