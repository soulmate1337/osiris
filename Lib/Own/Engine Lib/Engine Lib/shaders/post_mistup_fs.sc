$input v_texcoord0

// The air (post_mist_fs.sc) over the picture: from the half size pixels around, those at the
// distance of this one.

#include "post_common.sh"

SAMPLER2D(s_pDepth, 0);
SAMPLER2D(s_pColor, 1);

// [0] - , -, distance the air ends at
uniform vec4 u_mMist[11];

float distAt( vec2 vUV)
{
	return min( viewPos( vUV, texture2DLod( s_pDepth, vUV, 0.0).x).z, u_mMist[0].z);
}

void main()
{
	vec2 vSize = floor( u_pCam[4].xy * 0.5);
	vec2 vBase = floor( v_texcoord0 * vSize - 0.5) - 1.0;
	float fZ = distAt(v_texcoord0);
	vec4 vSum = vec4( 0.0, 0.0, 0.0, 0.0);
	vec4 vPlain = vec4( 0.0, 0.0, 0.0, 0.0);
	float fWeight = 0.0;

	for( int y=0; y<4; y++)
		for( int x=0; x<4; x++)
		{
			vec2 vUV = (vBase + vec2( float(x), float(y)) + 0.5) / vSize;
			vec4 vTap = texture2DLod( s_pColor, vUV, 0.0);
			float w = max( 0.0, 1.0 - abs( distAt(vUV) - fZ) / (0.6 + fZ * 0.08));

			vSum += vTap * w;
			vPlain += vTap;
			fWeight += w;
		}

	vec4 vAir = fWeight > 0.05 ? vSum / max( fWeight, 0.05) : vPlain / 16.0;

	// Hides the steps of slow gradients.
	float fNoise = fract( 52.9829189 * fract( dot( floor(gl_FragCoord.xy), vec2( 0.06711056, 0.00583715))));
	gl_FragColor = vec4( max( vAir.xyz + (fNoise - 0.5) / 400.0, 0.0), vAir.w);
}
