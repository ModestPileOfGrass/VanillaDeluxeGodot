shader_type canvas_item;
render_mode unshaded, blend_disabled;
// The lens blur of far things, once for every tile. The engine has none for pictures with a see-through background.
uniform sampler2D from : filter_linear, repeat_disable;
uniform float radius = 0.0;     // in dots

vec3 to_linear(vec3 c) { return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
vec3 to_srgb(vec3 c) { return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)); }

void fragment() {
	vec2 at = UV - (radius > 0.0 ? 0.5 : 0.0) * TEXTURE_PIXEL_SIZE;   // the engine's lens blur moves everything by half a dot
	vec4 c = texture(from, at);
	if (radius > 0.0) {
		vec4 sum = vec4(to_linear(c.rgb), c.a);
		for (int i = 0; i < 48; i++) {
			float a = float(i) * 2.399963, d = sqrt((float(i) + 0.5) / 48.0) * radius;
			vec4 s = texture(from, at + vec2(cos(a), sin(a)) * d * TEXTURE_PIXEL_SIZE);
			sum += vec4(to_linear(s.rgb), s.a);
		}
		c = vec4(to_srgb(sum.rgb / 49.0), sum.a / 49.0);
	}
	COLOR = c;
}
