#include "stdafx.h"
#include "TachyonCloak.h"

namespace
{
	const FLOAT STEP = 1.0f / 60.0f;		// the longest step in seconds
	const DWORD PAUSE = 250;				// ms without a picture after which it starts anew
	const FLOAT TELEPORT = 3.0f;			// so is a jump this far
	const FLOAT END_DISTANCE = 40.0f;		// from the camera, faded out over the last meters
	const FLOAT FADE = 5.0f;

	const FLOAT AIR_FULL = 9.0f;			// m/s at which it holds back half as much
	const FLOAT WIND = 7.0f;				// m/s for each 1 of LeafWind
	const FLOAT MAX_SPEED = 8.0f;			// of a point against the character

	const FLOAT BEND_COS = 0.643f;			// 50 degrees away from the animation at most
	const FLOAT BEND_SIN = 0.766f;
	const FLOAT FLOOR_GAP = 0.03f;
	const FLOAT CLOTH_GAP = 0.025f;
	const FLOAT PUSH_SPEED = 2.0f;			// m/s, three times in a step: legs push, they do not kick
	const FLOAT BOUNCE = 0.4f;				// how much of a push stays as speed

	const FLOAT SADDLE_WIDTH = 0.3f;		// to each side of the rider
	const FLOAT SADDLE_REACH = 0.15f;		// before the root of the cloak and behind its end
	const FLOAT SADDLE_GAP = 0.03f;
	const FLOAT SADDLE_TOP = 0.12f;			// what is not further below the root is a wing or a tail
	const FLOAT DRAPE_FALL = 0.85f;			// how steep it hangs where nothing holds it
	const FLOAT DRAPE_SIN = 0.35f;			// how steep the cloth climbs over the mount at most

	// Where a piece is checked against the body.
	const FLOAT vPLACE[] = { 0.4f, 0.7f, 1.0f };

	inline FLOAT Dot( const D3DXVECTOR3& a, const D3DXVECTOR3& b) { return D3DXVec3Dot( &a, &b); }
	inline FLOAT Length( const D3DXVECTOR3& a) { return sqrtf(Dot( a, a)); }
	inline FLOAT Limit( FLOAT f, FLOAT fMin, FLOAT fMax) { return f < fMin ? fMin : f > fMax ? fMax : f; }
	inline D3DXVECTOR3 GetPos( const D3DXMATRIX& m) { return D3DXVECTOR3( m._41, m._42, m._43); }

	// Without the place of the matrix.
	inline D3DXVECTOR3 Turn( const D3DXVECTOR3& v, const D3DXMATRIX& m)
	{
		return D3DXVECTOR3(
			v.x * m._11 + v.y * m._21 + v.z * m._31,
			v.x * m._12 + v.y * m._22 + v.z * m._32,
			v.x * m._13 + v.y * m._23 + v.z * m._33);
	}

	// FALSE leaves v as it is.
	inline BOOL Normalize( D3DXVECTOR3& v)
	{
		FLOAT f = Length(v);

		if( f < 1e-6f )
			return FALSE;
		v /= f;

		return TRUE;
	}

	// The matrix that turns vFROM to vTO the shortest way. Both have length 1.
	D3DXMATRIX GetTurn( const D3DXVECTOR3& vFROM, const D3DXVECTOR3& vTO)
	{
		D3DXVECTOR3 vAXIS;
		D3DXVec3Cross( &vAXIS, &vFROM, &vTO);

		D3DXQUATERNION q( vAXIS.x, vAXIS.y, vAXIS.z, 1.0f + Dot( vFROM, vTO));
		D3DXMATRIX vRESULT;

		if( q.w < 1e-4f )
			D3DXMatrixIdentity(&vRESULT);
		else
		{
			D3DXQuaternionNormalize( &q, &q);
			D3DXMatrixRotationQuaternion( &vRESULT, &q);
		}

		return vRESULT;
	}
}

