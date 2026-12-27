$input v_texcoord0

// Ambient occlusion at half size: how much of the surroundings of a pixel is in front of
// its surface, and the light that these surroundings throw back at it.
// [0] x: light left (1 open), y: view depth, zw: normal in the world, x and z
// [1] xyz: light thrown back, w: normal in the world, y
// post_apply_fs.sc blurs them.

#include "post_common.sh"

SAMPLER2D(s_pDepth, 0);
SAMPLER2D(s_pColor, 1);

#include "post_normal.sh"

// Radius (world units), strength, light thrown back, -.
uniform vec4 u_pAO;

#define SAMPLES 14

void main()
{
	float fDepth = texture2DLod( s_pDepth, v_texcoord0, 0.0).x;

	if( fDepth >= 1.0 )
	{
		gl_FragData[0] = vec4( 1.0, 10000.0, 0.0, 0.0);
		gl_FragData[1] = vec4( 0.0, 0.0, 0.0, 1.0);
		return;
	}

	vec3 vPos = viewPos( v_texcoord0, fDepth);
	vec3 vNormal = viewNormal( v_texcoord0, vPos);

	// The radius in texture coordinates. Close to the camera it is limited: the samples
	// would be too far apart.
	vec2 vRadius = min( 0.5 * u_pAO.x * u_pCam[0].xy / vPos.z, vec2( 0.12 * u_pCam[4].y / u_pCam[4].x, 0.12));

	// One of 16 rotations, repeated every 4 pixels: the 4x4 blur removes the pattern.
	vec2 vCell = mod( floor(gl_FragCoord.xy), 4.0);
	float fNoise = fract( (vCell.x * 4.0 + vCell.y) * 0.618034 + 0.03);
	float fSum = 0.0;
	vec3 vBounce = vec3( 0.0, 0.0, 0.0);

	for( int i=0; i<SAMPLES; i++)
	{
		float fRing = (float(i) + fNoise) / float(SAMPLES);
		float fAngle = (float(i) * 2.399963 + fNoise * 6.283185);
		vec2 vUV = v_texcoord0 + vec2( cos(fAngle), sin(fAngle)) * vRadius * (0.04 + 0.96 * fRing);

		vec2 vAt = clamp( vUV, 0.0, 1.0);
		vec3 vDelta = viewPos( vUV, texture2DLod( s_pDepth, vAt, 0.0).x) - vPos;
		float fDist2 = dot( vDelta, vDelta);
		float fFall = clamp( 1.0 - fDist2 / (u_pAO.x * u_pAO.x), 0.0, 1.0);

		// The bias grows with the distance: the depth buffer gets coarser.
		float fHit = max( dot( vDelta, vNormal) / sqrt( fDist2 + 0.0001) - 0.12 - vPos.z * 0.0006, 0.0) * fFall;
		fSum += fHit;

		if( u_pAO.z > 0.0 && fHit > 0.0 )
			vBounce += min( texture2DLod( s_pColor, vAt, 0.0).xyz, 1.0) * fHit;
	}

	float fOpen = clamp( 1.0 - 2.2 * fSum / float(SAMPLES), 0.0, 1.0);
	vec3 vUp = worldDir(vNormal);
	gl_FragData[0] = vec4( fOpen, vPos.z, vUp.x, vUp.z);
	gl_FragData[1] = vec4( vBounce * 2.2 * u_pAO.z / float(SAMPLES), vUp.y);
}
