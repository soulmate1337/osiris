// The material of a solid world surface in the world effects (TPostFX.h): the textures of the
// game have no normal or height map, so the brightness of the texture serves as its height.
// Joints between stones are dark and lie deep, blades of grass and planks are light and stand
// out. Used by ffp_fs.sc and ffp_fs_fast.sc when RELIEF is 1, for texture stage 0.

// A tile of fine noise, for the detail a texture seen from near does not have.
SAMPLER2D(s_detail, 4);

// [0] relief, depth of the parallax in world units (0 off), fine detail, sharpness
// [1] direction to the sun, mip bias
// [2] distance where the parallax ends, strength of the light on leaves (0: no leaves),
//     strength of the light on the rim (0: none), -
// [3] leaves: middle of the crown relative to the camera, its radius
// [4] leaves: tint of this tree, how green they are
// [5] objects: camera, how much of the ground they get at their foot (0: none)
// [6] terrain tiles per world unit, 1 / tiles of the ground map, light of the ground, strength
//     of the shadow the relief of the ground casts on itself
uniform vec4 u_tRelief[7];

// The ground around the camera, one texel for each corner of its tiles, repeating: its color
// and its height.
SAMPLER2D(s_ground, 5);

float reliefHeight( vec2 vUV, float fLod)
{
	return dot( texture2DLod( s_tex0, vUV, fLod).xyz, vec3( 0.3, 0.59, 0.11));
}

// How much light a surface gets from the sun, the sky and the side of the camera. Only the
// ratio between the bumpy and the flat normal is used: the game has lit the surface already.
float reliefLight( vec3 vNormal, vec3 vView)
{
	return 0.22 + 0.62 * max( dot( vNormal, u_tRelief[1].xyz), 0.0) + 0.16 * (vNormal.y * 0.5 + 0.5) + 0.14 * max( dot( vNormal, vView), 0.0);
}

