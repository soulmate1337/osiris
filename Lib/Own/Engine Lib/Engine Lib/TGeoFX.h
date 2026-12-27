#pragma once

// Geometry the world effects make out of what the game has (proof of concept). Included by
// TRenderBGFX.cpp only, inside its namespace. All of it is built by a thread of its own.
//
// RefineMesh turns a mesh into a finer one: edges the model only means to be round become round
// (curved PN triangles), and the brightness of the texture lifts and lowers the surface. It
// stays closed: points on a shared edge are found by the edge, not by their position.
//
// BuildRock grows angular rock on steep ground out of the corners of the terrain's tiles.

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <map>
#include <memory>
#include <thread>
#include <unordered_map>

inline FLOAT TMax( FLOAT a, FLOAT b) { return a > b ? a : b; }
inline FLOAT TMin( FLOAT a, FLOAT b) { return a < b ? a : b; }

inline void VecMinimize( D3DXVECTOR3 *pOUT, const D3DXVECTOR3 *p1, const D3DXVECTOR3 *p2)
{
	*pOUT = D3DXVECTOR3( TMin( p1->x, p2->x), TMin( p1->y, p2->y), TMin( p1->z, p2->z));
}

inline void VecMaximize( D3DXVECTOR3 *pOUT, const D3DXVECTOR3 *p1, const D3DXVECTOR3 *p2)
{
	*pOUT = D3DXVECTOR3( TMax( p1->x, p2->x), TMax( p1->y, p2->y), TMax( p1->z, p2->z));
}

class CTGeoWorker
{
public:
	~CTGeoWorker() { Stop(); }

	void Push( std::function<void()> vJOB)
	{
		std::lock_guard<std::mutex> vLOCK(m_vMUTEX);
		if(!m_vTHREAD.joinable())
		{
			m_bStop = false;
			m_vTHREAD = std::thread([this]() { Run(); });
		}
		m_vJOB.push_back(vJOB);
		m_vWAKE.notify_one();
	}

	size_t GetCount()
	{
		std::lock_guard<std::mutex> vLOCK(m_vMUTEX);
		return m_vJOB.size();
	}

	void Stop()
	{
		{
			std::lock_guard<std::mutex> vLOCK(m_vMUTEX);
			m_bStop = true;
			m_vJOB.clear();
			m_vWAKE.notify_one();
		}
		if(m_vTHREAD.joinable())
			m_vTHREAD.join();
	}

private:
	void Run()
	{
		SetThreadPriority( GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
		for( ; ; )
		{
			std::function<void()> vJOB;
			{
				std::unique_lock<std::mutex> vLOCK(m_vMUTEX);
				m_vWAKE.wait( vLOCK, [this]() { return m_bStop || !m_vJOB.empty(); });
				if(m_bStop)
					return;
				vJOB = m_vJOB.front();
				m_vJOB.pop_front();
			}
			vJOB();
		}
	}

	std::thread m_vTHREAD;
	std::mutex m_vMUTEX;
	std::condition_variable m_vWAKE;
	std::deque< std::function<void()> > m_vJOB;
	bool m_bStop = false;
};

// The brightness of a texture, 0-1, as height.
struct THEIGHTMAP
{
	int m_nWidth = 0;
	int m_nHeight = 0;
	std::vector<FLOAT> m_vDATA;

	FLOAT Get( FLOAT fU, FLOAT fV) const
	{
		FLOAT fX = (fU - floorf(fU)) * m_nWidth - 0.5f;
		FLOAT fY = (fV - floorf(fV)) * m_nHeight - 0.5f;
		int nX = int(floorf(fX));
		int nY = int(floorf(fY));
		fX -= nX;
		fY -= nY;
		int nX0 = (nX + m_nWidth) % m_nWidth;
		int nY0 = (nY + m_nHeight) % m_nHeight;
		int nX1 = (nX0 + 1) % m_nWidth;
		int nY1 = (nY0 + 1) % m_nHeight;
		const FLOAT *p = &m_vDATA[0];

		return (p[nY0 * m_nWidth + nX0] * (1.0f - fX) + p[nY0 * m_nWidth + nX1] * fX) * (1.0f - fY) +
			(p[nY1 * m_nWidth + nX0] * (1.0f - fX) + p[nY1 * m_nWidth + nX1] * fX) * fY;
	}

	THEIGHTMAP Half() const
	{
		THEIGHTMAP v;
		v.m_nWidth = m_nWidth > 1 ? m_nWidth / 2 : 1;
		v.m_nHeight = m_nHeight > 1 ? m_nHeight / 2 : 1;
		v.m_vDATA.resize(v.m_nWidth * v.m_nHeight);

		for( int y=0; y<v.m_nHeight; y++)
			for( int x=0; x<v.m_nWidth; x++)
			{
				int x0 = x * m_nWidth / v.m_nWidth;
				int y0 = y * m_nHeight / v.m_nHeight;
				int x1 = x0 + 1 < m_nWidth ? x0 + 1 : x0;
				int y1 = y0 + 1 < m_nHeight ? y0 + 1 : y0;
				v.m_vDATA[y * v.m_nWidth + x] = 0.25f * (m_vDATA[y0 * m_nWidth + x0] + m_vDATA[y0 * m_nWidth + x1] + m_vDATA[y1 * m_nWidth + x0] + m_vDATA[y1 * m_nWidth + x1]);
			}
		return v;
	}
};

// The vertex of a rigid mesh (T3DFVF_MESHVERTEX).
struct TGEOVERTEX
{
	D3DXVECTOR3 m_vPOS;
	D3DXVECTOR3 m_vNORMAL;
	FLOAT m_vUV[4];
};

// What moves a vertex of a skinned mesh, and the vertex as it is drawn (T3DFVF_WMESHVERTEX).
struct TGEOSKIN
{
	FLOAT m_vWEIGHT[3];		// the fourth makes the sum 1
	BYTE m_vBONE[4];
};

struct TSKINVERTEX
{
	D3DXVECTOR3 m_vPOS;
	TGEOSKIN m_vSKIN;
	D3DXVECTOR3 m_vNORMAL;
	FLOAT m_vUV[2];
};

struct TGEOMESH
{
	std::vector<BYTE> m_vVERTEX;
	std::vector<uint32_t> m_vINDEX;
	std::atomic<bool> m_bReady{false};
};

struct TREFINEJOB
{
	std::vector<TGEOVERTEX> m_vVERTEX;
	std::vector<uint32_t> m_vINDEX;
	std::shared_ptr<THEIGHTMAP> m_pHEIGHT;
	FLOAT m_fScale = 1.0f;			// world units per unit of the mesh
	FLOAT m_fDepth = 1.0f;			// strength of the relief
	FLOAT m_fRound = 1.0f;			// strength of the rounding
	UINT m_nMaxTriangles = 16000;
	bool m_bCrown = false;			// a closed crown of foliage: round all over, with lumps

