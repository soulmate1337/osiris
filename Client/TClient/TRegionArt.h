// TRegionArt.h: the picture that names a region when the player walks into it, and those of the
// chapter and quest messages.
//
// The name in thin Roman capitals with a gold gradient over a soft shadow, below it a line with
// an ornament in the middle, and below that what stood in brackets behind the name. All of it is
// drawn once into one A8R8G8B8 image. No Windows or engine types, so tools can draw it too.
//////////////////////////////////////////////////////////////////////

#pragma once

#include <algorithm>
#include <math.h>
#include <string>
#include <vector>

#ifndef STBTT_STATIC
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#endif
#include <stb/stb_truetype.h>

class CTRegionArt
{
public:
	int m_nWidth = 0;
	int m_nHeight = 0;
	int m_nTextTop = 0;					// where the capitals of the name begin
	std::vector<unsigned int> m_vPIXEL;	// A8R8G8B8, not premultiplied

	// vFONT: a TrueType file. fSize: the height of the capitals in pixels. FALSE when the font
	// lacks a letter: then the text is better drawn as before. bOrnament: FALSE for a small message
	// of two lines without the line between them.
	bool Draw( const std::vector<unsigned char>& vFONT, const std::wstring& strTitle, const std::wstring& strSub, float fSize, int nMaxWidth, bool bOrnament = true)
	{
		stbtt_fontinfo vINFO;
		if( vFONT.empty() || strTitle.empty() || !stbtt_InitFont( &vINFO, &vFONT[0], stbtt_GetFontOffsetForIndex( &vFONT[0], 0)) )
			return false;
		if( !HasAll( vINFO, strTitle) || !HasAll( vINFO, strSub) )
			return false;

		int x0, y0, x1, y1;
		if(!stbtt_GetCodepointBox( &vINFO, 'H', &x0, &y0, &x1, &y1))
			return false;

		// A long name gets smaller rather than wider than the screen.
		float fUnit = fSize / float(y1);
		float fWidth = Measure( vINFO, strTitle, fUnit, fSize * 0.10f);
		if( fWidth > nMaxWidth * 0.8f )
		{
			fUnit *= nMaxWidth * 0.8f / fWidth;
			fSize = fUnit * y1;
			fWidth = Measure( vINFO, strTitle, fUnit, fSize * 0.10f);
		}

		float fSubUnit = fUnit * (bOrnament ? 0.58f : 0.80f);
		float fSubTrack = fSize * 0.12f;
		float fSubWidth = Measure( vINFO, strSub, fSubUnit, fSubTrack);
		float fLine = std::min( std::max( std::max( fWidth, fSubWidth) * 0.62f, fSize * 6.0f), fSize * 13.0f);
		float fMargin = fSize * 1.6f;

		m_nWidth = int(ceilf( 2.0f * (std::max( std::max( fWidth, fSubWidth) * 0.5f, fLine) + fMargin)));
		m_nTextTop = int(ceilf( fSize * 1.1f));
		float fBase = m_nTextTop + floorf(fSize + 0.5f);
		float fOrnament = floorf( fBase + fSize * 0.95f) + 0.5f;
		float fSubBase = floorf( bOrnament ? fOrnament + fSize * 1.20f : fBase + fSize * 1.65f);
		m_nHeight = int(ceilf( (!strSub.empty() ? fSubBase : bOrnament ? fOrnament : fBase) + fSize * 1.3f));

		size_t nCount = size_t(m_nWidth) * m_nHeight;
		std::vector<float> vNAME( nCount, 0.0f);
		std::vector<float> vREST( nCount, 0.0f);
		float fMid = m_nWidth * 0.5f;

		Text( vINFO, strTitle, fUnit, fSize * 0.10f, fMid - fWidth * 0.5f, fBase, vNAME);
		Text( vINFO, strSub, fSubUnit, fSubTrack, fMid - fSubWidth * 0.5f, fSubBase, vREST);
		if(bOrnament)
			Ornament( fMid, fOrnament, fSize, fLine, vREST);

		// The shadow: close and dark for the edges, wide and faint against a bright world.
		std::vector<float> vNEAR(nCount);
		for( size_t i=0; i<nCount; i++)
			vNEAR[i] = std::max( vNAME[i], vREST[i]);
		std::vector<float> vWIDE(vNEAR);
		Blur( vNEAR, std::max( 1, int(fSize * 0.05f + 0.5f)));
		Blur( vWIDE, std::max( 2, int(fSize * 0.24f + 0.5f)));

		m_vPIXEL.assign( nCount, 0);
		for( int y=0; y<m_nHeight; y++)
		{
			// From ivory at the top of the capitals to gold at their foot.
			float t = Clamp( (y + 0.5f - m_nTextTop) / fSize);
			float vCOLOR[3] = { 1.0f + (0.89f - 1.0f) * t, 0.97f + (0.72f - 0.97f) * t, 0.88f + (0.42f - 0.88f) * t };

			for( int x=0; x<m_nWidth; x++)
			{
				size_t i = size_t(y) * m_nWidth + x;
				int nBelow = int(fSize * 0.05f + 0.5f);
				size_t j = y >= nBelow ? i - size_t(nBelow) * m_nWidth : i;
				float fShade = 1.0f - (1.0f - Clamp( vNEAR[j] * 1.8f) * 0.88f) * (1.0f - Clamp( vWIDE[i] * 1.7f) * 0.55f);

				// A veil behind all of it that ends nowhere in particular.
				float u = (x + 0.5f - fMid) / fMid;
				float v = (y + 0.5f - m_nHeight * 0.5f) / (m_nHeight * 0.5f);
				float fVeil = Clamp( 1.0f - u * u) * Clamp( 1.0f - v * v);
				fShade = 1.0f - (1.0f - fShade) * (1.0f - 0.50f * fVeil * fVeil * (3.0f - 2.0f * fVeil));

				float fName = Clamp(vNAME[i]);
				float fRest = Clamp(vREST[i]);
				float fInk = std::max( fName, fRest);
				float fAlpha = fInk + fShade * (1.0f - fInk);
				if( fAlpha < 0.002f )
					continue;

				unsigned int dw = (unsigned int)(fAlpha * 255.0f + 0.5f) << 24;
				static const float vGOLD[3] = { 0.96f, 0.84f, 0.58f };
				static const float vDARK[3] = { 0.05f, 0.035f, 0.02f };
				for( int c=0; c<3; c++)
				{
					float f = (fName >= fRest ? vCOLOR[c] : vGOLD[c]) * fInk + vDARK[c] * fShade * (1.0f - fInk);
					dw |= (unsigned int)(Clamp( f / fAlpha) * 255.0f + 0.5f) << (16 - c * 8);
				}
				m_vPIXEL[i] = dw;
			}
		}

		return true;
	}

private:
	static float Clamp( float f) { return f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f; }

