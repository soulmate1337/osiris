// The normal of a pixel from its depth neighbours: on each axis the neighbour closer in
// depth is on the same surface.
vec3 viewNormal( vec2 vUV, vec3 vPos)
{
	vec2 vPix = u_pCam[4].zw;
	vec2 l = vUV - vec2( vPix.x, 0.0);
	vec2 r = vUV + vec2( vPix.x, 0.0);
	vec2 t = vUV - vec2( 0.0, vPix.y);
	vec2 b = vUV + vec2( 0.0, vPix.y);

	vec3 vL = viewPos( l, texture2DLod( s_pDepth, l, 0.0).x);
	vec3 vR = viewPos( r, texture2DLod( s_pDepth, r, 0.0).x);
	vec3 vT = viewPos( t, texture2DLod( s_pDepth, t, 0.0).x);
	vec3 vB = viewPos( b, texture2DLod( s_pDepth, b, 0.0).x);

	vec3 vX = abs(vL.z - vPos.z) < abs(vR.z - vPos.z) ? vPos - vL : vR - vPos;
	vec3 vY = abs(vT.z - vPos.z) < abs(vB.z - vPos.z) ? vPos - vT : vB - vPos;
	vec3 vN = cross( vX, vY);

	// Toward the camera, which looks along +z.
	vN = normalize(vN + vec3( 0.0, 0.0, -0.0000001));
	return dot( vN, vPos) > 0.0 ? -vN : vN;
}