	// Skinned meshes: one for each vertex, and the length of an edge in world units. It must be
	// the same for all parts of a body, or their seams would be divided differently.
	std::vector<TGEOSKIN> m_vSKIN;
	FLOAT m_fEdge = 0.025f;
};

// Bend each connected leaf card around a branch running away from the crown centre.
// Extra layers open on either side of the same curved spine.
class CTLeaf
{
public:
	static void Run( const TREFINEJOB& J, FLOAT fFull, TGEOMESH *pOut)
	{
		size_t nFaces = J.m_vINDEX.size() / 3;
		size_t nVerts = J.m_vVERTEX.size();
		std::vector<int> vSET(nVerts);
		// Exporters sometimes split the two triangles along the diagonal. Bend
		// them together even if their normals differ, keeping UV seams separate.
		std::map<std::array<FLOAT, 5>, int> mapCorner;
		for( size_t i=0; i<nVerts; i++)
		{
			const TGEOVERTEX& v = J.m_vVERTEX[i];
			std::array<FLOAT, 5> key = { v.m_vPOS.x, v.m_vPOS.y, v.m_vPOS.z, v.m_vUV[0], v.m_vUV[1] };
			vSET[i] = mapCorner.emplace( key, int(i)).first->second;
		}
		auto Find = [&]( int n) { while( vSET[n] != n ) n = vSET[n] = vSET[vSET[n]]; return n; };
		for( size_t i=0; i<nFaces; i++)
		{
			vSET[Find(int(J.m_vINDEX[i * 3]))] = Find(int(J.m_vINDEX[i * 3 + 1]));
			vSET[Find(int(J.m_vINDEX[i * 3 + 1]))] = Find(int(J.m_vINDEX[i * 3 + 2]));
		}

		struct TCARD
		{
			D3DXVECTOR3 m_vMID = D3DXVECTOR3( 0, 0, 0);
			D3DXVECTOR3 m_vNORMAL = D3DXVECTOR3( 0, 0, 0);
			FLOAT m_fRadius = 0.0f;
			FLOAT m_fArea = 0.0f;
			std::vector<size_t> m_vFACE;
		};
		std::map<int, TCARD> mapCARD;

		for( size_t i=0; i<nFaces; i++)
		{
			const D3DXVECTOR3& a = J.m_vVERTEX[J.m_vINDEX[i * 3]].m_vPOS;
			const D3DXVECTOR3& b = J.m_vVERTEX[J.m_vINDEX[i * 3 + 1]].m_vPOS;
			const D3DXVECTOR3& c = J.m_vVERTEX[J.m_vINDEX[i * 3 + 2]].m_vPOS;
			D3DXVECTOR3 e1 = b - a;
			D3DXVECTOR3 e2 = c - a;
			D3DXVECTOR3 n;
			TCARD& vCARD = mapCARD[Find(int(J.m_vINDEX[i * 3]))];

			D3DXVec3Cross( &n, &e1, &e2);
			if( D3DXVec3Dot( &n, &vCARD.m_vNORMAL) < 0.0f )
				n = -n;
			FLOAT fArea = D3DXVec3Length(&n);
			vCARD.m_vNORMAL += n;
			vCARD.m_vMID += (a + b + c) * (fArea / 3.0f);
			vCARD.m_fArea += fArea;
			vCARD.m_vFACE.push_back(i);
		}

		for( auto& it : mapCARD)
		{
			TCARD& c = it.second;
			if( c.m_fArea > 0.0f )
				c.m_vMID /= c.m_fArea;
			for( size_t f : c.m_vFACE)
				for( int k=0; k<3; k++)
				{
					D3DXVECTOR3 d = J.m_vVERTEX[J.m_vINDEX[f * 3 + k]].m_vPOS - c.m_vMID;
					c.m_fRadius = TMax( c.m_fRadius, D3DXVec3Length(&d));
				}
		}

		D3DXVECTOR3 vCenter( 0, 0, 0);
		FLOAT fArea = 0.0f;
		for( const auto& it : mapCARD)
		{
			vCenter += it.second.m_vMID * it.second.m_fArea;
			fArea += it.second.m_fArea;
		}
		if( fArea > 0.0f )
			vCenter /= fArea;

		int nSets = fFull > 0.5f ? 3 : fFull > 0.0f ? 2 : 1;
		while( nSets > 1 && nFaces * nSets > J.m_nMaxTriangles )
			nSets--;
		int nCut = 4;
		while( nCut > 1 && nFaces * nSets * nCut * nCut > J.m_nMaxTriangles )
			nCut--;

		std::vector<TGEOVERTEX> vOUT;
		vOUT.reserve(nFaces * nSets * (nCut + 1) * (nCut + 2) / 2);

		for( auto& it : mapCARD)
		{
			const TCARD& c = it.second;
			D3DXVECTOR3 n = c.m_vNORMAL;
			FLOAT fLength = D3DXVec3Length(&n);

			// Not a flat card (a closed shape): left alone.
			BOOL bFlat = c.m_fArea > 0.0f && fLength > c.m_fArea * 0.75f && c.m_fRadius > 0.0f;
			if( fLength > 0.0f )
				n /= fLength;

			UINT nSeed = UINT(it.first) * 7919U + 17U;
			auto Rand = [&]() { nSeed = nSeed * 1664525U + 1013904223U; return FLOAT(nSeed >> 16) / 65535.0f; };
			FLOAT fPhase = Rand() * 6.2832f;
			D3DXVECTOR3 vOut = c.m_vMID - vCenter;
			vOut.y += c.m_fRadius * 0.35f;
			if( D3DXVec3Dot( &n, &vOut) < 0.0f )
				n = -n;

			D3DXVECTOR3 vAXIS = vOut - n * D3DXVec3Dot( &n, &vOut);
			if( D3DXVec3Length(&vAXIS) < 0.05f * c.m_fRadius )
			{
				// A centred horizontal card has no radial direction. Follow its longest edge.
				FLOAT fBest = 0.0f;
				for( size_t f : c.m_vFACE)
					for( int k=0; k<3; k++)
					{
						D3DXVECTOR3 e = J.m_vVERTEX[J.m_vINDEX[f * 3 + k]].m_vPOS -
							J.m_vVERTEX[J.m_vINDEX[f * 3 + (k + 1) % 3]].m_vPOS;
						e -= n * D3DXVec3Dot( &n, &e);
						if( D3DXVec3LengthSq(&e) > fBest )
						{
							fBest = D3DXVec3LengthSq(&e);
							vAXIS = e;
						}
					}
			}
			D3DXVec3Normalize( &vAXIS, &vAXIS);
			D3DXVECTOR3 vSIDE;
			D3DXVec3Cross( &vSIDE, &vAXIS, &n);

			for( int s=0; s<nSets; s++)
			{
				if( s && !bFlat )
					break;

				FLOAT fScale = s == 0 ? 1.0f : s == 1 ? 0.45f + 0.34f * fFull : 0.24f + 0.43f * fFull;
				FLOAT fTurn = (s == 1 ? 1.0f : -1.0f) * (0.78f + 0.30f * Rand());
				D3DXVECTOR3 vTURNED = n;
				if(s)
					vTURNED = n * cosf(fTurn) + vSIDE * sinf(fTurn);
				D3DXVECTOR3 vACROSS;
				D3DXVec3Cross( &vACROSS, &vAXIS, &vTURNED);

				for( size_t f : c.m_vFACE)
				{
					const TGEOVERTEX& a = J.m_vVERTEX[J.m_vINDEX[f * 3]];
					const TGEOVERTEX& b = J.m_vVERTEX[J.m_vINDEX[f * 3 + 1]];
					const TGEOVERTEX& d = J.m_vVERTEX[J.m_vINDEX[f * 3 + 2]];
					uint32_t nBase = uint32_t(vOUT.size());
					int nCuts = bFlat ? nCut : 1;

					for( int y=0; y<=nCuts; y++)
						for( int x=0; x<=nCuts - y; x++)
						{
							FLOAT v = FLOAT(x) / nCuts;
							FLOAT w = FLOAT(y) / nCuts;
							FLOAT u = 1.0f - v - w;
							TGEOVERTEX o;

							o.m_vPOS = a.m_vPOS * u + b.m_vPOS * v + d.m_vPOS * w;
							o.m_vNORMAL = a.m_vNORMAL * u + b.m_vNORMAL * v + d.m_vNORMAL * w;
							for( int k=0; k<4; k++)
								o.m_vUV[k] = a.m_vUV[k] * u + b.m_vUV[k] * v + d.m_vUV[k] * w;

							if(bFlat)
							{
								D3DXVECTOR3 r = o.m_vPOS - c.m_vMID;
								FLOAT fUp = D3DXVec3Dot( &r, &vAXIS);
								FLOAT fSide = D3DXVec3Dot( &r, &vSIDE);
								FLOAT p = fUp / c.m_fRadius;
								FLOAT q = fSide / c.m_fRadius;
								// Dome the middle, taper the sides and let the tips hang.
								// Keep the spine independent of layer width and rotation.
								FLOAT fArch = -p * p * (0.19f + 0.04f * sinf( 4.0f * p + fPhase));
								FLOAT fCurl = q * q * (0.36f + 0.08f * sinf( 5.0f * p + fPhase));
								o.m_vPOS += n * (c.m_fRadius * fArch);
								o.m_vPOS += (vACROSS * fScale - vSIDE) * fSide;
								o.m_vPOS -= vTURNED * (c.m_fRadius * fCurl * fScale);
								o.m_vPOS.y -= c.m_fRadius * (0.12f * q * q + 0.09f * TMax( p, 0.0f) * p);
							}
							vOUT.push_back(o);
						}

					uint32_t nRow = nBase;
					for( int y=0; y<nCuts; y++)
					{
						uint32_t nNext = nRow + uint32_t(nCuts - y + 1);
						for( int x=0; x<nCuts - y; x++)
						{
							uint32_t vTRI[6] = { nRow + x, nRow + x + 1, nNext + x, nRow + x + 1, nNext + x + 1, nNext + x };
							pOut->m_vINDEX.insert( pOut->m_vINDEX.end(), vTRI, vTRI + (x < nCuts - y - 1 ? 6 : 3));
						}
						nRow = nNext;
					}
				}
			}
		}

		pOut->m_vVERTEX.resize(vOUT.size() * sizeof(TGEOVERTEX));
		if(!vOUT.empty())
			memcpy( &pOut->m_vVERTEX[0], &vOUT[0], pOut->m_vVERTEX.size());
	}
};

// A crown that is one closed shape with foliage painted on it, like that of the mushroom trees.
// CTRefine makes it round and gives it lumps, Run lets real leaves grow out of it: each takes
// its color from the place of the texture it grows on.
class CTCrown
{
public:
	// How far apart the lumps of a crown are, in world units, by its surface.
	static FLOAT GetLump( FLOAT fArea) { return TMax( 0.45f, TMin( 2.4f, sqrtf(fArea) * 0.11f)); }