// Finds the chain: bones with a single child each down to the end, that carry the cloak's cloth.
void CTCloak::Init( CTachyonMesh *pMESH, CTachyonAnimation *pANI)
{
	m_bValid = FALSE;
	m_nBone = m_nPoint = m_nCapsule = 0;
	m_pMESH = NULL;

	if( !pMESH->m_pBones || !pMESH->m_pDATA || !pMESH->m_pDATA->m_pVB || pMESH->m_pDATA->m_dwFVF != T3DFVF_WMESHVERTEX )
		return;
	m_pMESH = pMESH;

	int nCount = INT(min( pMESH->m_dwNodeCount, pANI->GetNodeCount()));
	if( nCount > MAX_PIVOT )
		return;

	int vPARENT[MAX_PIVOT];
	int vCHILD[MAX_PIVOT];
	int vCHILDREN[MAX_PIVOT] = {};
	FLOAT vWEIGHT[MAX_PIVOT + 1] = {};
	D3DXVECTOR3 vBIND[MAX_PIVOT];

	for( int i=0; i<nCount; i++)
	{
		D3DXMATRIX vINV;

		vPARENT[i] = -1;
		vCHILD[i] = -1;
		if(!D3DXMatrixInverse( &vINV, NULL, &pMESH->m_pBones[i]))
			return;
		vBIND[i] = GetPos(vINV);
	}

	for( DWORD i=0; i<pANI->GetNodeCount(); i++)
	{
		int nINDEX = pANI->m_pTREE[i].m_bINDEX;
		int nPARENT = INT(pANI->m_pTREE[i].m_bParentPOS) - 1;

		if( nINDEX >= nCount || nPARENT >= nCount || nPARENT < 0 )
			continue;
		vPARENT[nINDEX] = nPARENT;
		vCHILD[nPARENT] = nINDEX;
		vCHILDREN[nPARENT]++;
	}

	const WMESHVERTEX *pVERTEX = (const WMESHVERTEX *) pMESH->m_pDATA->m_pVB;
	DWORD dwVertex = pMESH->m_pDATA->m_dwCount;

	// The weight of a bone at a vertex; matrix 0 is the world, bone i is matrix i + 1.
	auto GetWeight = []( const WMESHVERTEX& v, int nSLOT) {
		return nSLOT < WEIGHT_COUNT ? v.m_fWeight[nSLOT] : 1.0f - v.m_fWeight[0] - v.m_fWeight[1] - v.m_fWeight[2]; };
	auto GetBoneWeight = [&]( const WMESHVERTEX& v, int nBONE) {
		FLOAT f = 0.0f;
		for( int i=0; i<=WEIGHT_COUNT; i++)
			if( INT((v.m_dwMatIndex >> (8 * i)) & 0xFF) == nBONE + 1 )
				f += GetWeight( v, i);
		return f; };

	for( DWORD i=0; i<dwVertex; i++)
		for( int j=0; j<=WEIGHT_COUNT; j++)
		{
			DWORD dwBONE = (pVERTEX[i].m_dwMatIndex >> (8 * j)) & 0xFF;
			if( dwBONE && INT(dwBONE) <= nCount )
				vWEIGHT[dwBONE - 1] += GetWeight( pVERTEX[i], j);
		}

	FLOAT fBest = 0.5f;
	for( int i=0; i<nCount; i++)
	{
		if( vPARENT[i] < 0 || vCHILDREN[vPARENT[i]] == 1 )
			continue;

		int vCHAIN[MAX_POINT];
		int nChain = 0;
		int nBONE = i;
		FLOAT fWeight = 0.0f;

		while( nBONE >= 0 && vCHILDREN[nBONE] < 2 && nChain < MAX_POINT )
		{
			vCHAIN[nChain++] = nBONE;
			fWeight += vWEIGHT[nBONE];
			nBONE = vCHILD[nBONE];
		}

		if( nBONE < 0 && nChain > 2 && fWeight > fBest && vBIND[vCHAIN[nChain - 1]].y < vBIND[i].y )
		{
			fBest = fWeight;
			m_nBone = nChain;
			memcpy( m_vBONE, vCHAIN, sizeof(vCHAIN));
		}
	}

	if(!m_nBone)
		return;
	m_nChest = vPARENT[m_vBONE[0]];

	// The points in the pose the mesh was made in. Without an end bone the tip is where the cloth
	// of the last bone ends.
	D3DXVECTOR3 vPOINT[MAX_POINT];
	int nLast = m_vBONE[m_nBone - 1];

	m_nPoint = m_nBone;
	for( int i=0; i<m_nBone; i++)
		vPOINT[i] = vBIND[m_vBONE[i]];

	if( vWEIGHT[nLast] > 0.5f && m_nPoint < MAX_POINT )
	{
		D3DXVECTOR3 vDIR = vPOINT[m_nBone - 1] - vPOINT[m_nBone - 2];
		FLOAT fLength = 0.05f;

		if(!Normalize(vDIR))
			vDIR = D3DXVECTOR3( 0.0f, -1.0f, 0.0f);
		for( DWORD i=0; i<dwVertex; i++)
			if( GetBoneWeight( pVERTEX[i], nLast) >= 0.5f )
				fLength = max( fLength, Dot( vDIR, D3DXVECTOR3( pVERTEX[i].m_fPosX, pVERTEX[i].m_fPosY, pVERTEX[i].m_fPosZ) - vPOINT[m_nBone - 1]));

		vPOINT[m_nPoint] = vPOINT[m_nBone - 1] + vDIR * fLength;
		D3DXVec3TransformCoord( &m_vTIP, &vPOINT[m_nPoint], &pMESH->m_pBones[nLast]);
		m_nPoint++;
	}

	// How far the cloth reaches to both sides of a point.
	for( int i=0; i<m_nPoint; i++)
	{
		m_vSIDE[i][0] = m_vSIDE[i][1] = 0.0f;

		for( DWORD j=0; j<dwVertex; j++)
		{
			const WMESHVERTEX& v = pVERTEX[j];

			if( (i < m_nBone ? GetBoneWeight( v, m_vBONE[i]) : 0.0f) < 0.3f && (!i || GetBoneWeight( v, m_vBONE[i - 1]) < 0.3f) )
				continue;
			m_vSIDE[i][0] = min( m_vSIDE[i][0], v.m_fPosX - vPOINT[i].x);
			m_vSIDE[i][1] = max( m_vSIDE[i][1], v.m_fPosX - vPOINT[i].x);
		}
	}

	InitBody( vBIND, vPARENT, nCount);

	// The body is thinner than guessed where the cloth lies inside of it as it was made.
	m_vBACK = D3DXVECTOR3( 0.0f, 0.0f, 1.0f);
	for( int i=0; i<m_nPoint; i++)
	{
		m_vACROSS[i] = D3DXVECTOR3( 1.0f, 0.0f, 0.0f);
		m_vOUT[i] = m_vBACK;
	}
	m_fScale = 1.0f;

	for( int i=0; i<m_nCapsule; i++)
	{
		TCAPSULE& vCAPSULE = m_vCAPSULE[i];
		FLOAT fFull = vCAPSULE.m_fRadius;

		for( int j=0; j<2; j++)
			vCAPSULE.m_vPOS[j] = vBIND[vCAPSULE.m_nBONE[j]];
		for( int j=0; j<8 && vCAPSULE.m_fRadius > fFull * 0.35f; j++)
		{
			FLOAT fPush = 0.0f;
			for( int k=1; k<m_nPoint; k++)
				fPush = max( fPush, GetPush( vPOINT[k], k, vCAPSULE));
			if( fPush < 0.002f )
				break;
			vCAPSULE.m_fRadius *= 0.9f;
		}
	}

#ifdef TCLOAK_DEBUG
	printf( "CLOAK bones %d points %d chest %d chain", m_nBone, m_nPoint, m_nChest);
	for( int i=0; i<m_nPoint; i++)
		printf( " %d(%.2f %.2f %.2f side %.2f %.2f)", i < m_nBone ? m_vBONE[i] : -1, vPOINT[i].x, vPOINT[i].y, vPOINT[i].z, m_vSIDE[i][0], m_vSIDE[i][1]);
	printf("\n");
	for( int i=0; i<m_nCapsule; i++)
		printf( "  capsule %d-%d r %.3f from %.2f %.2f %.2f to %.2f %.2f %.2f\n", m_vCAPSULE[i].m_nBONE[0], m_vCAPSULE[i].m_nBONE[1], m_vCAPSULE[i].m_fRadius,
			m_vCAPSULE[i].m_vPOS[0].x, m_vCAPSULE[i].m_vPOS[0].y, m_vCAPSULE[i].m_vPOS[0].z, m_vCAPSULE[i].m_vPOS[1].x, m_vCAPSULE[i].m_vPOS[1].y, m_vCAPSULE[i].m_vPOS[1].z);
#endif
}

