shader_type spatial;
// Anime: a cliff in flat planes of colour, cut like with a palette knife. UV = level position, COLOR as in StyleGround.
#include "style_kit.gdshaderinc"
#include "style_M_cel.gdshaderinc"
uniform vec4 light_tone : source_color = vec4(0.98, 0.76, 0.42, 1.0);
uniform vec4 middle_tone : source_color = vec4(0.88, 0.55, 0.27, 1.0);
uniform vec4 dark_tone : source_color = vec4(0.66, 0.34, 0.24, 1.0);
uniform vec4 deep : source_color = vec4(0.40, 0.20, 0.26, 1.0);

// slanted slabs: x = distance to the slab above, y = distance to the next one, zw = number
vec4 slabs(vec2 p, vec2 size, float slant) {
	p.y += p.x * slant;
	float row = floor(p.y / size.y);
	float x = p.x + rnd1(row + 3.0) * size.x + (p.y - row * size.y) * 0.45;
	float col = floor(x / size.x);
	vec2 id = vec2(col, row);
	float y = p.y - row * size.y + (rnd(id) - 0.5) * size.y * 0.35;
	return vec4(y, min(x - col * size.x, (col + 1.0) * size.x - x), id);
}

void fragment() {
	vec2 wob = (vec2(texture(noise, UV / 230.0).r, texture(noise, UV / 230.0 + 0.4).r) - 0.5) * 7.0;
	vec4 a = slabs(UV + wob, vec2(27.0, 11.0), 0.06);
	vec4 b = slabs(UV + wob * 1.3 + 40.0, vec2(15.0, 7.0), -0.10);
	float px = fwidth(UV.x) + 0.02;
	float pick = rnd(a.zw + 7.0);
	vec3 c = pick < 0.45 ? light_tone.rgb : (pick < 0.80 ? middle_tone.rgb : mix(middle_tone.rgb, dark_tone.rgb, 0.5));
	float cut = rnd(b.zw + 1.0);
	c = cut < 0.22 ? mix(c, dark_tone.rgb, 0.45) : (cut > 0.84 ? mix(c, light_tone.rgb * 1.1, 0.6) : c);
	c = mix(c, light_tone.rgb * 1.12 + 0.05, smoothstep(0.9 + px, 0.9 - px, a.x) * step(0.0, a.x) * step(0.35, rnd(a.zw + 2.0)));   // upper edges catch the sun
	c = mix(c, deep.rgb, smoothstep(0.0 + px, -px, a.x + 0.5 * step(0.5, rnd(a.zw + 5.0))) * 0.9);
	c = mix(c, deep.rgb, smoothstep(0.30 + px, 0.30 - px, a.y) * 0.75 * step(0.3, rnd(a.zw + 9.0)));
	float under = COLOR.r * 128.0;
	float drop = 9.5 + 3.0 * abs(sin(UV.x * 0.21)) + 1.6 * sin(UV.x * 0.63);
	c = mix(c, c * vec3(0.52, 0.42, 0.62), smoothstep(drop + px, drop - px, under));      // shadow of the grass
	float rim_ = COLOR.g * 16.0;
	c = mix(c, light_tone.rgb * 1.15, smoothstep(1.5 + px, 1.5 - px, rim_) * step(NORMAL.x, 0.1) * 0.6);
	c = mix(c, deep.rgb * 0.7, smoothstep(0.55 + px, 0.55 - px, rim_));
	c *= mix(1.0, 0.5, COLOR.b);
	ALBEDO = c;
	ROUGHNESS = 1.0;
	SPECULAR = 0.0;
}