	// Round tufts next to each other: how far one stands out at a place.
	static FLOAT Lump( const D3DXVECTOR3& vPOS, FLOAT fLump)
	{
		FLOAT fSum = 0.0f;
		for( int o=0; o<2; o++)
		{
			FLOAT fCell = o ? fLump * 0.45f : fLump;
			D3DXVECTOR3 p = vPOS / fCell;
			int x0 = int(floorf(p.x));
			int y0 = int(floorf(p.y));
			int z0 = int(floorf(p.z));
			FLOAT fBest = 4.0f;

			for( int z=z0-1; z<=z0+1; z++)
				for( int y=y0-1; y<=y0+1; y++)
					for( int x=x0-1; x<=x0+1; x++)
					{
						UINT n = Hash( UINT(x) * 73856093U ^ UINT(y) * 19349663U ^ UINT(z) * 83492791U ^ UINT(o));
						D3DXVECTOR3 d( x + (n & 1023) / 1023.0f - p.x, y + ((n >> 10) & 1023) / 1023.0f - p.y, z + ((n >> 20) & 1023) / 1023.0f - p.z);
						fBest = TMin( fBest, D3DXVec3LengthSq(&d));
					}
			fSum += (0.55f - TMin( fBest, 1.1f)) * fCell * 0.42f;
		}
		return fSum;
	}

	static void Run( const TREFINEJOB& J, FLOAT fFull, TGEOMESH *pOut, UINT limit = MAXLEAVES)
	{
		size_t nFaces = pOut->m_vINDEX.size() / 3;
		size_t nVerts = pOut->m_vVERTEX.size() / sizeof(TGEOVERTEX);
		if( !nFaces || fFull <= 0.0f )
			return;

		std::vector<TGEOVERTEX> vOUT(nVerts);
		memcpy( &vOUT[0], &pOut->m_vVERTEX[0], pOut->m_vVERTEX.size());

		auto Area = [&]( size_t f, D3DXVECTOR3 *pNORMAL)
		{
			const D3DXVECTOR3& a = vOUT[pOut->m_vINDEX[f * 3]].m_vPOS;
			D3DXVECTOR3 e1 = vOUT[pOut->m_vINDEX[f * 3 + 1]].m_vPOS - a;
			D3DXVECTOR3 e2 = vOUT[pOut->m_vINDEX[f * 3 + 2]].m_vPOS - a;
			D3DXVec3Cross( pNORMAL, &e1, &e2);
			return D3DXVec3Length(pNORMAL) * 0.5f * J.m_fScale * J.m_fScale;
		};

		D3DXVECTOR3 n;
		double fArea = 0.0;
		for( size_t f=0; f<nFaces; f++)
			fArea += Area( f, &n);
		if( fArea <= 0.0 )
			return;

		// Small crowns have small leaves; the giants larger ones, or they would need too many.
		FLOAT fSize = TMax( TMax( 0.13f, TMin( 0.30f, sqrtf(FLOAT(fArea)) * 0.021f)), sqrtf( FLOAT(fArea) * 2.4f * fFull / MAXLEAVES));
		FLOAT fDensity = 2.4f * fFull / (fSize * fSize);
		fDensity = TMin(fDensity, limit / FLOAT(fArea));
		FLOAT fOwed = 0.0f;
		UINT nSeed = 4711U;
		auto Rand = [&]() { nSeed = nSeed * 1664525U + 1013904223U; return FLOAT(nSeed >> 16) / 65535.0f; };

		for( size_t f=0; f<nFaces; f++)
		{
			fOwed += Area( f, &n) * fDensity;
			if( fOwed < 1.0f )
				continue;
			D3DXVec3Normalize( &n, &n);

			// By value: vOUT grows.
			TGEOVERTEX v[3] = { vOUT[pOut->m_vINDEX[f * 3]], vOUT[pOut->m_vINDEX[f * 3 + 1]], vOUT[pOut->m_vINDEX[f * 3 + 2]] };
			D3DXVECTOR3 vSUM = v[0].m_vNORMAL + v[1].m_vNORMAL + v[2].m_vNORMAL;
			if( D3DXVec3Dot( &n, &vSUM) < 0.0f )
				n = -n;

			for( ; fOwed >= 1.0f; fOwed -= 1.0f)
			{
				FLOAT a = Rand();
				FLOAT b = Rand();
				if( a + b > 1.0f )
				{
					a = 1.0f - a;
					b = 1.0f - b;
				}
				TGEOVERTEX r;
				r.m_vPOS = v[0].m_vPOS * (1.0f - a - b) + v[1].m_vPOS * a + v[2].m_vPOS * b;
				r.m_vNORMAL = v[0].m_vNORMAL * (1.0f - a - b) + v[1].m_vNORMAL * a + v[2].m_vNORMAL * b;
				for( int k=0; k<4; k++)
					r.m_vUV[k] = v[0].m_vUV[k] * (1.0f - a - b) + v[1].m_vUV[k] * a + v[2].m_vUV[k] * b;

				// Hangs down over the ones below it, a little to all sides, and stands off.
				D3DXVECTOR3 vTO( Rand() * 2.0f - 1.0f, Rand() * 2.0f - 1.9f, Rand() * 2.0f - 1.0f);
				vTO -= n * D3DXVec3Dot( &vTO, &n);
				if( D3DXVec3Length(&vTO) < 0.05f )
					continue;
				D3DXVec3Normalize( &vTO, &vTO);
				FLOAT fUp = 0.25f + 0.75f * Rand();
				D3DXVECTOR3 vALONG = vTO * cosf(fUp) + n * sinf(fUp);
				D3DXVECTOR3 vSIDE;
				D3DXVec3Cross( &vSIDE, &vALONG, &n);
				D3DXVec3Normalize( &vSIDE, &vSIDE);
				D3DXVECTOR3 vFACE;
				D3DXVec3Cross( &vFACE, &vSIDE, &vALONG);

				FLOAT fLong = fSize * (1.2f + 0.7f * Rand()) / J.m_fScale;
				FLOAT fWide = fLong * (0.24f + 0.08f * Rand());
				FLOAT fU = (Rand() - 0.5f) * 0.10f;
				FLOAT fV = (Rand() - 0.5f) * 0.10f;
				D3DXVECTOR3 vMID = r.m_vNORMAL * 0.55f + vFACE * 0.75f;

				// The stem, the two sides, raised, and the tip, bent down.
				TGEOVERTEX q[4];
				for( int k=0; k<4; k++)
					q[k] = r;
				q[0].m_vPOS = r.m_vPOS - n * (fLong * 0.12f);
				q[1].m_vPOS = r.m_vPOS + vALONG * (fLong * 0.45f) - vSIDE * fWide + vFACE * (fWide * 0.35f);
				q[2].m_vPOS = r.m_vPOS + vALONG * (fLong * 0.45f) + vSIDE * fWide + vFACE * (fWide * 0.35f);
				q[3].m_vPOS = r.m_vPOS + vALONG * fLong - vFACE * (fLong * 0.10f);
				q[1].m_vNORMAL = vMID + vSIDE * 0.45f;
				q[2].m_vNORMAL = vMID - vSIDE * 0.45f;
				q[0].m_vNORMAL = q[3].m_vNORMAL = vMID;
				for( int k=0; k<4; k++)
				{
					D3DXVec3Normalize( &q[k].m_vNORMAL, &q[k].m_vNORMAL);
					q[k].m_vUV[0] += fU + (k == 1 ? -0.006f : k == 2 ? 0.006f : 0.0f);
					q[k].m_vUV[1] += fV + (k == 0 ? 0.010f : k == 3 ? -0.010f : 0.0f);
				}

				uint32_t nBase = uint32_t(vOUT.size());
				vOUT.insert( vOUT.end(), q, q + 4);
				uint32_t vTRI[6] = { nBase, nBase + 1, nBase + 3, nBase, nBase + 3, nBase + 2 };
				pOut->m_vINDEX.insert( pOut->m_vINDEX.end(), vTRI, vTRI + 6);
			}
		}

		pOut->m_vVERTEX.resize(vOUT.size() * sizeof(TGEOVERTEX));
		memcpy( &pOut->m_vVERTEX[0], &vOUT[0], pOut->m_vVERTEX.size());
	}

private:
	enum { MAXLEAVES = 80000 };

	static UINT Hash( UINT n)
	{
		n = (n ^ (n >> 15)) * 2246822519U;
		n = (n ^ (n >> 13)) * 3266489917U;
		return n ^ (n >> 16);
	}
};

class CTRefine
{
public:
	static void Run( const TREFINEJOB& vJOB, TGEOMESH *pOut)
	{
		CTRefine v(vJOB);
		v.Build(pOut);
	}

private:
	CTRefine( const TREFINEJOB& vJOB) : J(vJOB) {}

	struct TPOINT { FLOAT u, v, w; };	// of the original corners
	struct TEDGE { int m_vFACE[2]; int m_nCount; bool m_bSmooth; bool m_bBevel; };

	// The hard edges meeting at a corner: the other ends of the first two, and how many.
	struct TCHAIN { int m_vEND[2]; int m_nCount; bool m_bBevel; bool m_bKeep; };

	struct TKEY
	{
		UINT64 a;
		uint32_t b;
		bool operator==( const TKEY& k) const { return a == k.a && b == k.b; }
	};
	struct THASH { size_t operator()( const TKEY& k) const { return size_t((k.a * 11400714819323198485ull >> 32) ^ (k.b * 2654435761u)); } };