// The texture of stage 0 with its relief, lit. vWorld is relative to the camera, fBias is
// the stage's mip bias.
vec4 bumpTexture( vec2 vUV, vec3 vWorld, float fBias)
{
	vec3 vDPX = dFdx(vWorld);
	vec3 vDPY = dFdy(vWorld);
	vec2 vDUX = dFdx(vUV);
	vec2 vDUY = dFdy(vUV);
	vec4 vPlain = texture2DBias( s_tex0, vUV, fBias + u_tRelief[1].w);

	// World space along u and v.
	float fDet = vDUX.x * vDUY.y - vDUX.y * vDUY.x;
	vec3 vNormal = cross( vDPX, vDPY);
	float fArea = length(vNormal);

	if( abs(fDet) < 1e-12 || fArea < 1e-12 )
		return vPlain;

	vec3 vU = (vDPX * vDUY.y - vDPY * vDUX.y) / fDet;
	vec3 vV = (vDPY * vDUX.x - vDPX * vDUY.x) / fDet;
	float fU = max( length(vU), 0.0001);
	float fV = max( length(vV), 0.0001);
	vec3 vEye = -vWorld;
	float fDist = length(vEye);

	vEye /= max( fDist, 0.0001);
	vNormal /= fArea;
	if( dot( vNormal, vEye) < 0.0 )
		vNormal = -vNormal;

	vec2 vSize = vec2(textureSize( s_tex0, 0));
	vec2 vTexelX = vDUX * vSize;
	vec2 vTexelY = vDUY * vSize;

	// The smaller axis, like the anisotropic filter; below 0 the texture is magnified.
	float fTexels = min( dot( vTexelX, vTexelX), dot( vTexelY, vTexelY));
	float fMag = 0.5 * log2( max( fTexels, 1e-8));
	float fLod = max( fMag, 0.0);
	float fNoV = max( dot( vNormal, vEye), 0.0);
	vec2 vCoord = vUV;
	float fShade = 1.0;

	// Parallax: follows the line of sight into the relief.
	float fNear = 1.0 - smoothstep( 0.45, 1.0, fDist / u_tRelief[2].x);
	float fDepth = u_tRelief[0].y * fNear * smoothstep( 0.05, 0.3, fNoV);

	if( fDepth > 0.001 )
	{
		vec3 vAlong = (vNormal * fNoV - vEye) / max( fNoV, 0.25) * fDepth;
		vec2 vStep = vec2( dot( vAlong, vU) / (fU * fU), dot( vAlong, vV) / (fV * fV)) / 12.0;
		float fFlat = reliefHeight( vUV, 6.0);
		float fLevel = 1.0;
		float fPrev = 1.0;
		float fHeight = 1.0;

		for( int i=0; i<12; i++)
		{
			fHeight = clamp( 0.5 + (reliefHeight( vCoord, fLod + 0.7) - fFlat) * 2.2, 0.0, 1.0);
			if( fHeight >= fLevel )
				break;

			fPrev = fLevel - fHeight;
			vCoord += vStep;
			fLevel -= 1.0 / 12.0;
		}

		// Between the last two steps, and shifted so the middle height stays in place.
		float fOver = max( fHeight - fLevel, 0.0);
		vCoord -= vStep * fOver / max( fOver + fPrev, 0.0001);
		vCoord -= vStep * 6.0;

		// What stands out keeps the sun from what lies behind it.
		float fSunUp = dot( vNormal, u_tRelief[1].xyz);
		if( u_tRelief[6].w > 0.0 && fSunUp > 0.05 )
		{
			vec3 vRay = (u_tRelief[1].xyz - vNormal * fSunUp) / max( fSunUp, 0.35) * fDepth;
			vec2 vToSun = vec2( dot( vRay, vU) / (fU * fU), dot( vRay, vV) / (fV * fV)) / 6.0;
			float fStart = clamp( 0.5 + (reliefHeight( vCoord, fLod + 0.7) - fFlat) * 2.2, 0.0, 1.0);
			float fBlock = 0.0;

			for( int j=1; j<=5; j++)
			{
				float fRay = fStart + float(j) / 6.0;
				float fGround = clamp( 0.5 + (reliefHeight( vCoord + vToSun * float(j), fLod + 0.7) - fFlat) * 2.2, 0.0, 1.0);
				fBlock = max( fBlock, (fGround - fRay) * (1.0 - float(j) / 8.0));
			}
			fShade = 1.0 - u_tRelief[6].w * clamp( fBlock * 4.0, 0.0, 1.0) * fNear;
		}
	}

	vec4 vColor = texture2DGrad( s_tex0, vCoord, vDUX * exp2(fBias + u_tRelief[1].w), vDUY * exp2(fBias + u_tRelief[1].w));

	// Sharper: away from the blurred texture. By the brightness alone, or the wrong colors in
	// the blocks of a compressed texture would show.
	float fLuma = dot( vColor.xyz, vec3( 0.3, 0.59, 0.11));
	float fSharp = clamp( (fLuma - reliefHeight( vCoord, fLod + 1.6)) * u_tRelief[0].w, -0.16, 0.16);
	vColor.xyz *= clamp( (fLuma + fSharp) / max( fLuma, 0.02), 0.45, 1.7);

	// The slope of the brightness, over a bit more than one texel or pixel.
	vec2 vD = 1.3 * exp2(fLod) / vSize;
	float fSlopeLod = fLod + 0.5;
	float fL = reliefHeight( vCoord - vec2( vD.x, 0.0), fSlopeLod);
	float fR = reliefHeight( vCoord + vec2( vD.x, 0.0), fSlopeLod);
	float fT = reliefHeight( vCoord - vec2( 0.0, vD.y), fSlopeLod);
	float fB = reliefHeight( vCoord + vec2( 0.0, vD.y), fSlopeLod);
	vec2 vSlope = vec2( fR - fL, fB - fT);

	// Fine detail where one texel covers several pixels: 32 texels carry one tile of noise.
	float fFine = clamp( -fMag * 0.5, 0.0, 1.0) * u_tRelief[0].z;
	if( fFine > 0.001 )
	{
		vec3 vNoise = texture2D( s_detail, vCoord * vSize / 32.0).xyz * 2.0 - 1.0;

		vColor.xyz *= 1.0 + vNoise.x * fFine * 0.55;
		vSlope += vNoise.yz * fFine * 0.22;
	}

	vSlope = vSlope * u_tRelief[0].x * 5.0;
	vSlope /= max( 1.0, length(vSlope) / 1.4);

	vec3 vBump = normalize( vNormal - vU / fU * vSlope.x - vV / fV * vSlope.y);
	float fLight = reliefLight( vBump, vEye) / reliefLight( vNormal, vEye);

	vColor.xyz *= clamp( fLight, 0.45, 1.75) * fShade;

	return vec4( clamp( vColor.xyz, 0.0, 1.0), vPlain.w);
}

