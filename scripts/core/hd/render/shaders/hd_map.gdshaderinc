// The world map: the game's pictures as surfaces of real things. Colours decide what a surface is: green is grass, blue is
// water, everything else is ground or stone. Positions as in hd_piece.gdshaderinc.
instance uniform vec4 now_place : instance_index(0) = vec4(0.0, 0.0, 0.0, 1.0);
instance uniform vec4 last_place : instance_index(1) = vec4(0.0);
uniform sampler2D picture : source_color, repeat_enable, filter_linear_mipmap;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec4 wrap = vec4(0.0);
uniform float lit = 1.0;
uniform float nearer = 0.0;
varying vec3 at;

vec3 to_linear(vec3 c) { return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
float wrap_one(float x, float how, float edge) {
	if (how < 0.5) return clamp(x, edge, 1.0 - edge);
	if (how < 1.5) return x;
	return clamp(1.0 - abs(1.0 - mod(x, 2.0)), edge, 1.0 - edge);
}
vec4 smooth_picture(vec2 uv) {  // a smooth curve through the texels
	vec2 size = vec2(textureSize(picture, 0));
	vec2 dx = dFdx(uv), dy = dFdy(uv);
	vec2 edge = 0.5 / size;
	vec2 p = uv * size - 0.5;
	vec2 f = fract(p);
	vec2 c = floor(p) + 0.5;
	vec2 w0 = (1.0 - f) * (1.0 - f) * (1.0 - f) / 6.0, w1 = 2.0 / 3.0 - 0.5 * f * f * (2.0 - f);
	vec2 w3 = f * f * f / 6.0, w2 = 1.0 - w0 - w1 - w3;
	vec2 g0 = w0 + w1, g1 = w2 + w3;
	vec2 h0 = (c - 1.0 + w1 / g0) / size, h1 = (c + 1.0 + w3 / g1) / size;
	vec4 sum = vec4(0.0);
	for (int i = 0; i < 4; i++) {
		vec2 q = vec2((i & 1) == 0 ? h0.x : h1.x, i < 2 ? h0.y : h1.y);
		float w = ((i & 1) == 0 ? g0.x : g1.x) * (i < 2 ? g0.y : g1.y);
		sum += w * textureGrad(picture, vec2(wrap_one(q.x, wrap.x, edge.x), wrap_one(q.y, wrap.y, edge.y)), dx, dy);
	}
	return sum;
}

void vertex() {
	VERTEX = mix(CUSTOM0.xyz + last_place.xyz, VERTEX + now_place.xyz, now_place.w);
	at = VERTEX;
	COLOR.rgb = to_linear(COLOR.rgb);
	POSITION = PROJECTION_MATRIX * (MODELVIEW_MATRIX * vec4(VERTEX, 1.0));
	POSITION.z += nearer * 0.0005 * POSITION.w;
#ifdef UNFOLD   // for HdMapKeep: every face at its own place in a flat picture, light and shadow as where it stands
	float below = step(1.5, UV2.x);     // the larger copy of a face, see HdMapKeep
	if (!IN_SHADOW_PASS) POSITION = vec4((UV2.x - below * 2.0) * 2.0 - 1.0, UV2.y * 2.0 - 1.0, 0.5 - below * 0.2, 1.0);
#endif
}
