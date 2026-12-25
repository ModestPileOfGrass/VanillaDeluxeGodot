shader_type spatial;
// A ball of fire (or ice): white hot in the middle, its edge flickers.
render_mode unshaded, cull_back;
uniform float clock = 0.0;
uniform vec4 core : source_color = vec4(1.0, 0.97, 0.72, 1.0);
uniform vec4 body : source_color = vec4(1.0, 0.62, 0.08, 1.0);
uniform vec4 rim : source_color = vec4(0.93, 0.16, 0.02, 1.0);

varying float lick;

void vertex() {
	lick = sin(VERTEX.x * 5.0 + clock * 23.0) * sin(VERTEX.y * 6.0 - clock * 31.0) * cos(VERTEX.z * 4.0 + clock * 17.0);
	VERTEX += NORMAL * lick * 0.10;
}

void fragment() {
	float n = clamp(dot(NORMAL, VIEW), 0.0, 1.0) + lick * 0.10;
	vec3 c = mix(rim.rgb, body.rgb, smoothstep(0.34, 0.66, n));
	ALBEDO = mix(c, core.rgb, smoothstep(0.80, 1.0, n)) * 1.08;
}
