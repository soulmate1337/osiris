// Draws what moves by itself into the motion picture: where each point is, and where it was in
// the picture before. Same transforms as post_shadow_vs.sc. CompilePostShaders.cmake adds the
// $input/$output lines.

#include <bgfx_shader.sh>

#if POS_B4
#define MAX_WORLD 256
#else
#define MAX_WORLD 1
#endif
uniform vec4 u_sWorld[MAX_WORLD * 3];
uniform vec4 u_mWorld[MAX_WORLD * 3];

// Blend mode (0 world 0, 1 matrices 0-3, 2 indexed), weights, -, -; not used here.
uniform vec4 u_sVS[2];

// Rows of view * projection: [0-3] this picture with its offset, [4-7] this one without, [8-11]
// the one before without. All relative to the camera of this picture; [12] is its place.
uniform vec4 u_mView[13];

// Rows 0 and 1 of the texture transform of stage 0; (transform enabled, -, -, -).
uniform vec4 u_sTex[3];

vec3 pointNow( int n, vec4 p) { return vec3( dot( p, u_sWorld[n * 3]), dot( p, u_sWorld[n * 3 + 1]), dot( p, u_sWorld[n * 3 + 2])); }
vec3 pointOld( int n, vec4 p) { return vec3( dot( p, u_mWorld[n * 3]), dot( p, u_mWorld[n * 3 + 1]), dot( p, u_mWorld[n * 3 + 2])); }

vec4 clipPos( int n, vec4 p) { return vec4( dot( p, u_mView[n]), dot( p, u_mView[n + 1]), dot( p, u_mView[n + 2]), dot( p, u_mView[n + 3])); }

void main()
{
	vec4 vPos = vec4( a_position.xyz, 1.0);
	vec3 vNow;
	vec3 vOld;

#if POS_B4
	float fMode = u_sVS[0].x;

	if( fMode < 0.5 )
	{
		vNow = pointNow( 0, vPos);
		vOld = pointOld( 0, vPos);
	}
	else
	{
		int nCount = int(u_sVS[0].y + 0.5);
		vec4 vWeight = vec4( nCount > 0 ? a_weight.x : 0.0, nCount > 1 ? a_weight.y : 0.0, nCount > 2 ? a_weight.z : 0.0, 0.0);
		float fLast = 1.0 - vWeight.x - vWeight.y - vWeight.z;

		if( nCount == 0 ) vWeight.x = fLast;
		else if( nCount == 1 ) vWeight.y = fLast;
		else if( nCount == 2 ) vWeight.z = fLast;
		else vWeight.w = fLast;

		vec4 vIndex = fMode > 1.5 ? a_indices * 255.0 + 0.5 : vec4( 0.5, 1.5, 2.5, 3.5);

		vNow = vWeight.x * pointNow( int(vIndex.x), vPos) + vWeight.y * pointNow( int(vIndex.y), vPos) +
			vWeight.z * pointNow( int(vIndex.z), vPos) + vWeight.w * pointNow( int(vIndex.w), vPos);
		vOld = vWeight.x * pointOld( int(vIndex.x), vPos) + vWeight.y * pointOld( int(vIndex.y), vPos) +
			vWeight.z * pointOld( int(vIndex.z), vPos) + vWeight.w * pointOld( int(vIndex.w), vPos);
	}
#else
	vNow = pointNow( 0, vPos);
	vOld = pointOld( 0, vPos);
#endif

	vec4 vHere = vec4( vNow - u_mView[12].xyz, 1.0);
	vec4 vThere = vec4( vOld - u_mView[12].xyz, 1.0);

	gl_Position = clipPos( 0, vHere);
	v_now = clipPos( 4, vHere);
	v_old = clipPos( 8, vThere);

	vec2 vTex = vec2( 0.0, 0.0);
#if HAS_TEX
	vTex = a_texcoord0;
	if( u_sTex[2].x > 0.5 )
		vTex = vec2( dot( vec3( vTex, 1.0), u_sTex[0].xyz), dot( vec3( vTex, 1.0), u_sTex[1].xyz));
#endif
	v_texcoord0 = vTex;
}