// The legs: toe, foot, ankle, knee, hip, pelvis, root. Nothing else that reaches the ground is
// built like this. Without legs the cloak only swings.
void CTCloak::InitBody( const D3DXVECTOR3 *pBIND, const int *pPARENT, int nCount)
{
	enum { ANKLE = 2, KNEE, HIP, PELVIS, PATH };

	int vLEG[2][PATH];
	int nLeg = 0;
	FLOAT fLow = pBIND[0].y;
	FLOAT fHigh = pBIND[0].y;

	for( int i=1; i<nCount; i++)
	{
		fLow = min( fLow, pBIND[i].y);
		fHigh = max( fHigh, pBIND[i].y);
	}

	for( int i=0; i<nCount && nLeg<2; i++)
	{
		int vPATH[PATH];
		int nBONE = i;
		int nPath = 0;

		while( nBONE >= 0 && nPath < PATH )
		{
			vPATH[nPath++] = nBONE;
			nBONE = pPARENT[nBONE];
		}

		if( nPath < PATH || nBONE < 0 || pPARENT[nBONE] >= 0 ||
			pBIND[i].y > fLow + (fHigh - fLow) * 0.05f ||
			pBIND[vPATH[KNEE]].y >= pBIND[vPATH[HIP]].y ||
			pBIND[vPATH[ANKLE]].y >= pBIND[vPATH[KNEE]].y )
			continue;
		if( nLeg && (vLEG[0][HIP] == vPATH[HIP] || vLEG[0][PELVIS] != vPATH[PELVIS]) )
			continue;

		memcpy( vLEG[nLeg++], vPATH, sizeof(vPATH));
	}

	if( nLeg < 2 )
		return;

	FLOAT fHips = Length(pBIND[vLEG[0][HIP]] - pBIND[vLEG[1][HIP]]);
	auto Add = [&]( int nFROM, int nTO, FLOAT fRadius) {
		TCAPSULE& v = m_vCAPSULE[m_nCapsule++];
		v.m_nBONE[0] = nFROM;
		v.m_nBONE[1] = nTO;
		v.m_fRadius = fRadius * fHips; };

	for( int i=0; i<2; i++)
	{
		Add( vLEG[i][HIP], vLEG[i][KNEE], 0.45f);
		Add( vLEG[i][KNEE], vLEG[i][ANKLE], 0.34f);
	}
	Add( vLEG[0][HIP], vLEG[1][HIP], 0.55f);
	Add( vLEG[0][PELVIS], m_nChest, 0.62f);
}

FLOAT CTCloak::GetPush( const D3DXVECTOR3& vPOS, int nPOINT, const TCAPSULE& vCAPSULE)
{
	// The nearest places of two lines: across the cloak, and along the capsule.
	FLOAT fRadius = vCAPSULE.m_fRadius * m_fScale + CLOTH_GAP * m_fScale;
	D3DXVECTOR3 p = vPOS + m_vACROSS[nPOINT] * (m_vSIDE[nPOINT][0] * m_fScale);
	D3DXVECTOR3 u = m_vACROSS[nPOINT] * ((m_vSIDE[nPOINT][1] - m_vSIDE[nPOINT][0]) * m_fScale);
	D3DXVECTOR3 v = vCAPSULE.m_vPOS[1] - vCAPSULE.m_vPOS[0];
	D3DXVECTOR3 w = p - vCAPSULE.m_vPOS[0];

	FLOAT uu = Dot( u, u);
	FLOAT uv = Dot( u, v);
	FLOAT vv = Dot( v, v);
	FLOAT uw = Dot( u, w);
	FLOAT vw = Dot( v, w);
	FLOAT fDET = uu * vv - uv * uv;
	FLOAT s = fDET > 1e-9f ? Limit( (uv * vw - vv * uw) / fDET, 0.0f, 1.0f) : 0.5f;
	FLOAT t = vv > 1e-9f ? Limit( (vw + s * uv) / vv, 0.0f, 1.0f) : 0.0f;
	if( uu > 1e-9f )
		s = Limit( (t * uv - uw) / uu, 0.0f, 1.0f);

	D3DXVECTOR3 vAWAY = w + u * s - v * t;
	FLOAT fDIST = Dot( vAWAY, vAWAY);
	if( fDIST >= fRadius * fRadius )
		return 0.0f;

	FLOAT fBACK = Dot( vAWAY, m_vOUT[nPOINT]);

	return sqrtf(fBACK * fBACK - fDIST + fRadius * fRadius) - fBACK;
}

