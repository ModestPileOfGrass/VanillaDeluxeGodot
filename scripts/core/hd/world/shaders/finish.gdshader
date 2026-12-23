shader_type canvas_item;
// Last step over the finished picture: light shafts, model railway blur, colours. One full screen rectangle.
uniform sampler2D screen : hint_screen_texture, repeat_disable, filter_linear_mipmap;
uniform sampler2D noise : repeat_enable, filter_linear_mipmap;
uniform float contrast = 1.0;
uniform float saturation = 1.0;
uniform float exposure = 1.0;
uniform vec4 shadows : source_color = vec4(0.5, 0.5, 0.5, 1.0);   // grey = no change
uniform vec4 highlights : source_color = vec4(0.5, 0.5, 0.5, 1.0);
uniform float vignette = 0.0;
uniform float shafts = 0.0;
uniform vec4 shaft_colour : source_color = vec4(1.0, 0.85, 0.6, 1.0);
uniform vec2 sun_at = vec2(0.1, 0.1);      // place on the screen, may lie outside
uniform float shaft_from = 0.75;           // only things brighter than this send light
uniform float tilt = 0.0;                  // blur above and below the middle band, part of the screen height
uniform float tilt_middle = 0.72;
uniform float tilt_band = 0.2;

void fragment() {
	vec2 uv = SCREEN_UV;
	vec3 c = textureLod(screen, uv, 0.0).rgb;
	float aspect = SCREEN_PIXEL_SIZE.y / SCREEN_PIXEL_SIZE.x;
	if (tilt > 0.0) {
		float r = tilt * smoothstep(tilt_band, tilt_band + 0.35, abs(uv.y - tilt_middle));
		if (r > 0.0003) {
			vec3 sum = c;
			float lod = log2(max(r / SCREEN_PIXEL_SIZE.y * 0.35, 1.0));
			for (int i = 0; i < 20; i++) {
				float a = float(i) * 2.399963;
				float d = sqrt((float(i) + 0.5) / 20.0) * r;
				sum += textureLod(screen, uv + vec2(cos(a) / aspect, sin(a)) * d, lod).rgb;
			}
			c = sum / 21.0;
		}
	}
	if (shafts > 0.0) {
		vec2 step_uv = (sun_at - uv) / 28.0;
		vec2 p = uv + step_uv * texture(noise, FRAGCOORD.xy / 64.0).b;
		float sum = 0.0;
		float weight = 1.0;
		for (int i = 0; i < 28; i++) {
			vec3 s = textureLod(screen, clamp(p, vec2(0.0), vec2(1.0)), 3.0).rgb;
			sum += smoothstep(shaft_from, shaft_from + 0.25, dot(s, vec3(0.3, 0.55, 0.15))) * weight;
			weight *= 0.955;
			p += step_uv;
		}
		vec2 away = (uv - sun_at) * vec2(aspect, 1.0);
		float angle = atan(away.y, away.x);
		float rays = 0.55 + 0.9 * texture(noise, vec2(angle * 0.9 + TIME * 0.002, 0.3)).r * texture(noise, vec2(angle * 2.3 - TIME * 0.003, 0.7)).r * 2.0;
		c += shaft_colour.rgb * shafts * sum / 28.0 * rays * exp(-length(away) * 0.9);
	}
	c *= exposure;
	float l = dot(c, vec3(0.3, 0.59, 0.11));
	c = mix(vec3(l), c, saturation);
	c = mix(c, c * c * (3.0 - 2.0 * c), contrast - 1.0);
	vec3 low = (shadows.rgb - 0.214) * 1.2, high = (highlights.rgb - 0.214) * 1.2;
	c += low * (1.0 - smoothstep(0.0, 0.6, l)) * 0.35 + high * smoothstep(0.4, 1.0, l) * 0.35;
	vec2 v = (uv - 0.5) * vec2(1.0, 0.85);
	c *= 1.0 - vignette * smoothstep(0.25, 0.75, length(v));
	COLOR = vec4(c, 1.0);
}
