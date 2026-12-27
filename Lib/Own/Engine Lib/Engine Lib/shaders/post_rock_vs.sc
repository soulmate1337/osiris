$input a_position, a_normal, a_tangent, a_color0, a_color1
$output v_color0, v_color1, v_world, v_normal, v_ground

// The rock on steep ground (TGeoFX.h), in world coordinates.

#include <bgfx_shader.sh>

// Rows of view * projection; camera.
uniform vec4 u_rView[5];

void main()
{
	// A little nearer than it is: the terrain draws its tiles coarser in places, and would
	// come through.
	vec3 vTo = a_position - u_rView[4].xyz;
	float fDist = length(vTo);
	float fNear = min( 0.12 + 0.008 * fDist, fDist * 0.2);
	vec4 vPos = vec4( a_position - vTo / max( fDist, 0.001) * fNear, 1.0);

	v_color0 = vec4( a_color0.xyz, max( a_normal.w, 0.0));
	v_color1 = a_color1;
	v_world = a_position - u_rView[4].xyz;
	v_normal = a_normal.xyz;
	v_ground = a_tangent.xyz * 2.0 - 1.0;
	gl_Position = vec4( dot( vPos, u_rView[0]), dot( vPos, u_rView[1]), dot( vPos, u_rView[2]), dot( vPos, u_rView[3]));
}