// Always to the outer face, which is backwards when the cloak hangs and up when it flies: cloth
// that came between the legs must not end up in front of them.
void CTCloak::Collide( const D3DXVECTOR3 *pPOSE, FLOAT fStep)
{
	FLOAT fMost = PUSH_SPEED * m_fScale * fStep;

	for( int i=1; i<m_nPoint; i++)
	{
		for( int j=0; j<m_nCapsule; j++)
			for( int k=0; k<3; k++)
			{
				FLOAT fPush = GetPush( m_vPOS[i - 1] + (m_vPOS[i] - m_vPOS[i - 1]) * vPLACE[k], i, m_vCAPSULE[j]);

				// Where the animation is as close, the body is thinner than guessed.
				fPush = (fPush - m_vNEAR[i][j][k]) / vPLACE[k];
				if( fPush > 0.0f )
					m_vPOS[i] += m_vOUT[i] * min( fPush, fMost);
			}

		if(m_bSaddle)
			for( int k=0; k<3; k++)
			{
				FLOAT fSink = GetSink(m_vPOS[i - 1] + (m_vPOS[i] - m_vPOS[i - 1]) * vPLACE[k]) / vPLACE[k];
				if( fSink > 0.0f )
					m_vPOS[i] += m_vUP * min( fSink, fMost);
			}

		if( m_vPOS[i].y < m_vFLOOR[i] )
			m_vPOS[i].y = m_vFLOOR[i];

		D3DXVECTOR3 vDIR = m_vPOS[i] - m_vPOS[i - 1];
		if(Normalize(vDIR))
			m_vPOS[i] = m_vPOS[i - 1] + vDIR * Length(pPOSE[i] - pPOSE[i - 1]);
	}
}

// Looks up the skin of the mount once: for each place behind the rider the triangle on top, as up
// to four bones with their share of the point. Nothing of the mount's meshes is kept.
void CTCloak::InitSaddle( CTachyonObject *pMOUNT, const D3DXMATRIX& vRIDER, const D3DXVECTOR3& vROOT)
{
	const int FINE = 4;		// places looked at in each direction for one that is kept
	const int nROW = SADDLE_ROW * FINE;
	const int nCOLUMN = SADDLE_COLUMN * FINE;

	D3DXMATRIX vINV;
	D3DXVECTOR3 vTOP;

	m_bSaddle = FALSE;
	memset( m_vSADDLE, 0, sizeof(m_vSADDLE));
	if( !pMOUNT->m_OBJ.m_pOBJ || !pMOUNT->m_pBone || !D3DXMatrixInverse( &vINV, NULL, &vRIDER) )
		return;
	D3DXVec3TransformCoord( &vTOP, &vROOT, &vINV);

	// The cloth as long as it can get, straight back. All of this is in the space of the rider.
	FLOAT fLength = 0.0f;
	for( int i=1; i<m_nPoint; i++)
		fLength += Length(m_vPOSE[i] - m_vPOSE[i - 1]);
	fLength /= m_fScale;
	fLength += 2.0f * SADDLE_REACH;

	FLOAT fROW = fLength / nROW;
	FLOAT fCOLUMN = 2.0f * SADDLE_WIDTH / nCOLUMN;
	FLOAT fZ = vTOP.z - SADDLE_REACH;
	FLOAT fX = -SADDLE_WIDTH;
	FLOAT vBEST[SADDLE_ROW][SADDLE_COLUMN];
	int nBones = pMOUNT->m_OBJ.m_pOBJ->m_bPivotCount;

	for( int i=0; i<SADDLE_ROW; i++)
		for( int j=0; j<SADDLE_COLUMN; j++)
			vBEST[i][j] = -FLT_MAX;

	auto GetWeight = []( const WMESHVERTEX& v, int nSLOT) {
		return nSLOT < WEIGHT_COUNT ? v.m_fWeight[nSLOT] : 1.0f - v.m_fWeight[0] - v.m_fWeight[1] - v.m_fWeight[2]; };

	MAPOBJPART::iterator itDRAW;
	for( itDRAW = pMOUNT->m_OBJ.m_mapDRAW.begin(); itDRAW != pMOUNT->m_OBJ.m_mapDRAW.end(); itDRAW++)
		for( size_t nPART=0; (*itDRAW).second && nPART<(*itDRAW).second->size(); nPART++)
		{
			LPOBJPART pPART = (*(*itDRAW).second)[nPART];
			CTachyonMesh *pMESH = pPART ? pPART->m_pMESH : NULL;

			if( !pMESH || !pMESH->m_pBones || !pMESH->m_pMESH || !pMESH->m_pDATA || !pMESH->m_pDATA->m_pVB ||
				pMESH->m_pDATA->m_dwFVF != T3DFVF_WMESHVERTEX || INT(pMESH->m_dwNodeCount) >= nBones ||
				pPART->m_dwIndex >= pMESH->m_dwMeshCount || pMESH->m_pMESH[pPART->m_dwIndex].empty() )
				continue;

			const WMESHVERTEX *pVERTEX = (const WMESHVERTEX *) pMESH->m_pDATA->m_pVB;
			DWORD dwCount = pMESH->m_pDATA->m_dwCount;
			std::vector<D3DXVECTOR3> vPOINT(dwCount);

			for( DWORD i=0; i<dwCount; i++)
			{
				D3DXVECTOR3 vPOS( pVERTEX[i].m_fPosX, pVERTEX[i].m_fPosY, pVERTEX[i].m_fPosZ);
				D3DXVECTOR3 vSUM( 0.0f, 0.0f, 0.0f);

				for( int j=0; j<=WEIGHT_COUNT; j++)
				{
					DWORD dwBONE = (pVERTEX[i].m_dwMatIndex >> (8 * j)) & 0xFF;
					if( dwBONE && dwBONE <= pMESH->m_dwNodeCount )
					{
						D3DXVECTOR3 v;
						D3DXVec3TransformCoord( &v, &vPOS, &pMESH->m_pBones[dwBONE - 1]);
						D3DXVec3TransformCoord( &v, &v, &pMOUNT->m_pBone[dwBONE]);
						vSUM += v * GetWeight( pVERTEX[i], j);
					}
				}
				D3DXVec3TransformCoord( &vPOINT[i], &vSUM, &vINV);
			}

			LPIBINFO pINFO = pMESH->m_pMESH[pPART->m_dwIndex][0];
			for( size_t nIB=0; nIB<pINFO->m_vIB.size(); nIB++)
			{
				const WORD *pIB = pINFO->m_vIB[nIB]->m_pIB;

				for( DWORD i=0; pIB && i+2<pINFO->m_vIB[nIB]->m_dwCount; i+=3)
				{
					if( pIB[i] >= dwCount || pIB[i + 1] >= dwCount || pIB[i + 2] >= dwCount )
						continue;
					const D3DXVECTOR3& a = vPOINT[pIB[i]];
					const D3DXVECTOR3& b = vPOINT[pIB[i + 1]];
					const D3DXVECTOR3& c = vPOINT[pIB[i + 2]];
					FLOAT fDET = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);

					if( fabsf(fDET) < 1e-9f )
						continue;

					int nROW0 = max( 0, INT(ceilf( (min( a.z, min( b.z, c.z)) - fZ) / fROW - 0.5f)));
					int nROW1 = min( nROW - 1, INT(floorf( (max( a.z, max( b.z, c.z)) - fZ) / fROW - 0.5f)));
					int nCOL0 = max( 0, INT(ceilf( (min( a.x, min( b.x, c.x)) - fX) / fCOLUMN - 0.5f)));
					int nCOL1 = min( nCOLUMN - 1, INT(floorf( (max( a.x, max( b.x, c.x)) - fX) / fCOLUMN - 0.5f)));

					for( int r=nROW0; r<=nROW1; r++)
						for( int q=nCOL0; q<=nCOL1; q++)
						{
							FLOAT x = fX + (q + 0.5f) * fCOLUMN - a.x;
							FLOAT z = fZ + (r + 0.5f) * fROW - a.z;
							FLOAT u = (x * (c.z - a.z) - (c.x - a.x) * z) / fDET;
							FLOAT v = ((b.x - a.x) * z - x * (b.z - a.z)) / fDET;

							if( u < 0.0f || v < 0.0f || u + v > 1.0f )
								continue;

							FLOAT y = a.y + (b.y - a.y) * u + (c.y - a.y) * v;
							if( y > vTOP.y - SADDLE_TOP || y <= vBEST[r / FINE][q / FINE] )
								continue;
							vBEST[r / FINE][q / FINE] = y;

							// The bones of the three corners, the four strongest of them.
							int vBONE[12];
							D3DXVECTOR3 vPOS[12];
							FLOAT fWEIGHT[12];
							int nAll = 0;
							FLOAT vCORNER[3] = { 1.0f - u - v, u, v };

							for( int n=0; n<3; n++)
							{
								const WMESHVERTEX& vVERTEX = pVERTEX[pIB[i + n]];
								D3DXVECTOR3 vMODEL( vVERTEX.m_fPosX, vVERTEX.m_fPosY, vVERTEX.m_fPosZ);

								for( int j=0; j<=WEIGHT_COUNT; j++)
								{
									int nBONE = INT((vVERTEX.m_dwMatIndex >> (8 * j)) & 0xFF);
									FLOAT f = GetWeight( vVERTEX, j) * vCORNER[n];
									int k = 0;

									if( !nBONE || nBONE > INT(pMESH->m_dwNodeCount) || f <= 0.0f )
										continue;
									while( k < nAll && vBONE[k] != nBONE )
										k++;
									if( k == nAll )
									{
										vBONE[k] = nBONE;
										vPOS[k] = D3DXVECTOR3( 0.0f, 0.0f, 0.0f);
										fWEIGHT[k] = 0.0f;
										nAll++;
									}

									D3DXVECTOR3 vLOCAL;
									D3DXVec3TransformCoord( &vLOCAL, &vMODEL, &pMESH->m_pBones[nBONE - 1]);
									vPOS[k] += vLOCAL * f;
									fWEIGHT[k] += f;
								}
							}

							TSADDLE& vSADDLE = m_vSADDLE[r / FINE][q / FINE];
							FLOAT fSum = 0.0f;
							vSADDLE.m_nBone = 0;
							while( vSADDLE.m_nBone < SADDLE_BONE )
							{
								int nMost = -1;
								for( int k=0; k<nAll; k++)
									if( fWEIGHT[k] > 0.01f && (nMost < 0 || fWEIGHT[k] > fWEIGHT[nMost]) )
										nMost = k;
								if( nMost < 0 )
									break;
								vSADDLE.m_vBONE[vSADDLE.m_nBone] = vBONE[nMost];
								vSADDLE.m_vPOS[vSADDLE.m_nBone] = vPOS[nMost];
								vSADDLE.m_fWeight[vSADDLE.m_nBone] = fWEIGHT[nMost];
								fSum += fWEIGHT[nMost];
								fWEIGHT[nMost] = 0.0f;
								vSADDLE.m_nBone++;
							}
							for( int k=0; k<vSADDLE.m_nBone; k++)
							{
								vSADDLE.m_vPOS[k] /= fSum;
								vSADDLE.m_fWeight[k] /= fSum;
							}
							m_bSaddle = TRUE;
						}
				}
			}
		}
}

