// Clay: dents, finger prints, and the light of a soft, slightly shining, slightly see-through mass.
uniform float prints = 1.0;      // depth of the finger prints
uniform float dents = 1.0;
uniform float marble = 0.5;      // two tones not fully mixed
uniform float rough = 0.60;
uniform float polish = 0.42;
uniform float glow = 0.35;       // light inside the mass at the border to the shadow
uniform float alive = 1.0;       // stop motion: the marks change a few times a second

// height of the surface in pixels at a flat place p
float clay(vec2 p, float frame) {
	float h = (texture(noise, p / 150.0 + frame * 0.013).r - 0.5) * 3.4 * dents;
	h += (texture(noise, p / 520.0).b - 0.5) * 0.95 * dents + (texture(noise, p / 170.0).b - 0.5) * 0.10;
	vec2 g = p / vec2(8.5, 10.0);
	g.x += 0.5 * mod(floor(g.y), 2.0);
	vec2 c = floor(g);
	vec2 a = rnd2(c + 3.0);
	if (a.x < 0.5) {
		vec2 q = (g - c - 0.5) * vec2(8.5, 10.0) - (rnd2(c + 9.0) - 0.5) * 2.0;
		float t = (a.y - 0.5) * 2.4;
		q = mat2(vec2(cos(t), sin(t)), vec2(-sin(t), cos(t))) * q;
		float on = smoothstep(1.0, 0.55, length(q / vec2(3.1, 4.2)));
		float lines = sin((length((q - vec2(0.0, -2.6)) * vec2(1.0, 0.62)) + texture(noise, q / 60.0 + a.x).r * 1.6) * 7.4);
		h += on * (lines * 0.055 * smoothstep(0.55, 0.25, fwidth(p.x)) - 0.17) * prints;
	}
	return h;
}

vec2 flat_place(vec3 p, vec3 n) {
	vec3 a = abs(n);
	return a.z > a.x && a.z > a.y ? p.xy : (a.x > a.y ? p.zy : p.xz);
}

void light() {
	float n = dot(NORMAL, LIGHT);
	float lit = smoothstep(-0.35, 1.0, n) * 1.08;
	float at = mix(1.0, ATTENUATION, smoothstep(0.02, 0.45, n));
	vec3 inside = mix(vec3(1.0), ALBEDO * 1.6 + 0.1, 0.7);  // light that went through takes the colour
	float border = smoothstep(-0.55, 0.05, n) * smoothstep(0.75, 0.05, n);
	DIFFUSE_LIGHT += (lit * at + border * glow * inside * (0.35 + 0.65 * ATTENUATION)) * LIGHT_COLOR / PI;
	vec3 h = normalize(LIGHT + VIEW);
	float a = ROUGHNESS * ROUGHNESS;
	float nh = clamp(dot(NORMAL, h), 0.0, 1.0);
	float d = nh * nh * (a * a - 1.0) + 1.0;
	SPECULAR_LIGHT += LIGHT_COLOR / PI * min(a * a / (d * d) * 0.05, 1.6) * polish * clamp(n * 3.0, 0.0, 1.0) * ATTENUATION;
}
