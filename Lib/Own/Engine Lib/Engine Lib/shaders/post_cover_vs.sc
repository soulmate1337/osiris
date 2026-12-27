$input a_position, a_normal, i_data0, i_data1
$output v_color0, v_world

// What lies on bare ground: stones, fallen leaves and twigs. Small meshes, placed, turned and
// coloured by the instance; the fragment shader is the one of the grass.

#include <bgfx_shader.sh>

// i_data0: place in the world, size. i_data1: color, rank 0-1.

// [0] camera, -
// [1] slope it may lie on, how deep it sits in the ground, distance where it ends, 1 for leaves
// [2] light of the ground
// [3] direction to the sun
uniform vec4 u_cCover[4];

float hash( vec2 v) { return fract( sin( dot( v, vec2( 12.9898, 78.233))) * 43758.5453); }

void main()
{
	vec2 vSeed = fract(i_data0.xz * 0.173) * 53.0;
	float h1 = hash(vSeed);
	float h2 = hash( vSeed + 2.3);
	float h3 = hash( vSeed + 5.9);

	float fFar = length(i_data0.xyz - u_cCover[0].xyz) / u_cCover[1].z;
	float fGrow = smoothstep( 0.0, 0.18, clamp( (1.0 - fFar) * 1.35, 0.0, 1.0) - i_data1.w * 0.82);

	// No two alike: stretched, turned and tilted.
	vec3 vShape = mix( vec3( 0.75 + 0.5 * h2, 0.55 + 0.45 * h3, 0.75 + 0.5 * h1), vec3( 0.85 + 0.3 * h2, 1.0, 0.85 + 0.3 * h1), u_cCover[1].w);
	vec3 p = a_position * vShape;
	vec3 n = a_normal.xyz / vShape;

	float fTilt = (h3 - 0.5) * u_cCover[1].x;
	float fTurn = h1 * 6.2832;
	vec2 t = vec2( cos(fTilt), sin(fTilt));
	vec2 r = vec2( cos(fTurn), sin(fTurn));
	p.xy = vec2( p.x * t.x - p.y * t.y, p.x * t.y + p.y * t.x);
	n.xy = vec2( n.x * t.x - n.y * t.y, n.x * t.y + n.y * t.x);
	p.xz = vec2( p.x * r.x - p.z * r.y, p.x * r.y + p.z * r.x);
	n.xz = vec2( n.x * r.x - n.z * r.y, n.x * r.y + n.z * r.x);
	n = normalize(n);

	vec3 vPos = i_data0.xyz + (p - vec3( 0.0, u_cCover[1].y, 0.0)) * i_data0.w * fGrow;
	float fUp = clamp( p.y - u_cCover[1].y + 0.15, 0.0, 1.0);

	// As bright as the ground when it points up, with the sun on one side and dark below.
	float fLight = 0.50 + 0.55 * max( dot( n, u_cCover[3].xyz), 0.0) + 0.26 * (n.y * 0.5 + 0.5);
	fLight *= mix( 0.62 + 0.60 * min( fUp * 1.6, 1.0), 1.15, u_cCover[1].w);

	v_color0 = vec4( i_data1.xyz * u_cCover[2].xyz * fLight, 1.0);
	v_world = vPos;
	gl_Position = mul( u_viewProj, vec4( vPos, 1.0));
}
