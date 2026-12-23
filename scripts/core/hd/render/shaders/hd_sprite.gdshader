shader_type spatial;
// A small DS picture standing in the scene: colours run smoothly from texel to texel, the outline is a clean curve at any
// size. The light treats it as slightly round, so it does not look like cardboard.
render_mode cull_disabled, diffuse_lambert_wrap, alpha_to_coverage;
uniform sampler2D picture : source_color, repeat_disable, filter_linear;

vec4 smooth_picture(vec2 uv) {
	vec2 size = vec2(textureSize(picture, 0));
	vec2 at = uv * size - 0.5;
	vec2 f = fract(at);
	vec2 c = floor(at) + 0.5;
	vec2 w0 = (1.0 - f) * (1.0 - f) * (1.0 - f) / 6.0, w1 = 2.0 / 3.0 - 0.5 * f * f * (2.0 - f);
	vec2 w3 = f * f * f / 6.0, w2 = 1.0 - w0 - w1 - w3;
	vec2 g0 = w0 + w1, g1 = w2 + w3;
	vec2 h0 = (c - 1.0 + w1 / g0) / size, h1 = (c + 1.0 + w3 / g1) / size;
	return g0.y * (g0.x * texture(picture, h0) + g1.x * texture(picture, vec2(h1.x, h0.y)))
		+ g1.y * (g0.x * texture(picture, vec2(h0.x, h1.y)) + g1.x * texture(picture, h1));
}

void fragment() {
	vec4 t = smooth_picture(UV);
	ALBEDO = t.rgb;
	ALPHA = clamp((t.a - 0.5) / max(fwidth(t.a), 0.001) + 0.5, 0.0, 1.0);
	ALPHA_SCISSOR_THRESHOLD = 0.5;
	ROUGHNESS = 0.7;
	SPECULAR = 0.2;
	vec2 bend = (UV - 0.5) * 1.1;
	NORMAL = normalize(vec3(bend.x, -bend.y, 1.0));
}
