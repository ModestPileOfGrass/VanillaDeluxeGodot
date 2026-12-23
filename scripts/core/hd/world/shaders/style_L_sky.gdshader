shader_type spatial;
// Knitted sky: rows from dark to light blue, the tones mixed stitch by stitch. UV = screen pixels, y down.
render_mode specular_disabled;
#include "style_kit.gdshaderinc"
#include "style_L_yarn.gdshaderinc"
uniform vec4 tones[6] : source_color;

void fragment() {
	vec2 p = UV + vec2(sin(UV.y * 0.03) * 2.0, sin(UV.x * 0.017) * 2.5);
	vec2 q = knit_centre(p);
	float y = clamp((q.y + 6.0) / 168.0, 0.0, 0.999) * 5.0;
	float mixed = step(rnd(knit_id(p) + 3.0) * 0.55 + 0.45 * mod(knit_id(p).x + knit_id(p).y, 2.0), fract(y));
	vec3 c = tones[clamp(int(floor(y) + mixed), 0, 5)].rgb;
	float e = 0.3;
	float h = wool(p);
	vec2 g = vec2(wool(p + vec2(e, 0.0)) - h, wool(p + vec2(0.0, e)) - h) / e * depth_;
	g /= max(1.0, length(g) / 1.4);
	NORMAL = normalize(NORMAL - vec3(g.x, -g.y, 0.0) * 0.45);
	ALBEDO = yarn(c, p, mix(knit(p).x, 0.7, 0.45));
	ROUGHNESS = 1.0;
}