// Where an object stands on the ground: earth and moss climb up its foot with a ragged edge, and
// it gets darker toward the ground.
vec3 groundTexture( vec3 vColor, vec3 vWorld)
{
	vec3 p = vWorld + u_tRelief[5].xyz;
	vec4 vGround = texture2DLod( s_ground, (p.xz * u_tRelief[6].x + 0.5) * u_tRelief[6].y, 0.0);
	float fHigh = p.y - vGround.w;

	if( abs(fHigh) > 1.2 )
		return vColor;

	vec3 n = texture2DLod( s_detail, vec2( p.x + p.z * 0.83, p.y * 1.1 - p.x * 0.21 + p.z * 0.37) / 4.5, 0.0).xyz;
	float fRough = n.x * 0.65 + 0.35 * texture2DLod( s_detail, vec2( p.x - p.z * 0.71, p.y + p.z * 0.3) / 1.3, 0.0).x;
	float fFade = u_tRelief[5].w * smoothstep( -1.2, -0.5, fHigh) * (1.0 - smoothstep( 32.0, 44.0, length(vWorld)));
	float fEdge = 0.05 + 0.75 * max( fRough - 0.30, 0.0);

	vColor *= 1.0 - 0.45 * fFade * (1.0 - smoothstep( 0.0, 0.55, fHigh));
	vec3 vSoil = vGround.xyz * u_tRelief[6].z * (0.55 + 0.75 * fRough);
	return mix( vColor, vSoil, fFade * 0.92 * (1.0 - smoothstep( fEdge * 0.55, fEdge, fHigh)));
}

// Leaves are painted on flat cards that point anywhere. They are lit as the round crown they
// stand for: light outside, dark inside, and the sun shines through the edge.
vec4 leafTexture( vec4 vColor, vec3 vWorld)
{
	vec3 vOut = (vWorld - u_tRelief[3].xyz) / u_tRelief[3].w;
	float fOut = length(vOut);
	vec3 vNormal = normalize( vOut + vec3( 0.0, 0.3, 0.0));
	vec3 vLook = normalize(vWorld);
	float fSun = dot( vNormal, u_tRelief[1].xyz);
	float fEdge = smoothstep( 0.25, 0.95, fOut);

	float fLight = mix( 0.62, 1.0, fEdge) * (1.12 + 0.70 * max( fSun, 0.0) + 0.16 * vNormal.y);
	float fThrough = pow( max( dot( vLook, u_tRelief[1].xyz) * 0.5 + 0.5, 0.0), 3.0) * (0.35 + 0.65 * fEdge) * u_tRelief[4].w;
	vec3 vTint = vec3( 1.0, 1.0, 1.0) + u_tRelief[4].xyz;
	vec3 vLit = vColor.xyz * vTint * (fLight + vec3( 0.85, 0.95, 0.20) * fThrough * 0.75);

	// A hard edge one pixel wide, wherever the texture's own is soft.
	float fAlpha = clamp( (vColor.w - 0.5) / max( fwidth(vColor.w), 0.02) + 0.75, 0.0, 1.0);

	// A card seen from its edge is only a streak: it goes, the others of the crown stay.
	vec3 vFace = cross( dFdx(vWorld), dFdy(vWorld));
	float fFacing = abs( dot( vFace, vLook)) / max( length(vFace), 1e-9);
	fAlpha *= smoothstep( 0.10, 0.34, fFacing + (1.0 - fAlpha) * 0.1);

	return vec4( clamp( mix( vColor.xyz, vLit, u_tRelief[2].y), 0.0, 1.0), fAlpha);
}

// The edge of a round body seen against the light: what turns away from the eye and toward the
// sun or the sky shines. vNormal is that of the vertices, or each face would have its own edge.
vec3 rimTexture( vec3 vColor, vec3 vWorld, vec3 vNormal)
{
	float fLength = length(vNormal);
	if( fLength < 0.0001 )
		return vColor;

	vec3 n = vNormal / fLength;
	vec3 vEye = -normalize(vWorld);

	// The back of a cloak has the normal of its front.
	vec3 vFace = cross( dFdx(vWorld), dFdy(vWorld));
	vFace *= dot( vFace, vEye) < 0.0 ? -1.0 : 1.0;
	n *= dot( vFace, n) < 0.0 ? -1.0 : 1.0;

	float fEdge = pow( 1.0 - clamp( dot( n, vEye), 0.0, 1.0), 3.0);
	float fSun = smoothstep( -0.15, 0.65, dot( n, u_tRelief[1].xyz));
	float fSky = smoothstep( 0.0, 0.9, n.y) * 0.35;
	vec3 vRim = (vec3( 1.0, 0.92, 0.78) * fSun + vec3( 0.72, 0.86, 1.0) * fSky) * fEdge * u_tRelief[2].z;

	return clamp( vColor * (1.0 + vRim * 1.6) + vRim * 0.30, 0.0, 1.0);
}

vec4 reliefTexture( vec2 vUV, vec3 vWorld, vec3 vNormal, float fBias)
{
	vec4 vColor = bumpTexture( vUV, vWorld, fBias);

	if( u_tRelief[2].z > 0.0 )
		vColor.xyz = rimTexture( vColor.xyz, vWorld, vNormal);
	if( u_tRelief[5].w > 0.0 )
		vColor.xyz = groundTexture( vColor.xyz, vWorld);

	return u_tRelief[2].y > 0.0 ? leafTexture( vColor, vWorld) : vColor;
}
