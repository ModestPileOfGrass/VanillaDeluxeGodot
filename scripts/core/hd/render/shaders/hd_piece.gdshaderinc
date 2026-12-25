// The DS game's own 3D models, drawn with modern light. Shared by hd_piece_solid, _cut and _soft.
// Positions: CUSTOM0 = one step ago. now_place and last_place move both into the level, now_place.w = moment 0..1.
#include "hd_character_light.gdshaderinc"
instance uniform vec4 now_place : instance_index(0) = vec4(0.0, 0.0, 0.0, 1.0);
instance uniform vec4 last_place : instance_index(1) = vec4(0.0);

uniform sampler2D picture : source_color, repeat_enable, filter_linear_mipmap;
uniform vec4 wrap = vec4(0.0);        // x y: 0 stop at the edge, 1 repeat, 2 mirror. z: 1 = has a picture
uniform vec4 flash = vec4(0.0);       // the game colours what was hit (Bosses, a Bob-omb before it blows up). a = how much
uniform float lit = 1.0;              // 0: the game chose the final colour itself (effects)
uniform float rough = 0.62;
uniform float shine = 0.06;           // little, or the sky colours the clean reds and blues

vec3 to_linear(vec3 c) {
	return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
}

float wrap_one(float x, float how, float edge) {
	if (how < 0.5) return clamp(x, edge, 1.0 - edge);
	if (how < 1.5) return x;
	return clamp(1.0 - abs(1.0 - mod(x, 2.0)), edge, 1.0 - edge);
}

// Smooth curve through the texels instead of straight lines between them: small pictures stay soft without blocks.
vec4 smooth_picture(vec2 uv) {
	vec2 size = vec2(textureSize(picture, 0));
	vec2 dx = dFdx(uv), dy = dFdy(uv);
	vec2 edge = 0.5 / size;
	vec2 at = uv * size - 0.5;
	vec2 f = fract(at);
	vec2 c = floor(at) + 0.5;
	vec2 w0 = (1.0 - f) * (1.0 - f) * (1.0 - f) / 6.0, w1 = 2.0 / 3.0 - 0.5 * f * f * (2.0 - f);
	vec2 w3 = f * f * f / 6.0, w2 = 1.0 - w0 - w1 - w3;
	vec2 g0 = w0 + w1, g1 = w2 + w3;
	vec2 h0 = (c - 1.0 + w1 / g0) / size, h1 = (c + 1.0 + w3 / g1) / size;
	vec4 sum = vec4(0.0);
	for (int i = 0; i < 4; i++) {
		vec2 p = vec2((i & 1) == 0 ? h0.x : h1.x, i < 2 ? h0.y : h1.y);
		float w = ((i & 1) == 0 ? g0.x : g1.x) * (i < 2 ? g0.y : g1.y);
		sum += w * textureGrad(picture, vec2(wrap_one(p.x, wrap.x, edge.x), wrap_one(p.y, wrap.y, edge.y)), dx, dy);
	}
	return sum;
}

void vertex() {
	VERTEX = mix(CUSTOM0.xyz + last_place.xyz, VERTEX + now_place.xyz, now_place.w);
	COLOR.rgb = to_linear(COLOR.rgb);
}

void shade(inout vec3 albedo, inout float alpha, vec2 uv, vec4 color) {
	vec4 t = wrap.z > 0.5 ? smooth_picture(uv) : vec4(1.0);
	albedo = mix(t.rgb * color.rgb, to_linear(flash.rgb), flash.a);
	alpha = t.a * color.a;
}