// Where the back of the mount is in this picture. The cloak has one chain, it lies on the highest
// point across its width.
void CTCloak::CalcSaddle( CTachyonObject *pMOUNT, const D3DXMATRIX& vRIDER)
{
	m_vUP = D3DXVECTOR3( vRIDER._21, vRIDER._22, vRIDER._23);
	m_vBEHIND = D3DXVECTOR3( vRIDER._31, vRIDER._32, vRIDER._33);
	if( !Normalize(m_vUP) || !Normalize(m_vBEHIND) )
	{
		m_bSaddle = FALSE;
		return;
	}
	m_nRow = 0;

	for( int i=0; i<SADDLE_ROW; i++)
	{
		FLOAT fHeight = -FLT_MAX;
		FLOAT fPlace = 0.0f;
		int nCount = 0;

		for( int j=0; j<SADDLE_COLUMN; j++)
		{
			const TSADDLE& vSADDLE = m_vSADDLE[i][j];
			if(!vSADDLE.m_nBone)
				continue;

			D3DXVECTOR3 vPOS( 0.0f, 0.0f, 0.0f);
			for( int k=0; k<vSADDLE.m_nBone; k++)
			{
				const D3DXMATRIX& vBONE = pMOUNT->m_pBone[vSADDLE.m_vBONE[k]];
				vPOS += Turn( vSADDLE.m_vPOS[k], vBONE) + (GetPos(vBONE) - m_vROOT) * vSADDLE.m_fWeight[k];
			}
			fHeight = max( fHeight, min( Dot( vPOS, m_vUP), -SADDLE_TOP * m_fScale));
			fPlace += Dot( vPOS, m_vBEHIND);
			nCount++;
		}

		// In order, also when the mount bends.
		if( nCount && (!m_nRow || fPlace / nCount > m_vPLACE[m_nRow - 1] + 0.001f) )
		{
			m_vHEIGHT[m_nRow] = fHeight;
			m_vPLACE[m_nRow] = fPlace / nCount;
			m_nRow++;
		}
	}
}

