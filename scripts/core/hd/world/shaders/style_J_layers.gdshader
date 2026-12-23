shader_type spatial;
// Paper earth: sheets of card, cut in scallops and glued on top of each other like tiles on a roof. UV = level position,
// COLOR as in StyleGround. Every sheet throws a shadow on the next lower one.
render_mode diffuse_lambert_wrap, specular_disabled;
#include "style_kit.gdshaderinc"
uniform vec4 tone_a : source_color = vec4(0.96, 0.74, 0.36, 1.0);
uniform vec4 tone_b : source_color = vec4(0.91, 0.52, 0.26, 1.0);
uniform vec4 tone_c : source_color = vec4(0.98, 0.86, 0.62, 1.0);
uniform vec4 tone_d : source_color = vec4(0.78, 0.38, 0.22, 1.0);
uniform vec4 core : source_color = vec4(0.80, 0.62, 0.42, 1.0);  // brown board on the cut borders
uniform float sheet = 8.0;       // visible height of one sheet

float border(float x, float i) {
	float w = 9.0 + 5.0 * step(0.5, rnd1(i + 4.0));
	float s = fract(x / w + rnd1(i) * 7.0) * 2.0 - 1.0;
	float round_ = sqrt(max(0.0, 1.0 - s * s));
	float flat_ = (texture(noise, vec2(x / 170.0, i * 0.37)).r - 0.5) * 6.0;
	return (i + 0.4) * sheet + (mod(i, 2.0) < 0.5 ? round_ * 3.2 : flat_);
}

float pulp(vec2 p) {
	return texture(noise, p * vec2(0.25, 1.0) / 40.0).b * 0.4 + texture(noise, p.yx * vec2(0.3, 1.0) / 33.0 + 0.3).b * 0.35 + texture(noise, p / 14.0).b * 0.25;
}

void fragment() {
	vec2 p = UV;
	float i = floor(p.y / sheet - 1.0);
	for (int k = 0; k < 3; k++) if (p.y > border(p.x, i)) i++;
	// i = the sheet seen here; the border of i - 1 lies above and throws the shadow
	float above = p.y - border(p.x + 1.3, i - 1.0);
	float below = border(p.x, i) - p.y;
	float pick = rnd1(i * 1.7 + 3.0);
	vec3 c = mod(i, 2.0) < 0.5 ? (pick < 0.6 ? tone_a.rgb : tone_c.rgb) : (pick < 0.6 ? tone_b.rgb : tone_d.rgb);
	float who = rnd1(i + 0.7);
	if (who < 0.30) { vec2 g = p / 5.0; g.x += 0.5 * mod(floor(g.y), 2.0); c = mix(c, c * 1.25 + 0.05, smoothstep(0.22, 0.17, length(fract(g) - 0.5))); }
	else if (who < 0.5) c *= 1.0 + 0.16 * smoothstep(0.30, 0.24, abs(fract((p.x - p.y) / 5.0) - 0.5));
	float h = pulp(p);
	vec2 lean = vec2(h - pulp(p + vec2(0.35, 0.0)), pulp(p + vec2(0.0, 0.35)) - h);
	c *= 1.0 + (h - 0.5) * 0.30;
	c = mix(c, c * 1.35 + 0.10, smoothstep(0.45, 0.25, below));      // light on the cut
	float under = COLOR.r * 128.0;
	float shade = 1.0 - 0.55 * exp(-max(above, 0.0) / 1.5);
	shade *= 1.0 - 0.5 * exp(-max(under - 7.0, 0.0) / 4.0);
	// the outer border shows the board: a thin band with waves of card in it
	float rim = COLOR.g * 16.0;
	if (COLOR.b < 0.5 && rim < 1.5 && abs(NORMAL.x) < 0.9) {
		float wave = sin((p.y + p.x) * 2.6) * 0.32 + 0.75;
		c = mix(core.rgb * 1.12, core.rgb * 0.62, smoothstep(0.22, 0.10, abs(rim - wave)));
		shade = mix(shade, 1.0, 0.5);
	} else if (COLOR.b < 0.5) shade *= 1.0 - 0.35 * exp(-(rim - 1.5) / 0.9);
	if (abs(NORMAL.x) > 0.9 || abs((INV_VIEW_MATRIX * vec4(NORMAL, 0.0)).x) > 0.9) { c = core.rgb * (0.85 + 0.25 * step(0.5, fract(p.x / 2.2))); shade = 0.8; }
	NORMAL = normalize(NORMAL + (VIEW_MATRIX * vec4(lean.x, lean.y, 0.0, 0.0)).xyz * 0.9);
	ALBEDO = c * shade;
	ROUGHNESS = 0.95;
}
