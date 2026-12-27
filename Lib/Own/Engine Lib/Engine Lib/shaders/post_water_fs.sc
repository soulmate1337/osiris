$input v_world

// Water: what lies under it bent and dimmed by its depth, what stands around it mirrored from
// the picture itself, the sun on the waves and foam where it is shallow. Drawn after
// post_apply_fs.sc over a copy of the picture, without a depth buffer: it compares the depth
// itself, because it reads it.

#include "post_common.sh"

SAMPLER2D(s_pDepth, 0);
SAMPLER2D(s_pColor, 1);
SAMPLER2DSHADOW(s_pShadow, 2);
SAMPLER2D(s_noise, 3);

// As in post_apply_fs.sc.
uniform vec4 u_pApply[5];
uniform vec4 u_pLight[6];

uniform vec4 u_wVP[4];

// [0] camera, seconds
// [1] color of deep water, dimming per world unit
// [2] height of the waves, reflection, foam, brightness of the daylight
// [3] fog color, 1 under the sun, 0 indoors
uniform vec4 u_wWater[4];

float sceneZ( vec2 vUV) { return viewPos( vUV, texture2DLod( s_pDepth, vUV, 0.0).x).z; }

vec3 project( vec3 w)
{
	vec4 v = vec4( w, 1.0);
	float fW = dot( v, u_wVP[3]);
	vec2 p = vec2( dot( v, u_wVP[0]), dot( v, u_wVP[1])) / max( fW, 0.0001);

	return vec3( p.x * 0.5 + 0.5, 0.5 - p.y * 0.5, fW);
}

float shadowTap( vec2 v, float z, float fCascade)
{
	v = clamp( v, u_pApply[1].w, 1.0 - u_pApply[1].w);
	return shadow2D( s_pShadow, vec3( (v.x + fCascade) * 0.5, v.y, z));
}

float sunLight( vec3 vWorld)
{
	if( u_pApply[0].y <= 0.0 )
		return 1.0;

	vec4 w = vec4( vWorld, 1.0);
	float fCascade = 0.0;
	vec3 p = vec3( dot( w, u_pLight[0]), dot( w, u_pLight[1]), dot( w, u_pLight[2]));

	if( max( abs(p.x), abs(p.y)) > 0.95 )
	{
		fCascade = 1.0;
		p = vec3( dot( w, u_pLight[3]), dot( w, u_pLight[4]), dot( w, u_pLight[5]));
	}
	if( max( abs(p.x), abs(p.y)) >= 1.0 || p.z >= 1.0 )
		return 1.0;

	vec2 vUV = vec2( p.x * 0.5 + 0.5, 0.5 - p.y * 0.5);
	float s = 1.5 * u_pApply[1].w;
	return 0.25 * (shadowTap( vUV + vec2( -s, -s), p.z, fCascade) + shadowTap( vUV + vec2( s, -s), p.z, fCascade) +
		shadowTap( vUV + vec2( s, s), p.z, fCascade) + shadowTap( vUV + vec2( -s, s), p.z, fCascade));
}

vec2 wave( vec2 p, vec2 vDir, float fTile, float fTime)
{
	return texture2D( s_noise, (p + vDir * fTime) / fTile).yz * 2.0 - 1.0;
}