	struct TSHARED
	{
		D3DXVECTOR3 m_vNORMAL = D3DXVECTOR3( 0, 0, 0);
		D3DXVECTOR3 m_vFLAT = D3DXVECTOR3( 0, 0, 0);
		D3DXVECTOR3 m_vBUMP = D3DXVECTOR3( 0, 0, 0);
		FLOAT m_fHeight = 0.0f;
		FLOAT m_fCount = 0.0f;
		bool m_bFixed = false;
		bool m_bBevel = false;
	};

	const TREFINEJOB& J;
	std::vector<int> m_vWELD;
	std::vector<int> m_vLAYER;		// of a face: added to its corners
	std::vector<D3DXVECTOR3> m_vFACE;
	std::vector<D3DXVECTOR3> m_vCORNER;
	std::vector<int> m_vSET;
	std::unordered_map<UINT64, TEDGE> m_mapEDGE;
	std::unordered_map<int, bool> m_mapBORDER;
	std::unordered_map<int, TCHAIN> m_mapCHAIN;
	std::vector<D3DXVECTOR3> m_vPLACE;

	static UINT64 EdgeKey( int a, int b) { return a < b ? (UINT64(a) << 32) | UINT64(b) : (UINT64(b) << 32) | UINT64(a); }
	int Find( int n) { while( m_vSET[n] != n ) n = m_vSET[n] = m_vSET[m_vSET[n]]; return n; }
	void Join( int a, int b) { m_vSET[Find(a)] = Find(b); }

	void Build( TGEOMESH *pOut)
	{
		size_t nFaces = J.m_vINDEX.size() / 3;
		size_t nVerts = J.m_vVERTEX.size();
		if( !nFaces || !nVerts )
			return;

		// Corners at the same place are one.
		D3DXVECTOR3 vMIN = J.m_vVERTEX[0].m_vPOS;
		D3DXVECTOR3 vMAX = vMIN;
		for( size_t i=1; i<nVerts; i++)
		{
			VecMinimize( &vMIN, &vMIN, &J.m_vVERTEX[i].m_vPOS);
			VecMaximize( &vMAX, &vMAX, &J.m_vVERTEX[i].m_vPOS);
		}
		D3DXVECTOR3 vSIZE = vMAX - vMIN;
		FLOAT fCell = TMax( D3DXVec3Length(&vSIZE) * 2.0e-5f, 1.0e-6f);

		std::unordered_map<TKEY, int, THASH> mapPOS;
		m_vWELD.resize(nVerts);
		for( size_t i=0; i<nVerts; i++)
		{
			D3DXVECTOR3 p = (J.m_vVERTEX[i].m_vPOS - vMIN) / fCell;
			TKEY k = { (UINT64(uint32_t(p.x + 0.5f)) << 32) | uint32_t(p.y + 0.5f), uint32_t(p.z + 0.5f) };
			m_vWELD[i] = mapPOS.insert(std::make_pair( k, int(mapPOS.size()))).first->second;
			if( m_vWELD[i] == int(m_vPLACE.size()) )
				m_vPLACE.push_back(J.m_vVERTEX[i].m_vPOS);
		}

		bool bSkin = !J.m_vSKIN.empty();
		m_vLAYER.assign( nFaces, 0);
		if(bSkin)
			FindBacks(nFaces);

		// Faces and edges.
		double fArea = 0.0;
		m_vFACE.resize(nFaces);
		m_vSET.resize(nFaces * 3);
		for( size_t f=0; f<nFaces; f++)
		{
			const D3DXVECTOR3& a = P( f, 0);
			D3DXVECTOR3 e1 = P( f, 1) - a;
			D3DXVECTOR3 e2 = P( f, 2) - a;
			D3DXVec3Cross( &m_vFACE[f], &e1, &e2);
			fArea += D3DXVec3Length(&m_vFACE[f]) * 0.5;

			for( int c=0; c<3; c++)
			{
				m_vSET[f * 3 + c] = int(f * 3 + c);
				int n0 = W( f, c);
				int n1 = W( f, (c + 1) % 3);
				if( n0 == n1 )
					continue;

				TEDGE vNEW = { { -1, -1 }, 0, false, false };
				TEDGE& e = m_mapEDGE.insert(std::make_pair( EdgeKey( n0, n1), vNEW)).first->second;
				if( e.m_nCount < 2 )
					e.m_vFACE[e.m_nCount] = int(f);
				e.m_nCount++;
			}
		}

		for( auto& it : m_mapEDGE)
		{
			TEDGE& e = it.second;
			int a = int(it.first >> 32);
			int b = int(it.first & 0xFFFFFFFF);

			if( e.m_nCount == 1 )
			{
				m_mapBORDER[a] = m_mapBORDER[b] = true;
				AddChain( a, b, false, true);
			}
			if( e.m_nCount != 2 )
				continue;

			// Six or more sides mean a round thing, a right angle an edge.
			D3DXVECTOR3 n0;
			D3DXVECTOR3 n1;
			D3DXVec3Normalize( &n0, &m_vFACE[e.m_vFACE[0]]);
			D3DXVec3Normalize( &n1, &m_vFACE[e.m_vFACE[1]]);
			if( bSkin ? !IsRound( e.m_vFACE[0], e.m_vFACE[1], a, b) : D3DXVec3Dot( &n0, &n1) < (J.m_bCrown ? -0.5f : 0.46f) )
			{
				// Only an edge that stands out is worn off, not the bottom of a groove.
				D3DXVECTOR3 vOPPOSITE = m_vPLACE[a];
				for( int c=0; c<3; c++)
					if( W( e.m_vFACE[1], c) != a && W( e.m_vFACE[1], c) != b )
						vOPPOSITE = P( e.m_vFACE[1], c);
				vOPPOSITE -= m_vPLACE[a];
				D3DXVec3Normalize( &vOPPOSITE, &vOPPOSITE);

				e.m_bBevel = !bSkin && D3DXVec3Dot( &vOPPOSITE, &n0) < -0.05f && D3DXVec3Dot( &n0, &n1) > -0.95f;
				AddChain( a, b, e.m_bBevel, !e.m_bBevel);
				continue;
			}

			e.m_bSmooth = true;
			for( int c0=0; c0<3; c0++)
				for( int c1=0; c1<3; c1++)
				{
					int w = W( e.m_vFACE[0], c0);
					if( (w == a || w == b) && w == W( e.m_vFACE[1], c1) )
						Join( e.m_vFACE[0] * 3 + c0, e.m_vFACE[1] * 3 + c1);
				}
		}

		// The normal of a corner, over the faces around it that belong together.
		std::vector<D3DXVECTOR3> vSUM( nFaces * 3, D3DXVECTOR3( 0, 0, 0));
		for( size_t f=0; f<nFaces; f++)
			for( int c=0; c<3; c++)
			{
				D3DXVECTOR3 e1 = P( f, (c + 1) % 3) - P( f, c);
				D3DXVECTOR3 e2 = P( f, (c + 2) % 3) - P( f, c);
				D3DXVECTOR3 n;
				D3DXVec3Normalize( &e1, &e1);
				D3DXVec3Normalize( &e2, &e2);
				D3DXVec3Normalize( &n, bSkin ? &V( f, c).m_vNORMAL : &m_vFACE[f]);
				vSUM[Find(int(f * 3 + c))] += n * acosf(TMax( -1.0f, TMin( 1.0f, D3DXVec3Dot( &e1, &e2))));
			}
		m_vCORNER.resize(nFaces * 3);
		for( size_t i=0; i<m_vCORNER.size(); i++)
			D3DXVec3Normalize( &m_vCORNER[i], &vSUM[Find(int(i))]);

		// How fine, in units of the mesh.
		FLOAT fWorldArea = FLOAT(fArea) * J.m_fScale * J.m_fScale;
		FLOAT fEdge = TMax( 0.055f, sqrtf( fWorldArea / (0.26f * J.m_nMaxTriangles)));
		if(bSkin)
		{
			// The parts of a body have to split their common seams alike, so the length is
			// fixed. Giants take steps of two, or they would get millions of triangles.
			fEdge = J.m_fEdge;
			while( fWorldArea / (0.26f * fEdge * fEdge) > 90000.0f )
				fEdge *= 2.0f;
		}
		m_fTarget = fEdge / J.m_fScale;

		// The level of the texture with one texel for each point, and a blurred one: only
		// what stands out from its surroundings moves the surface.
		double fUV = 0.0;
		for( size_t f=0; f<nFaces; f++)
		{
			const FLOAT *a = V( f, 0).m_vUV;
			const FLOAT *b = V( f, 1).m_vUV;
			const FLOAT *c = V( f, 2).m_vUV;
			fUV += fabs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) * 0.5;
		}

		THEIGHTMAP vFINE;
		THEIGHTMAP vCOARSE;
		FLOAT fDepth = 0.0f;
		if( J.m_pHEIGHT && J.m_pHEIGHT->m_nWidth && fUV > 1.0e-6 && fArea > 0.0 )
		{
			vFINE = *J.m_pHEIGHT;
			double fTexel = sqrt( fArea / (fUV * vFINE.m_nWidth * vFINE.m_nHeight));
			while( fTexel < m_fTarget * 0.7 && vFINE.m_nWidth > 2 && vFINE.m_nHeight > 2 )
			{
				vFINE = vFINE.Half();
				fTexel *= 2.0;
			}
			vCOARSE = vFINE;
			for( int i=0; i<3 && vCOARSE.m_nWidth > 2 && vCOARSE.m_nHeight > 2; i++)
				vCOARSE = vCOARSE.Half();
			fDepth = J.m_fDepth * TMin( fEdge * 1.5f, 0.16f) / J.m_fScale;
		}

