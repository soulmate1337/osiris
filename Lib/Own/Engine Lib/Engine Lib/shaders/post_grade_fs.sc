$input v_texcoord0

// The HDR world picture to the 0-1 range of the screen: bloom, exposure, a soft shoulder for
// what is brighter than white, contrast and saturation.

#include <bgfx_shader.sh>

SAMPLER2D(s_pColor, 0);
SAMPLER2D(s_pBloom, 1);

// [0] bloom, exposure, contrast, saturation
// [1] warmth, where the shoulder begins, -, -
uniform vec4 u_pGrade[2];

vec3 shoulder( vec3 c)
{
	// Unchanged up to there, then ever flatter: from 0.8, 1 gives 0.93, 2 gives 1.
	float s = u_pGrade[1].y;
	vec3 t = max( c - s, 0.0) / (1.0 - s);
	return min( c, vec3( s, s, s)) + (1.0 - s) * (1.0 - exp(-t));
}

void main()
{
	vec3 c = max( texture2DLod( s_pColor, v_texcoord0, 0.0).xyz, 0.0);

	c += texture2DLod( s_pBloom, v_texcoord0, 0.0).xyz * u_pGrade[0].x;
	c = shoulder( c * u_pGrade[0].y);
	c = mix( c, c * c * (3.0 - 2.0 * c), u_pGrade[0].z);

	// Pale colors gain more than strong ones.
	float fLuma = dot( c, vec3( 0.299, 0.587, 0.114));
	float fMax = max( c.x, max( c.y, c.z));
	float fMin = min( c.x, min( c.y, c.z));
	c = mix( vec3( fLuma, fLuma, fLuma), c, 1.0 + (u_pGrade[0].w - 1.0) * (1.0 - 0.6 * (fMax - fMin)));

	// Warm lights, cool shadows.
	c += u_pGrade[1].x * (fLuma - 0.35) * vec3( 1.0, 0.15, -1.0) * fLuma;

	// Hides the steps of 8 bits in the sky.
	float fNoise = fract( 52.9829189 * fract( dot( floor(gl_FragCoord.xy), vec2( 0.06711056, 0.00583715))));
	gl_FragColor = vec4( clamp( c + (fNoise - 0.5) / 255.0, 0.0, 1.0), 1.0);
}
