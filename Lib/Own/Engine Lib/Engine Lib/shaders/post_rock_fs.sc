$input v_color0, v_color1, v_world, v_normal, v_ground

// Rock: its texture is laid on from three sides, so it is never stretched on a steep face. The
// colors are those of the ground, whose lighting is in them already: only the ratio between
// the light on the rock and on the smooth ground is applied.

#include <bgfx_shader.sh>

// x brightness, yz slope, w height; tiles.
SAMPLER2D(s_rock, 0);

// [0] camera, distance it ends at
// [1] direction to the sun, strength of the light on the rim
// [2] light of the ground, -
uniform vec4 u_rRock[3];

// As in post_grass_fs.sc.
uniform vec4 u_gFog[3];

float light( vec3 vNormal, vec3 vView)
{
	return 0.16 + 0.72 * max( dot( vNormal, u_rRock[1].xyz), 0.0) + 0.2 * (vNormal.y * 0.5 + 0.5) + 0.1 * max( dot( vNormal, vView), 0.0);
}

// Brightness, and the slope in the world.
vec4 threeSides( vec3 vPos, vec3 vWeight)
{
	vec4 x = texture2D( s_rock, vPos.zy) * 2.0 - 1.0;
	vec4 y = texture2D( s_rock, vPos.xz + 0.37) * 2.0 - 1.0;
	vec4 z = texture2D( s_rock, vPos.xy + 0.71) * 2.0 - 1.0;

	return vec4( vec3( 0.0, x.z, x.y) * vWeight.x + vec3( y.y, 0.0, y.z) * vWeight.y + vec3( z.y, z.z, 0.0) * vWeight.z,
		x.x * vWeight.x + y.x * vWeight.y + z.x * vWeight.z);
}

void main()
{
	vec3 vNormal = normalize(v_normal);
	vec3 vFace = cross( dFdx(v_world), dFdy(v_world));
	float fDist = length(v_world);
	vec3 vView = -v_world / max( fDist, 0.001);

	// Between the smooth normal and the one of the face: rock breaks along edges.
	vFace = normalize( vFace + vec3( 0.0, 1e-9, 0.0));
	vFace *= dot( vFace, vNormal) < 0.0 ? -1.0 : 1.0;
	vNormal = normalize( mix( vNormal, vFace, 0.35));

	vec3 vWeight = pow( abs(vNormal), vec3( 5.0, 5.0, 5.0));
	vWeight /= vWeight.x + vWeight.y + vWeight.z;

	vec3 vPos = v_world + u_rRock[0].xyz;
	vec4 vBig = threeSides( vPos / 7.0, vWeight);
	vec4 vSmall = threeSides( vPos / 1.9, vWeight);
	vec3 vSlope = vBig.xyz * 0.8 + vSmall.xyz * 0.4;
	vec3 vBump = normalize( vNormal - (vSlope - vNormal * dot( vSlope, vNormal)));

	// Soil and moss lie on what points up.
	float fUp = smoothstep( 0.62, 0.88, vNormal.y + vBig.w * 0.22);
	vec3 vRock = v_color0.xyz * (1.0 + vBig.w * 0.5 + vSmall.w * 0.35);
	vec3 vColor = mix( vRock, v_color1.xyz * (1.0 + vSmall.w * 0.5), fUp * 0.85);

	float fLight = light( vBump, vView) / light( normalize(v_ground), vView);
	vColor *= u_rRock[2].xyz * clamp( fLight, 0.35, 1.55) * (1.0 - 0.5 * v_color0.w);

	// Ledges and spikes that turn away from the eye, toward the sun or the sky, shine.
	vec3 vRidge = normalize( vNormal + vBump);
	float fRim = pow( 1.0 - clamp( dot( vRidge, vView), 0.0, 1.0), 3.0) * u_rRock[1].w
		* (smoothstep( -0.1, 0.7, dot( vRidge, u_rRock[1].xyz)) + 0.3 * smoothstep( 0.0, 0.9, vRidge.y));
	// Right before the eye the whole face would, and soil doesn't.
	fRim *= smoothstep( 4.0, 20.0, fDist) * (1.0 - 0.7 * fUp);
	vColor += (vColor * 1.5 + 0.05 * u_rRock[2].xyz) * vec3( 1.0, 0.93, 0.82) * fRim;

	// The edge is ragged, as the cracks run.
	float fAlpha = smoothstep( 0.0, 1.0, v_color1.w * 1.6 + (vSmall.w + vBig.w) * 0.35 * (1.0 - v_color1.w) - 0.12);
	fAlpha *= 1.0 - smoothstep( 0.75, 0.97, fDist / u_rRock[0].w);
	if( fAlpha < 0.02 )
		discard;

	float fZ = dot( vec4( vPos, 1.0), u_gFog[2]);
	float fFog = 1.0;
	if( u_gFog[0].w > 2.5 ) fFog = clamp( (u_gFog[1].y - fZ) / max( u_gFog[1].y - u_gFog[1].x, 0.0001), 0.0, 1.0);
	else if( u_gFog[0].w > 1.5 ) fFog = exp( -(u_gFog[1].z * fZ) * (u_gFog[1].z * fZ));
	else if( u_gFog[0].w > 0.5 ) fFog = exp( -u_gFog[1].z * fZ);

	gl_FragColor = vec4( mix( u_gFog[0].xyz, max( vColor, vec3( 0.0, 0.0, 0.0)), fFog), fAlpha);
}