		// Split and curve each face.
		std::vector<TGEOVERTEX> vOUT;
		std::vector<TGEOSKIN> vSKIN;
		std::vector<int> vSHARE;
		std::vector<TSHARED> vSHARED;
		std::unordered_map<TKEY, int, THASH> mapSHARED;

		for( size_t f=0; f<nFaces; f++)
		{
			if( D3DXVec3Length(&m_vFACE[f]) <= 0.0f )
				continue;
			SetPatch(f);
			m_vPOINT.clear();
			m_mapPOINT.clear();
			m_vTRI.clear();

			int a = AddPoint( 1 << 12, 0, 0);
			int b = AddPoint( 0, 1 << 12, 0);
			int c = AddPoint( 0, 0, 1 << 12);
			Split( f, a, b, c, 0);

			uint32_t nBase = uint32_t(vOUT.size());
			for( size_t i=0; i<m_vPOINT.size(); i++)
			{
				const IPT& q = m_vPOINT[i];
				FLOAT w[3] = { q.i / 4096.0f, q.j / 4096.0f, q.k / 4096.0f };
				TGEOVERTEX v;
				D3DXVECTOR3 vGEO( 0, 0, 0);

				v.m_vPOS = Curve( w[0], w[1], w[2]);
				v.m_vNORMAL = D3DXVECTOR3( 0, 0, 0);
				for( int n=0; n<4; n++)
					v.m_vUV[n] = 0.0f;
				for( int n=0; n<3; n++)
				{
					const TGEOVERTEX& s = V( f, n);
					v.m_vNORMAL += s.m_vNORMAL * w[n];
					vGEO += m_vCORNER[f * 3 + n] * w[n];
					for( int m=0; m<4; m++)
						v.m_vUV[m] += s.m_vUV[m] * w[n];
				}
				D3DXVec3Normalize( &vGEO, &vGEO);

				TKEY k;
				bool bFixed = false;
				bool bBevel = false;
				GetShared( f, q, uint32_t(vOUT.size()), &k, &bFixed, &bBevel);
				int nShare = mapSHARED.insert(std::make_pair( k, int(vSHARED.size()))).first->second;
				if( nShare == int(vSHARED.size()) )
					vSHARED.push_back(TSHARED());

				TSHARED& s = vSHARED[nShare];
				s.m_vNORMAL += vGEO;
				if( fDepth > 0.0f )
					s.m_fHeight += vFINE.Get( v.m_vUV[0], v.m_vUV[1]) - vCOARSE.Get( v.m_vUV[0], v.m_vUV[1]);
				s.m_fCount += 1.0f;
				if(bFixed)
					s.m_bFixed = true;
				if(bBevel)
					s.m_bBevel = true;

				vOUT.push_back(v);
				if(bSkin)
					vSKIN.push_back(Blend( f, w));
				vSHARE.push_back(nShare);
			}
			for( size_t i=0; i<m_vTRI.size(); i++)
				pOut->m_vINDEX.push_back(nBase + m_vTRI[i]);
		}

		// Edges that are sharp in the model are worn off a little, as far as the mesh is fine
		// enough to show it.
		FLOAT fWorn = TMin( J.m_fRound, 1.0f) * TMax( 0.0f, TMin( 1.0f, 1.0f - (fEdge - 0.06f) / 0.20f));
		FLOAT fBevel = TMin( fEdge * 0.3f, 0.02f) / J.m_fScale * fWorn;

		FLOAT fLump = CTCrown::GetLump(fWorldArea);

		// Move the points, and turn the normals of the model by what that changed.
		for( size_t i=0; i<pOut->m_vINDEX.size(); i+=3)
			AddNormal( vOUT, vSHARE, vSHARED, &pOut->m_vINDEX[i], &TSHARED::m_vFLAT);

		for( size_t i=0; i<vOUT.size(); i++)
		{
			const TSHARED& s = vSHARED[vSHARE[i]];
			FLOAT fLength = D3DXVec3Length(&s.m_vNORMAL);
			if( s.m_bFixed || fLength < s.m_fCount * 0.3f )
				continue;

			FLOAT fHeight = TMax( -0.35f, TMin( 0.35f, s.m_fHeight / s.m_fCount * 1.6f)) / 0.35f;

			// More out than in: many models have another one close under their surface.
			fHeight *= fHeight < 0.0f ? 0.10f : 0.55f;
			FLOAT fMove = fHeight * fDepth * (s.m_bBevel ? 0.5f : 1.0f) - (s.m_bBevel ? fBevel : 0.0f);
			if(J.m_bCrown)
				fMove += CTCrown::Lump( vOUT[i].m_vPOS * J.m_fScale, fLump) / J.m_fScale;
			vOUT[i].m_vPOS += s.m_vNORMAL * (fMove / fLength);
		}

		for( size_t i=0; i<pOut->m_vINDEX.size(); i+=3)
			AddNormal( vOUT, vSHARE, vSHARED, &pOut->m_vINDEX[i], &TSHARED::m_vBUMP);

		for( size_t i=0; i<vOUT.size(); i++)
		{
			const TSHARED& s = vSHARED[vSHARE[i]];
			D3DXVECTOR3 vFLAT;
			D3DXVECTOR3 vBUMP;
			D3DXVec3Normalize( &vFLAT, &s.m_vFLAT);
			D3DXVec3Normalize( &vBUMP, &s.m_vBUMP);
			D3DXVec3Normalize( &vOUT[i].m_vNORMAL, &vOUT[i].m_vNORMAL);
			vOUT[i].m_vNORMAL += (vBUMP - vFLAT) * (bSkin ? 1.2f : 0.85f);
			if( s.m_bBevel && !s.m_bFixed )
			{
				D3DXVECTOR3 vROUND;
				D3DXVec3Normalize( &vROUND, &s.m_vNORMAL);
				vOUT[i].m_vNORMAL += (vROUND - vOUT[i].m_vNORMAL) * (0.7f * fWorn);
			}
			D3DXVec3Normalize( &vOUT[i].m_vNORMAL, &vOUT[i].m_vNORMAL);
		}

		if(bSkin)
		{
			pOut->m_vVERTEX.resize(vOUT.size() * sizeof(TSKINVERTEX));
			for( size_t i=0; i<vOUT.size(); i++)
			{
				TSKINVERTEX& v = ((TSKINVERTEX *) &pOut->m_vVERTEX[0])[i];
				v.m_vPOS = vOUT[i].m_vPOS;
				v.m_vSKIN = vSKIN[i];
				v.m_vNORMAL = vOUT[i].m_vNORMAL;
				v.m_vUV[0] = vOUT[i].m_vUV[0];
				v.m_vUV[1] = vOUT[i].m_vUV[1];
			}
			return;
		}

		pOut->m_vVERTEX.resize(vOUT.size() * sizeof(TGEOVERTEX));
		if(!vOUT.empty())
			memcpy( &pOut->m_vVERTEX[0], &vOUT[0], pOut->m_vVERTEX.size());
	}

	// Cloaks and skirts have a second set of faces for their back, on the same corners. They
	// become a surface of their own, or no edge would have the two faces a curve needs.
	void FindBacks( size_t nFaces)
	{
		int nPlaces = int(m_vPLACE.size());
		std::map< std::vector<int>, bool> mapFACE;

		for( size_t f=0; f<nFaces; f++)
		{
			// Turned so that the smallest corner is first: the winding stays.
			int v[3] = { W( f, 0), W( f, 1), W( f, 2) };
			int nFirst = v[0] < v[1] ? (v[0] < v[2] ? 0 : 2) : (v[1] < v[2] ? 1 : 2);
			std::vector<int> vFACE = { v[nFirst], v[(nFirst + 1) % 3], v[(nFirst + 2) % 3] };
			std::vector<int> vBACK = { vFACE[0], vFACE[2], vFACE[1] };

			if(mapFACE.count(vBACK))
				m_vLAYER[f] = nPlaces;
			else
				mapFACE[vFACE] = true;
		}
		for( int i=0; i<nPlaces; i++)
			m_vPLACE.push_back(D3DXVECTOR3(m_vPLACE[i]));
	}

	// Whether the model lights two faces as one round surface: its normals say so better than
	// the angle, an arm often has four sides only.
	bool IsRound( int f0, int f1, int a, int b)
	{
		for( int c0=0; c0<3; c0++)
			for( int c1=0; c1<3; c1++)
			{
				int w = W( f0, c0);
				if( (w == a || w == b) && w == W( f1, c1) )
				{
					D3DXVECTOR3 n0;
					D3DXVECTOR3 n1;
					D3DXVec3Normalize( &n0, &V( f0, c0).m_vNORMAL);
					D3DXVec3Normalize( &n1, &V( f1, c1).m_vNORMAL);
					if( D3DXVec3Dot( &n0, &n1) < 0.8f )
						return false;
				}
			}
		return true;
	}

