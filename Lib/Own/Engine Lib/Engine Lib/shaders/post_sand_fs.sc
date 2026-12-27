$input v_texcoord0, v_color0, v_world

// A grain of sand (post_sand_vs.sc), behind what is in front of it.

#include "post_common.sh"

SAMPLER2D(s_pDepth, 0);

void main()
{
	vec2 vUV = gl_FragCoord.xy * u_pCam[4].zw;
	vec3 vCam = vec3( u_pCam[1].w, u_pCam[2].w, u_pCam[3].w);
	vec3 vLook = vec3( u_pCam[1].z, u_pCam[2].z, u_pCam[3].z);
	float fZ = dot( v_world - vCam, vLook);
	float fBehind = viewPos( vUV, texture2DLod( s_pDepth, vUV, 0.0).x).z;

	float fAlpha = v_color0.w * (1.0 - v_texcoord0.x * v_texcoord0.x) * clamp( (fBehind - fZ) * 12.0, 0.0, 1.0);
	if( fAlpha < 0.004 )
		discard;

	gl_FragColor = vec4( v_color0.xyz, fAlpha);
}
