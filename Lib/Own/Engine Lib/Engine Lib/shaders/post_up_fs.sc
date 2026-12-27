$input v_texcoord0

// Bloom: a smaller size blurred and added over the next larger one.

#include <bgfx_shader.sh>

SAMPLER2D(s_pColor, 0);
uniform vec4 u_pBloom;

void main()
{
	vec2 d = u_pBloom.xy;
	vec3 c = texture2DLod( s_pColor, v_texcoord0, 0.0).xyz * 4.0;

	c += (texture2DLod( s_pColor, v_texcoord0 + vec2( -d.x, 0.0), 0.0).xyz +
		texture2DLod( s_pColor, v_texcoord0 + vec2( d.x, 0.0), 0.0).xyz +
		texture2DLod( s_pColor, v_texcoord0 + vec2( 0.0, -d.y), 0.0).xyz +
		texture2DLod( s_pColor, v_texcoord0 + vec2( 0.0, d.y), 0.0).xyz) * 2.0;
	c += texture2DLod( s_pColor, v_texcoord0 + vec2( -d.x, -d.y), 0.0).xyz +
		texture2DLod( s_pColor, v_texcoord0 + vec2( d.x, -d.y), 0.0).xyz +
		texture2DLod( s_pColor, v_texcoord0 + vec2( -d.x, d.y), 0.0).xyz +
		texture2DLod( s_pColor, v_texcoord0 + vec2( d.x, d.y), 0.0).xyz;

	gl_FragColor = vec4( c / 16.0 * u_pBloom.z, 1.0);
}