	// The bones of a point: those of the corners, by how near they are, and of these the four
	// that count most. A point on an edge only gets those of its two ends, so that it moves the
	// same on both sides.
	TGEOSKIN Blend( size_t f, const FLOAT *pCorner)
	{
		std::pair<FLOAT, int> v[12];
		int nCount = 0;

		for( int c=0; c<3; c++)
		{
			if( pCorner[c] <= 0.0f )
				continue;

			const TGEOSKIN& s = J.m_vSKIN[J.m_vINDEX[f * 3 + c]];
			FLOAT vWEIGHT[4] = { s.m_vWEIGHT[0], s.m_vWEIGHT[1], s.m_vWEIGHT[2], 1.0f - s.m_vWEIGHT[0] - s.m_vWEIGHT[1] - s.m_vWEIGHT[2] };
			for( int i=0; i<4; i++)
			{
				if( vWEIGHT[i] < 0.0005f )
					continue;

				int n = 0;
				while( n < nCount && v[n].second != s.m_vBONE[i] )
					n++;
				if( n == nCount )
					v[nCount++] = std::make_pair( 0.0f, int(s.m_vBONE[i]));
				v[n].first += vWEIGHT[i] * pCorner[c];
			}
		}
		std::sort( v, v + nCount, []( const std::pair<FLOAT, int>& a, const std::pair<FLOAT, int>& b)
		{
			return fabsf(a.first - b.first) > 0.00001f ? a.first > b.first : a.second < b.second;
		});

		FLOAT fSum = 0.0f;
		for( int i=0; i<nCount && i<4; i++)
			fSum += v[i].first;

		TGEOSKIN vOUT = { { 0.0f, 0.0f, 0.0f }, { 0, 0, 0, 0 } };
		for( int i=0; i<nCount && i<4; i++)
		{
			vOUT.m_vBONE[i] = BYTE(v[i].second);
			if( i < 3 )
				vOUT.m_vWEIGHT[i] = v[i].first / fSum;
		}

		// With fewer bones rounding leaves a tiny rest for the fourth: a bone that is used.
		for( int i=nCount; i<4; i++)
			vOUT.m_vBONE[i] = vOUT.m_vBONE[0];
		return vOUT;
	}

	static void AddNormal( const std::vector<TGEOVERTEX>& vOUT, const std::vector<int>& vSHARE, std::vector<TSHARED>& vSHARED, const uint32_t *pTRI, D3DXVECTOR3 TSHARED::*pNORMAL)
	{
		D3DXVECTOR3 e1 = vOUT[pTRI[1]].m_vPOS - vOUT[pTRI[0]].m_vPOS;
		D3DXVECTOR3 e2 = vOUT[pTRI[2]].m_vPOS - vOUT[pTRI[0]].m_vPOS;
		D3DXVECTOR3 n;
		D3DXVec3Cross( &n, &e1, &e2);
		for( int i=0; i<3; i++)
			vSHARED[vSHARE[pTRI[i]]].*pNORMAL += n;
	}

	const TGEOVERTEX& V( size_t f, int c) { return J.m_vVERTEX[J.m_vINDEX[f * 3 + c]]; }
	const D3DXVECTOR3& P( size_t f, int c) { return V( f, c).m_vPOS; }
	int W( size_t f, int c) { return m_vWELD[J.m_vINDEX[f * 3 + c]] + m_vLAYER[f]; }

	void AddChain( int a, int b, bool bBevel, bool bKeep)
	{
		for( int i=0; i<2; i++)
		{
			TCHAIN vNEW = { { -1, -1 }, 0, false, false };
			TCHAIN& c = m_mapCHAIN.insert(std::make_pair( i ? b : a, vNEW)).first->second;
			if( c.m_nCount < 2 )
				c.m_vEND[c.m_nCount] = i ? a : b;
			c.m_nCount++;
			c.m_bBevel = c.m_bBevel || bBevel;
			c.m_bKeep = c.m_bKeep || bKeep;
		}
	}

	// The control point of a hard edge next to corner a: on the curve through the corners before
	// and after it when they follow a round line, such as the rim of a log. The same from both
	// faces, and from another mesh that ends at the same corners.
	D3DXVECTOR3 HardPoint( int a, int b)
	{
		const D3DXVECTOR3& pA = m_vPLACE[a];
		D3DXVECTOR3 e = m_vPLACE[b] - pA;
		D3DXVECTOR3 vFLAT = pA + e / 3.0f;
		std::unordered_map<int, TCHAIN>::iterator it = m_mapCHAIN.find(a);

		if( it == m_mapCHAIN.end() || it->second.m_nCount != 2 )
			return vFLAT;

		int nBefore = it->second.m_vEND[0] == b ? it->second.m_vEND[1] : it->second.m_vEND[0];
		D3DXVECTOR3 g = pA - m_vPLACE[nBefore];
		FLOAT fE = D3DXVec3Length(&e);
		FLOAT fG = D3DXVec3Length(&g);
		if( fE <= 0.0f || fG <= 0.0f || fG > fE * 2.5f || fE > fG * 2.5f || D3DXVec3Dot( &e, &g) < fE * fG * 0.46f )
			return vFLAT;

		D3DXVECTOR3 t = e / fE + g / fG;
		D3DXVec3Normalize( &t, &t);
		return vFLAT + (pA + t * (fE * 0.35f) - vFLAT) * TMin( J.m_fRound, 1.0f);
	}

	// The turn of a chain of hard edges at corner a of edge a-b, as a cosine; 1 is straight, and
	// also stands for none.
	FLOAT Turn( int a, int b)
	{
		std::unordered_map<int, TCHAIN>::iterator it = m_mapCHAIN.find(a);
		if( it == m_mapCHAIN.end() || it->second.m_nCount != 2 )
			return 1.0f;

		D3DXVECTOR3 e = m_vPLACE[b] - m_vPLACE[a];
		D3DXVECTOR3 g = m_vPLACE[a] - m_vPLACE[it->second.m_vEND[0] == b ? it->second.m_vEND[1] : it->second.m_vEND[0]];
		FLOAT fE = D3DXVec3Length(&e);
		FLOAT fG = D3DXVec3Length(&g);
		return fE > 0.0f && fG > 0.0f && fE < fG * 1.7f && fG < fE * 1.7f ? D3DXVec3Dot( &e, &g) / (fE * fG) : 1.0f;
	}

	// An open edge may lie against a mesh that is divided differently, and a curve would tear
	// a gap there: only where it clearly is a part of a circle that goes all the way round, such
	// as the end of a log. The seams between the cloths of a tent are pieces of one.
	bool IsArc( int a, int b)
	{
		FLOAT f0 = Turn( a, b);
		FLOAT f1 = Turn( b, a);
		if( f0 >= 0.97f || f1 >= 0.97f || f0 <= 0.46f || f1 <= 0.46f || fabsf(f0 - f1) >= 0.15f )
			return false;

		int nFrom = a;
		int nAt = b;
		for( int i=0; i<64 && nAt != a; i++)
		{
			const TCHAIN& c = m_mapCHAIN[nAt];
			if( c.m_nCount != 2 )
				return false;
			int nNext = c.m_vEND[0] == nFrom ? c.m_vEND[1] : c.m_vEND[0];
			FLOAT fTurn = Turn( nAt, nNext);
			if( fTurn <= 0.46f || fTurn >= 0.9999f )
				return false;
			nFrom = nAt;
			nAt = nNext;
		}
		return nAt == a;
	}

	// A curved triangle: 10 control points (Vlachos, Curved PN Triangles).
	void SetPatch( size_t f)
	{
		D3DXVECTOR3 vEDGE( 0, 0, 0);

		for( int c=0; c<3; c++)
		{
			int d = (c + 1) % 3;
			const D3DXVECTOR3& p0 = P( f, c);
			const D3DXVECTOR3& p1 = P( f, d);
			D3DXVECTOR3 e = p1 - p0;
			std::unordered_map<UINT64, TEDGE>::iterator it = m_mapEDGE.find(EdgeKey( W( f, c), W( f, d)));

			m_vC[c] = p0;
			m_vE[c][0] = p0 + e / 3.0f;
			m_vE[c][1] = p1 - e / 3.0f;
			if( it != m_mapEDGE.end() && it->second.m_bSmooth )
			{
				const D3DXVECTOR3& n0 = m_vCORNER[f * 3 + c];
				const D3DXVECTOR3& n1 = m_vCORNER[f * 3 + d];
				m_vE[c][0] -= n0 * (D3DXVec3Dot( &e, &n0) / 3.0f * J.m_fRound);
				m_vE[c][1] += n1 * (D3DXVec3Dot( &e, &n1) / 3.0f * J.m_fRound);
			}
			else if( it != m_mapEDGE.end() && (it->second.m_nCount == 2 || (it->second.m_nCount == 1 && IsArc( W( f, c), W( f, d)))) )
			{
				m_vE[c][0] = HardPoint( W( f, c), W( f, d));
				m_vE[c][1] = HardPoint( W( f, d), W( f, c));
			}

			// Bodies: 3 cm, or armor would come through what is worn over it.
			FLOAT fMost = J.m_vSKIN.empty() ? 0.08f : 0.03f;

			// At most 8 cm out, and less where it would be far more: the cloths of a tent lie over
			// each other, and the curve would lift one off the next or push it through.
			for( int n=0; n<2; n++)
			{
				D3DXVECTOR3 vFLAT = n ? p1 - e / 3.0f : p0 + e / 3.0f;
				D3DXVECTOR3 vOUT = m_vE[c][n] - vFLAT;
				FLOAT fOut = D3DXVec3Length(&vOUT) * J.m_fScale * 0.75f;
				if(J.m_bCrown)
					fMost = D3DXVec3Length(&e) * J.m_fScale * 0.22f;
				if( fOut > fMost )
				{
					// Clamp rigid curves at the limit. Squaring the ratio flattens
					// the longest edges again. Keep the extra clearance for clothing.
					FLOAT fLimit = fMost / fOut;
					m_vE[c][n] = vFLAT + vOUT * (J.m_vSKIN.empty() ? fLimit : fLimit * fLimit);
				}
			}
			vEDGE += m_vE[c][0] + m_vE[c][1];
		}
		vEDGE /= 6.0f;
		m_vMID = vEDGE + (vEDGE - (m_vC[0] + m_vC[1] + m_vC[2]) / 3.0f) * 0.5f;
	}