void main()
{
	vec2 vUV = gl_FragCoord.xy * u_pCam[4].zw;
	vec3 P = v_world;
	float fTime = u_wWater[0].w;
	float fZ = project(P).z;
	float fSceneZ = sceneZ(vUV);

	if( fSceneZ < fZ )
		discard;

	vec3 vTo = P - u_wWater[0].xyz;
	float fDist = length(vTo);
	vec3 vLook = vTo / max( fDist, 0.001);
	bool bUnder = vLook.y > 0.0;

	// Three sizes of waves, each a pair moving against each other. Flatter in the distance,
	// where they are smaller than a pixel.
	vec2 q = P.xz;
	vec2 vSlope =
		(wave( q, vec2( 0.55, 0.32), 58.0, fTime) + wave( q.yx + 7.3, vec2( -0.41, 0.47), 43.0, fTime)) * 0.55 +
		(wave( q, vec2( -0.30, 0.42), 21.0, fTime) + wave( q.yx + 3.1, vec2( 0.36, 0.22), 15.0, fTime)) * 0.40 +
		(wave( q, vec2( 0.26, -0.21), 6.1, fTime) + wave( q.yx + 5.7, vec2( -0.2, -0.27), 4.3, fTime)) * 0.22 / (1.0 + fDist * 0.05);
	vSlope *= u_wWater[2].x * 0.30 / (1.0 + fDist * 0.012);

	vec3 N = normalize( vec3( -vSlope.x, 1.0, -vSlope.y));
	vec3 vGround = worldPos( viewPos( vUV, texture2DLod( s_pDepth, vUV, 0.0).x));
	float fDeep = max( P.y - vGround.y, 0.0);

	// The ground, bent by the waves. Not where something in front of the water would be seen.
	vec2 vBent = vUV + vec2( N.x, -N.z) * min( fDeep, 1.6) * 0.55 / max( fZ, 1.5);
	float fBentZ = sceneZ(vBent);
	if( fBentZ < fZ + 0.02 )
	{
		vBent = vUV;
		fBentZ = fSceneZ;
	}
	vec3 vBottom = texture2DLod( s_pColor, vBent, 0.0).xyz;
	vec3 vBentPos = worldPos( viewPos( vBent, texture2DLod( s_pDepth, vBent, 0.0).x));
	float fPath = min( length( vBentPos - P), 200.0);
	float fSun = sunLight(P);

	// Light the waves gather on shallow ground.
	float fA = texture2D( s_noise, (vBentPos.xz + vec2( 0.31, 0.17) * fTime) / 17.0).x;
	float fB = texture2D( s_noise, (vBentPos.zx + vec2( -0.21, 0.28) * fTime) / 13.0).x;
	float fNet = pow( clamp( 1.0 - abs( fA + fB - 1.0) * 3.2, 0.0, 1.0), 4.0);
	float fBelow = max( P.y - vBentPos.y, 0.0);
	vBottom *= 1.0 + fNet * 0.9 * fSun * smoothstep( 0.05, 0.5, fBelow) * exp( -fBelow * 0.7);

	vec3 vClear = exp( -fPath * u_wWater[1].w * vec3( 1.7, 0.85, 0.75));
	vec3 vBody = u_wWater[1].xyz * u_wWater[2].w * (0.65 + 0.35 * fSun) * (1.0 + vSlope.x * 1.2);
	vec3 vColor = mix( vBody, vBottom, vClear);

	if(!bUnder)
	{
		// The mirror image: along the reflected ray until it is behind something in the picture.
		vec3 R = reflect( vLook, N);
		R.y = max( abs(R.y), 0.02);
		R = normalize(R);

		vec3 vSky = mix( u_wWater[3].xyz, u_wWater[3].xyz * vec3( 0.50, 0.68, 0.92), clamp( R.y * 1.6, 0.0, 1.0));
		vec3 vFar = project( P + R * 500.0);
		if( vFar.z > 0.0 && vFar.x > 0.0 && vFar.x < 1.0 && vFar.y > 0.0 && vFar.y < 1.0 )
		{
			vec2 vEdge = min( vFar.xy, 1.0 - vFar.xy);
			if( texture2DLod( s_pDepth, vFar.xy, 0.0).x >= 0.99999 )
				vSky = mix( vSky, texture2DLod( s_pColor, vFar.xy, 0.0).xyz, smoothstep( 0.0, 0.08, min( vEdge.x, vEdge.y)));
		}

		float fNoise = fract( 52.9829189 * fract( dot( floor(gl_FragCoord.xy), vec2( 0.06711056, 0.00583715))));
		float t = 0.25 + 0.2 * fNoise;
		float fStep = 0.35;
		float fHit = 0.0;
		vec3 vHit = vec3( 0.0, 0.0, 0.0);

		for( int i=0; i<26; i++)
		{
			vec3 s = project( P + R * t);
			if( s.z <= 0.0 || s.x < 0.0 || s.x > 1.0 || s.y < 0.0 || s.y > 1.0 )
				break;

			float fOver = s.z - sceneZ(s.xy);
			if( fOver > 0.0 && fOver < fStep * 1.5 + 0.6 )
			{
				float fLow = t - fStep;
				float fHigh = t;
				for( int j=0; j<5; j++)
				{
					float fMid = (fLow + fHigh) * 0.5;
					s = project( P + R * fMid);
					if( s.z > sceneZ(s.xy) )
						fHigh = fMid;
					else
						fLow = fMid;
				}
				s = project( P + R * fHigh);

				vec2 vEdge = min( s.xy, 1.0 - s.xy);
				fHit = smoothstep( 0.0, 0.10, min( vEdge.x, vEdge.y));
				vHit = texture2DLod( s_pColor, s.xy, 0.0).xyz;
				break;
			}
			fStep *= 1.24;
			t += fStep;
		}

		float fFacing = max( dot( -vLook, N), 0.0);
		float fMirror = clamp( (0.03 + 0.90 * pow( 1.0 - fFacing, 4.5)) * u_wWater[2].y, 0.0, 0.92);
		vColor = mix( vColor, mix( vSky, vHit, fHit), fMirror);

		// The sun on the waves: brighter than white, so it glows (bloom).
		vec3 vSpark = normalize( vec3( -vSlope.x * 1.6, 1.0, -vSlope.y * 1.6));
		float fHalf = max( dot( vSpark, normalize( u_pApply[1].xyz - vLook)), 0.0);
		vColor += vec3( 1.0, 0.93, 0.78) * (pow( fHalf, 420.0) * 3.5 + pow( fHalf, 60.0) * 0.12) * fSun * u_wWater[3].w * u_wWater[2].w * u_wWater[2].y;
	}

	// Foam at the shore, in shreds that come and go.
	float fShore = 1.0 - smoothstep( 0.0, 0.34 + 0.14 * sin( fTime * 0.8 + P.x * 0.35 + P.z * 0.27), fDeep);
	float fShred = texture2D( s_noise, (q + vec2( 0.12, 0.07) * fTime) / 9.0).x * 0.6 + texture2D( s_noise, (q.yx - vec2( 0.09, 0.13) * fTime) / 3.7).x * 0.4;
	float fFoam = smoothstep( 0.52, 0.80, fShred + (fShore - 0.62) * 0.42) * smoothstep( 0.0, 0.5, fShore) * u_wWater[2].z;
	vColor = mix( vColor, vec3( 0.82, 0.88, 0.88) * u_wWater[2].w * (0.55 + 0.45 * fSun), clamp( fFoam * 0.6, 0.0, 1.0));

	vColor = mix( u_wWater[3].xyz, vColor, fogFactor( vec3( 0.0, 0.0, fZ)));
	gl_FragColor = vec4( vColor, bUnder ? 0.9 : smoothstep( 0.0, 0.16, fDeep));
}
