shader_type canvas_item;
// A small picture of the DS drawn large: soft inside, with clean sharp borders between its colours.
uniform float strength = 1.0;
void fragment() {
	vec2 size = 1.0 / TEXTURE_PIXEL_SIZE;
	vec2 p = UV * size - 0.5;
	vec2 b = floor(p), f = p - b;
	vec3 sum = vec3(0.0), low = vec3(9.0), high = vec3(-9.0);
	float cover = 0.0, all = 0.0, weight = 0.0;
	for (int y = -1; y <= 2; y++) for (int x = -1; x <= 2; x++) {
		vec4 t = texelFetch(TEXTURE, ivec2(clamp(b + vec2(float(x), float(y)), vec2(0.0), size - 1.0)), 0);
		vec2 d = vec2(float(x), float(y)) - f;
		float w = exp(-dot(d, d) * 1.2);
		all += w;
		cover += w * t.a;
		if (t.a > 0.5) {
			sum += t.rgb * w;
			weight += w;
			if (dot(d, d) < 1.7) { low = min(low, t.rgb); high = max(high, t.rgb); }
		}
	}
	float edge = max(fwidth(cover / all), 0.02);
	vec3 c = weight > 0.0 ? sum / weight : vec3(0.0);
	low = min(low, c);
	high = max(high, c);
	vec3 k = (c - low) / max(high - low, vec3(0.004));
	c = mix(low, high, smoothstep(0.30, 0.70, k));
	COLOR = vec4(c, clamp((cover / all - 0.5) / edge + 0.5, 0.0, 1.0) * strength);
}
