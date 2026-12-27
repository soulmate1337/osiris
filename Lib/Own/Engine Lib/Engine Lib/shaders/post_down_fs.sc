$input v_texcoord0

// Bloom: half the size of the source. The first pass also keeps only the bright parts.

#include <bgfx_shader.sh>

SAMPLER2D(s_pColor, 0);

// 1 / size of the source; threshold (0 off), soft range under it.
uniform vec4 u_pBloom;

vec3 tap( vec2 vUV)
{
	vec3 c = clamp( texture2DLod( s_pColor, vUV, 0.0).xyz, 0.0, 16.0);

	if( u_pBloom.z > 0.0 )
	{
		float fMax = max( c.x, max( c.y, c.z));
		float fSoft = clamp( fMax - u_pBloom.z + u_pBloom.w, 0.0, 2.0 * u_pBloom.w);
		float fKeep = max( fSoft * fSoft / (4.0 * u_pBloom.w + 0.0001), fMax - u_pBloom.z);

		// Single very bright pixels would flicker: they count less.
		c *= fKeep / max( fMax, 0.0001) / (1.0 + 0.25 * fMax);
	}

	return c;
}

void main()
{
	vec3 c = tap( v_texcoord0 + vec2( 0.0, 0.0) * u_pBloom.xy) * 4.0;
	c += tap( v_texcoord0 + vec2( -1.0, -1.0) * u_pBloom.xy) + tap( v_texcoord0 + vec2( 1.0, -1.0) * u_pBloom.xy) + tap( v_texcoord0 + vec2( -1.0, 1.0) * u_pBloom.xy) + tap( v_texcoord0 + vec2( 1.0, 1.0) * u_pBloom.xy);

	gl_FragColor = vec4( c / 8.0, 1.0);
}
