shader_type spatial;
// Walls of blocks: forts, castles, towers. UV = place on the wall in pixels (x along the wall, y down).
// COLOR.rgb is the colour (sRGB), COLOR.a = 1: with joints, 0: plain.
render_mode diffuse_lambert_wrap;
#include "style.gdshaderinc"
uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;
uniform vec2 block = vec2(12.0, 8.0);
uniform float joint = 0.9;       // width of the gaps
uniform float soft = 1.3;        // round edge
uniform float relief = 1.0;
uniform float grain = 0.35;
uniform float vary = 0.22;       // blocks differ in colour
uniform float blotch = 0.2;
uniform vec4 joint_colour : source_color = vec4(0.25, 0.14, 0.08, 1.0);
uniform float rough = 0.8;
uniform float gloss = 0.3;
uniform float haze = 0.0;
uniform vec4 haze_colour : source_color = vec4(0.8, 0.93, 1.0, 1.0);
varying mat3 frame;

void vertex() {
	vec3 along = normalize(vec3(NORMAL.z, 0.0, -NORMAL.x) + vec3(1e-4, 0.0, 0.0));
	frame = mat3((MODELVIEW_MATRIX * vec4(along, 0.0)).xyz, (MODELVIEW_MATRIX * vec4(0.0, -1.0, 0.0, 0.0)).xyz, NORMAL);
}

float rnd(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

// distance to the nearest joint and the number of the block
float wall(vec2 p, out vec2 id) {
	p += (texture(noise, p / 70.0).rb - 0.5) * 0.9;
	float row = floor(p.y / block.y);
	float x = p.x + (mod(row, 2.0) * 0.5 + (rnd(vec2(row, 3.0)) - 0.5) * 0.3) * block.x;
	float col = floor(x / block.x);
	id = vec2(col, row);
	vec2 f = vec2(x - col * block.x, p.y - row * block.y);
	vec2 d = min(f, block - f);
	vec2 q = max(vec2(soft * 1.5) - d, vec2(0.0));
	return soft * 1.5 - length(q) - joint * 0.5 + min(min(d.x, d.y) - soft * 1.5, 0.0) * 0.0;
}

float height(vec2 p) {
	vec2 id;
	float d = wall(p, id);
	return smoothstep(0.0, soft, d) * relief + (texture(noise, p / 60.0).b - 0.5) * grain * 2.0 + rnd(id) * 0.0;
}

void fragment() {
	vec2 p = UV;
	float e = 0.3;
	float h = height(p);
	vec2 g = vec2(height(p + vec2(e, 0.0)) - h, height(p + vec2(0.0, e)) - h) / e * mix(0.3, 1.0, COLOR.a);
	NORMAL = normalize(NORMAL - normalize(frame[0]) * g.x - normalize(frame[1]) * g.y);
	vec2 id;
	float d = wall(p, id);
	vec3 c = pow(max(COLOR.rgb, vec3(0.0)), vec3(2.2));
	c *= 1.0 + (rnd(id + 0.5) - 0.5) * 2.0 * vary * COLOR.a;
	c *= 1.0 + (texture(noise, p / 90.0).r - 0.5) * 2.0 * blotch + (texture(noise, p / 40.0).b - 0.5) * 0.25;
	float gap = (1.0 - smoothstep(-0.1, soft * 0.6, d)) * COLOR.a;
	c = mix(c, joint_colour.rgb, gap * 0.85);
	ALBEDO = mix(c, haze_colour.rgb, haze);
	AO = 1.0 - 0.5 * gap;
	AO_LIGHT_AFFECT = 0.5;
	ROUGHNESS = rough;
	SPECULAR = gloss * (1.0 - haze);
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);  // no reflections of the scene, see mirror.gdshaderinc
	STYLE(ALBEDO)
}