	D3DXVECTOR3 Curve( FLOAT u, FLOAT v, FLOAT w)
	{
		return m_vC[0] * (u * u * u) + m_vC[1] * (v * v * v) + m_vC[2] * (w * w * w) +
			m_vE[0][0] * (3 * u * u * v) + m_vE[0][1] * (3 * u * v * v) +
			m_vE[1][0] * (3 * v * v * w) + m_vE[1][1] * (3 * v * w * w) +
			m_vE[2][0] * (3 * w * w * u) + m_vE[2][1] * (3 * w * u * u) + m_vMID * (6 * u * v * w);
	}

	struct IPT { int i, j, k; };

	int AddPoint( int i, int j, int k)
	{
		IPT p = { i, j, k };
		std::pair<std::unordered_map<int, int>::iterator, bool> r = m_mapPOINT.insert(std::make_pair( i * 8192 + j, int(m_vPOINT.size())));
		if(r.second)
			m_vPOINT.push_back(p);
		return r.first->second;
	}

	// The length of a line of the flat triangle, the same from both of its sides.
	FLOAT Length( size_t f, int a, int b)
	{
		IPT p = m_vPOINT[a];
		IPT q = m_vPOINT[b];
		D3DXVECTOR3 v = P( f, 0) * ((q.i - p.i) / 4096.0f) + P( f, 1) * ((q.j - p.j) / 4096.0f) + P( f, 2) * ((q.k - p.k) / 4096.0f);
		return D3DXVec3Length(&v);
	}

	int Middle( int a, int b)
	{
		IPT p = m_vPOINT[a];
		IPT q = m_vPOINT[b];
		return AddPoint( (p.i + q.i) / 2, (p.j + q.j) / 2, (p.k + q.k) / 2);
	}

	void Split( size_t f, int a, int b, int c, int nDepth)
	{
		FLOAT fAB = Length( f, a, b);
		FLOAT fBC = Length( f, b, c);
		FLOAT fCA = Length( f, c, a);
		FLOAT fMax = m_fTarget * 1.4f;
		bool bAB = fAB > fMax;
		bool bBC = fBC > fMax;
		bool bCA = fCA > fMax;
		int nCount = (bAB ? 1 : 0) + (bBC ? 1 : 0) + (bCA ? 1 : 0);

		if( !nCount || nDepth >= 24 || !CanSplit( a, b, bAB) || !CanSplit( b, c, bBC) || !CanSplit( c, a, bCA) )
		{
			m_vTRI.push_back(a);
			m_vTRI.push_back(b);
			m_vTRI.push_back(c);
			return;
		}

		if( nCount == 3 && TMax( fAB, TMax( fBC, fCA)) < 2.2f * TMin( fAB, TMin( fBC, fCA)) )
		{
			int ab = Middle( a, b);
			int bc = Middle( b, c);
			int ca = Middle( c, a);
			Split( f, a, ab, ca, nDepth + 1);
			Split( f, ab, b, bc, nDepth + 1);
			Split( f, ca, bc, c, nDepth + 1);
			Split( f, ab, bc, ca, nDepth + 1);
		}
		else if( fAB >= fBC && fAB >= fCA )
		{
			int m = Middle( a, b);
			Split( f, a, m, c, nDepth + 1);
			Split( f, m, b, c, nDepth + 1);
		}
		else if( fBC >= fCA )
		{
			int m = Middle( b, c);
			Split( f, a, b, m, nDepth + 1);
			Split( f, a, m, c, nDepth + 1);
		}
		else
		{
			int m = Middle( c, a);
			Split( f, a, b, m, nDepth + 1);
			Split( f, m, b, c, nDepth + 1);
		}
	}

	bool CanSplit( int a, int b, bool bSplit)
	{
		const IPT& p = m_vPOINT[a];
		const IPT& q = m_vPOINT[b];
		return !bSplit || !(((p.i + q.i) | (p.j + q.j) | (p.k + q.k)) & 1);
	}

	// What a point is shared by: a corner of the model, an edge and the place on it, or nothing.
	void GetShared( size_t f, const IPT& q, uint32_t nSelf, TKEY *pKey, bool *pFixed, bool *pBevel)
	{
		int v[3] = { q.i, q.j, q.k };

		for( int c=0; c<3; c++)
			if( v[c] == 4096 )
			{
				pKey->a = UINT64(W( f, c));
				pKey->b = 0xFFFFFFFF;
				*pFixed = m_mapBORDER.count(W( f, c)) != 0;
				std::unordered_map<int, TCHAIN>::iterator it = m_mapCHAIN.find(W( f, c));
				*pBevel = it != m_mapCHAIN.end() && it->second.m_bBevel && !it->second.m_bKeep;
				return;
			}

		for( int c=0; c<3; c++)
			if( !v[c] )
			{
				int a = (c + 1) % 3;
				int b = (c + 2) % 3;
				int nA = W( f, a);
				int nB = W( f, b);
				pKey->a = EdgeKey( nA, nB);
				pKey->b = uint32_t(nA < nB ? v[a] : v[b]);
				std::unordered_map<UINT64, TEDGE>::iterator it = m_mapEDGE.find(pKey->a);
				*pFixed = it == m_mapEDGE.end() || it->second.m_nCount == 1;
				*pBevel = it != m_mapEDGE.end() && it->second.m_bBevel;
				return;
			}

		pKey->a = 0xFFFFFFFFFFFFFFFFull;
		pKey->b = nSelf;
	}

	D3DXVECTOR3 m_vC[3];
	D3DXVECTOR3 m_vE[3][2];
	D3DXVECTOR3 m_vMID;
	FLOAT m_fTarget = 1.0f;
	std::vector<IPT> m_vPOINT;
	std::unordered_map<int, int> m_mapPOINT;
	std::vector<int> m_vTRI;
};


// The vertex of the rock (post_rock_vs.sc).
struct TROCKVERTEX
{
	D3DXVECTOR3 m_vPOS;
	SHORT m_vNORMAL[4];		// w: how deep in a crack
	BYTE m_vGROUND[4];		// normal of the smooth ground
	BYTE m_vROCK[4];
	BYTE m_vSOIL[4];
};

class CTRock
{
public:
	enum { TILES = TROCK_TILES, STEPS = 6, SIDE = TILES * STEPS };

	static DWORD Hash( int x, int y, int z, int n)
	{
		DWORD h = DWORD(x) * 73856093u ^ DWORD(y) * 19349663u ^ DWORD(z) * 83492791u ^ DWORD(n) * 2654435761u;
		h ^= h >> 13;
		h *= 1274126177u;
		return h ^ (h >> 16);
	}
	static FLOAT Rand( int x, int y, int z, int n) { return FLOAT(Hash( x, y, z, n) & 0xFFFFFF) / 16777215.0f; }

