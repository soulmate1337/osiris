#include <bgfx_shader.sh>

// [0] projection _11, _22, _33, _43
// [1-3] rows of the inverse view (dot with a view space point gives world x, y, z)
// [4] size of the world picture, 1 / size
// [5] fog mode (0 none, 1 exp, 2 exp2, 3 linear), start, end, density
uniform vec4 u_pCam[6];

// View space position of a pixel. D3D: depth = _33 + _43 / z.
vec3 viewPos( vec2 vUV, float fDepth)
{
	float fZ = u_pCam[0].w / min( fDepth - u_pCam[0].z, -0.0000001);
	vec2 vNDC = vec2( vUV.x * 2.0 - 1.0, 1.0 - vUV.y * 2.0);

	return vec3( vNDC * fZ / u_pCam[0].xy, fZ);
}

vec3 worldPos( vec3 vView)
{
	vec4 v = vec4( vView, 1.0);
	return vec3( dot( v, u_pCam[1]), dot( v, u_pCam[2]), dot( v, u_pCam[3]));
}

vec3 worldDir( vec3 vView)
{
	return vec3( dot( vView, u_pCam[1].xyz), dot( vView, u_pCam[2].xyz), dot( vView, u_pCam[3].xyz));
}

// 1 without fog, 0 in full fog.
float fogFactor( vec3 vView)
{
	vec4 vFog = u_pCam[5];
	float fDist = vView.z;

	if( vFog.x < 0.5 ) return 1.0;
	if( vFog.x > 2.5 ) return clamp( (vFog.z - fDist) / max( vFog.z - vFog.y, 0.0001), 0.0, 1.0);
	if( vFog.x > 1.5 ) return exp( -(vFog.w * fDist) * (vFog.w * fDist));
	return exp( -vFog.w * fDist);
}

float luma( vec3 c) { return dot( c, vec3( 0.299, 0.587, 0.114)); }
