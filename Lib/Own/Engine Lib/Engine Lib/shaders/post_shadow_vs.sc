// Draws a mesh into the shadow map. Same transforms as ffp_vs.sc (POS_B4 blends the
// world matrices), with the view of the light. CompileShaders.cmake adds the
// $input/$output lines.

#include <bgfx_shader.sh>

#if POS_B4
#define MAX_WORLD 256
#else
#define MAX_WORLD 1
#endif
uniform vec4 u_sWorld[MAX_WORLD * 3];

// Blend mode (0 world 0, 1 matrices 0-3, 2 indexed), weights, -, -; leaves in the wind.
uniform vec4 u_sVS[2];

#include "leaf_wind.sh"

// Rows 0 and 1 of the texture transform of stage 0; (transform enabled, -, -, -).
uniform vec4 u_sTex[3];

vec3 transformPoint( int nIndex, vec4 vPos)
{
	return vec3(
		dot( vPos, u_sWorld[nIndex * 3]),
		dot( vPos, u_sWorld[nIndex * 3 + 1]),
		dot( vPos, u_sWorld[nIndex * 3 + 2]));
}

void main()
{
	vec4 vPos = vec4( a_position.xyz, 1.0);
	vec3 vWorld = vec3( 0.0, 0.0, 0.0);

#if POS_B4
	float fMode = u_sVS[0].x;

	if( fMode < 0.5 )
		vWorld = transformPoint( 0, vPos);
	else
	{
		int nCount = int(u_sVS[0].y + 0.5);
		vec4 vWeight = vec4( nCount > 0 ? a_weight.x : 0.0, nCount > 1 ? a_weight.y : 0.0, nCount > 2 ? a_weight.z : 0.0, 0.0);
		float fLast = 1.0 - vWeight.x - vWeight.y - vWeight.z;

		// The last weight makes the sum 1.
		if( nCount == 0 ) vWeight.x = fLast;
		else if( nCount == 1 ) vWeight.y = fLast;
		else if( nCount == 2 ) vWeight.z = fLast;
		else vWeight.w = fLast;

		vec4 vIndex = fMode > 1.5 ? a_indices * 255.0 + 0.5 : vec4( 0.5, 1.5, 2.5, 3.5);

		vWorld =
			vWeight.x * transformPoint( int(vIndex.x), vPos) +
			vWeight.y * transformPoint( int(vIndex.y), vPos) +
			vWeight.z * transformPoint( int(vIndex.z), vPos) +
			vWeight.w * transformPoint( int(vIndex.w), vPos);
	}
#else
	vWorld = transformPoint( 0, vPos);
#endif

	if( u_sVS[1].y > 0.0 )
		vWorld = leafWind( vWorld, u_sVS[1]);

	gl_Position = mul( u_viewProj, vec4( vWorld, 1.0));

	vec2 vTex = vec2( 0.0, 0.0);
#if HAS_TEX
	vTex = a_texcoord0;

	// D3D9 transforms 2D coordinates as (u, v, 1).
	if( u_sTex[2].x > 0.5 )
		vTex = vec2( dot( vec3( vTex, 1.0), u_sTex[0].xyz), dot( vec3( vTex, 1.0), u_sTex[1].xyz));
#endif
	v_texcoord0 = vTex;
}
