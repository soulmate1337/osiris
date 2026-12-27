$input v_texcoord0

// The air of the world at half size: mist that lies in valleys and at the foot of cliffs, thin
// haze in which the shadows of trees and houses show as shafts of light, spray at waterfalls.
// rgb: light the air adds, a: how much of the picture behind it is left.

#include "post_common.sh"

SAMPLER2D(s_pDepth, 0);
// 64 x 64 places of 8 units around the camera: the height the mist lies at, and how far the
// ground rises above it nearby, the height of the ground itself.
SAMPLER2D(s_ground, 1);
SAMPLER2DSHADOW(s_pShadow, 2);
SAMPLER2D(s_noise, 3);

// As in post_apply_fs.sc.
uniform vec4 u_pApply[5];
uniform vec4 u_pLight[6];

// [0] density of the mist, of the haze, distance it ends at, distance where the mist is full
// [1] color in the shade, time
// [2] color the sun adds, whether there is a shadow map
// [3] corner of the map, 1 / its length, height of the mist
// [4-7] waterfalls: foot, radius
// [8] their strength
// [9] sand in the wind: how much of it streams over the ground, how much is in the air, the
//     direction of the wind x, z
// [10] color of the sand, speed of the wind
uniform vec4 u_mMist[11];

#define STEPS 24

float sunAt( vec3 vWorld)
{
	vec4 v = vec4( vWorld, 1.0);
	vec3 p = vec3( dot( v, u_pLight[0]), dot( v, u_pLight[1]), dot( v, u_pLight[2]));
	float fCascade = 0.0;

	if( max( abs(p.x), abs(p.y)) > 0.97 )
	{
		p = vec3( dot( v, u_pLight[3]), dot( v, u_pLight[4]), dot( v, u_pLight[5]));
		fCascade = 1.0;
		if( max( abs(p.x), abs(p.y)) > 0.99 )
			return 1.0;
	}

	return shadow2D( s_pShadow, vec3( (p.x * 0.5 + 0.5 + fCascade) * 0.5, 0.5 - p.y * 0.5, p.z));
}

float fallAt( vec3 vWorld, vec4 vFall, float fStrength)
{
	vec3 d = (vWorld - vFall.xyz) / max( vFall.w, 0.01);
	d.y *= d.y > 0.0 ? 1.1 : 3.0;
	return fStrength * exp( -dot( d, d) * 1.6);
}

