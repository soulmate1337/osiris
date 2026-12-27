$input a_position, a_texcoord0
$output v_world, v_texcoord0

// A waterfall: the sheet of the game, drawn anew by post_fall_fs.sc.

#include <bgfx_shader.sh>

// Rows of the world matrix.
uniform vec4 u_wWorld[3];
// Rows of view * projection.
uniform vec4 u_wVP[4];

void main()
{
	vec4 p = vec4( a_position, 1.0);
	vec4 w = vec4( dot( p, u_wWorld[0]), dot( p, u_wWorld[1]), dot( p, u_wWorld[2]), 1.0);

	v_world = w.xyz;
	v_texcoord0 = a_texcoord0;
	gl_Position = vec4( dot( w, u_wVP[0]), dot( w, u_wVP[1]), dot( w, u_wVP[2]), dot( w, u_wVP[3]));
}
