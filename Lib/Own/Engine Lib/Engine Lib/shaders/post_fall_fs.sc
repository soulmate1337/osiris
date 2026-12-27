$input v_world, v_texcoord0

// A waterfall: strands of white water that fall faster the deeper they get, over a darker and
// nearly solid sheet, so the rock behind it does not show. Drawn after post_apply_fs.sc,
// without a depth buffer: it compares the depth itself. Rock that sticks out of the sheet only
// a little is covered, the edge toward everything else is soft.

#include "post_common.sh"

SAMPLER2D(s_pDepth, 0);
SAMPLER2D(s_sTex, 1);
SAMPLER2DSHADOW(s_pShadow, 2);
SAMPLER2D(s_noise, 3);

// As in post_apply_fs.sc.
uniform vec4 u_pApply[5];
uniform vec4 u_pLight[6];

// [0] camera, seconds
// [1] world units per unit of u and v, 1 when it falls along v, direction it falls in
// [2] height of the top and of the foot, brightness of the daylight, strength of the foam
// [3] fog color, 1 under the sun, 0 indoors
// [4] the two sides of the sheet, in world units across
uniform vec4 u_wFall[5];

float shadowTap( vec2 v, float z)
{
	return shadow2D( s_pShadow, vec3( (v.x + 1.0) * 0.5, v.y, z));
}

float sunLight( vec3 vWorld)
{
	if( u_pApply[0].y <= 0.0 )
		return 1.0;

	vec4 w = vec4( vWorld, 1.0);
	vec3 p = vec3( dot( w, u_pLight[3]), dot( w, u_pLight[4]), dot( w, u_pLight[5]));
	if( max( abs(p.x), abs(p.y)) >= 0.98 || p.z >= 1.0 )
		return 1.0;

	vec2 vUV = vec2( p.x * 0.5 + 0.5, 0.5 - p.y * 0.5);
	float s = 5.0 * u_pApply[1].w;
	return 0.25 * (shadowTap( vUV + vec2( -s, -s), p.z) + shadowTap( vUV + vec2( s, -s), p.z) +
		shadowTap( vUV + vec2( s, s), p.z) + shadowTap( vUV + vec2( -s, s), p.z));
}

// Noise around 0, stretched along the fall. x the value, y its slope across.
vec2 strand( vec2 p, float fWide, float fLong, float fSpeed)
{
	vec3 n = texture2D( s_noise, vec2( p.x / (fWide * 32.0), (p.y - u_wFall[0].w * fSpeed) / (fLong * 32.0))).xyz * 2.0 - 1.0;
	return n.xy;
}

void main()
{
	vec2 vUV = gl_FragCoord.xy * u_pCam[4].zw;
	vec3 P = v_world;
	vec3 vTo = P - u_wFall[0].xyz;
	float fDist = length(vTo);
	float fZ = dot( vTo, normalize(worldDir( vec3( 0.0, 0.0, 1.0))));
	float fSceneZ = viewPos( vUV, texture2DLod( s_pDepth, vUV, 0.0).x).z;
	float fBehind = fSceneZ - fZ;

	if( fBehind < -1.6 )
		discard;

	// Along the sheet, in world units: across and down.
	vec2 q = v_texcoord0 * u_wFall[1].xy;
	q = u_wFall[1].z > 0.5 ? q : q.yx;
	q.y *= u_wFall[1].w;

	float fDown = clamp( (u_wFall[2].x - P.y) / max( u_wFall[2].x - u_wFall[2].y, 0.1), 0.0, 1.0);

	// The strands sway and tear apart on their way down.
	q.x += (texture2D( s_noise, vec2( q.x / 90.0, (q.y - u_wFall[0].w * 3.0) / 260.0)).x - 0.5) * 0.9 * (0.3 + fDown);

	float fSideDist = min( q.x - u_wFall[4].x, u_wFall[4].y - q.x);
	vec2 a = strand( q, 0.55, 5.5, 6.5);
	vec2 b = strand( q + 11.3, 0.24, 2.6, 8.5);
	vec2 c = strand( q + 27.1, 0.10, 0.9, 11.0);
	vec2 d = strand( q + 5.7, 1.70, 9.0, 5.0);
	float fNear = 1.0 / (1.0 + fDist * 0.02);
	// Bursts of spray that tumble down within the strands.
	vec2 e = strand( q + 41.9, 0.42, 0.85, 7.5);
	vec2 g = strand( q + 63.7, 0.16, 0.30, 9.5);
	float n = a.x * 0.75 + b.x * 0.55 + c.x * 0.45 * fNear + d.x * 0.7 + e.x * 0.6 + g.x * 0.5 * fNear;

	float fMore = mix( 0.12, 0.42, fDown) + smoothstep( 0.80, 1.0, fDown) * 0.4;
	float fWhite = smoothstep( -0.75, 0.85, n + fMore) * u_wFall[2].w;
	float fThick = smoothstep( -0.9, 0.1, n + 0.25);

	float fSun = sunLight(P);
	float fSide = clamp( 0.5 + (a.y + b.y * 0.6 + e.y * 0.7 + (c.y + g.y) * 0.4 * fNear) * 0.9, 0.0, 1.0);
	float fLight = u_wFall[2].z * mix( 0.62, 0.72 + 0.28 * fSun, u_wFall[3].w);

	vec3 vDeep = vec3( 0.27, 0.38, 0.42) * (0.65 + 0.5 * fSide);
	vec3 vFoam = vec3( 0.86, 0.91, 0.93) * (0.72 + 0.32 * fSide);
	vec3 vColor = mix( vDeep, vFoam, fWhite) * fLight;

	// The shape of the sheet is the one the game's texture has when it is blurred; its rim and
	// its foot are torn.
	float fShape = texture2DLod( s_sTex, v_texcoord0, 5.0).w;
	float fAlpha = smoothstep( 0.04, 0.30, fShape + n * 0.10) * mix( 0.88, 1.0, fThick);
	fAlpha *= smoothstep( 0.0, 1.3, fSideDist - 0.15 + n * 0.55);
	fAlpha *= smoothstep( -1.6, -0.5, fBehind);
	fAlpha *= 1.0 - smoothstep( 0.93, 1.0, fDown) * (0.55 - 0.45 * n);

	vColor = mix( u_wFall[3].xyz, vColor, fogFactor( vec3( 0.0, 0.0, fZ)));
	gl_FragColor = vec4( vColor, clamp( fAlpha, 0.0, 1.0));
}
