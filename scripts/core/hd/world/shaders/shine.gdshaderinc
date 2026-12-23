// A soft band of light that crosses a block from left to right, once in the time the original's mark runs around it
// (36 frames of 1/60 s). clock = game time in seconds, HdWorld sets it.
uniform float shine = 0.0;
uniform float clock = 0.0;
uniform float period = 0.6;
uniform float rest = 0.45;  // part of the period without a band
varying vec3 shine_at;

float shine_band() {
	float t = clamp((fract(clock / period) - rest) / (1.0 - rest), 0.0, 1.0);
	float d = shine_at.x + shine_at.y * 0.45 - mix(-19.0, 19.0, t);
	return shine * exp(-d * d / 9.0) * smoothstep(5.0, 7.0, shine_at.z);
}
