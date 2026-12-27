$input a_position, i_data0, i_data1
$output v_color0, v_world

// A tuft of grass: a static mesh of blades (x the side -1..1, y the height 0..1, z the number of
// the blade), placed, bent and coloured by the instance.

#include <bgfx_shader.sh>

// i_data0: root in the world, height. i_data1: color of the ground there, rank 0-1.

// [0] camera, seconds
// [1] character, radius it bends the grass in
// [2] distance where the grass ends, width of a blade, wind, width of a pixel at distance 1
// [3] light of the ground, -
// [4] direction to the sun, -
uniform vec4 u_gGrass[5];

float hash( vec2 v) { return fract( sin( dot( v, vec2( 12.9898, 78.233))) * 43758.5453); }

void main()
{
	float fBlade = a_position.z;
	float t = a_position.y;
	vec2 vSeed = fract(i_data0.xz * 0.137) * 61.0 + vec2( fBlade * 7.31, fBlade * 3.17);
	float h1 = hash(vSeed);
	float h2 = hash( vSeed + 1.7);
	float h3 = hash( vSeed + 4.1);
	float h4 = hash( vSeed + 9.3);

	float fDist = length(i_data0.xyz - u_gGrass[0].xyz);
	float fFar = fDist / u_gGrass[2].x;

	// Fewer tufts far away: each goes at its own distance, by shrinking into the ground.
	float fKeep = clamp( (1.0 - fFar) * 1.35, 0.0, 1.0);
	float fGrow = smoothstep( 0.0, 0.18, fKeep - i_data1.w * 0.82);
	float fHeight = i_data0.w * (0.6 + 0.75 * h1) * fGrow;

	float fTurn = h2 * 6.2832;
	float fSpread = sqrt(h3) * 0.27;
	vec3 vRoot = i_data0.xyz + vec3( cos( h4 * 6.2832) * fSpread, -0.02, sin( h4 * 6.2832) * fSpread);
	vec2 vLean = vec2( cos(fTurn), sin(fTurn));

	// Two waves over the meadow and a flutter of each blade.
	float fTime = u_gGrass[0].w;
	float fWave = sin( dot( vRoot.xz, vec2( 0.31, 0.22)) - fTime * 1.7) * 0.6 + sin( dot( vRoot.xz, vec2( -0.13, 0.47)) - fTime * 2.6) * 0.4;
	vec2 vBend = vLean * (0.25 + 0.55 * h3);
	vBend += vec2( 0.8, 0.6) * u_gGrass[2].z * (0.35 + 0.65 * fWave);
	vBend += vLean.yx * u_gGrass[2].z * 0.18 * sin( fTime * (4.0 + 3.0 * h1) + h2 * 20.0);

	// Pushed aside and down by the character.
	vec2 vAway = vRoot.xz - u_gGrass[1].xz;
	float fAway = length(vAway);
	float fPush = (1.0 - smoothstep( u_gGrass[1].w * 0.35, u_gGrass[1].w, fAway)) * (1.0 - smoothstep( 0.8, 2.0, abs(vRoot.y - u_gGrass[1].y)));
	vBend += vAway / max( fAway, 0.01) * fPush * 1.6;

	float fBent = length(vBend);
	float fUp = 1.0 / sqrt( 1.0 + fBent * fBent * 0.7 * t);
	vec3 vPos = vRoot;
	vPos.xz += vBend * fHeight * t * t * fUp;
	vPos.y += fHeight * t * fUp * (1.0 - 0.6 * fPush);

	// Never thinner than a pixel, or it would flicker. Turned to the camera by half.
	vec3 vEye = normalize(u_gGrass[0].xyz - vRoot);
	vec2 vSide = normalize( vec2( -vLean.y, vLean.x) + vec2( vEye.z, -vEye.x) * (dot( vec2( -vLean.y, vLean.x), vec2( vEye.z, -vEye.x)) < 0.0 ? -1.2 : 1.2));
	float fWidth = max( u_gGrass[2].y * (0.7 + 0.6 * h4), fDist * u_gGrass[2].w * 1.1) * (1.0 - t * t * 0.85);
	vPos.xz += vSide * a_position.x * fWidth * 0.5 * step( 0.001, fGrow);

	// Dark at the root, light at the tip, brighter when the sun shines through it. On average
	// as bright as the ground, so the meadow keeps its color.
	float fThrough = pow( max( dot( -vEye, u_gGrass[4].xyz), 0.0), 3.0);
	float fShade = mix( 0.6, 1.9 + 0.7 * fThrough, t) * (0.75 + 0.5 * h2);
	vec3 vColor = i_data1.xyz * u_gGrass[3].xyz * fShade;

	// Some blades drier than others.
	vColor *= mix( vec3( 1.0, 1.0, 1.0), vec3( 1.18, 1.04, 0.72), h4 * h4 * t);

	v_color0 = vec4( mix( i_data1.xyz * u_gGrass[3].xyz, vColor, clamp( 1.6 - fFar * 1.4, 0.0, 1.0)), 1.0);
	v_world = vPos;
	gl_Position = mul( u_viewProj, vec4( vPos, 1.0));
}