	static bool HasAll( const stbtt_fontinfo& vINFO, const std::wstring& str)
	{
		for( size_t i=0; i<str.size(); i++)
			if( str[i] != L' ' && !stbtt_FindGlyphIndex( &vINFO, str[i]) )
				return false;
		return true;
	}

	static float Step( const stbtt_fontinfo& vINFO, const std::wstring& str, size_t i, float fUnit, float fTrack)
	{
		int nAdvance, nLeft;
		stbtt_GetCodepointHMetrics( &vINFO, str[i], &nAdvance, &nLeft);
		int nKern = i + 1 < str.size() ? stbtt_GetCodepointKernAdvance( &vINFO, str[i], str[i + 1]) : 0;
		return (nAdvance + nKern) * fUnit + (i + 1 < str.size() ? fTrack : 0.0f);
	}

	static float Measure( const stbtt_fontinfo& vINFO, const std::wstring& str, float fUnit, float fTrack)
	{
		float f = 0.0f;
		for( size_t i=0; i<str.size(); i++)
			f += Step( vINFO, str, i, fUnit, fTrack);
		return f;
	}

	void Text( const stbtt_fontinfo& vINFO, const std::wstring& str, float fUnit, float fTrack, float fX, float fY, std::vector<float>& vOUT) const
	{
		std::vector<unsigned char> vGLYPH;

		for( size_t i=0; i<str.size(); i++)
		{
			int x0, y0, x1, y1;
			float fPart = fX - floorf(fX);
			stbtt_GetCodepointBitmapBoxSubpixel( &vINFO, str[i], fUnit, fUnit, fPart, 0.0f, &x0, &y0, &x1, &y1);
			int w = x1 - x0;
			int h = y1 - y0;

			if( w > 0 && h > 0 )
			{
				vGLYPH.assign( size_t(w) * h, 0);
				stbtt_MakeCodepointBitmapSubpixel( &vINFO, &vGLYPH[0], w, h, w, fUnit, fUnit, fPart, 0.0f, str[i]);
				for( int y=0; y<h; y++)
					for( int x=0; x<w; x++)
						Put( vOUT, int(floorf(fX)) + x0 + x, int(fY) + y0 + y, vGLYPH[size_t(y) * w + x] / 255.0f);
			}
			fX += Step( vINFO, str, i, fUnit, fTrack);
		}
	}

