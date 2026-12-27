$input v_texcoord0

// Lights the world picture (multiplied over it, above 1 too): ambient occlusion, the sun and
// its shadow, light of the sky and the ground in the colors of the area. Runs after the solid world and before water and effects.

#include "post_common.sh"

SAMPLER2D(s_pDepth, 0);
SAMPLER2D(s_pAO, 1);
SAMPLER2DSHADOW(s_pShadow, 2);
SAMPLER2D(s_pBounce, 3);

#include "post_normal.sh"

// [0] AO strength, shadow strength, shadow fade start, end (distance from the focus)
// [1] direction to the sun, texel size of the shadow map (one cascade)
// [2] shadow color, blur radius in texels
// [3] focus, half size of cascade 0
// [4] half size of cascade 1, debug view, -, -
uniform vec4 u_pApply[5];

// 2 cascades side by side in the map: rows x, y, z of the light's view projection.
uniform vec4 u_pLight[6];

// [0] light of the sky, strength of it all
// [1] light from the ground, -
// [2] light of the sun, 0 indoors
uniform vec4 u_pTone[3];

// x: light left. vNormal is shorter where the surface is rough.
float aoBlur( vec2 vUV, float fZ, out vec3 vNormal, out vec3 vBounce)
{
	vNormal = vec3( 0.0, 0.0, 0.0);
	vBounce = vec3( 0.0, 0.0, 0.0);

	// The 16 half size pixels around: one of each rotation.
	vec2 vSize = floor( u_pCam[4].xy * 0.5);
	vec2 vBase = floor( vUV * vSize - 0.5) - 1.0;
	float fSum = 0.0;
	float fWeight = 0.0001;

	for( int y=0; y<4; y++)
		for( int x=0; x<4; x++)
		{
			vec2 vAt = (vBase + vec2( float(x), float(y)) + 0.5) / vSize;
			vec4 vTap = texture2DLod( s_pAO, vAt, 0.0);
			float w = max( 0.0, 1.0 - abs(vTap.y - fZ) / (0.15 + fZ * 0.02));

			fSum += vTap.x * w;
			fWeight += w;

			if( u_pTone[0].w > 0.0 )
			{
				vec4 vMore = texture2DLod( s_pBounce, vAt, 0.0);
				vNormal += vec3( vTap.z, vMore.w, vTap.w) * w;
				vBounce += vMore.xyz * w;
			}
		}

	vNormal /= fWeight;
	vBounce /= fWeight;

	return fWeight < 0.01 ? 1.0 : fSum / fWeight;
}

float shadowTap( vec3 vUV, int nCascade)
{
	// Half a texel stays inside the cascade's half of the map.
	vec2 v = clamp( vUV.xy, u_pApply[1].w, 1.0 - u_pApply[1].w);
	return shadow2D( s_pShadow, vec3( (v.x + float(nCascade)) * 0.5, v.y, vUV.z));
}

vec3 lightUV( vec3 vWorld, int nCascade)
{
	vec4 v = vec4( vWorld, 1.0);
	vec3 p = nCascade == 0
		? vec3( dot( v, u_pLight[0]), dot( v, u_pLight[1]), dot( v, u_pLight[2]))
		: vec3( dot( v, u_pLight[3]), dot( v, u_pLight[4]), dot( v, u_pLight[5]));

	return vec3( p.x * 0.5 + 0.5, 0.5 - p.y * 0.5, p.z);
}

float sunLight( vec3 vWorld, vec3 vNormal, float fNoise)
{
	vec3 vUV = lightUV( vWorld, 0);
	vec2 vEdge = abs( vUV.xy * 2.0 - 1.0);
	int nCascade = max( vEdge.x, vEdge.y) < 0.95 ? 0 : 1;
	float fTexel = 2.0 * (nCascade == 0 ? u_pApply[3].w : u_pApply[4].x) * u_pApply[1].w;

	// Starts off the surface, so it does not shadow itself.
	vUV = lightUV( vWorld + vNormal * fTexel * 2.0 + u_pApply[1].xyz * fTexel * 1.5, nCascade);
	if( max( abs(vUV.x * 2.0 - 1.0), abs(vUV.y * 2.0 - 1.0)) > 1.0 || vUV.z >= 1.0 )
		return 1.0;

	// The same blur in world units for both cascades, never under one texel.
	float fRadius = nCascade == 0 ? u_pApply[2].w : max( 1.0, u_pApply[2].w * u_pApply[3].w / u_pApply[4].x);
	float fSum = 0.0;

	for( int i=0; i<12; i++)
	{
		float fAngle = float(i) * 2.399963 + fNoise * 6.283185;
		float fRing = sqrt( (float(i) + 0.5) / 12.0) * fRadius * u_pApply[1].w;

		fSum += shadowTap( vec3( vUV.xy + vec2( cos(fAngle), sin(fAngle)) * fRing, vUV.z), nCascade);
	}

	return fSum / 12.0;
}

void main()
{
	float fDepth = texture2DLod( s_pDepth, v_texcoord0, 0.0).x;
	vec3 vResult = vec3( 1.0, 1.0, 1.0);

	if( fDepth < 1.0 )
	{
		vec3 vPos = viewPos( v_texcoord0, fDepth);
		float fFog = fogFactor(vPos);

		vec3 vSmooth;
		vec3 vBounce;
		float fOpen = aoBlur( v_texcoord0, vPos.z, vSmooth, vBounce);
		float fSun = 1.0;

		vResult *= mix( 1.0, fOpen, clamp( u_pApply[0].x * fFog, 0.0, 1.0));

		if( u_pApply[0].y > 0.0 )
		{
			vec3 vWorld = worldPos(vPos);
			vec3 vNormal = worldDir(viewNormal( v_texcoord0, vPos));
			float fNoise = fract( 52.9829189 * fract( dot( floor(gl_FragCoord.xy), vec2( 0.06711056, 0.00583715))));

			// Faces away from the sun are dark already: the engine lights them so.
			float fFacing = smoothstep( 0.02, 0.3, dot( vNormal, u_pApply[1].xyz));
			float fFade = 1.0 - smoothstep( u_pApply[0].z, u_pApply[0].w, length( vWorld.xz - u_pApply[3].xz));
			fSun = mix( 1.0, sunLight( vWorld, vNormal, fNoise), fFade);
			float fShade = (1.0 - fSun) * fFacing * fFog * u_pApply[0].y;

			vResult *= mix( vec3( 1.0, 1.0, 1.0), u_pApply[2].xyz, clamp( fShade, 0.0, 1.0));
		}

		if( u_pTone[0].w > 0.0 )
		{
			vec3 vLight = mix( u_pTone[1].xyz, u_pTone[0].xyz, vSmooth.y * 0.5 + 0.5);
			vLight += u_pTone[2].xyz * fSun * smoothstep( -0.05, 0.85, dot( vSmooth, u_pApply[1].xyz));
			vResult *= mix( vec3( 1.0, 1.0, 1.0), vLight, u_pTone[0].w * fFog);
			vResult += vBounce * u_pTone[0].w * fFog;
		}
	}

	gl_FragColor = vec4( vResult, 1.0);
}
