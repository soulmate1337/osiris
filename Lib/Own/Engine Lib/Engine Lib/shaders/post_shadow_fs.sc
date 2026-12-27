$input v_texcoord0

// Leaves, fences and hair: the transparent parts of the texture cast no shadow.

#include <bgfx_shader.sh>

SAMPLER2D(s_sTex, 0);

// Texture bound, smallest alpha that casts a shadow.
uniform vec4 u_sPS;

void main()
{
	if( u_sPS.x > 0.5 && texture2D( s_sTex, v_texcoord0).w < u_sPS.y )
		discard;

	gl_FragColor = vec4( 0.0, 0.0, 0.0, 0.0);
}