	void Put( std::vector<float>& vOUT, int x, int y, float f) const
	{
		if( x < 0 || y < 0 || x >= m_nWidth || y >= m_nHeight )
			return;
		float& o = vOUT[size_t(y) * m_nWidth + x];
		o = std::max( o, f);
	}

	// A diamond in an open one, a scroll and a small diamond to each side, and lines that get
	// thinner and fade toward their ends.
	void Ornament( float fMid, float fY, float fSize, float fLine, std::vector<float>& vOUT) const
	{
		std::vector<float> vCURVE;
		const int nPoints = 48;
		for( int i=0; i<=nPoints; i++)
		{
			// Runs out of the line and rolls up.
			float t = float(i) / nPoints;
			float a = t * 7.2f - 1.5708f;
			float r = fSize * 0.27f * (1.0f - 0.80f * t);
			vCURVE.push_back( fSize * 0.98f - cosf(a) * r);
			vCURVE.push_back( -fSize * 0.27f - sinf(a) * r);
		}

		float fThin = std::max( 0.55f, fSize * 0.028f);
		int nReach = int(fSize) + 2;
		for( int y=std::max( 0, int(fY) - nReach); y<std::min( m_nHeight, int(fY) + nReach); y++)
			for( int x=0; x<m_nWidth; x++)
			{
				float dx = fabsf( x + 0.5f - fMid);
				float dy = y + 0.5f - fY;
				if( dx > fLine )
					continue;

				float f = 0.0f;
				float d = (dx + fabsf(dy)) * 0.7071f;
				f = std::max( f, Clamp( fSize * 0.125f - d + 0.5f));
				f = std::max( f, Clamp( fThin - fabsf( d - fSize * 0.25f) + 0.5f));
				f = std::max( f, Clamp( fSize * 0.065f - (fabsf( dx - fSize * 1.72f) + fabsf(dy)) * 0.7071f + 0.5f));

				float fFrom = fSize * 0.46f;
				if( dx > fFrom && fabsf( dx - fSize * 1.72f) > fSize * 0.16f )
				{
					float t = (dx - fFrom) / (fLine - fFrom);
					f = std::max( f, Clamp( fThin * (1.15f - 0.5f * t) - fabsf(dy) + 0.5f) * (1.0f - t * t * t));
				}

				if( dx < fSize * 1.5f )
				{
					// The scroll above the line and its mirror image below.
					float fBest = 1e9f;
					for( size_t i=0; i + 3 < vCURVE.size(); i += 2)
						fBest = std::min( fBest, Distance( dx, -fabsf(dy), &vCURVE[i]) - fThin * 1.25f * (1.0f - 0.55f * i / vCURVE.size()));
					f = std::max( f, Clamp( 0.5f - fBest));
				}

				Put( vOUT, x, y, f);
			}
	}

	static float Distance( float x, float y, const float *p)
	{
		float ax = p[2] - p[0];
		float ay = p[3] - p[1];
		float t = Clamp( ((x - p[0]) * ax + (y - p[1]) * ay) / std::max( ax * ax + ay * ay, 1e-6f));
		float dx = x - p[0] - ax * t;
		float dy = y - p[1] - ay * t;
		return sqrtf( dx * dx + dy * dy);
	}

	// Three box blurs are close to a Gaussian one.
	void Blur( std::vector<float>& v, int nRadius) const
	{
		std::vector<float> vLINE;
		for( int nPass=0; nPass<3; nPass++)
			for( int nAxis=0; nAxis<2; nAxis++)
			{
				int nLines = nAxis ? m_nWidth : m_nHeight;
				int nLength = nAxis ? m_nHeight : m_nWidth;
				size_t nStep = nAxis ? m_nWidth : 1;

				vLINE.resize(nLength);
				for( int i=0; i<nLines; i++)
				{
					float *p = &v[nAxis ? size_t(i) : size_t(i) * m_nWidth];
					float fSum = 0.0f;
					for( int j=0; j<nLength; j++)
						vLINE[j] = p[j * nStep];
					for( int j=-nRadius; j<nLength; j++)
					{
						if( j + nRadius < nLength )
							fSum += vLINE[j + nRadius];
						if( j - nRadius - 1 >= 0 )
							fSum -= vLINE[j - nRadius - 1];
						if( j >= 0 )
							p[j * nStep] = std::max( fSum, 0.0f) / float(2 * nRadius + 1);
					}
				}
			}
	}
};
