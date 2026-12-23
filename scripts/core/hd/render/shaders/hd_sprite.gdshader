shader_type spatial;
// A small DS picture standing in the scene, for things that have no model yet. The outline is worked out from a wider
// area than one texel, so it is a clean curve at any size. Colours keep narrow steps instead of being washed together.
render_mode cull_disabled, diffuse_lambert, ambient_light_disabled, alpha_to_coverage;
#include "hd_character_light.gdshaderinc"
uniform sampler2D picture : source_color, repeat_disable, filter_nearest;

vec4 texel(ivec2 p, ivec2 size) {
	if (p.x < 0 || p.y < 0 || p.x >= size.x || p.y >= size.y) return vec4(0.0);
	return texelFetch(picture, p, 0);
}

void fragment() {
	ivec2 size = textureSize(picture, 0);
	vec2 at = UV * vec2(size) - 0.5;
	ivec2 c = ivec2(floor(at + 0.5));
	float cover = 0.0, all = 0.0;
	vec3 sum = vec3(0.0);
	float have = 0.0;
	for (int y = -2; y <= 2; y++) {
		for (int x = -2; x <= 2; x++) {
			vec4 s = texel(c + ivec2(x, y), size);
			vec2 d = vec2(c + ivec2(x, y)) - at;
			float r = dot(d, d);
			float wide = exp(-r / 1.25);        // outline: about one texel to each side
			cover += wide * step(0.5, s.a);
			all += wide;
			float w = exp(-r * 3.2) * s.a;      // colour: mostly the texel itself
			sum += s.rgb * w;
			have += w;
		}
	}
	float a = cover / all;
	float edge = max(fwidth(a), 0.002);
	ALPHA = clamp((a - 0.5) / edge + 0.5, 0.0, 1.0);
	ALPHA_SCISSOR_THRESHOLD = 0.5;
	ALBEDO = have > 0.0001 ? sum / have : vec3(0.0);
	ROUGHNESS = 0.8;
	SPECULAR = 0.1;
	NORMAL = vec3(0.0, 0.0, 1.0);
	// The same warm edge as on the models, from the outline of the picture: it is where the cover falls off to the upper left.
	vec2 off = vec2(dFdx(a), -dFdy(a));
	float side = length(off) > 0.00001 ? clamp(dot(-normalize(off), normalize(vec2(-0.75, 0.65))) + 0.35, 0.0, 1.0) : 0.0;
	EMISSION = ALBEDO * CHARACTER_BASE + CHARACTER_RIM * (0.2 + 0.8 * ALBEDO) * smoothstep(0.95, 0.55, a) * side * 0.6;
}
