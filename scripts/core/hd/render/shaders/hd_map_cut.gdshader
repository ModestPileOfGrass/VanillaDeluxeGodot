shader_type spatial;
render_mode cull_disabled, diffuse_lambert_wrap, alpha_to_coverage;
#include "hd_map.gdshaderinc"

void fragment() {
	vec4 t = wrap.z > 0.5 ? smooth_picture(UV) : vec4(1.0);
	vec3 c = t.rgb * COLOR.rgb;
	// a real normal for faces the game sent without one
	vec3 face = normalize(cross(dFdx(VERTEX), dFdy(VERTEX)));
	if (face.z < 0.0) face = -face;
	vec3 n = lit > 0.5 ? normalize(FRONT_FACING ? NORMAL : -NORMAL) : face;
#ifdef UNFOLD   // the front is not known here: the side towards the camera counts
	if (dot(n, VIEW) < 0.0) n = -n;
#endif
	vec3 up = (INV_VIEW_MATRIX * vec4(n, 0.0)).xyz;
	vec2 p = abs(up.y) > 0.5 ? at.xz : vec2(at.x + at.z, at.y);
	// what the game paints black is the bottom of a pit: dark earth instead
	float black = (1.0 - smoothstep(0.0, 0.03, dot(c, vec3(0.34)))) * (1.0 - lit);
	c = mix(c, vec3(0.050, 0.030, 0.020) * (0.4 + 1.6 * texture(noise, at.xz / 34.0).g), black);
	float grass = smoothstep(1.02, 1.25, c.g / max(c.r, 0.02)) * smoothstep(1.1, 1.5, c.g / max(c.b, 0.02)) * (1.0 - lit);
	float water = smoothstep(1.05, 1.35, c.b / max(c.r, 0.02)) * smoothstep(0.75, 1.0, c.b / max(c.g, 0.02)) * (1.0 - lit) * smoothstep(0.7, 0.95, up.y) * smoothstep(0.60, 0.80, 1.0 - c.r / max(c.b, 0.02));
	float fine = texture(noise, p / 21.0).b, soft = texture(noise, p / 90.0).r;
	float blades = texture(noise, p * vec2(1.0, 0.35) / 11.0).b;
	c = mix(c, vec3(dot(c, vec3(0.3, 0.6, 0.1))), 0.22 * (1.0 - lit));
	c *= mix(vec3(1.0), mix(vec3(0.46, 0.44, 0.40), vec3(1.02, 0.78, 0.62), blades * 0.8 + soft * 0.6 - 0.2), grass);
	c *= 1.0 + (fine - 0.5) * 0.35 * (1.0 - grass) * (1.0 - water) * (1.0 - lit) + (soft - 0.5) * 0.35 * (1.0 - lit);
	float e = 0.4;
	vec2 g = vec2(texture(noise, (p + vec2(e, 0.0)) / 21.0).b - fine, texture(noise, (p + vec2(0.0, e)) / 21.0).b - fine) / e;
	if (water > 0.01) {
		vec2 w = p / 46.0;
		float a = texture(noise, w + TIME * vec2(0.010, 0.006)).r, b2 = texture(noise, w * 1.7 - TIME * vec2(0.008, 0.012)).r;
		g += vec2(a - b2, b2 - 0.5) * 1.2 * water;
		c = mix(c, c * 0.72 + vec3(1.0, 0.72, 0.45) * smoothstep(0.56, 0.86, (a + b2) * 0.62) * 0.12, water);
	}
	NORMAL = normalize(n - (VIEW_MATRIX * vec4(g.x, 0.0, g.y, 0.0)).xyz * 0.55 * (1.0 - lit));
	ALBEDO = c;
	ROUGHNESS = mix(0.85, 0.16, water);
	SPECULAR = mix(0.15, 0.6, water);
	RADIANCE = vec4(0.0, 0.0, 0.0, 1.0);
#ifdef UNFOLD
	ALPHA = t.a * COLOR.a;
#else
	ALPHA = clamp((t.a * COLOR.a - 0.5) / max(fwidth(t.a), 0.001) + 0.5, 0.0, 1.0);
	ALPHA_SCISSOR_THRESHOLD = 0.5;
#endif
}
