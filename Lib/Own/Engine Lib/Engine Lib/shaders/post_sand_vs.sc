$input a_position, a_normal
$output v_texcoord0, v_color0, v_world

// Grains of sand in the wind of a desert. Each quad has a seed; it drifts through a box that
// goes with the camera, so there is no simulation: the place follows from the time.

#include "post_common.sh"

SAMPLER2D(s_ground, 1);

// [0] camera, time
// [1] direction of the wind x, z, speed, how much there is
// [2] color, half the height of a pixel at distance 1
// [3] corner of the map of the ground, 1 / its length, size of the box
uniform vec4 u_sSand[4];

void main()
{
	// a_position: seed. a_normal: corner -1..1, two more random numbers.
	vec3 vSeed = a_position;
	vec2 vWind = u_sSand[1].xy;
	float fBox = u_sSand[3].w;
	float fTime = u_sSand[0].w;
	float fSpeed = u_sSand[1].z * (0.65 + 0.7 * a_normal.z);

	vec2 vAcross = vec2( -vWind.y, vWind.x);
	float fSway = sin( fTime * (0.7 + vSeed.y) + vSeed.x * 40.0);
	vec2 p = vSeed.xz * fBox + vWind * fSpeed * fTime + vAcross * fSway * 0.5;
	vec2 vHere = mod( p - u_sSand[0].xz + fBox * 0.5, fBox) - fBox * 0.5;
	vec2 vPlace = u_sSand[0].xz + vHere;

	// Most fly low.
	float fGround = texture2DLod( s_ground, (vPlace - u_sSand[3].xy) * u_sSand[3].z, 0.0).z;
	float fHigh = 0.08 + vSeed.y * vSeed.y * vSeed.y * 3.6 + 0.10 * sin( fTime * 2.3 + a_normal.w * 30.0);
	vec3 vPos = vec3( vPlace.x, fGround + fHigh, vPlace.y);

	vec3 vTo = u_sSand[0].xyz - vPos;
	float fDist = max( length(vTo), 0.01);
	vec3 vAlong = normalize( vec3( vWind.x, 0.12 * cos( fTime * 2.3 + a_normal.w * 30.0), vWind.y) + vec3( vAcross.x, 0.0, vAcross.y) * 0.15 * fSway);
	vec3 vSide = normalize( cross( vAlong, vTo) + vec3( 0.0, 0.00001, 0.0));

	// Never thinner than a pixel, but fainter instead.
	float fWide = 0.004 + 0.006 * a_normal.w * a_normal.w;
	float fPixel = fDist * u_sSand[2].w;
	float fSeen = max( fWide, fPixel);
	float fLong = max( fWide * 5.0 + 0.05 * fSpeed / 8.0, fSeen);

	// It comes in gusts.
	vec2 vGust = vPlace - vWind * u_sSand[1].z * fTime;
	float fGust = 0.5 + 0.5 * sin( dot( vGust, vWind) * 0.23 + sin( dot( vGust, vAcross) * 0.31) * 1.7);
	float fAlpha = smoothstep( 1.0, 2.5, fDist) * (1.0 - smoothstep( fBox * 0.34, fBox * 0.49, fDist))
		* (0.25 + 0.75 * fGust) * min( fWide / fSeen * 1.4, 1.0) * clamp( u_sSand[1].w, 0.0, 1.0);

	vPos += vAlong * a_normal.x * fLong + vSide * a_normal.y * fSeen;

	v_texcoord0 = a_normal.xy;
	v_color0 = vec4( u_sSand[2].xyz * (0.8 + 0.5 * vSeed.x), fAlpha);
	v_world = vPos;
	gl_Position = mul( u_viewProj, vec4( vPos, 1.0));
}
