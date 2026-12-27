$input v_texcoord0, v_now, v_old

// How far a point has moved over the screen since the picture before, and its distance.

#include <bgfx_shader.sh>

SAMPLER2D(s_sTex, 0);

uniform vec4 u_sPS;

void main()
{
	if( u_sPS.x > 0.5 && texture2D( s_sTex, v_texcoord0).w < u_sPS.y )
		discard;

	vec2 vMove = v_now.xy / v_now.w - v_old.xy / max( v_old.w, 0.001);
	gl_FragColor = vec4( vMove * vec2( 0.5, -0.5), v_now.w, 1.0);
}