FLOAT CTCloak::GetSink( const D3DXVECTOR3& vPOS)
{
	FLOAT f = Dot( vPOS, m_vBEHIND);

	if( !m_nRow || f < 0.0f || f > m_vPLACE[m_nRow - 1] + 0.1f * m_fScale )
		return 0.0f;

	int nROW = 0;
	while( nROW < m_nRow && m_vPLACE[nROW] < f )
		nROW++;

	FLOAT fHeight = m_vHEIGHT[min( nROW, m_nRow - 1)];
	if( nROW && nROW < m_nRow )
		fHeight = m_vHEIGHT[nROW - 1] + (fHeight - m_vHEIGHT[nROW - 1]) * (f - m_vPLACE[nROW - 1]) / (m_vPLACE[nROW] - m_vPLACE[nROW - 1]);

	return max( 0.0f, fHeight + SADDLE_GAP * m_fScale - Dot( vPOS, m_vUP));
}

void CTCloak::Drape( D3DXVECTOR3 *pPOSE)
{
	const FLOAT vCHECK[] = { 0.4f, 0.6f, 0.8f, 1.0f };
	D3DXVECTOR3 vNEW[MAX_POINT];

	vNEW[0] = pPOSE[0];
	for( int i=1; i<m_nPoint; i++)
	{
		D3DXVECTOR3 vPIECE = pPOSE[i] - pPOSE[i - 1];
		FLOAT fLength = Length(vPIECE);
		FLOAT fUp = Dot( vPIECE, m_vUP);
		D3DXVECTOR3 vFLAT = vPIECE - m_vUP * fUp;
		FLOAT fFlat = Length(vFLAT);

		if( fLength < 1e-4f )
		{
			vNEW[i] = vNEW[i - 1];
			continue;
		}
		// Past the saddle it falls onto the mount by its own weight, whatever the animation does.
		if( i > 1 )
			fUp = min( fUp, -fLength * DRAPE_FALL);
		vFLAT = fFlat > fLength * 0.05f && Dot( vFLAT, m_vBEHIND) > 0.0f ? vFLAT / fFlat : m_vBEHIND;
		vPIECE = vFLAT * sqrtf(max( 0.0f, fLength * fLength - fUp * fUp)) + m_vUP * fUp;

		for( int j=0; j<12; j++)
		{
			FLOAT fRaise = 0.0f;
			for( int k=0; k<4; k++)
				fRaise = max( fRaise, GetSink(vNEW[i - 1] + vPIECE * vCHECK[k]) / vCHECK[k]);
			if( fRaise < 0.004f * m_fScale )
				break;
			fUp = min( fUp + fRaise * 0.5f, fLength * DRAPE_SIN);
			vPIECE = vFLAT * sqrtf(max( 0.0f, fLength * fLength - fUp * fUp)) + m_vUP * fUp;
		}
		vNEW[i] = vNEW[i - 1] + vPIECE;
	}
	memcpy( pPOSE, vNEW, sizeof(D3DXVECTOR3) * m_nPoint);
}

// Every piece keeps its length and stays near the direction it has in the animation.
void CTCloak::KeepShape( const D3DXVECTOR3 *pPOSE)
{
	for( int i=1; i<m_nPoint; i++)
	{
		D3DXVECTOR3 vPOSE = pPOSE[i] - pPOSE[i - 1];
		D3DXVECTOR3 vDIR = m_vPOS[i] - m_vPOS[i - 1];
		FLOAT fLength = Length(vPOSE);

		if( !Normalize(vPOSE) || !Normalize(vDIR) )
		{
			m_vPOS[i] = m_vPOS[i - 1] + pPOSE[i] - pPOSE[i - 1];
			continue;
		}

		FLOAT fCOS = Dot( vDIR, vPOSE);
		if( fCOS < BEND_COS )
		{
			D3DXVECTOR3 vSIDE = vDIR - vPOSE * fCOS;
			vDIR = Normalize(vSIDE) ? vPOSE * BEND_COS + vSIDE * BEND_SIN : vPOSE;
		}

		FLOAT fHigh = Limit( vDIR.y, max( vPOSE.y - m_pCLOTH->m_fDroop, -1.0f), min( vPOSE.y + m_pCLOTH->m_fRise, 1.0f));
		if( fHigh != vDIR.y )
		{
			D3DXVECTOR3 vFLAT( vDIR.x, 0.0f, vDIR.z);
			if( !Normalize(vFLAT) )
			{
				vFLAT = D3DXVECTOR3( vPOSE.x, 0.0f, vPOSE.z);
				if(!Normalize(vFLAT))
					vFLAT = m_vBACK;
			}
			vDIR = vFLAT * sqrtf(max( 0.0f, 1.0f - fHigh * fHigh));
			vDIR.y = fHigh;
		}

		m_vPOS[i] = m_vPOS[i - 1] + vDIR * fLength;
	}
}

