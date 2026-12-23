// A simple sky with bright windows, reflected by shiny things. It does not need reflections in the scene.
uniform float mirror = 0.0;       // strength
uniform float mirror_tint = 0.5;  // 0: white like lacquer, 1: takes the colour of the thing, like metal
uniform vec4 mirror_sky : source_color = vec4(0.55, 0.80, 1.0, 1.0);
uniform vec4 mirror_ground : source_color = vec4(0.10, 0.22, 0.08, 1.0);

vec3 mirror_light(vec3 n, vec3 v, mat4 to_world, vec3 c) {
	vec3 r = (to_world * vec4(reflect(-v, n), 0.0)).xyz;
	vec3 s = mix(mirror_ground.rgb, mix(vec3(1.0), mirror_sky.rgb, clamp(r.y * 1.6, 0.0, 1.0)), smoothstep(-0.12, 0.10, r.y));
	float a = atan(r.x, r.z);
	float window = smoothstep(0.34, 0.20, abs(a + 1.05)) * smoothstep(-0.9, -0.3, r.y);
	window += 0.55 * smoothstep(0.10, 0.05, abs(a + 0.52)) + 0.40 * smoothstep(0.16, 0.08, abs(a - 1.75));
	float edge = pow(1.0 - clamp(dot(n, v), 0.0, 1.0), 4.0);
	return (s * (0.03 + 0.5 * edge) + vec3(1.0) * window * (0.22 + 0.5 * edge)) * mix(vec3(1.0), c * 1.7, mirror_tint) * mirror;
}