void main()
{
	vec3 vPos = viewPos( v_texcoord0, texture2DLod( s_pDepth, v_texcoord0, 0.0).x);
	vec3 vStart = vec3( u_pCam[1].w, u_pCam[2].w, u_pCam[3].w);
	vec3 vRay = worldDir(vPos);
	float fFar = length(vRay);
	vRay /= max( fFar, 0.0001);
	fFar = min( fFar, u_mMist[0].z);

	// One of 16 offsets, repeated every 4 pixels: the 4x4 blur removes the pattern.
	vec2 vCell = mod( floor(gl_FragCoord.xy), 4.0);
	float fNoise = fract( (vCell.x * 4.0 + vCell.y) * 0.618034 + 0.03);

	// The air is brighter toward the sun.
	float fSun = dot( vRay, u_pApply[1].xyz);
	float fToward = max( fSun * 0.5 + 0.5, 0.0);
	vec3 vSun = u_mMist[2].xyz * (0.30 + 0.95 * pow( fToward, 5.0));

	// The haze has hardly any light of its own: only where the sun gets through it shows.
	vec3 vShaft = u_mMist[2].xyz * (0.50 + 3.6 * pow( fToward, 7.0));

	float fLeft = 1.0;
	float fFrom = 0.0;
	vec3 vLight = vec3( 0.0, 0.0, 0.0);
	float fTime = u_mMist[1].w;

	for( int i=0; i<STEPS; i++)
	{
		float a = (float(i) + 1.0) / float(STEPS);
		float fTo = fFar * a * sqrt(a);
		float fStep = fTo - fFrom;
		float t = fFrom + fStep * fNoise;
		vec3 P = vStart + vRay * t;
		fFrom = fTo;

		vec4 vMap = texture2DLod( s_ground, (P.xz - u_mMist[3].xy) * u_mMist[3].z, 0.0);
		float fRise = smoothstep( 6.0, 45.0, vMap.y);
		float fHigh = max( P.y - vMap.x, 0.0);

		// Drifting banks.
		float n = texture2DLod( s_noise, vec2( P.x + fTime * 0.9, P.z + P.y * 0.7) / 420.0, 2.0).x * 0.6
			+ texture2DLod( s_noise, vec2( P.z - fTime * 0.6, P.x - P.y * 0.9) / 170.0, 2.0).x * 0.4;
		float fBank = clamp( 1.0 + (n - 0.5) * 5.0, 0.15, 2.2);

		// Clear around the camera and the character.
		float fMist = u_mMist[0].x * mix( 0.16, 1.0, fRise) * exp( -fHigh / (u_mMist[3].w * (1.0 + 1.6 * fRise))) * fBank
			* smoothstep( u_mMist[0].w * 0.25, u_mMist[0].w, t);
		float fHaze = u_mMist[0].y * exp( -fHigh / 45.0) * smoothstep( 2.0, 14.0, t);
		float fSpray = (fallAt( P, u_mMist[4], u_mMist[8].x) + fallAt( P, u_mMist[5], u_mMist[8].y)
			+ fallAt( P, u_mMist[6], u_mMist[8].z) + fallAt( P, u_mMist[7], u_mMist[8].w)) * fBank * smoothstep( 1.0, 8.0, t);

		// Sand: veils that stream over the ground, stretched along the wind, and dust above them.
		float fVeil = 0.0;
		float fDust = 0.0;
		if( u_mMist[9].x + u_mMist[9].y > 0.0 )
		{
			vec2 vWind = u_mMist[9].zw;
			float fAlong = dot( P.xz, vWind) - fTime * u_mMist[10].w;
			float fAcross = dot( P.xz, vec2( -vWind.y, vWind.x));
			float fAbove = max( P.y - vMap.z, 0.0);
			float v1 = texture2DLod( s_noise, vec2( fAlong / 150.0, fAcross / 34.0 + fAlong / 900.0), 1.0).x;
			float v2 = texture2DLod( s_noise, vec2( (fAlong - fTime * 2.0) / 420.0, fAcross / 160.0), 2.0).x;
			float fStream = smoothstep( 0.44, 0.72, v1 * 0.65 + v2 * 0.35);

			fVeil = u_mMist[9].x * fStream * exp( -fAbove / (0.7 + 1.5 * v2)) * smoothstep( 1.5, 7.0, t);
			fDust = u_mMist[9].y * (0.35 + 1.3 * smoothstep( 0.35, 0.65, v2)) * exp( -fAbove / 16.0) * smoothstep( 5.0, 40.0, t);
		}

		float fWhite = fMist + fSpray;
		float fSand = fVeil + fDust;
		float fAll = fWhite + fHaze + fSand;
		float fPass = exp( -fAll * fStep);
		float fLit = u_mMist[2].w > 0.5 ? sunAt(P) : 1.0;
		vec3 vHere = (u_mMist[1].xyz * mix( 0.72, 1.0, fLit) + vSun * fLit) * fWhite + (u_mMist[1].xyz * 0.20 + vShaft * fLit) * fHaze
			+ u_mMist[10].xyz * (mix( 0.62, 1.0, fLit) + 0.35 * fLit * pow( fToward, 5.0)) * fSand;

		vLight += fLeft * (1.0 - fPass) * vHere / max( fAll, 0.000001);
		fLeft *= fPass;
	}

	gl_FragColor = vec4( vLight, fLeft);
}
