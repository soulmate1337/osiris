$input v_texcoord0

// Smooths the edges over time: each picture is drawn a part of a pixel further, and this puts
// it together with the ones before. What moved is looked up where it was; colors that are not
// around a pixel any more are drawn in to the ones that are, so nothing leaves a trail.

#include "post_common.sh"

SAMPLER2D(s_pColor, 0);
SAMPLER2D(s_pDepth, 1);
SAMPLER2D(s_pHistory, 2);
SAMPLER2D(s_pMove, 3);

// [0-3] rows: view space of this picture to the clip space of the one before
// [4] offset of this picture in pixels, share of the new picture, 1: there is a picture before
uniform vec4 u_pTaa[5];

// Bright pixels count less, or a single one would flicker through the average.
vec3 press( vec3 c) { return c / (1.0 + max( c.x, max( c.y, c.z))); }
vec3 unpress( vec3 c) { return c / max( 1.0 - max( c.x, max( c.y, c.z)), 0.001); }
vec3 toLuma( vec3 c) { return vec3( dot( c, vec3( 0.25, 0.5, 0.25)), dot( c, vec3( 0.5, 0.0, -0.5)), dot( c, vec3( -0.25, 0.5, -0.25))); }
vec3 fromLuma( vec3 c) { return vec3( c.x + c.y - c.z, c.x + c.z, c.x - c.y - c.z); }
vec3 history( vec2 vUV) { return texture2DLod( s_pHistory, vUV, 0.0).xyz; }

// Catmull-Rom in five taps: a plain linear one would blur more with every picture.
vec3 sharpHistory( vec2 vUV)
{
	vec2 vSize = u_pCam[4].xy;
	vec2 vTexel = u_pCam[4].zw;
	vec2 p = vUV * vSize;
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

	vec4 r = vec4( history( vec2( t12.x, t0.y)), 1.0) * (w12.x * w0.y)
		+ vec4( history( vec2( t0.x, t12.y)), 1.0) * (w0.x * w12.y)
		+ vec4( history( vec2( t12.x, t12.y)), 1.0) * (w12.x * w12.y)
		+ vec4( history( vec2( t3.x, t12.y)), 1.0) * (w3.x * w12.y)
		+ vec4( history( vec2( t12.x, t3.y)), 1.0) * (w12.x * w3.y);
	return max( r.xyz / r.w, 0.0);
}

void main()
{
	vec2 d = u_pCam[4].zw;
	vec3 vMean = vec3( 0.0, 0.0, 0.0);
	vec3 vSquare = vec3( 0.0, 0.0, 0.0);
	vec3 vLow = vec3( 100.0, 100.0, 100.0);
	vec3 vHigh = vec3( -100.0, -100.0, -100.0);
	vec4 vNew = vec4( 0.0, 0.0, 0.0, 0.0);
	float fNear = 2.0;
	vec2 vNear = v_texcoord0;

	for( int y=-1; y<=1; y++)
		for( int x=-1; x<=1; x++)
		{
			vec2 vOff = vec2( float(x), float(y));
			vec2 vUV = v_texcoord0 + vOff * d;
			vec3 c = toLuma( press( max( texture2DLod( s_pColor, vUV, 0.0).xyz, 0.0)));
			float fDepth = texture2DLod( s_pDepth, vUV, 0.0).x;

			vMean += c;
			vSquare += c * c;
			vLow = min( vLow, c);
			vHigh = max( vHigh, c);

			// This picture's points lie beside the middle of the pixels.
			vec2 vTo = vOff - u_pTaa[4].xy;
			float w = exp( -2.29 * dot( vTo, vTo));
			vNew += vec4( c, 1.0) * w;

			// The nearest thing around decides, so its edge moves with it.
			if( fDepth < fNear )
			{
				fNear = fDepth;
				vNear = vUV;
			}
		}

	vec3 vColor = vNew.xyz / vNew.w;
	vec3 vResult = vColor;

	vec3 vPos = viewPos( vNear, min( fNear, 0.999999));
	vec4 p = vec4( vPos, 1.0);
	vec3 vClip = vec3( dot( p, u_pTaa[0]), dot( p, u_pTaa[1]), dot( p, u_pTaa[3]));
	vec2 vOld = vec2( vClip.x, -vClip.y) / max( vClip.z, 0.001) * 0.5 + 0.5;
	vec2 vMove = vNear - vOld;

	vec4 vOwn = texture2DLod( s_pMove, vNear, 0.0);
	if( vOwn.w > 0.5 && abs( vOwn.z - vPos.z) < 0.03 + vPos.z * 0.01 )
		vMove = vOwn.xy;

	vec2 vBack = v_texcoord0 - vMove;

	if( u_pTaa[4].w > 0.5 && vBack.x > 0.0 && vBack.y > 0.0 && vBack.x < 1.0 && vBack.y < 1.0 )
	{
		vMean /= 9.0;
		vec3 vSpread = sqrt( max( vSquare / 9.0 - vMean * vMean, 0.0)) * 1.25;
		vec3 vMin = max( vLow, vMean - vSpread);
		vec3 vMax = min( vHigh, vMean + vSpread);

		// Pulled along the line to the middle of the colors around, not cut off per channel.
		vec3 vPast = toLuma( press( sharpHistory(vBack)));
		vec3 vMid = (vMin + vMax) * 0.5;
		vec3 vHalf = (vMax - vMin) * 0.5 + 0.0005;
		vec3 vOff = vPast - vMid;
		vec3 vRatio = abs( vOff / vHalf);
		float fOut = max( vRatio.x, max( vRatio.y, vRatio.z));
		if( fOut > 1.0 )
			vPast = vMid + vOff / fOut;

		// Fast things take more of the new picture: they are not looked at that closely.
		float fPixels = length( vMove * u_pCam[4].xy);
		float fShare = mix( u_pTaa[4].z, 0.16, clamp( fPixels / 60.0, 0.0, 1.0));
		vResult = mix( vPast, vColor, fShare);
	}

	gl_FragColor = vec4( unpress( max( fromLuma(vResult), 0.0)), 1.0);
}
