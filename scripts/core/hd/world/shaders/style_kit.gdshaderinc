// Small helpers shared by the shaders of the style worlds.
uniform sampler2D noise : repeat_enable, filter_linear_mipmap_anisotropic;  // see HdTheme.noise(): r clouds, g cells, b grain
uniform float spin = 0.0;        // 1: turns like a coin
uniform float shine = 0.0;       // a band of light runs over question blocks, the mark itself always stands still
uniform float clock = 0.0;       // game time in seconds, set by StyleWorld
uniform float half_turn = 0.5333;  // seconds, as in the original

float rnd1(float a) { return fract(sin(a * 12.9898) * 43758.5453); }
float rnd(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
vec2 rnd2(vec2 p) { return fract(sin(vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)))) * 43758.5453); }
vec3 paint(vec3 c) { return pow(clamp(c, vec3(0.0), vec3(1.1)), vec3(2.2)); }  // vertex colours are written as sRGB. On the edge of a sliver the card reads
// them far beyond its corners: such a pixel would glow over everything around it

// surface noise from three sides, size = pixels of one repeat
vec4 around(vec3 p, vec3 n, float size) {
	vec3 w = pow(abs(n), vec3(4.0));
	w /= w.x + w.y + w.z;
	return texture(noise, p.zy / size) * w.x + texture(noise, p.xz / size) * w.y + texture(noise, p.xy / size) * w.z;
}

void spin_thing(inout vec3 v, inout vec3 n) {
	float a = clock / half_turn * 3.14159265;
	if (spin > 0.5) {
		mat2 r = mat2(vec2(cos(a), -sin(a)), vec2(sin(a), cos(a)));
		v.xz = r * v.xz;
		n.xz = r * n.xz;
	}
}

// The band of light at a place inside the block, once in 36 frames of 1/60 s like in the base scenery.
vec3 glint(vec3 p) {
	float d = p.x + p.y * 0.45 - mix(-19.0, 19.0, clamp((fract(clock / 0.6) - 0.45) / 0.55, 0.0, 1.0));
	return vec3(1.0, 0.94, 0.78) * shine * exp(-d * d / 9.0) * smoothstep(5.0, 7.0, p.z);
}

// Place on a thing in pixels, different for every copy. The distance moves with the camera, its things get a fixed place in
// fixed_spot (StyleBack): with the one in the world their pattern would jump in every picture.
instance uniform vec3 fixed_spot = vec3(0.0);
vec3 own_place(vec3 v, mat4 m) {
	vec3 o = fixed_spot == vec3(0.0) ? m[3].xyz : fixed_spot;
	return v * vec3(length(m[0].xyz), length(m[1].xyz), length(m[2].xyz)) + fract(floor(o) * 0.0137) * 91.0;
}

// Joints of a wall of blocks at the place p (pixels): distance to the nearest joint, id = number of the block.
float wall_joint(vec2 p, vec2 block, out vec2 id) {
	p += (texture(noise, p / 70.0).rb - 0.5) * 0.9;
	float row = floor(p.y / block.y);
	float x = p.x + (mod(row, 2.0) * 0.5 + (rnd(vec2(row, 3.0)) - 0.5) * 0.3) * block.x;
	float col = floor(x / block.x);
	id = vec2(col, row);
	vec2 f = vec2(x - col * block.x, p.y - row * block.y);
	vec2 d = min(f, block - f);
	return min(d.x, d.y);
}
