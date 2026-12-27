$input v_texcoord0

// Smooths the edges (after FXAA by Timothy Lottes: finds an edge by its brightness, follows it to
// both ends and shifts the sample across it) and writes the picture and its depth to the
// screen. Names and the 3D parts of the interface drawn later need the depth.

#include <bgfx_shader.sh>

SAMPLER2D(s_pColor, 0);
SAMPLER2D(s_pDepth, 1);

// 1 / size, edge smoothing (0 off, 0.75 only the steps left over, 1 all), sharpness.
// 1 / size of the screen, size of the world picture against it.
uniform vec4 u_pFinal[2];

vec3 color( vec2 vUV) { return texture2DLod( s_pColor, vUV, 0.0).xyz; }
float bright( vec2 vUV) { return dot( color(vUV), vec3( 0.299, 0.587, 0.114)); }

vec3 smoothEdges( vec2 vUV)
{
	vec2 d = u_pFinal[0].xy;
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

	return color( vUV + vAcross * max( fShift, fSub * fSub * (u_pFinal[0].z > 0.9 ? 0.6 : 0.0)));
}

// A larger picture is averaged, a smaller one drawn up with a curve that keeps its edges.
vec3 fit( vec2 vUV)
{
	vec2 o = u_pFinal[1].xy;

	if( u_pFinal[1].z > 1.01 )
		return (color( vUV + o * vec2( -0.25, -0.25)) + color( vUV + o * vec2( 0.25, -0.25)) +
			color( vUV + o * vec2( -0.25, 0.25)) + color( vUV + o * vec2( 0.25, 0.25))) * 0.25;
	if( u_pFinal[1].z > 0.99 )
		return color(vUV);

	vec2 vTexel = u_pFinal[0].xy;
	vec2 p = vUV / vTexel;
	vec2 c = floor( p - 0.5) + 0.5;
	vec2 f = p - c;
	vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f));
	vec2 w1 = 1.0 + f * f * (-2.5 + 1.5 * f);
	vec2 w2 = f * (0.5 + f * (2.0 - 1.5 * f));
	vec2 w3 = f * f * (-0.5 + 0.5 * f);
	vec2 w12 = w1 + w2;
	vec2 t0 = (c - 1.0) * vTexel;
	vec2 t12 = (c + w2 / w12) * vTexel;
	vec2 t3 = (c + 2.0) * vTexel;
	vec4 r = vec4( color( vec2( t12.x, t0.y)), 1.0) * (w12.x * w0.y)
		+ vec4( color( vec2( t0.x, t12.y)), 1.0) * (w0.x * w12.y)
		+ vec4( color( vec2( t12.x, t12.y)), 1.0) * (w12.x * w12.y)
		+ vec4( color( vec2( t3.x, t12.y)), 1.0) * (w3.x * w12.y)
		+ vec4( color( vec2( t12.x, t3.y)), 1.0) * (w12.x * w3.y);
	return clamp( r.xyz / r.w, 0.0, 1.0);
}

// Sharper by the local contrast (after the CAS of AMD): less where the contrast is high already,
// so edges get no light fringe.
vec3 sharpen( vec3 c, vec2 vUV)
{
	vec2 d = max( u_pFinal[0].xy, u_pFinal[1].xy);
	vec3 n = color( vUV + vec2( 0.0, -d.y));
	vec3 s = color( vUV + vec2( 0.0, d.y));
	vec3 w = color( vUV + vec2( -d.x, 0.0));
	vec3 e = color( vUV + vec2( d.x, 0.0));
	vec3 vLow = min( c, min( min( n, s), min( w, e)));
	vec3 vHigh = max( c, max( max( n, s), max( w, e)));
	vec3 vRoom = sqrt( clamp( min( vLow, 1.0 - vHigh) / max( vHigh, 0.001), 0.0, 1.0));
	vec3 vWeight = -vRoom * u_pFinal[0].w * 0.2;

	return clamp( (c + (n + s + w + e) * vWeight) / (1.0 + 4.0 * vWeight), 0.0, 1.0);
}

void main()
{
	vec3 vColor = u_pFinal[0].z > 0.5 && abs( u_pFinal[1].z - 1.0) < 0.01 ? smoothEdges(v_texcoord0) : fit(v_texcoord0);

	if( u_pFinal[0].w > 0.0 )
		vColor = sharpen( vColor, v_texcoord0);

	gl_FragColor = vec4( vColor, 1.0);
	gl_FragDepth = texture2DLod( s_pDepth, v_texcoord0, 0.0).x;
}
