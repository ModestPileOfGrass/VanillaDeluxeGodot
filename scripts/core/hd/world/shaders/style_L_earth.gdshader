shader_type spatial;
// Knitted earth: a big blanket in warm stripes with a pattern of steps, worked stitch by stitch. UV = level position,
// COLOR as in StyleGround.
render_mode specular_disabled;
#include "style_kit.gdshaderinc"
#include "style_L_yarn.gdshaderinc"
uniform vec4 tone_a : source_color = vec4(0.95, 0.72, 0.38, 1.0);
uniform vec4 tone_b : source_color = vec4(0.85, 0.42, 0.20, 1.0);
uniform vec4 tone_c : source_color = vec4(0.99, 0.88, 0.68, 1.0);
uniform vec4 tone_d : source_color = vec4(0.58, 0.26, 0.18, 1.0);
varying vec3 along_view;
varying vec3 down_view;

void vertex() {
	vec3 along = abs(NORMAL.x) > 0.95 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
	along_view = normalize((MODELVIEW_MATRIX * vec4(along, 0.0)).xyz);
	down_view = normalize((MODELVIEW_MATRIX * vec4(0.0, -1.0, 0.0, 0.0)).xyz);
}

void fragment() {
	vec2 p = UV;
	vec2 q = knit_centre(p);
	float row = mod(floor(q.y / stitch.y + 0.5), 16.0);
	float col = floor(q.x / stitch.x);
	vec3 c = tone_a.rgb;
	float w = abs(mod(col, 8.0) - 4.0);                       // 0..4 zigzag
	if (row >= 5.0 && row <= 11.0) c = abs(row - 8.0 - (w - 2.0)) < 1.6 ? tone_b.rgb : (row - 8.0 > w - 2.0 ? tone_d.rgb : tone_a.rgb);
	if (row > 11.0) c = tone_b.rgb;
	if (row == 13.0 && mod(col, 4.0) < 1.0) c = tone_c.rgb;    // small dots
	if (row == 2.0 && mod(col + 2.0, 4.0) < 2.0) c = tone_c.rgb;
	float e = 0.22;
	float h = wool(p);
	vec2 g = vec2(wool(p + vec2(e, 0.0)) - h, wool(p + vec2(0.0, e)) - h) / e * depth_;
	g /= max(1.0, length(g) / 1.4);
	NORMAL = normalize(NORMAL - (along_view * g.x + down_view * g.y) * 0.55);
	c = yarn(c, p, knit(p).x);
	float under = COLOR.r * 128.0;
	c *= mix(vec3(1.0), vec3(0.50, 0.38, 0.44), 0.85 * exp(-max(under - 9.0, 0.0) / 4.5));
	c *= mix(1.0, 0.5, COLOR.b);
	ALBEDO = c;
	ROUGHNESS = 1.0;
}
