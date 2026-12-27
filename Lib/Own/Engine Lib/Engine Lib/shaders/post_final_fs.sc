$input v_texcoord0

// Smooths the edges (after FXAA by Timothy Lottes: finds an edge by its brightness, follows it to
// both ends and shifts the sample across it) and writes the picture and its depth to the
// screen. Names and the 3D parts of the interface drawn later need the depth.

#include <bgfx_shader.sh>

SAMPLER2D(s_pColor, 0);
SAMPLER2D(s_pDepth, 1);

// 1 / size, edge smoothing (0 off), sharpness.
uniform vec4 u_pFinal;

vec3 color( vec2 vUV) { return texture2DLod( s_pColor, vUV, 0.0).xyz; }
float bright( vec2 vUV) { return dot( color(vUV), vec3( 0.299, 0.587, 0.114)); }

vec3 smoothEdges( vec2 vUV)
{
	vec2 d = u_pFinal.xy;
	vec3 vCenter = color(vUV);
	float fM = dot( vCenter, vec3( 0.299, 0.587, 0.114));
	float fN = bright( vUV + vec2( 0.0, -d.y));
	float fS = bright( vUV + vec2( 0.0, d.y));
	float fW = bright( vUV + vec2( -d.x, 0.0));
	float fE = bright( vUV + vec2( d.x, 0.0));
	float fHigh = max( fM, max( max( fN, fS), max( fW, fE)));
	float fLow = min( fM, min( min( fN, fS), min( fW, fE)));
	float fRange = fHigh - fLow;

	if( fRange < max( 0.03, fHigh * 0.1) )
		return vCenter;

	float fNW = bright( vUV + vec2( -d.x, -d.y));
	float fNE = bright( vUV + vec2( d.x, -d.y));
	float fSW = bright( vUV + vec2( -d.x, d.y));
	float fSE = bright( vUV + vec2( d.x, d.y));

	float fHorz = abs(fNW + fSW - 2.0 * fW) + 2.0 * abs(fN + fS - 2.0 * fM) + abs(fNE + fSE - 2.0 * fE);
	float fVert = abs(fNW + fNE - 2.0 * fN) + 2.0 * abs(fW + fE - 2.0 * fM) + abs(fSW + fSE - 2.0 * fS);
	bool bHorz = fHorz >= fVert;

	float f1 = bHorz ? fN : fW;
	float f2 = bHorz ? fS : fE;
	float fGrad = max( abs(f1 - fM), abs(f2 - fM));
	float fStep = bHorz ? d.y : d.x;
	float fSide = abs(f1 - fM) >= abs(f2 - fM) ? -1.0 : 1.0;
	float fEdge = 0.5 * ((fSide < 0.0 ? f1 : f2) + fM);

	vec2 vAcross = bHorz ? vec2( 0.0, fStep * fSide) : vec2( fStep * fSide, 0.0);
	vec2 vAlong = bHorz ? vec2( d.x, 0.0) : vec2( 0.0, d.y);
	vec2 vStart = vUV + vAcross * 0.5;

	float fA = 0.0;
	float fB = 0.0;
	float fEndA = 0.0;
	float fEndB = 0.0;
	bool bA = false;
	bool bB = false;

	for( int i=0; i<10; i++)
	{
		float fGo = i < 4 ? 1.0 : (i < 8 ? 2.0 : 4.0);

		if(!bA)
		{
			fA += fGo;
			fEndA = bright( vStart - vAlong * fA) - fEdge;
			bA = abs(fEndA) >= fGrad * 0.25;
		}

		if(!bB)
		{
			fB += fGo;
			fEndB = bright( vStart + vAlong * fB) - fEdge;
			bB = abs(fEndB) >= fGrad * 0.25;
		}
	}

	float fNear = min( fA, fB);
	float fEnd = fA < fB ? fEndA : fEndB;
	float fShift = (fEnd < 0.0) != (fM - fEdge < 0.0) ? 0.5 - fNear / (fA + fB) : 0.0;

	// Single pixels and thin lines.
	float fAverage = (2.0 * (fN + fS + fW + fE) + fNW + fNE + fSW + fSE) / 12.0;
	float fSub = smoothstep( 0.0, 1.0, clamp( abs(fAverage - fM) / fRange, 0.0, 1.0));

	return color( vUV + vAcross * max( fShift, fSub * fSub * 0.6));
}

// Sharper by the local contrast (after the CAS of AMD): less where the contrast is high already,
// so edges get no light fringe.
vec3 sharpen( vec3 c, vec2 vUV)
{
	vec2 d = u_pFinal.xy;
	vec3 n = color( vUV + vec2( 0.0, -d.y));
	vec3 s = color( vUV + vec2( 0.0, d.y));
	vec3 w = color( vUV + vec2( -d.x, 0.0));
	vec3 e = color( vUV + vec2( d.x, 0.0));
	vec3 vLow = min( c, min( min( n, s), min( w, e)));
	vec3 vHigh = max( c, max( max( n, s), max( w, e)));
	vec3 vRoom = sqrt( clamp( min( vLow, 1.0 - vHigh) / max( vHigh, 0.001), 0.0, 1.0));
	vec3 vWeight = -vRoom * u_pFinal.w * 0.2;

	return clamp( (c + (n + s + w + e) * vWeight) / (1.0 + 4.0 * vWeight), 0.0, 1.0);
}

void main()
{
	vec3 vColor = u_pFinal.z > 0.5 ? smoothEdges(v_texcoord0) : color(v_texcoord0);

	if( u_pFinal.w > 0.0 )
		vColor = sharpen( vColor, v_texcoord0);

	gl_FragColor = vec4( vColor, 1.0);
	gl_FragDepth = texture2DLod( s_pDepth, v_texcoord0, 0.0).x;
}