void CTCloak::Step( const D3DXVECTOR3 *pPOSE, const D3DXVECTOR3& vROOTVEL, const TCLOAKFX& vFX, FLOAT fStep)
{
	D3DXVECTOR3 vFREE[MAX_POINT];
	D3DXVECTOR3 vSHAPE[MAX_POINT];
	FLOAT fSpeed = min( Length(vROOTVEL), 12.0f);
	FLOAT t = vFX.m_fTime;

	// The body of the animation moves in jerks from key to key: the cloth takes a part along.
	D3DXVECTOR3 vJERK = (vROOTVEL - m_vVEL[0]) * m_pCLOTH->m_fCarry;

	m_vPOS[0] = D3DXVECTOR3( 0.0f, 0.0f, 0.0f);
	m_vVEL[0] = vROOTVEL;

	for( int i=1; i<m_nPoint; i++)
	{
		// The wind of the leaves (leaf_wind.sh), so everything sways together.
		FLOAT x = m_vROOT.x + m_vPOS[i].x;
		FLOAT z = m_vROOT.z + m_vPOS[i].z;
		FLOAT fSway = sinf( t * 1.1f + x * 0.25f + z * 0.2f) * 0.6f + sinf( t * 1.9f + x * 0.5f - z * 0.4f) * 0.4f;
		FLOAT fSide = sinf( t * 5.3f + x * 3.1f + z * 2.7f - i * 0.9f) * 0.3f + sinf( t * 3.7f - x * 1.9f + z * 3.3f - i * 0.6f) * 0.25f;
		D3DXVECTOR3 vWIND(
			(0.8f * (0.3f + fSway) - 0.6f * fSide) * vFX.m_fWind * WIND, 0.0f,
			(0.6f * (0.3f + fSway) + 0.8f * fSide) * vFX.m_fWind * WIND);

		D3DXVECTOR3 vAIR = vWIND - m_vVEL[i];
		vAIR *= m_pCLOTH->m_fAir / (1.0f + Length(vAIR) / AIR_FULL);

		D3DXVECTOR3 vACC = (m_vPOS[i - 1] + pPOSE[i] - pPOSE[i - 1] - m_vPOS[i]) * m_pCLOTH->m_fPull + (m_vVEL[i - 1] - m_vVEL[i]) * m_pCLOTH->m_fDamp + vAIR;
		vACC.y -= m_pCLOTH->m_fGravity * m_fScale;

		// The cloth flaps the more the faster it is carried along, most at its end.
		FLOAT fFlap = sinf( t * 9.0f - i * 1.3f + m_vSIDE[1][1] * 40.0f) * 0.6f + sinf( t * 13.7f - i * 2.1f) * 0.4f;
		vACC += (m_vBACK * fFlap + m_vACROSS[i] * (0.5f * sinf( t * 7.1f - i * 0.8f))) * (m_pCLOTH->m_fFlutter * fSpeed * i / FLOAT(m_nPoint - 1));

		m_vVEL[i] += vACC * fStep + vJERK;
		m_vPOS[i] += (m_vVEL[i] - vROOTVEL) * fStep;
		vFREE[i] = m_vPOS[i];
	}

	KeepShape(pPOSE);
	for( int i=1; i<m_nPoint; i++)
		vSHAPE[i] = m_vPOS[i];
	for( int i=0; i<3; i++)
		Collide( pPOSE, fStep);

	// What the limits took from the way is taken from the speed too.
	for( int i=1; i<m_nPoint; i++)
	{
		D3DXVECTOR3 vOWN = m_vVEL[i] + (vSHAPE[i] - vFREE[i] + (m_vPOS[i] - vSHAPE[i]) * BOUNCE) / fStep - vROOTVEL;
		FLOAT fOwn = Length(vOWN);

		if( fOwn > MAX_SPEED )
			vOWN *= MAX_SPEED / fOwn;
		m_vVEL[i] = vROOTVEL + vOWN;
	}
}