	// Blocks of stone: each cell is a tilted plane, with a crack to the next one. 0-1.
	static FLOAT Blocks( const D3DXVECTOR3& p, int nSeed, FLOAT *pCrack)
	{
		int nX = int(floorf(p.x));
		int nY = int(floorf(p.y));
		int nZ = int(floorf(p.z));
		FLOAT fBest = 1.0e9f;
		FLOAT fNext = 1.0e9f;
		D3DXVECTOR3 vTO( 0, 0, 0);
		int vCELL[3] = { 0, 0, 0 };

		for( int z=nZ-1; z<=nZ+1; z++)
			for( int y=nY-1; y<=nY+1; y++)
				for( int x=nX-1; x<=nX+1; x++)
				{
					D3DXVECTOR3 d( p.x - x - Rand( x, y, z, nSeed), p.y - y - Rand( x, y, z, nSeed + 1), p.z - z - Rand( x, y, z, nSeed + 2));
					FLOAT fDist = D3DXVec3LengthSq(&d);
					if( fDist < fBest )
					{
						fNext = fBest;
						fBest = fDist;
						vTO = d;
						vCELL[0] = x;
						vCELL[1] = y;
						vCELL[2] = z;
					}
					else if( fDist < fNext )
						fNext = fDist;
				}

		D3DXVECTOR3 vTILT(
			Rand( vCELL[0], vCELL[1], vCELL[2], nSeed + 3) - 0.5f,
			Rand( vCELL[0], vCELL[1], vCELL[2], nSeed + 4) - 0.5f,
			Rand( vCELL[0], vCELL[1], vCELL[2], nSeed + 5) - 0.5f);
		FLOAT fHeight = 0.25f + 0.5f * Rand( vCELL[0], vCELL[1], vCELL[2], nSeed + 6) + D3DXVec3Dot( &vTILT, &vTO) * 0.9f;

		*pCrack = TMin( (sqrtf(fNext) - sqrtf(fBest)) / 0.16f, 1.0f);
		return TMax( 0.0f, TMin( 1.0f, fHeight));
	}

	static void Build( const TROCKCORNER *pCORNER, FLOAT fTile, FLOAT fStrength, TGEOMESH *pOut)
	{
		const int nRow = SIDE + 3;
		std::vector<TPOINT> v(nRow * nRow);

		// One point more on each side, for the normals.
		for( int j=0; j<nRow; j++)
			for( int i=0; i<nRow; i++)
				GetPoint( pCORNER, fTile, fStrength, i - 1, j - 1, &v[j * nRow + i]);

		std::vector<TROCKVERTEX> vOUT((SIDE + 1) * (SIDE + 1));
		for( int j=0; j<=SIDE; j++)
			for( int i=0; i<=SIDE; i++)
			{
				const TPOINT& p = v[(j + 1) * nRow + i + 1];
				D3DXVECTOR3 vX = v[(j + 1) * nRow + i + 2].m_vPOS - v[(j + 1) * nRow + i].m_vPOS;
				D3DXVECTOR3 vZ = v[(j + 2) * nRow + i + 1].m_vPOS - v[j * nRow + i + 1].m_vPOS;
				D3DXVECTOR3 n;
				D3DXVec3Cross( &n, &vZ, &vX);
				D3DXVec3Normalize( &n, &n);

				TROCKVERTEX& o = vOUT[j * (SIDE + 1) + i];
				o.m_vPOS = p.m_vPOS;
				o.m_vNORMAL[0] = SHORT(n.x * 32767.0f);
				o.m_vNORMAL[1] = SHORT(n.y * 32767.0f);
				o.m_vNORMAL[2] = SHORT(n.z * 32767.0f);
				o.m_vNORMAL[3] = SHORT(p.m_fCrack * 32767.0f);
				for( int c=0; c<3; c++)
				{
					o.m_vGROUND[c] = Byte((&p.m_vNORMAL.x)[c] * 0.5f + 0.5f);
					o.m_vROCK[c] = Byte(p.m_vROCK[c]);
					o.m_vSOIL[c] = Byte(p.m_vSOIL[c]);
				}
				o.m_vGROUND[3] = o.m_vROCK[3] = 255;
				o.m_vSOIL[3] = Byte(p.m_fOver / 0.22f);		// fades in over the ground
			}

		for( int j=0; j<SIDE; j++)
			for( int i=0; i<SIDE; i++)
			{
				int a = j * (SIDE + 1) + i;
				int vQUAD[4] = { a, a + 1, a + SIDE + 1, a + SIDE + 2 };
				bool bOver = false;
				for( int c=0; c<4; c++)
					if( v[(vQUAD[c] / (SIDE + 1) + 1) * nRow + vQUAD[c] % (SIDE + 1) + 1].m_fOver > 0.0f )
						bOver = true;
				if(!bOver)
					continue;

				// As the terrain, clockwise from above.
				int vTRI[6] = { vQUAD[0], vQUAD[2], vQUAD[1], vQUAD[1], vQUAD[2], vQUAD[3] };
				for( int c=0; c<6; c++)
					pOut->m_vINDEX.push_back(uint32_t(vTRI[c]));
			}

		if(pOut->m_vINDEX.empty())
			return;
		pOut->m_vVERTEX.resize(vOUT.size() * sizeof(TROCKVERTEX));
		memcpy( &pOut->m_vVERTEX[0], &vOUT[0], pOut->m_vVERTEX.size());
	}

private:
	struct TPOINT
	{
		D3DXVECTOR3 m_vPOS;
		D3DXVECTOR3 m_vNORMAL;
		FLOAT m_vROCK[3];
		FLOAT m_vSOIL[3];
		FLOAT m_fCrack;
		FLOAT m_fOver;
	};

	static BYTE Byte( FLOAT f) { return BYTE(TMax( 0.0f, TMin( 1.0f, f)) * 255.0f + 0.5f); }

	static void GetPoint( const TROCKCORNER *pCORNER, FLOAT fTile, FLOAT fStrength, int i, int j, TPOINT *pOut)
	{
		// The corners start one tile before the patch.
		int nX = (i + STEPS) / STEPS;
		int nZ = (j + STEPS) / STEPS;
		FLOAT fX = FLOAT((i + STEPS) % STEPS) / STEPS;
		FLOAT fZ = FLOAT((j + STEPS) % STEPS) / STEPS;
		const int nRow = TILES + 3;
		const TROCKCORNER *c[4] = { pCORNER + nZ * nRow + nX, pCORNER + nZ * nRow + nX + 1, pCORNER + (nZ + 1) * nRow + nX, pCORNER + (nZ + 1) * nRow + nX + 1 };
		FLOAT w[4] = { (1 - fX) * (1 - fZ), fX * (1 - fZ), (1 - fX) * fZ, fX * fZ };

		// The height on the same two triangles the terrain draws.
		FLOAT fHeight = fX + fZ < 1.0f ?
			c[0]->m_vPOS.y + (c[1]->m_vPOS.y - c[0]->m_vPOS.y) * fX + (c[2]->m_vPOS.y - c[0]->m_vPOS.y) * fZ :
			c[3]->m_vPOS.y + (c[2]->m_vPOS.y - c[3]->m_vPOS.y) * (1 - fX) + (c[1]->m_vPOS.y - c[3]->m_vPOS.y) * (1 - fZ);

		FLOAT fWeight = 0.0f;
		pOut->m_vNORMAL = D3DXVECTOR3( 0, 0, 0);
		for( int n=0; n<3; n++)
			pOut->m_vROCK[n] = pOut->m_vSOIL[n] = 0.0f;
		for( int k=0; k<4; k++)
		{
			fWeight += c[k]->m_fRock * w[k];
			pOut->m_vNORMAL += c[k]->m_vNORMAL * w[k];
			for( int n=0; n<3; n++)
			{
				pOut->m_vROCK[n] += c[k]->m_vROCK[n] * w[k];
				pOut->m_vSOIL[n] += c[k]->m_vSOIL[n] * w[k];
			}
		}
		D3DXVec3Normalize( &pOut->m_vNORMAL, &pOut->m_vNORMAL);
		D3DXVECTOR3 p( c[0]->m_vPOS.x + fX * fTile, fHeight, c[0]->m_vPOS.z + fZ * fTile);

		pOut->m_vPOS = p;
		pOut->m_fCrack = 0.0f;
		pOut->m_fOver = -1.0f;
		if( fWeight <= 0.0f )
		{
			pOut->m_vPOS -= pOut->m_vNORMAL * 0.4f;
			return;
		}

		// Big blocks lying in layers, broken into smaller ones.
		D3DXVECTOR3 q = p;
		q.x += sinf( p.z * 0.31f + p.y * 0.23f) * 0.9f;
		q.y += sinf( p.x * 0.19f + p.z * 0.11f) * 0.8f;
		q.z += sinf( p.x * 0.27f - p.y * 0.29f) * 0.9f;
		FLOAT fCrack0;
		FLOAT fCrack1;
		FLOAT fBig = Blocks( D3DXVECTOR3( q.x / 4.6f, q.y / 2.7f, q.z / 4.6f), 11, &fCrack0);
		FLOAT fSmall = Blocks( D3DXVECTOR3( q.x / 1.5f, q.y / 1.0f, q.z / 1.5f), 57, &fCrack1);
		FLOAT fShape = fBig * 0.72f * (0.65f + 0.35f * fCrack0) + fSmall * 0.28f * (0.5f + 0.5f * fCrack1);

		// Steep rock stands out further.
		FLOAT fSteep = TMax( 0.0f, TMin( 1.0f, (0.93f - pOut->m_vNORMAL.y) / 0.35f));
		FLOAT fDepth = (0.35f + 1.25f * fSteep) * fStrength;
		FLOAT fOver = fShape * fDepth - 0.10f - (1.0f - fWeight) * (0.35f + fDepth * 0.75f);

		pOut->m_fOver = fOver;
		pOut->m_fCrack = 1.0f - TMin( fCrack0, 0.4f + 0.6f * fCrack1);
		pOut->m_vPOS += pOut->m_vNORMAL * TMax( fOver, -0.5f);
	}
};
