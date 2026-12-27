$input v_color0, v_world

// Grass in the shadow of the sun and in the fog. Drawn after post_apply_fs.sc has darkened the
// rest of the world, so it looks up the shadow itself.

#include <bgfx_shader.sh>

SAMPLER2DSHADOW(s_pShadow, 2);

// As in post_apply_fs.sc.
uniform vec4 u_pApply[5];
uniform vec4 u_pLight[6];
uniform vec4 u_pTone[3];

// [0] fog color, fog mode (0 none, 1 exp, 2 exp2, 3 linear)
// [1] fog start, end, density, -
// [2] row z of the view
uniform vec4 u_gFog[3];

float shadowTap( vec2 v, float z, float fCascade)
{
	v = clamp( v, u_pApply[1].w, 1.0 - u_pApply[1].w);
	return shadow2D( s_pShadow, vec3( (v.x + fCascade) * 0.5, v.y, z));
}

void main()
{
	vec3 vColor = v_color0.xyz;
	vec4 vWorld = vec4( v_world, 1.0);
	float fZ = dot( vWorld, u_gFog[2]);
	float fFog = 1.0;

	if( u_gFog[0].w > 2.5 ) fFog = clamp( (u_gFog[1].y - fZ) / max( u_gFog[1].y - u_gFog[1].x, 0.0001), 0.0, 1.0);
	else if( u_gFog[0].w > 1.5 ) fFog = exp( -(u_gFog[1].z * fZ) * (u_gFog[1].z * fZ));
	else if( u_gFog[0].w > 0.5 ) fFog = exp( -u_gFog[1].z * fZ);

	float fSun = 1.0;
	if( u_pApply[0].y > 0.0 )
	{
		float fCascade = 0.0;
		vec3 p = vec3( dot( vWorld, u_pLight[0]), dot( vWorld, u_pLight[1]), dot( vWorld, u_pLight[2]));

		if( max( abs(p.x), abs(p.y)) > 0.95 )
		{
			fCascade = 1.0;
			p = vec3( dot( vWorld, u_pLight[3]), dot( vWorld, u_pLight[4]), dot( vWorld, u_pLight[5]));
		}

		float fLight = 1.0;
		if( max( abs(p.x), abs(p.y)) < 1.0 && p.z < 1.0 )
		{
			vec2 vUV = vec2( p.x * 0.5 + 0.5, 0.5 - p.y * 0.5);
			float fSoft = (fCascade < 0.5 ? u_pApply[2].w * 0.6 : 1.0) * u_pApply[1].w;
			float fZL = p.z - 0.0003;

			fLight = 0.25 * (
				shadowTap( vUV + vec2( -fSoft, -fSoft * 0.4), fZL, fCascade) + shadowTap( vUV + vec2( fSoft * 0.4, -fSoft), fZL, fCascade) +
				shadowTap( vUV + vec2( fSoft, fSoft * 0.4), fZL, fCascade) + shadowTap( vUV + vec2( -fSoft * 0.4, fSoft), fZL, fCascade));
		}

		float fFade = 1.0 - smoothstep( u_pApply[0].z, u_pApply[0].w, length( v_world.xz - u_pApply[3].xz));
		fSun = mix( 1.0, fLight, fFade);
		vColor *= mix( vec3( 1.0, 1.0, 1.0), u_pApply[2].xyz, clamp( (1.0 - fSun) * u_pApply[0].y, 0.0, 1.0));
	}

	// The light the flat ground gets there.
	vec3 vLight = u_pTone[0].xyz + u_pTone[2].xyz * 0.6 * fSun * smoothstep( -0.05, 0.85, u_pApply[1].y);
	vColor *= mix( vec3( 1.0, 1.0, 1.0), vLight, u_pTone[0].w);

	gl_FragColor = vec4( mix( u_gFog[0].xyz, vColor, fFog), 1.0);
}