BOOL CTCloak::Apply( LPD3DXMATRIX pBone,
					 CTachyonMesh *pMESH,
					 CTachyonAnimation *pANI,
					 CTachyonMAP *pGROUND,
					 CTachyonObject *pMOUNT,
					 const TCLOAKFX& vFX,
					 DWORD dwTick)
{
	if( m_pMESH != pMESH )
		Init( pMESH, pANI);
	if(!m_nBone)
		return FALSE;

	int nCount = INT(pANI->GetNodeCount());
	for( int i=0; i<m_nBone; i++)
		if( m_vBONE[i] >= nCount )
			return FALSE;

	D3DXVECTOR3 vROOT = GetPos(pBone[m_vBONE[0] + 1]);
	FLOAT fFade = Limit( (END_DISTANCE - Length(vROOT - vFX.m_vCAMERA)) / FADE, 0.0f, 1.0f);
	if( fFade <= 0.0f )
	{
		m_bValid = FALSE;
		return FALSE;
	}

	D3DXVECTOR3 vPOSE[MAX_POINT];
	for( int i=0; i<m_nBone; i++)
		vPOSE[i] = GetPos(pBone[m_vBONE[i] + 1]) - vROOT;
	if( m_nPoint > m_nBone )
	{
		vPOSE[m_nBone] = vPOSE[m_nBone - 1] + Turn( m_vTIP, pBone[m_vBONE[m_nBone - 1] + 1]);
	}

	// The own character is drawn a second time at the end of the picture: that is no movement.
	BOOL bJump = Length(vROOT - m_vROOT) > TELEPORT;
	if( m_bValid && !dwTick && bJump )
		return FALSE;

	static const TCLOTH vWALK = {
		38.0f,		// pulled to the animation, 1/s^2
		4.5f,		// brake of the swing around the point above, 1/s
		3.0f,		// the animation hangs already: only what swings up falls
		0.5f,		// how much the air holds it back, 1/s
		0.4f,		// how much of a jerk of the body it takes along
		0.35f,		// flapping, m/s^2 for each m/s the character moves
		0.25f,		// how much steeper than the animation it may hang: no sinking into a bench
		0.4f };		// and how much higher it may fly
	static const TCLOTH vRIDE = { 26.0f, 4.5f, 4.0f, 1.1f, 0.4f, 0.45f, 0.35f, 0.5f };

	m_fScale = Length(D3DXVECTOR3( pBone[0]._21, pBone[0]._22, pBone[0]._23));
	m_pCLOTH = pMOUNT ? &vRIDE : &vWALK;
	if( m_pMOUNT != pMOUNT || (pMOUNT && (m_pMOUNTOBJ != pMOUNT->m_OBJ.m_pOBJ || m_nMountPart != pMOUNT->m_OBJ.m_mapDRAW.size())) )
	{
		m_pMOUNT = pMOUNT;
		m_bSaddle = FALSE;
		if(pMOUNT)
		{
			m_pMOUNTOBJ = pMOUNT->m_OBJ.m_pOBJ;
			m_nMountPart = pMOUNT->m_OBJ.m_mapDRAW.size();
			memcpy( m_vPOSE, vPOSE, sizeof(m_vPOSE));
			InitSaddle( pMOUNT, pBone[0], vROOT);
		}
	}

	D3DXVECTOR3 vANI[MAX_POINT];
	memcpy( vANI, vPOSE, sizeof(vANI));
	if(m_bSaddle)
	{
		D3DXVECTOR3 vKEEP = m_vROOT;
		m_vROOT = vROOT;
		CalcSaddle( pMOUNT, pBone[0]);
		m_vROOT = vKEEP;
		if(m_bSaddle)
			Drape(vPOSE);
	}

	if( !m_bValid || dwTick > PAUSE || bJump )
	{
		for( int i=0; i<m_nPoint; i++)
		{
			m_vPOS[i] = m_vPOSE[i] = vPOSE[i];
			m_vVEL[i] = D3DXVECTOR3( 0.0f, 0.0f, 0.0f);
		}
		m_vROOT = vROOT;
		m_bValid = TRUE;
	}
	else if(dwTick)
	{
		FLOAT fTime = dwTick * 0.001f;
		int nStep = INT(ceilf( fTime / STEP - 0.01f));
		if( nStep < 1 )
			nStep = 1;

		D3DXVECTOR3 vROOTVEL = (vROOT - m_vROOT) / fTime;
		const D3DXVECTOR3 vRIGHT( 1.0f, 0.0f, 0.0f);
		const D3DXVECTOR3 vBEHIND( 0.0f, 0.0f, 1.0f);
		D3DXMATRIX vSKIN = pMESH->m_pBones[m_nChest] * pBone[m_nChest + 1];

		m_vBACK = Turn( vBEHIND, vSKIN);
		if(!Normalize(m_vBACK))
			m_vBACK = vBEHIND;

		for( int i=0; i<m_nPoint; i++)
		{
			int nBONE = m_vBONE[min( i, m_nBone - 1)];

			vSKIN = pMESH->m_pBones[nBONE] * pBone[nBONE + 1];
			m_vACROSS[i] = Turn( vRIGHT, vSKIN);
			if(!Normalize(m_vACROSS[i]))
				m_vACROSS[i] = vRIGHT;

			m_vOUT[i] = m_vBACK;
			if(i)
			{
				D3DXVECTOR3 vPIECE = vPOSE[i] - vPOSE[i - 1];
				D3DXVec3Cross( &m_vOUT[i], &vPIECE, &m_vACROSS[i]);
				if(!Normalize(m_vOUT[i]))
					m_vOUT[i] = m_vBACK;
			}

			// The ground below, not when the cloak hangs over an edge or under a bridge.
			m_vFLOOR[i] = -FLT_MAX;
			if( pGROUND && i )
			{
				FLOAT fFLOOR = pGROUND->GetHeight( vROOT.x + m_vPOS[i].x, vROOT.y, vROOT.z + m_vPOS[i].z) - vROOT.y + FLOOR_GAP;
				if( fFLOOR < 0.0f )
					m_vFLOOR[i] = fFLOOR;
			}
		}

		for( int i=0; i<m_nCapsule; i++)
			for( int j=0; j<2; j++)
				m_vCAPSULE[i].m_vPOS[j] = GetPos(pBone[m_vCAPSULE[i].m_nBONE[j] + 1]) - vROOT;

		for( int i=1; i<m_nPoint; i++)
			for( int j=0; j<m_nCapsule; j++)
				for( int k=0; k<3; k++)
					m_vNEAR[i][j][k] = GetPush( vPOSE[i - 1] + (vPOSE[i] - vPOSE[i - 1]) * vPLACE[k], i, m_vCAPSULE[j]);

		m_vROOT = vROOT;
		for( int i=1; i<=nStep; i++)
		{
			D3DXVECTOR3 vNOW[MAX_POINT];
			for( int j=0; j<m_nPoint; j++)
				vNOW[j] = m_vPOSE[j] + (vPOSE[j] - m_vPOSE[j]) * (FLOAT(i) / nStep);

			Step( vNOW, vROOTVEL, vFX, fTime / nStep);
		}
		memcpy( m_vPOSE, vPOSE, sizeof(m_vPOSE));
	}

	// Back into the bones: each is turned from where the animation points to where the cloth is.
	D3DXVECTOR3 vJOINT = vROOT;
	D3DXMATRIX vTURN;
	D3DXMatrixIdentity(&vTURN);

	for( int i=0; i<m_nBone; i++)
	{
		D3DXVECTOR3 vPIECE( 0.0f, 0.0f, 0.0f);

		if( i + 1 < m_nPoint )
		{
			D3DXVECTOR3 vFROM = vANI[i + 1] - vANI[i];
			D3DXVECTOR3 vTO = m_vPOS[i + 1] - m_vPOS[i];

			vPIECE = vFROM;
			vTO = vFROM + (vTO - vFROM) * fFade;
			if( Normalize(vFROM) && Normalize(vTO) )
			{
				vTURN = GetTurn( vFROM, vTO);
				vPIECE = vTO * Length(vPIECE);
			}
		}

		D3DXMATRIX& vBONE = pBone[m_vBONE[i] + 1];
		vBONE._41 = vBONE._42 = vBONE._43 = 0.0f;
		vBONE = vBONE * vTURN;
		vBONE._41 = vJOINT.x;
		vBONE._42 = vJOINT.y;
		vBONE._43 = vJOINT.z;
		vJOINT += vPIECE;
	}

	return TRUE;
}
