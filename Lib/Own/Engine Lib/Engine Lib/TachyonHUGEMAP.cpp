#include "StdAfx.h"
#include <algorithm>

FLOAT CTachyonHUGEMAP::m_fCullDIST = 192.0f;

int CTachyonHUGEMAP::m_nDiffuseCount = 10;
int CTachyonHUGEMAP::m_nLODBound = 0;
int CTachyonHUGEMAP::m_nIndexCount = 0;

int CTachyonHUGEMAP::m_nMaxLength = 0;
int CTachyonHUGEMAP::m_nMaxLevel = 10;

BYTE CTachyonHUGEMAP::m_bHideShadow = FALSE;


CTachyonHUGEMAP::CTachyonHUGEMAP()
{
	m_fGrassDensity = 0.0f;
	m_fCoverDensity = 0.0f;
	m_dwGroundID = 0;
	m_dwMistID = 0;
	m_dwMistTick = 0;
	m_bMistHole = FALSE;
	m_nMistX = m_nMistZ = 0;
	memset( m_vGROUNDKEY, 0xFF, sizeof(m_vGROUNDKEY));
	for( BYTE i=0; i<9; i++)
	{
		m_mapOBJECT[i].clear();
		m_mapMAPSFX[i].clear();
		m_mapMAPSND[i].clear();

		m_bUPDATE[i] = FALSE;
		m_bLOAD[i] = FALSE;
		m_bLOCK[i] = FALSE;
		m_pUNIT[i] = NULL;

		m_bINDEX[i] = 0xFF;
		m_bUNIT[i] = 0xFF;
	}

	m_vLIGHT.x = 0.0f;
	m_vLIGHT.y = 0.0f;
	m_vLIGHT.z = 0.0f;

	m_fSpecRange = 256.0f;
	m_fIntensity = 35.0f;
	m_fSpecMax = 0.7f;

	m_bDrawShadow = TRUE;
	m_bUseSHADER = FALSE;
	m_bResetVB = FALSE;
	m_bSHADOW = 0x60;

	m_nTextureSize = 512;
	m_nShadowPixel = 1;
	m_nTileLength = 0;
	m_nUnitLength = 0;
	m_nUnitCountX = 0;
	m_nUnitCountZ = 0;
	m_nBlockCount = 0;
	m_nCellCount = 0;

	m_nUnitX = -2;
	m_nUnitZ = -2;
	m_nCellX = -2;
	m_nCellZ = -2;

	m_vDETAILSDATA.clear();
	m_vDETAILDATA.clear();

	m_vDETAILS.clear();
	m_vDETAIL.clear();

	m_mapDIFFUSEINDEX.clear();
	m_vDIFFUSELOCK.clear();
	m_vDIFFUSEBUF.clear();
	m_vDIFFUSEID.clear();
	m_vDIFFUSE.clear();

	m_vBLENDTILE.clear();
	m_vBLOCK.clear();
	m_vBLEND.clear();
	m_vCOUNT.clear();

	m_vBSTART.clear();
	m_vSTART.clear();

	m_pSHADOWTEX = NULL;
	m_pTILETEX = NULL;
	m_pGEOTEX = NULL;

	m_pINDEXBUF = NULL;
	m_pINDEX = NULL;
	m_pENABLE = NULL;
	m_pBLOCK = NULL;

	m_pPOSVB = NULL;
	m_pUVVB = NULL;
	m_pRES = NULL;
	m_dwID = 0;

	m_fDIR = 2.0f * D3DX_PI;
	m_vCENTER.m_dwID = 0;
	m_vPIVOT.m_dwID = 0;

	D3DXMatrixIdentity(&m_vSHADOWTRANS);
}

CTachyonHUGEMAP::~CTachyonHUGEMAP()
{
	m_vDETAILSDATA.clear();
	m_vDETAILDATA.clear();

	m_vDIFFUSEID.clear();
	m_vDETAILS.clear();
	m_vDETAIL.clear();

	m_vBLEND.clear();
	m_vCOUNT.clear();

	m_vBSTART.clear();
	m_vSTART.clear();

	Release();
}

void CTachyonHUGEMAP::InitVB( CD3DDevice *pDevice)
{
	int nLength = m_nUnitLength / m_nCellCount;
	int nCount = nLength + 1;
	Release();

	for( int i=0; i<9; i++)
	{
		CRect rect( 0, 0, nLength, nLength);

		rect.OffsetRect(
			-nLength / 2,
			-nLength / 2);

		rect.OffsetRect(
			(i % 3 - 1) * nLength,
			(i / 3 - 1) * nLength);

		BuildBLOCK(rect);
	}

	m_pENABLE = new BYTE[m_nUnitCountX * m_nUnitCountZ];
	m_pBLOCK = new LPBLOCK[INT(m_vBLOCK.size())];
	ComplateBLOCK();

	nLength = 9 * nLength * nLength;
	nCount = 9 * nCount * nCount;
	m_nBlockCount = 0;

	for(auto i=0; i<m_nDiffuseCount; i++)
	{
		LPTVERTEXBUFFER pVB = NULL;

		pDevice->m_pDevice->CreateVertexBuffer(
			nCount * sizeof(DWORD),
			0, D3DFVF_DIFFUSE,
			D3DPOOL_MANAGED,
			&pVB, NULL);

		m_vDIFFUSEBUF.push_back(new DWORD[nCount]);
		m_vDIFFUSE.push_back(pVB);
		m_vDIFFUSELOCK.push_back(0);
		m_vBLENDTILE.push_back(new WORD[nLength]);

		memset( LPDWORD(m_vDIFFUSEBUF.back()), 0x00000000, nCount * sizeof(DWORD));
		memset( LPWORD(m_vBLENDTILE.back()), 0xFFFF, nLength * sizeof(WORD));
	}
	InitForNULLTILE();

	pDevice->m_pDevice->CreateIndexBuffer(
		pDevice->m_vCAPS.MaxVertexIndex > 0x0000FFFF ?
		m_nIndexCount * sizeof(DWORD) :
		m_nIndexCount * sizeof(WORD),
		D3DUSAGE_DYNAMIC|D3DUSAGE_WRITEONLY,
		pDevice->m_vCAPS.MaxVertexIndex > 0x0000FFFF ?
		D3DFMT_INDEX32 : D3DFMT_INDEX16,
		D3DPOOL_DEFAULT,
		&m_pINDEX, NULL);

	m_pINDEXBUF = pDevice->m_vCAPS.MaxVertexIndex > 0x0000FFFF ?
		(LPVOID) new DWORD[m_nIndexCount] :
		(LPVOID) new WORD[m_nIndexCount];

	pDevice->m_pDevice->CreateVertexBuffer(
		nCount * sizeof(D3DXVECTOR3),
		0, D3DFVF_XYZ,
		D3DPOOL_MANAGED,
		&m_pPOSVB, NULL);

	pDevice->m_pDevice->CreateVertexBuffer(
		nCount * sizeof(D3DXVECTOR2),
		0, D3DFVF_TEX1,
		D3DPOOL_MANAGED,
		&m_pUVVB, NULL);
}

void CTachyonHUGEMAP::Release()
{
	for( BYTE i=0; i<9; i++)
	{
		MAPOBJECT::iterator itOBJ;
		MAPDWORD::iterator itSFX;
		MAPSNDIDX::iterator itSND;

		for( itOBJ = m_mapOBJECT[i].begin(); itOBJ != m_mapOBJECT[i].end(); itOBJ++)
			if((*itOBJ).second)
				delete (*itOBJ).second;
		m_mapOBJECT[i].clear();

		for( itSFX = m_mapMAPSFX[i].begin(); itSFX != m_mapMAPSFX[i].end(); itSFX++)
			CTachyonSFX::Release((*itSFX).second);
		m_mapMAPSFX[i].clear();

		for( itSND = m_mapMAPSND[i].begin(); itSND != m_mapMAPSND[i].end(); itSND++)
		{
			LPSNDIDX pIDX = (*itSND).second;

			if( pIDX && pIDX->m_pSND )
			{
				pIDX->m_pSND->Stop(pIDX->m_nIndex);
				pIDX->m_pSND->Unlock(pIDX->m_nIndex);
			}

			delete pIDX;
		}
		m_mapMAPSND[i].clear();

		m_bUPDATE[i] = FALSE;
		m_bLOAD[i] = FALSE;
		m_bLOCK[i] = FALSE;
		m_pUNIT[i] = NULL;

		m_bINDEX[i] = 0xFF;
		m_bUNIT[i] = 0xFF;
	}

	while(!m_vBLENDTILE.empty())
	{
		delete[] m_vBLENDTILE.back();
		m_vBLENDTILE.pop_back();
	}

	while(!m_vDIFFUSEBUF.empty())
	{
		delete[] m_vDIFFUSEBUF.back();
		m_vDIFFUSEBUF.pop_back();
	}

	while(!m_vDIFFUSE.empty())
	{
		m_vDIFFUSE.back()->Release();
		m_vDIFFUSE.pop_back();
	}

	while(!m_vBLOCK.empty())
	{
		delete m_vBLOCK.back();
		m_vBLOCK.pop_back();
	}

	if(m_pBLOCK)
	{
		delete[] m_pBLOCK;
		m_pBLOCK = NULL;
	}

	if(m_pINDEXBUF)
	{
		delete[] m_pINDEXBUF;
		m_pINDEXBUF = NULL;
	}

	if(m_pINDEX)
	{
		m_pINDEX->Release();
		m_pINDEX = NULL;
	}

	if(m_pPOSVB)
	{
		m_pPOSVB->Release();
		m_pPOSVB = NULL;
	}

	if(m_pUVVB)
	{
		m_pUVVB->Release();
		m_pUVVB = NULL;
	}

	if(m_pSHADOWTEX)
	{
		m_pSHADOWTEX->Release();
		m_pSHADOWTEX = NULL;
	}

	if(m_pTILETEX)
	{
		m_pTILETEX->Release();
		m_pTILETEX = NULL;
	}

	if(m_pGEOTEX)
	{
		m_pGEOTEX->Release();
		m_pGEOTEX = NULL;
	}

	if(m_pENABLE)
	{
		delete[] m_pENABLE;
		m_pENABLE = NULL;
	}

	m_mapDIFFUSEINDEX.clear();
	m_vDIFFUSELOCK.clear();
	m_mapGRASSCOLOR.clear();
	m_mapGRASSTEX.clear();
	m_mapGRASS.clear();

	m_fDIR = 2.0f * D3DX_PI;
	m_vCENTER.m_dwID = 0;
	m_vPIVOT.m_dwID = 0;
	m_bResetVB = FALSE;

	D3DXMatrixIdentity(&m_vSHADOWTRANS);
	m_nBlockCount = 0;
	m_nUnitX = -2;
	m_nUnitZ = -2;
	m_nCellX = -2;
	m_nCellZ = -2;
}

void CTachyonHUGEMAP::DeleteForRestore()
{
	if(m_pINDEX)
	{
		m_pINDEX->Release();
		m_pINDEX = NULL;
	}
}

void CTachyonHUGEMAP::Restore( CD3DDevice *pDevice, CD3DCamera *pCamera)
{
	LPVOID pBUF = NULL;

	pDevice->m_pDevice->CreateIndexBuffer(
		pDevice->m_vCAPS.MaxVertexIndex > 0x0000FFFF ?
		m_nIndexCount * sizeof(DWORD) :
		m_nIndexCount * sizeof(WORD),
		D3DUSAGE_DYNAMIC|D3DUSAGE_WRITEONLY,
		pDevice->m_vCAPS.MaxVertexIndex > 0x0000FFFF ?
		D3DFMT_INDEX32 : D3DFMT_INDEX16,
		D3DPOOL_DEFAULT,
		&m_pINDEX, NULL);

	m_pINDEX->Lock( 0, 0, &pBUF, NULL);
	memcpy( pBUF, m_pINDEXBUF, m_nIndexCount * (pDevice->m_vCAPS.MaxVertexIndex > 0x0000FFFF ? sizeof(DWORD) : sizeof(WORD)));
	m_pINDEX->Unlock();

	m_bResetVB = TRUE;
}

void CTachyonHUGEMAP::InitForNULLTILE()
{
	LPDWORD pDIFFUSE = (LPDWORD) m_vDIFFUSEBUF[0];

	int nLength = m_nUnitLength / m_nCellCount;
	int nCount = nLength + 1;

	nLength = 9 * nLength * nLength;
	nCount = 9 * nCount * nCount;

	for( int i=0; i<nCount; i++)
		pDIFFUSE[i] = 0xFF000000;

	m_vDIFFUSE[0]->Lock( 0, 0, (LPVOID *) &pDIFFUSE, 0);
	memcpy( pDIFFUSE, m_vDIFFUSEBUF[0], nCount * sizeof(DWORD));
	m_vDIFFUSE[0]->Unlock();

	m_mapDIFFUSEINDEX.insert( MAPDWORD::value_type( TILE_NULL, 0));
	m_vDIFFUSELOCK[0] = 0x000001FF;
	memset( LPWORD(m_vBLENDTILE[0]), 0xFFFF, nLength * sizeof(WORD));
}

void CTachyonHUGEMAP::ResetTEX( LPTRENDERDEVICE pDevice,
								LPIPOINT pCENTER)
{
	LPTSURFACE pTTILE = NULL;
	LPTSURFACE pTIMG = NULL;

	if( m_bDrawShadow && !m_pSHADOWTEX )
	{
		D3DXCreateTexture(
			pDevice,
			SHADOWTEX_SIZE,
			SHADOWTEX_SIZE,
			1, 0,
			D3DFMT_A8,
			D3DPOOL_MANAGED,
			&m_pSHADOWTEX);
	}

	if(!m_pTILETEX)
	{
		D3DXCreateTexture(
			pDevice,
			m_nTextureSize,
			m_nTextureSize,
			1, 0,
			D3DFMT_R5G6B5,
			D3DPOOL_MANAGED,
			&m_pTILETEX);
	}

	if(!m_pGEOTEX)
	{
		D3DXCreateTexture(
			pDevice,
			m_nTextureSize,
			m_nTextureSize,
			1, 0,
			D3DFMT_R5G6B5,
			D3DPOOL_MANAGED,
			&m_pGEOTEX);
	}

	VECTORBYTE vUNIT;
	vUNIT.clear();

	CRect rect(
		m_nCellX * m_nUnitLength / m_nCellCount,
		m_nCellZ * m_nUnitLength / m_nCellCount,
		(m_nCellX + 3) * m_nUnitLength / m_nCellCount,
		(m_nCellZ + 3) * m_nUnitLength / m_nCellCount);

	m_pTILETEX->GetSurfaceLevel( 0, &pTTILE);
	m_pGEOTEX->GetSurfaceLevel( 0, &pTIMG);

	for( BYTE i=0; i<9; i++)
		if(m_pUNIT[i])
		{
			CRect unit(
				(m_nUnitX + i % 3) * m_nUnitLength,
				(m_nUnitZ + i / 3) * m_nUnitLength,
				(m_nUnitX + i % 3 + 1) * m_nUnitLength,
				(m_nUnitZ + i / 3 + 1) * m_nUnitLength);
			CRect joint;

			if(joint.IntersectRect( &rect, &unit))
			{
				CRect vTDEST(&joint);
				CRect vTSRC(&joint);

				vTDEST.OffsetRect(
					-rect.left,
					-rect.top);

				vTSRC.OffsetRect(
					-unit.left,
					-unit.top);

				vTDEST.MulDiv( m_nTextureSize, m_nUnitLength);
				vTSRC.MulDiv( m_nTextureSize, m_nUnitLength);

				D3DXLoadSurfaceFromSurface(
					pTTILE,
					NULL,
					&vTDEST,
					m_pUNIT[i]->m_pTILETEX,
					NULL,
					&vTSRC,
					D3DX_FILTER_NONE,
					NULL);

				D3DXLoadSurfaceFromSurface(
					pTIMG,
					NULL,
					&vTDEST,
					m_pUNIT[i]->m_pGEOTEX,
					NULL,
					&vTSRC,
					D3DX_FILTER_NONE,
					NULL);
				vUNIT.push_back(i);
			}
		}

	pTTILE->Release();
	pTIMG->Release();

	///////////////////////////////////////////////////////////////////
	// build shadow texture
	if(m_bDrawShadow)
	{
		int nTextureCount = m_nUnitLength * m_nShadowPixel;

		nTextureCount = nTextureCount / SHADOWTEX_SIZE + (nTextureCount % SHADOWTEX_SIZE ? 1 : 0);
		m_pSHADOWTEX->GetSurfaceLevel( 0, &pTIMG);

		rect.SetRect(
			0, 0,
			SHADOWTEX_SIZE,
			SHADOWTEX_SIZE);

		rect.OffsetRect(
			pCENTER->m_nX * m_nShadowPixel - SHADOWTEX_SIZE / 2,
			pCENTER->m_nY * m_nShadowPixel - SHADOWTEX_SIZE / 2);

		for(auto i=0; i<INT(vUNIT.size()); i++)
		{
			int nPosX = (m_nUnitX + vUNIT[i] % 3) * m_nUnitLength * m_nShadowPixel;
			int nPosZ = (m_nUnitZ + vUNIT[i] / 3) * m_nUnitLength * m_nShadowPixel;

			for( int j=0; j<INT(m_pUNIT[vUNIT[i]]->m_vSHADOWTEX.size()); j++)
			{
				CRect unit(
					0, 0,
					SHADOWTEX_SIZE,
					SHADOWTEX_SIZE);
				CRect joint;

				unit.OffsetRect(
					nPosX + (j % nTextureCount) * SHADOWTEX_SIZE,
					nPosZ + (j / nTextureCount) * SHADOWTEX_SIZE);

				if(joint.IntersectRect( &rect, &unit))
				{
					CRect vTDEST(&joint);
					CRect vTSRC(&joint);

					vTDEST.OffsetRect(
						-rect.left,
						-rect.top);

					joint.top = SHADOWTEX_SIZE - vTDEST.bottom;
					vTDEST.bottom = SHADOWTEX_SIZE - vTDEST.top;
					vTDEST.top = joint.top;

					vTSRC.OffsetRect(
						-unit.left,
						-unit.top);

					joint.top = SHADOWTEX_SIZE - vTSRC.bottom;
					vTSRC.bottom = SHADOWTEX_SIZE - vTSRC.top;
					vTSRC.top = joint.top;

					D3DXLoadSurfaceFromSurface(
						pTIMG,
						NULL,
						&vTDEST,
						m_pUNIT[vUNIT[i]]->m_vSHADOWTEX[j],
						NULL,
						&vTSRC,
						D3DX_FILTER_NONE,
						NULL);
				}
			}
		}

		FLOAT fSCALE = FLOAT(m_nShadowPixel * m_nUnitLength) / FLOAT(SHADOWTEX_SIZE);
		FLOAT fU = fSCALE * FLOAT(m_nCellX) / FLOAT(m_nCellCount) - FLOAT(pCENTER->m_nX * m_nShadowPixel) / FLOAT(SHADOWTEX_SIZE) + 0.5f;
		FLOAT fV = FLOAT(pCENTER->m_nY * m_nShadowPixel) / FLOAT(SHADOWTEX_SIZE) - fSCALE * FLOAT(m_nCellZ) / FLOAT(m_nCellCount) + 0.5f;

		m_vSHADOWTRANS._11 = fSCALE;
		m_vSHADOWTRANS._22 = -fSCALE;

		m_vSHADOWTRANS._31 = fU;
		m_vSHADOWTRANS._32 = fV;

		pTIMG->Release();
	}

	vUNIT.clear();
}

void CTachyonHUGEMAP::Render( CD3DDevice *pDevice)
{
	static D3DXMATRIX vWorld(
		1.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f);
	static FLOAT vCONST[16];

	int nLength = m_nUnitLength / m_nCellCount + 1;
	int nCount = 9 * nLength * nLength;
	int nTotal = 0;

	FLOAT fDetailU = FLOAT(m_nCellX) / FLOAT(m_nCellCount);
	FLOAT fDetailV = FLOAT(m_nCellZ) / FLOAT(m_nCellCount);

	FLOAT fDepthBias = FLOAT(m_vDETAIL.size() + 1) * EXTBIAS_BASE;
	FLOAT fMipBias = 0.0f;

	pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
	pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_PASSTHRU);
	pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
	pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
	pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);

	pDevice->m_pDevice->SetTextureStageState( 1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	pDevice->m_pDevice->SetTextureStageState( 1, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_PASSTHRU);
	pDevice->m_pDevice->SetTextureStageState( 1, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	pDevice->m_pDevice->SetTextureStageState( 1, D3DTSS_COLORARG2, D3DTA_CURRENT);
	pDevice->m_pDevice->SetTextureStageState( 1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

	pDevice->m_pDevice->SetSamplerState( 0, D3DSAMP_MIPMAPLODBIAS, *((LPDWORD) &fMipBias));
	pDevice->m_pDevice->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
	pDevice->m_pDevice->SetSamplerState( 0, D3DSAMP_MINFILTER, CD3DDevice::m_WorldMinFilter);
	pDevice->m_pDevice->SetSamplerState( 0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);

	pDevice->m_pDevice->SetSamplerState( 0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
	pDevice->m_pDevice->SetSamplerState( 0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
	pDevice->m_pDevice->SetSamplerState( 1, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	pDevice->m_pDevice->SetSamplerState( 1, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

	pDevice->m_pDevice->SetSamplerState( 1, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
	pDevice->m_pDevice->SetSamplerState( 1, D3DSAMP_MINFILTER, CD3DDevice::m_WorldMinFilter);
	pDevice->m_pDevice->SetSamplerState( 1, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);

	pDevice->m_pDevice->SetRenderState( D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
	pDevice->m_pDevice->SetRenderState( D3DRS_ZWRITEENABLE, TRUE);
	pDevice->m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);

	pDevice->m_pDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	pDevice->m_pDevice->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	pDevice->m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE);

	pDevice->m_pDevice->SetRenderState( D3DRS_ALPHAFUNC, D3DCMP_GREATER);
	pDevice->m_pDevice->SetRenderState( D3DRS_ALPHAREF, 0x00000000);
	pDevice->m_pDevice->SetRenderState( D3DRS_ALPHATESTENABLE, TRUE);

	pDevice->m_pDevice->SetRenderState( D3DRS_FILLMODE, D3DFILL_SOLID);
	pDevice->m_pDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_CCW);
	nLength *= nLength;

	vWorld._11 = 1.0f;
	vWorld._22 = 1.0f;
	vWorld._31 = 0.0f;
	vWorld._32 = 0.0f;

	if( m_bUseSHADER && pDevice->m_bEnableSHADER )
	{
		D3DXMatrixTranspose( (LPD3DXMATRIX) vCONST, &vWorld);
		pDevice->m_pDevice->SetVertexShaderConstantF(
			pDevice->m_vConstantVS[VC_WORLD],
			vCONST, 3);

		pDevice->m_pDevice->SetVertexDeclaration(pDevice->m_pDECL[VS_LVERTEX]);
		pDevice->m_pDevice->SetVertexShader(pDevice->m_pVertexShader[VS_LVERTEX]);
	}
	else
	{
		pDevice->m_pDevice->SetTransform( D3DTS_WORLD, &vWorld);
		pDevice->m_pDevice->SetFVF(T3DFVF_LVERTEX);

		pDevice->m_pDevice->SetVertexDeclaration(pDevice->m_pDECL[VS_LVERTEX]);
	}

	pDevice->m_pDevice->SetStreamSource( 0, m_pPOSVB, 0, sizeof(D3DXVECTOR3));
	pDevice->m_pDevice->SetStreamSource( 2, m_pUVVB, 0, sizeof(D3DXVECTOR2));

	pDevice->m_pDevice->SetTexture( 1, m_pGEOTEX);
	pDevice->m_pDevice->SetIndices(m_pINDEX);

	for( int i=0; i<INT(m_vDETAIL.size()); i++)
	{
		if(m_vDETAIL[i])
			m_vDETAIL[i]->m_dwCurTick = 0;
		LPTTEXTURE pTexture = m_vDETAIL[i] ? m_vDETAIL[i]->GetTexture() : NULL;

		pDevice->m_pDevice->SetWorldSurface( !pTexture ? TWORLDSURFACE_NONE : IsGrassTexture( pDevice->m_pDevice, m_vDETAIL[i]) ? TWORLDSURFACE_GRASS : TWORLDSURFACE_TERRAIN);
		pDevice->m_pDevice->SetStreamSource( 1, m_vDIFFUSE[m_vDIFFUSEID[i]], 0, sizeof(DWORD));
		pDevice->m_pDevice->SetRenderState( D3DRS_DEPTHBIAS, *((LPDWORD) &fDepthBias));
		fDepthBias -= EXTBIAS_BASE;
		vWorld._11 = m_vDETAILS[i];
		vWorld._22 = m_vDETAILS[i];
		vWorld._31 = m_vDETAILS[i] * fDetailU;
		vWorld._32 = m_vDETAILS[i] * fDetailV;

		if( m_bUseSHADER && pDevice->m_bEnableSHADER )
		{
			PSTYPE nPS = pTexture ? PS_DETAILMAP : PS_MAP;

			pDevice->m_pDevice->SetSamplerState( 0, D3DSAMP_ADDRESSU, pTexture ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP);
			pDevice->m_pDevice->SetSamplerState( 0, D3DSAMP_ADDRESSV, pTexture ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP);

			if(pTexture)
			{
				D3DXMatrixTranspose( (LPD3DXMATRIX) vCONST, &vWorld);
				pDevice->m_pDevice->SetVertexShaderConstantF(
					pDevice->m_vConstantVS[VC_TEXTRAN0],
					vCONST, 2);
			}

			vWorld._11 = 1.0f;
			vWorld._22 = 1.0f;
			vWorld._31 = 0.0f;
			vWorld._32 = 0.0f;

			if(!pTexture)
			{
				D3DXMatrixTranspose( (LPD3DXMATRIX) vCONST, &vWorld);
				pDevice->m_pDevice->SetVertexShaderConstantF(
					pDevice->m_vConstantVS[VC_TEXTRAN0],
					vCONST, 2);
			}

			pDevice->m_pDevice->SetVertexShaderConstantF(
				pDevice->m_vConstantVS[VC_TEXTRAN1],
				(FLOAT *) &vWorld, 2);

			pDevice->m_pDevice->SetTexture( 0, pTexture ? pTexture : m_pTILETEX);
			pDevice->m_pDevice->SetPixelShader(pDevice->m_pPixelShader[nPS]);
		}
		else if(pTexture)
		{
			pDevice->m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP, D3DTOP_MODULATE);
			pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
			pDevice->m_pDevice->SetTransform( D3DTS_TEXTURE0, &vWorld);
			vWorld._11 = 1.0f;
			vWorld._22 = 1.0f;
			vWorld._31 = 0.0f;
			vWorld._32 = 0.0f;
			pDevice->m_pDevice->SetTransform( D3DTS_TEXTURE1, &vWorld);
			pDevice->m_pDevice->SetTexture( 0, pTexture);
		}
		else
		{
			pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP, D3DTOP_MODULATE);
			pDevice->m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP, D3DTOP_MODULATE);
			vWorld._11 = 1.0f;
			vWorld._22 = 1.0f;
			vWorld._31 = 0.0f;
			vWorld._32 = 0.0f;

			pDevice->m_pDevice->SetTransform( D3DTS_TEXTURE0, &vWorld);
			pDevice->m_pDevice->SetTransform( D3DTS_TEXTURE1, &vWorld);
			pDevice->m_pDevice->SetTexture( 0, m_pTILETEX);
		}

		if( pDevice->m_vCAPS.MaxVertexIndex > 0x0000FFFF )
		{
			if(m_vCOUNT[i])
			{
				pDevice->m_pDevice->DrawIndexedPrimitive(
					D3DPT_TRIANGLELIST,
					0, 0, nCount,
					m_vSTART[i],
					m_vCOUNT[i]);
				nTotal += m_vCOUNT[i];
			}

			if(m_vBLEND[i])
			{
				pDevice->m_pDevice->DrawIndexedPrimitive(
					D3DPT_TRIANGLELIST,
					0, 0, nCount,
					m_vBSTART[i],
					m_vBLEND[i]);
			}
		}
		else
		{
			for( int j=0; j<9; j++)
			{
				int nBASE = j * nLength;

				if(m_vCOUNT[i * 9 + j])
				{
					pDevice->m_pDevice->DrawIndexedPrimitive(
						D3DPT_TRIANGLELIST,
						nBASE, 0,
						nCount - nBASE,
						m_vSTART[i * 9 + j],
						m_vCOUNT[i * 9 + j]);
				}

				if(m_vBLEND[i * 9 + j])
				{
					pDevice->m_pDevice->DrawIndexedPrimitive(
						D3DPT_TRIANGLELIST,
						nBASE, 0,
						nCount - nBASE,
						m_vBSTART[i * 9 + j],
						m_vBLEND[i * 9 + j]);
				}
			}
		}
	}

	pDevice->m_pDevice->SetWorldSurface(TWORLDSURFACE_OBJECT);
	RenderGROUND(pDevice->m_pDevice);
	RenderMIST(pDevice->m_pDevice);
	RenderROCK(pDevice->m_pDevice);
	RenderGRASS(pDevice->m_pDevice);

	if( m_bDrawShadow && m_pSHADOWTEX && !m_bHideShadow )
	{
		pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		pDevice->m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP, D3DTOP_DISABLE);

		pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		pDevice->m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);

		pDevice->m_pDevice->SetSamplerState( 0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
		pDevice->m_pDevice->SetSamplerState( 0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);

		pDevice->m_pDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( m_bSHADOW, 0x00, 0x00, 0x00));
		pDevice->m_pDevice->SetRenderState( D3DRS_DEPTHBIAS, *((LPDWORD) &fDepthBias));
		pDevice->m_pDevice->SetRenderState( D3DRS_ZWRITEENABLE, FALSE);

		pDevice->m_pDevice->SetTransform( D3DTS_TEXTURE0, &m_vSHADOWTRANS);
		pDevice->m_pDevice->SetTexture( 0, m_pSHADOWTEX);

		if( pDevice->m_vCAPS.MaxVertexIndex > 0x0000FFFF )
		{
			if( pDevice->m_vCAPS.MaxPrimitiveCount < nTotal )
			{
				for(auto i=0; i<INT(m_vDETAIL.size()); i++)
				{
					pDevice->m_pDevice->DrawIndexedPrimitive(
						D3DPT_TRIANGLELIST,
						0, 0, nCount,
						m_vSTART[i],
						m_vCOUNT[i]);
				}
			}
			else
			{
				pDevice->m_pDevice->DrawIndexedPrimitive(
					D3DPT_TRIANGLELIST,
					0, 0, nCount,
					0, nTotal);
			}
		}
		else
		{
			for(auto i=0; i<INT(m_vDETAIL.size()); i++)
				for( int j=0; j<9; j++)
				{
					pDevice->m_pDevice->DrawIndexedPrimitive(
						D3DPT_TRIANGLELIST,
						j * nLength, 0,
						nCount - j * nLength,
						m_vSTART[i * 9 + j],
						m_vCOUNT[i * 9 + j]);
				}
		}
	}
	fDepthBias = EXTBIAS_BASE;

	pDevice->m_pDevice->SetRenderState( D3DRS_DEPTHBIAS, *((LPDWORD) &fDepthBias));
	pDevice->m_pDevice->SetRenderState( D3DRS_ZWRITEENABLE, TRUE);
	pDevice->m_pDevice->SetVertexShader(NULL);
	pDevice->m_pDevice->SetPixelShader(NULL);
}

#define GRASS_TILES		8		// tiles along a patch

void CTachyonHUGEMAP::RenderGRASS( LPTRENDERDEVICE pDevice)
{
	D3DXVECTOR3 vCENTER;
	FLOAT fDensity = 0.0f;
	FLOAT fRadius = 0.0f;
	FLOAT fCover = 0.0f;
	FLOAT fCoverRadius = 0.0f;

	if(!m_pGEOTEX)
		return;
	if(!pDevice->GetGrassArea( &vCENTER, &fRadius, &fDensity))
		fRadius = fDensity = 0.0f;
	if(!pDevice->GetCoverArea( &vCENTER, &fCoverRadius, &fCover))
		fCoverRadius = fCover = 0.0f;
	fRadius = max( fRadius, fCoverRadius);
	if( fRadius <= 0.0f )
		return;

	if( fDensity != m_fGrassDensity || fCover != m_fCoverDensity )
	{
		m_fGrassDensity = fDensity;
		m_fCoverDensity = fCover;
		m_mapGRASS.clear();
	}

	FLOAT fPatch = FLOAT(GRASS_TILES * m_nTileLength);
	int nRange = INT(fRadius / fPatch) + 1;
	int nX = INT(floorf(vCENTER.x / fPatch));
	int nZ = INT(floorf(vCENTER.z / fPatch));

	// Patches left far behind.
	for( map<DWORD, TGRASSPATCH>::iterator it = m_mapGRASS.begin(); it != m_mapGRASS.end(); )
	{
		int nPatchX = INT(LOWORD((*it).first));
		int nPatchZ = INT(HIWORD((*it).first));

		if( abs(nPatchX - nX) > nRange + 2 || abs(nPatchZ - nZ) > nRange + 2 )
			it = m_mapGRASS.erase(it);
		else
			it++;
	}

	// The nearest first, some new ones a frame.
	int nBuild = 6;

	for( int nRing=0; nRing<=nRange; nRing++)
		for( int i=nZ-nRing; i<=nZ+nRing; i++)
			for( int j=nX-nRing; j<=nX+nRing; j++)
			{
				if( (abs(i - nZ) != nRing && abs(j - nX) != nRing) || i < 0 || j < 0 )
					continue;

				DWORD dwKEY = MAKELONG( j, i);
				map<DWORD, TGRASSPATCH>::iterator finder = m_mapGRASS.find(dwKEY);

				if( finder == m_mapGRASS.end() )
				{
					TGRASSPATCH vPATCH;

					if( nBuild <= 0 || !BuildGRASS( pDevice, &vPATCH, j * GRASS_TILES, i * GRASS_TILES) )
						continue;

					nBuild--;
					finder = m_mapGRASS.insert( map<DWORD, TGRASSPATCH>::value_type( dwKEY, vPATCH)).first;
				}

				TGRASSPATCH& vPATCH = (*finder).second;
				if(!vPATCH.m_vTUFT.empty())
					pDevice->AddGrass( &vPATCH.m_vTUFT[0], UINT(vPATCH.m_vTUFT.size()), vPATCH.m_vCENTER, vPATCH.m_fRadius);
				for( BYTE k=0; k<TGROUNDCOVER_COUNT; k++)
					if(!vPATCH.m_vCOVER[k].empty())
						pDevice->AddCover( k, &vPATCH.m_vCOVER[k][0], UINT(vPATCH.m_vCOVER[k].size()), vPATCH.m_vCENTER, vPATCH.m_fRadius);
			}
}

// The grass textures are told by their color: about as much green as red and little blue.
// Stone has more blue, sand and earth have more red.
const FLOAT *CTachyonHUGEMAP::GetGrassColor( LPTRENDERDEVICE pDevice,
											 WORD wTileID)
{
	map<WORD, D3DXVECTOR4>::iterator finder = m_mapGRASSCOLOR.find(wTileID);

	if( finder == m_mapGRASSCOLOR.end() )
	{
		D3DXVECTOR4 vCOLOR( 0.0f, 0.0f, 0.0f, 0.0f);

		if( wTileID < m_vDETAILDATA.size() && m_vDETAILDATA[wTileID] &&
			pDevice->GetTextureColor( m_vDETAILDATA[wTileID]->GetTexture(), (FLOAT *) &vCOLOR) &&
			vCOLOR.y > 0.02f && vCOLOR.z < vCOLOR.y * 0.52f )
			vCOLOR.w = min( max( (vCOLOR.y / max( vCOLOR.x, 0.01f) - 0.82f) / 0.16f, 0.0f), 1.0f);

		finder = m_mapGRASSCOLOR.insert( map<WORD, D3DXVECTOR4>::value_type( wTileID, vCOLOR)).first;
	}

	return (const FLOAT *) &(*finder).second;
}

// Whether most of a ground texture is grass.
BYTE CTachyonHUGEMAP::IsGrassTexture( LPTRENDERDEVICE pDevice,
									  LPTEXTURESET pTEX)
{
	map<LPVOID, BYTE>::iterator finder = m_mapGRASSTEX.find(pTEX);

	if( finder == m_mapGRASSTEX.end() )
	{
		BYTE bGrass = FALSE;

		for( WORD i=0; i<WORD(m_vDETAILDATA.size()); i++)
			if( m_vDETAILDATA[i] == pTEX )
			{
				bGrass = GetGrassColor( pDevice, i)[3] > 0.5f;
				break;
			}
		finder = m_mapGRASSTEX.insert( map<LPVOID, BYTE>::value_type( pTEX, bGrass)).first;
	}

	return (*finder).second;
}

static bool CompareTUFT( const TGRASSTUFT& a, const TGRASSTUFT& b)
{
	return a.m_fRank < b.m_fRank;
}

// The layers of a tile in the order they are drawn: its own, then those of the neighbours
// blended over it, with the alpha of the four corners. 0 where there is none.
int CTachyonHUGEMAP::GetTileLayers( LPTRENDERDEVICE pDevice,
									int nX,
									int nZ,
									const FLOAT **pLAYER,
									FLOAT (*pALPHA)[4])
{
	int nLength = m_nUnitLength / m_nCellCount;
	int nCellX = nX / nLength - m_nCellX;
	int nCellZ = nZ / nLength - m_nCellZ;

	if( nX < 0 || nZ < 0 || nCellX < 0 || nCellX > 2 || nCellZ < 0 || nCellZ > 2 )
		return 0;

	BYTE bINDEX = m_bINDEX[nCellZ * 3 + nCellX];
	if( bINDEX == 0xFF )
		return 0;

	WORD wOWN = FindDetailID( nX, nZ);
	if( wOWN == TILE_NULL || GetRegionID( nX, nZ) == BLANK_REGION )
		return 0;
	wOWN &= TILE_MASK;

	int nLocalX = nX % nLength;
	int nLocalZ = nZ % nLength;
	int nLayer = 1;

	pLAYER[0] = GetGrassColor( pDevice, wOWN);
	for( int k=0; k<4; k++)
		pALPHA[0][k] = 1.0f;

	for( MAPDWORD::iterator it = m_mapDIFFUSEINDEX.upper_bound(DWORD(wOWN)); it != m_mapDIFFUSEINDEX.end() && (*it).first != TILE_NULL && nLayer < 8; it++)
	{
		DWORD dwBUF = (*it).second;

		if( LPWORD(m_vBLENDTILE[dwBUF])[(bINDEX * nLength + nLocalZ) * nLength + nLocalX] != WORD((*it).first) )
			continue;

		LPDWORD pBUF = LPDWORD(m_vDIFFUSEBUF[dwBUF]) + (bINDEX * (nLength + 1) + nLocalZ) * (nLength + 1) + nLocalX;
		pALPHA[nLayer][0] = FLOAT(pBUF[0] >> 24) / 255.0f;
		pALPHA[nLayer][1] = FLOAT(pBUF[1] >> 24) / 255.0f;
		pALPHA[nLayer][2] = FLOAT(pBUF[nLength + 1] >> 24) / 255.0f;
		pALPHA[nLayer][3] = FLOAT(pBUF[nLength + 2] >> 24) / 255.0f;
		pLAYER[nLayer] = GetGrassColor( pDevice, WORD((*it).first));
		nLayer++;
	}

	return nLayer;
}

static FLOAT SmoothStep( FLOAT fMin, FLOAT fMax, FLOAT f)
{
	f = min( max( (f - fMin) / (fMax - fMin), 0.0f), 1.0f);
	return f * f * (3.0f - 2.0f * f);
}

// Sends the ground around the camera to the world effects, some patches a frame.
void CTachyonHUGEMAP::RenderGROUND( LPTRENDERDEVICE pDevice)
{
	D3DXVECTOR3 vCENTER;
	DWORD dwID = m_pGEOTEX ? pDevice->GetGroundArea(&vCENTER) : 0;

	if(!dwID)
		return;
	if( dwID != m_dwGroundID )
	{
		m_dwGroundID = dwID;
		memset( m_vGROUNDKEY, 0xFF, sizeof(m_vGROUNDKEY));
	}

	FLOAT fTile = FLOAT(m_nTileLength);
	int nCX = INT(floorf(vCENTER.x / (8.0f * fTile)));
	int nCZ = INT(floorf(vCENTER.z / (8.0f * fTile)));
	int nLength = m_nUnitLength / m_nCellCount;
	int nBuild = 3;

	for( int nRing=0; nRing<=3 && nBuild; nRing++)
		for( int i=nCZ-nRing; i<=nCZ+nRing && nBuild; i++)
			for( int j=nCX-nRing; j<=nCX+nRing && nBuild; j++)
			{
				if( (abs(i - nCZ) != nRing && abs(j - nCX) != nRing) || i < 1 || j < 1 )
					continue;

				DWORD dwKEY = MAKELONG( j, i);
				DWORD& dwHAS = m_vGROUNDKEY[(i & 7) * 8 + (j & 7)];
				if( dwHAS == dwKEY )
					continue;

				BYTE bLoaded = TRUE;
				for( int k=0; k<4; k++)
				{
					int nCellX = (j * 8 + ((k & 1) ? 9 : -2)) / nLength - m_nCellX;
					int nCellZ = (i * 8 + ((k & 2) ? 9 : -2)) / nLength - m_nCellZ;
					if( nCellX < 0 || nCellX > 2 || nCellZ < 0 || nCellZ > 2 || m_bINDEX[nCellZ * 3 + nCellX] == 0xFF )
						bLoaded = FALSE;
				}
				D3DLOCKED_RECT vGEO;
				if( !bLoaded || FAILED(m_pGEOTEX->LockRect( 0, &vGEO, NULL, D3DLOCK_READONLY)) )
					continue;

				FLOAT vDATA[8 * 8 * 4];
				for( int z=0; z<8; z++)
					for( int x=0; x<8; x++)
					{
						TROCKCORNER vCORNER;
						GetRockCorner( pDevice, vGEO, j * 8 + x, i * 8 + z, &vCORNER);
						FLOAT *p = &vDATA[(z * 8 + x) * 4];
						p[0] = vCORNER.m_vSOIL[0];
						p[1] = vCORNER.m_vSOIL[1];
						p[2] = vCORNER.m_vSOIL[2];
						p[3] = vCORNER.m_vPOS.y;
					}
				m_pGEOTEX->UnlockRect(0);

				pDevice->SetGround( j * 8, i * 8, vDATA, fTile);
				dwHAS = dwKEY;
				nBuild--;
			}
}

// The least and the most of each place and those up to nRadius away along one direction.
static void SpreadHeight( FLOAT *p, int nStep, int nRadius, BYTE bMax)
{
	FLOAT v[TMIST_SIZE];

	for( int i=0; i<TMIST_SIZE; i++)
	{
		v[i] = TMIN_HEIGHT;
		for( int j=max( i - nRadius, 0); j<=min( i + nRadius, TMIST_SIZE - 1); j++)
		{
			FLOAT f = p[j * nStep];
			if( f > TMIN_HEIGHT && (v[i] <= TMIN_HEIGHT || (bMax ? f > v[i] : f < v[i])) )
				v[i] = f;
		}
	}
	for( int i=0; i<TMIST_SIZE; i++)
		p[i * nStep] = v[i];
}

static void BlurHeight( FLOAT *p, int nStep, int nRadius)
{
	FLOAT v[TMIST_SIZE];

	for( int i=0; i<TMIST_SIZE; i++)
	{
		FLOAT fSum = 0.0f;
		int nCount = 0;
		for( int j=max( i - nRadius, 0); j<=min( i + nRadius, TMIST_SIZE - 1); j++)
			if( p[j * nStep] > TMIN_HEIGHT )
			{
				fSum += p[j * nStep];
				nCount++;
			}
		v[i] = nCount ? fSum / nCount : TMIN_HEIGHT;
	}
	for( int i=0; i<TMIST_SIZE; i++)
		p[i * nStep] = v[i];
}

// Sends the lie of the land around the camera to the world effects, anew every 32 units.
void CTachyonHUGEMAP::RenderMIST( LPTRENDERDEVICE pDevice)
{
	D3DXVECTOR3 vCENTER;
	DWORD dwID = pDevice->GetMistArea(&vCENTER);
	if(!dwID)
		return;

	int nX = (INT(floorf(vCENTER.x / 32.0f)) * 32) - TMIST_SIZE * TMIST_STEP / 2;
	int nZ = (INT(floorf(vCENTER.z / 32.0f)) * 32) - TMIST_SIZE * TMIST_STEP / 2;
	DWORD dwNow = GetTickCount();
	if( dwID == m_dwMistID && nX == m_nMistX && nZ == m_nMistZ && (!m_bMistHole || dwNow - m_dwMistTick < 1000) )
		return;

	m_dwMistID = dwID;
	m_dwMistTick = dwNow;
	m_nMistX = nX;
	m_nMistZ = nZ;
	m_bMistHole = FALSE;

	static FLOAT vLOW[TMIST_SIZE * TMIST_SIZE];
	static FLOAT vHIGH[TMIST_SIZE * TMIST_SIZE];
	static FLOAT vGROUND[TMIST_SIZE * TMIST_SIZE];
	static FLOAT vDATA[TMIST_SIZE * TMIST_SIZE * 4];
	FLOAT fCell = FLOAT(m_nUnitLength / m_nCellCount * m_nTileLength);

	for( int i=0; i<TMIST_SIZE; i++)
		for( int j=0; j<TMIST_SIZE; j++)
		{
			FLOAT fX = FLOAT(nX + j * TMIST_STEP) + 0.5f * TMIST_STEP;
			FLOAT fZ = FLOAT(nZ + i * TMIST_STEP) + 0.5f * TMIST_STEP;
			int nCellX = INT(floorf(fX / fCell)) - m_nCellX;
			int nCellZ = INT(floorf(fZ / fCell)) - m_nCellZ;
			FLOAT fHeight = TMIN_HEIGHT;

			if( nCellX >= 0 && nCellX <= 2 && nCellZ >= 0 && nCellZ <= 2 && m_bINDEX[nCellZ * 3 + nCellX] != 0xFF )
				fHeight = GetHeight( fX, 0.0f, fZ);
			else
				m_bMistHole = TRUE;
			vLOW[i * TMIST_SIZE + j] = vHIGH[i * TMIST_SIZE + j] = vGROUND[i * TMIST_SIZE + j] = fHeight;
		}

	for( int nPass=0; nPass<4; nPass++)
		for( int i=0; i<TMIST_SIZE; i++)
		{
			int nStep = (nPass & 1) ? TMIST_SIZE : 1;
			int nFrom = (nPass & 1) ? i : i * TMIST_SIZE;

			if( nPass < 2 )
			{
				SpreadHeight( &vLOW[nFrom], nStep, 4, FALSE);
				SpreadHeight( &vHIGH[nFrom], nStep, 6, TRUE);
			}
			else
			{
				BlurHeight( &vLOW[nFrom], nStep, 3);
				BlurHeight( &vLOW[nFrom], nStep, 2);
				BlurHeight( &vHIGH[nFrom], nStep, 4);
			}
		}

	for( int i=0; i<TMIST_SIZE * TMIST_SIZE; i++)
	{
		vDATA[i * 4] = vLOW[i];
		vDATA[i * 4 + 1] = max( vHIGH[i] - vLOW[i], 0.0f);
		vDATA[i * 4 + 2] = vGROUND[i];
		vDATA[i * 4 + 3] = 0.0f;
	}
	pDevice->SetMist( nX, nZ, vDATA);
}

// Stones, leaves and twigs where no grass grows. Grey ground is stony, brown ground has leaves
// and twigs, sand has few of all.
void CTachyonHUGEMAP::BuildCOVER( LPTRENDERDEVICE pDevice,
								  const D3DLOCKED_RECT& vGEO,
								  TGRASSPATCH *pPATCH,
								  int nTileX,
								  int nTileZ)
{
	FLOAT fTile = FLOAT(m_nTileLength);
	int nLength = m_nUnitLength / m_nCellCount;
	DWORD dwSeed = DWORD(nTileX) * 83492791 ^ DWORD(nTileZ) * 73856093 ^ 0x5bd1e995;
	#define COVER_RAND (dwSeed = dwSeed * 1664525 + 1013904223, FLOAT(dwSeed >> 8) / 16777216.0f)

	// At most this many on a square unit, of all kinds.
	int nTry = INT(9.0f * m_fCoverDensity * fTile * fTile + 0.5f);

	for( int i=0; i<GRASS_TILES; i++)
		for( int j=0; j<GRASS_TILES; j++)
		{
			int nX = nTileX + j;
			int nZ = nTileZ + i;
			const FLOAT *vLAYER[8];
			FLOAT vALPHA[8][4];
			int nLayer = GetTileLayers( pDevice, nX, nZ, vLAYER, vALPHA);
			BYTE bBare = FALSE;

			for( int l=0; l<nLayer; l++)
				if( vLAYER[l][3] < 0.9f )
					bBare = TRUE;
			if(!bBare)
				continue;

			FLOAT fBaseX = FLOAT(nX) * fTile;
			FLOAT fBaseZ = FLOAT(nZ) * fTile;
			FLOAT fH0 = GetHeight( fBaseX + 0.01f, 0.0f, fBaseZ + 0.01f);
			FLOAT fHX = GetHeight( fBaseX + fTile * 0.99f, 0.0f, fBaseZ + 0.01f) - fH0;
			FLOAT fHZ = GetHeight( fBaseX + 0.01f, 0.0f, fBaseZ + fTile * 0.99f) - fH0;
			if( sqrtf( fHX * fHX + fHZ * fHZ) > fTile * 0.75f )
				continue;

			int nGeoX = min( max( (nX - m_nCellX * nLength) * m_nTextureSize / m_nUnitLength, 0), m_nTextureSize - 1);
			int nGeoZ = min( max( (nZ - m_nCellZ * nLength) * m_nTextureSize / m_nUnitLength, 0), m_nTextureSize - 1);
			WORD wTEXEL = LPWORD(LPBYTE(vGEO.pBits) + nGeoZ * vGEO.Pitch)[nGeoX];
			FLOAT vLIGHT[3] = { FLOAT((wTEXEL >> 11) & 0x1F) / 31.0f, FLOAT((wTEXEL >> 5) & 0x3F) / 63.0f, FLOAT(wTEXEL & 0x1F) / 31.0f };

			for( int k=0; k<nTry; k++)
			{
				FLOAT fX = COVER_RAND;
				FLOAT fZ = COVER_RAND;
				FLOAT fKind = COVER_RAND;
				FLOAT fSize = COVER_RAND;
				FLOAT fTint = COVER_RAND;
				FLOAT fHue = COVER_RAND;
				FLOAT fRank = COVER_RAND;
				FLOAT fHere = COVER_RAND;
				FLOAT vWEIGHT[4] = { (1.0f - fX) * (1.0f - fZ), fX * (1.0f - fZ), (1.0f - fX) * fZ, fX * fZ };
				FLOAT vCOLOR[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

				for( int l=0; l<nLayer; l++)
				{
					FLOAT fAlpha = 0.0f;
					for( int m=0; m<4; m++)
						fAlpha += vALPHA[l][m] * vWEIGHT[m];
					for( int m=0; m<4; m++)
						vCOLOR[m] += (vLAYER[l][m] - vCOLOR[m]) * fAlpha;
				}

				FLOAT fLuma = vCOLOR[0] * 0.3f + vCOLOR[1] * 0.59f + vCOLOR[2] * 0.11f;
				FLOAT fGrey = SmoothStep( 0.45f, 0.85f, vCOLOR[2] / max( vCOLOR[0], 0.01f));
				FLOAT fSand = SmoothStep( 0.52f, 0.68f, fLuma);
				FLOAT x = fBaseX + fX * fTile;
				FLOAT z = fBaseZ + fZ * fTile;

				// They lie in groups.
				FLOAT fGroup = 0.5f + 0.5f * sinf( x * 0.61f + 1.7f * sinf(z * 0.23f)) * sinf( z * 0.53f + 1.3f * sinf(x * 0.31f));
				FLOAT vSHARE[4] = {
					(0.10f + 0.20f * fGrey) * (0.35f + fGroup),
					(0.08f + 0.12f * fGrey) * (0.35f + fGroup),
					(0.34f - 0.26f * fGrey) * (0.4f + 1.1f * (1.0f - fGroup)),
					(0.085f - 0.06f * fGrey) * (0.4f + 1.1f * (1.0f - fGroup)) };
				FLOAT fAll = (1.0f - vCOLOR[3]) * (1.0f - 0.8f * fSand);
				if( fHere >= fAll )
					continue;

				int nKind = 0;
				while( nKind < TGROUNDCOVER_COUNT && fKind >= vSHARE[nKind] )
					fKind -= vSHARE[nKind++];
				if( nKind == TGROUNDCOVER_COUNT )
					continue;

				TGRASSTUFT vTUFT;
				FLOAT vHUE[3];
				if( nKind <= TGROUNDCOVER_FLATSTONE )
				{
					// Many small ones, few large ones.
					FLOAT s = fSize * fSize;
					vTUFT.m_fHeight = nKind ? 0.035f + 0.16f * s * s : 0.030f + 0.20f * s * s * s;
					for( int m=0; m<3; m++)
						vHUE[m] = (vCOLOR[m] * 0.45f + fLuma * 0.55f) * (0.95f + 0.55f * fTint);
				}
				else if( nKind == TGROUNDCOVER_LEAF )
				{
					static const FLOAT vLEAF[4][3] = { { 0.46f, 0.30f, 0.12f }, { 0.36f, 0.22f, 0.10f }, { 0.52f, 0.41f, 0.15f }, { 0.30f, 0.33f, 0.12f } };
					const FLOAT *pLEAF = vLEAF[min( INT(fHue * 4.0f), 3)];
					vTUFT.m_fHeight = 0.09f + 0.09f * fSize;
					FLOAT fBright = max( min( fLuma / 0.32f, 1.25f), 0.45f) * (0.75f + 0.5f * fTint);
					for( int m=0; m<3; m++)
						vHUE[m] = (pLEAF[m] * 0.75f + vCOLOR[m] * 0.25f) * fBright;
				}
				else
				{
					vTUFT.m_fHeight = 0.30f + 0.65f * fSize * fSize;
					FLOAT fBright = max( min( fLuma / 0.32f, 1.2f), 0.5f) * (0.7f + 0.5f * fTint);
					vHUE[0] = 0.33f * fBright;
					vHUE[1] = 0.24f * fBright;
					vHUE[2] = 0.15f * fBright;
				}

				vTUFT.m_vPOS = D3DXVECTOR3( x, GetHeight( x, 0.0f, z), z);
				for( int m=0; m<3; m++)
					vTUFT.m_vCOLOR[m] = vHUE[m] * vLIGHT[m];

				// The large ones are seen from farther away.
				vTUFT.m_fRank = nKind == TGROUNDCOVER_LEAF ? fRank : max( fRank * (1.0f - fSize * fSize * 0.8f), 0.0f);
				pPATCH->m_vCOVER[nKind].push_back(vTUFT);
			}
		}
	#undef COVER_RAND

	for( int k=0; k<TGROUNDCOVER_COUNT; k++)
		sort( pPATCH->m_vCOVER[k].begin(), pPATCH->m_vCOVER[k].end(), CompareTUFT);
}

// Rock where the ground is steep: soon on bare ground, later on grass.
void CTachyonHUGEMAP::RenderROCK( LPTRENDERDEVICE pDevice)
{
	D3DXVECTOR3 vCENTER;
	FLOAT fRadius;

	if( !m_pGEOTEX || !pDevice->GetRockArea( &vCENTER, &fRadius) )
		return;

	FLOAT fTile = FLOAT(m_nTileLength);
	FLOAT fPatch = FLOAT(TROCK_TILES) * fTile;
	int nLength = m_nUnitLength / m_nCellCount;
	int nRange = INT(fRadius / fPatch) + 1;
	int nCX = INT(floorf(vCENTER.x / fPatch));
	int nCZ = INT(floorf(vCENTER.z / fPatch));
	int nBuild = 6;

	for( int nRing=0; nRing<=nRange; nRing++)
		for( int i=nCZ-nRing; i<=nCZ+nRing; i++)
			for( int j=nCX-nRing; j<=nCX+nRing; j++)
			{
				if( (abs(i - nCZ) != nRing && abs(j - nCX) != nRing) || i < 1 || j < 1 )
					continue;

				FLOAT fDX = (FLOAT(j) + 0.5f) * fPatch - vCENTER.x;
				FLOAT fDZ = (FLOAT(i) + 0.5f) * fPatch - vCENTER.z;
				if( fDX * fDX + fDZ * fDZ > fRadius * fRadius )
					continue;

				UINT64 qwPATCH = (UINT64(m_dwID) << 32) | (UINT64(i) << 16) | UINT64(j);
				if( pDevice->DrawRock( qwPATCH, NULL, fTile) || nBuild <= 0 )
					continue;

				// Only on ground that is loaded, with the tiles around it.
				int nX0 = j * TROCK_TILES;
				int nZ0 = i * TROCK_TILES;
				BYTE bLoaded = TRUE;
				for( int k=0; k<4; k++)
				{
					int nCellX = (nX0 + ((k & 1) ? TROCK_TILES + 2 : -2)) / nLength - m_nCellX;
					int nCellZ = (nZ0 + ((k & 2) ? TROCK_TILES + 2 : -2)) / nLength - m_nCellZ;
					if( nCellX < 0 || nCellX > 2 || nCellZ < 0 || nCellZ > 2 || m_bINDEX[nCellZ * 3 + nCellX] == 0xFF )
						bLoaded = FALSE;
				}
				D3DLOCKED_RECT vGEO;
				if( !bLoaded || FAILED(m_pGEOTEX->LockRect( 0, &vGEO, NULL, D3DLOCK_READONLY)) )
					continue;

				TROCKCORNER vCORNER[(TROCK_TILES + 3) * (TROCK_TILES + 3)];
				for( int z=0; z<TROCK_TILES + 3; z++)
					for( int x=0; x<TROCK_TILES + 3; x++)
						GetRockCorner( pDevice, vGEO, nX0 + x - 1, nZ0 + z - 1, &vCORNER[z * (TROCK_TILES + 3) + x]);
				m_pGEOTEX->UnlockRect(0);

				pDevice->DrawRock( qwPATCH, vCORNER, fTile);
				nBuild--;
			}
}

void CTachyonHUGEMAP::GetRockCorner( LPTRENDERDEVICE pDevice,
									 const D3DLOCKED_RECT& vGEO,
									 int nX,
									 int nZ,
									 TROCKCORNER *pCORNER)
{
	FLOAT fTile = FLOAT(m_nTileLength);
	FLOAT fX = FLOAT(nX) * fTile;
	FLOAT fZ = FLOAT(nZ) * fTile;
	int nLength = m_nUnitLength / m_nCellCount;

	pCORNER->m_vPOS = D3DXVECTOR3( fX, GetHeight( fX, 0.0f, fZ), fZ);
	pCORNER->m_vNORMAL = D3DXVECTOR3(
		GetHeight( fX - fTile, 0.0f, fZ) - GetHeight( fX + fTile, 0.0f, fZ),
		2.0f * fTile,
		GetHeight( fX, 0.0f, fZ - fTile) - GetHeight( fX, 0.0f, fZ + fTile));
	FLOAT fSlope = sqrtf( pCORNER->m_vNORMAL.x * pCORNER->m_vNORMAL.x + pCORNER->m_vNORMAL.z * pCORNER->m_vNORMAL.z) / (2.0f * fTile);
	D3DXVec3Normalize( &pCORNER->m_vNORMAL, &pCORNER->m_vNORMAL);

	// The ground there: the four tiles around it, each at its corner.
	FLOAT vSOIL[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	FLOAT vBARE[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	int nCount = 0;

	for( int k=0; k<4; k++)
	{
		const FLOAT *vLAYER[8];
		FLOAT vALPHA[8][4];
		FLOAT vCOLOR[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		int nLayer = GetTileLayers( pDevice, nX - (k & 1), nZ - (k >> 1), vLAYER, vALPHA);

		if(!nLayer)
			continue;
		for( int l=0; l<nLayer; l++)
		{
			for( int m=0; m<4; m++)
				vCOLOR[m] += (vLAYER[l][m] - vCOLOR[m]) * vALPHA[l][k];

			FLOAT fBare = (1.0f - vLAYER[l][3]) * (l ? vALPHA[l][k] : 0.05f);
			for( int m=0; m<3; m++)
				vBARE[m] += vLAYER[l][m] * fBare;
			vBARE[3] += fBare;
		}
		for( int m=0; m<4; m++)
			vSOIL[m] += vCOLOR[m];
		nCount++;
	}

	int nTexX = min( max( (nX - m_nCellX * nLength) * m_nTextureSize / m_nUnitLength, 0), m_nTextureSize - 1);
	int nTexZ = min( max( (nZ - m_nCellZ * nLength) * m_nTextureSize / m_nUnitLength, 0), m_nTextureSize - 1);
	WORD wTEXEL = LPWORD(LPBYTE(vGEO.pBits) + nTexZ * vGEO.Pitch)[nTexX];
	FLOAT vLIGHT[3] = {
		FLOAT((wTEXEL >> 11) & 0x1F) / 31.0f,
		FLOAT((wTEXEL >> 5) & 0x3F) / 63.0f,
		FLOAT(wTEXEL & 0x1F) / 31.0f };

	for( int m=0; m<4 && nCount; m++)
		vSOIL[m] /= FLOAT(nCount);

	// Rock takes the color of the bare ground around, paler; grey where there is only grass.
	static const FLOAT vGREY[3] = { 0.46f, 0.39f, 0.27f };
	FLOAT fKnown = min( vBARE[3], 1.0f);
	FLOAT vROCK[3];
	for( int m=0; m<3; m++)
		vROCK[m] = vBARE[3] > 0.001f ? vBARE[m] / vBARE[3] * fKnown + vGREY[m] * (1.0f - fKnown) : vGREY[m];
	FLOAT fLuma = vROCK[0] * 0.3f + vROCK[1] * 0.59f + vROCK[2] * 0.11f;

	for( int m=0; m<3; m++)
	{
		pCORNER->m_vROCK[m] = (vROCK[m] * 0.6f + fLuma * 0.4f) * 1.25f * vLIGHT[m];
		pCORNER->m_vSOIL[m] = vSOIL[m] * vLIGHT[m];
	}

	pCORNER->m_fRock = nCount < 4 ? 0.0f : max(
		(1.0f - vSOIL[3]) * SmoothStep( 0.45f, 0.75f, fSlope),
		SmoothStep( 0.70f, 1.10f, fSlope) * 0.85f);
}

// FALSE while the ground there is not loaded.
BYTE CTachyonHUGEMAP::BuildGRASS( LPTRENDERDEVICE pDevice,
								  TGRASSPATCH *pPATCH,
								  int nTileX,
								  int nTileZ)
{
	int nLength = m_nUnitLength / m_nCellCount;
	int nCellX = nTileX / nLength - m_nCellX;
	int nCellZ = nTileZ / nLength - m_nCellZ;

	if( nCellX < 0 || nCellX > 2 || nCellZ < 0 || nCellZ > 2 )
		return FALSE;

	BYTE bINDEX = m_bINDEX[nCellZ * 3 + nCellX];
	if( bINDEX == 0xFF )
		return FALSE;

	D3DLOCKED_RECT vGEO;
	if(FAILED(m_pGEOTEX->LockRect( 0, &vGEO, NULL, D3DLOCK_READONLY)))
		return FALSE;

	FLOAT fTile = FLOAT(m_nTileLength);
	FLOAT fPatch = FLOAT(GRASS_TILES) * fTile;
	FLOAT fMinY = 1.0e6f;
	FLOAT fMaxY = -1.0e6f;

	// The same grass every time: the numbers start from the place.
	DWORD dwSeed = DWORD(nTileX) * 73856093 ^ DWORD(nTileZ) * 19349663;
	#define GRASS_RAND (dwSeed = dwSeed * 1664525 + 1013904223, FLOAT(dwSeed >> 8) / 16777216.0f)

	int nTuft = INT(m_fGrassDensity * fTile * fTile + 0.5f);
	int nSide = max( INT(ceilf(sqrtf(FLOAT(nTuft)))), 1);

	for( int i=0; i<GRASS_TILES; i++)
		for( int j=0; j<GRASS_TILES; j++)
		{
			int nX = nTileX + j;
			int nZ = nTileZ + i;
			const FLOAT *vLAYER[8];
			FLOAT vALPHA[8][4];
			int nLayer = GetTileLayers( pDevice, nX, nZ, vLAYER, vALPHA);
			BYTE bGrass = FALSE;

			for( int l=0; l<nLayer; l++)
				if( vLAYER[l][3] > 0.0f )
					bGrass = TRUE;

			if(!bGrass)
				continue;

			// No grass on rock faces.
			FLOAT fBaseX = FLOAT(nX) * fTile;
			FLOAT fBaseZ = FLOAT(nZ) * fTile;
			FLOAT fH0 = GetHeight( fBaseX + 0.01f, 0.0f, fBaseZ + 0.01f);
			FLOAT fHX = GetHeight( fBaseX + fTile * 0.99f, 0.0f, fBaseZ + 0.01f) - fH0;
			FLOAT fHZ = GetHeight( fBaseX + 0.01f, 0.0f, fBaseZ + fTile * 0.99f) - fH0;
			FLOAT fSlope = sqrtf( fHX * fHX + fHZ * fHZ) / fTile;

			if( fSlope > 1.1f )
				continue;

			int nGeoX = (nX - m_nCellX * nLength) * m_nTextureSize / m_nUnitLength;
			int nGeoZ = (nZ - m_nCellZ * nLength) * m_nTextureSize / m_nUnitLength;
			int nGeoX1 = min( nGeoX + 1, m_nTextureSize - 1);
			int nGeoZ1 = min( nGeoZ + 1, m_nTextureSize - 1);
			WORD vTEXEL[4] = {
				LPWORD(LPBYTE(vGEO.pBits) + nGeoZ * vGEO.Pitch)[nGeoX],
				LPWORD(LPBYTE(vGEO.pBits) + nGeoZ * vGEO.Pitch)[nGeoX1],
				LPWORD(LPBYTE(vGEO.pBits) + nGeoZ1 * vGEO.Pitch)[nGeoX],
				LPWORD(LPBYTE(vGEO.pBits) + nGeoZ1 * vGEO.Pitch)[nGeoX1]};

			// One in each square of a grid, so they spread evenly.
			for( int k=0; k<nSide * nSide; k++)
			{
				FLOAT fX = (FLOAT(k % nSide) + GRASS_RAND) / FLOAT(nSide);
				FLOAT fZ = (FLOAT(k / nSide) + GRASS_RAND) / FLOAT(nSide);
				FLOAT fRand = GRASS_RAND;
				FLOAT fSize = GRASS_RAND;
				FLOAT fTint = GRASS_RAND;
				FLOAT fRank = GRASS_RAND;
				FLOAT vWEIGHT[4] = { (1.0f - fX) * (1.0f - fZ), fX * (1.0f - fZ), (1.0f - fX) * fZ, fX * fZ };

				if( GRASS_RAND * FLOAT(nSide * nSide) >= m_fGrassDensity * fTile * fTile )
					continue;

				FLOAT vCOLOR[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				for( int l=0; l<nLayer; l++)
				{
					FLOAT fAlpha = 0.0f;
					for( int m=0; m<4; m++)
						fAlpha += vALPHA[l][m] * vWEIGHT[m];
					for( int m=0; m<4; m++)
						vCOLOR[m] += (vLAYER[l][m] - vCOLOR[m]) * fAlpha;
				}

				FLOAT fCover = vCOLOR[3] * min( max( (1.1f - fSlope) / 0.4f, 0.0f), 1.0f);
				if( fRand >= fCover )
					continue;

				FLOAT vGROUND[3] = { 0.0f, 0.0f, 0.0f };
				for( int m=0; m<4; m++)
				{
					vGROUND[0] += FLOAT((vTEXEL[m] >> 11) & 0x1F) / 31.0f * vWEIGHT[m];
					vGROUND[1] += FLOAT((vTEXEL[m] >> 5) & 0x3F) / 63.0f * vWEIGHT[m];
					vGROUND[2] += FLOAT(vTEXEL[m] & 0x1F) / 31.0f * vWEIGHT[m];
				}

				TGRASSTUFT vTUFT;
				vTUFT.m_vPOS.x = fBaseX + fX * fTile;
				vTUFT.m_vPOS.z = fBaseZ + fZ * fTile;
				vTUFT.m_vPOS.y = GetHeight( vTUFT.m_vPOS.x, 0.0f, vTUFT.m_vPOS.z);
				vTUFT.m_fHeight = (0.65f + 0.6f * fSize) * (0.45f + 0.55f * fCover);
				for( int m=0; m<3; m++)
					vTUFT.m_vCOLOR[m] = vCOLOR[m] * vGROUND[m] * (0.88f + 0.24f * fTint);
				vTUFT.m_fRank = fRank;

				fMinY = min( fMinY, vTUFT.m_vPOS.y);
				fMaxY = max( fMaxY, vTUFT.m_vPOS.y);
				pPATCH->m_vTUFT.push_back(vTUFT);
			}
		}
	#undef GRASS_RAND

	if( m_fCoverDensity > 0.0f )
		BuildCOVER( pDevice, vGEO, pPATCH, nTileX, nTileZ);
	m_pGEOTEX->UnlockRect(0);
	for( int k=0; k<TGROUNDCOVER_COUNT; k++)
		for( size_t n=0; n<pPATCH->m_vCOVER[k].size(); n++)
		{
			fMinY = min( fMinY, pPATCH->m_vCOVER[k][n].m_vPOS.y);
			fMaxY = max( fMaxY, pPATCH->m_vCOVER[k][n].m_vPOS.y);
		}
	sort( pPATCH->m_vTUFT.begin(), pPATCH->m_vTUFT.end(), CompareTUFT);

	if( fMinY > fMaxY )
		fMinY = fMaxY = 0.0f;

	pPATCH->m_vCENTER = D3DXVECTOR3(
		FLOAT(nTileX) * fTile + fPatch / 2.0f,
		(fMinY + fMaxY) / 2.0f,
		FLOAT(nTileZ) * fTile + fPatch / 2.0f);
	pPATCH->m_fRadius = sqrtf( fPatch * fPatch / 2.0f + (fMaxY - fMinY) * (fMaxY - fMinY) / 4.0f) + 1.0f;

	return TRUE;
}

void CTachyonHUGEMAP::ResetVB( CD3DDevice *pDevice,
							   CD3DCamera *pCamera,
							   BYTE bCullView,
							   BYTE bTargetLOD)
{
	IPOINT vCENTER(
		INT((bTargetLOD ? pCamera->m_vTarget.x : pCamera->m_vPosition.x) / m_nTileLength),
		INT((bTargetLOD ? pCamera->m_vTarget.z : pCamera->m_vPosition.z) / m_nTileLength));

	IPOINT vPIVOT(
		INT(pCamera->m_vTarget.x / m_nTileLength),
		INT(pCamera->m_vTarget.z / m_nTileLength));

	FLOAT fRANGE = 0.0f;
	FLOAT fDIFF = 0.0f;
	FLOAT fDIR = 0.0f;

	MAPDWORD mapTILE;
	mapTILE.clear();

	if(bCullView)
	{
		D3DXVECTOR3 vDIR = pCamera->m_vTarget - pCamera->m_vPosition;

		if( !pCamera->IsOrthoCamera() && (vDIR.x != 0.0f || vDIR.z != 0.0f) )
		{
			fRANGE = pCamera->m_fFOV * pCamera->m_fWidth / pCamera->m_fHeight + D3DX_PI / 6.0f;
			fDIR = atan2f( vDIR.x, vDIR.z) - fRANGE / 2.0f;

			if( fDIR < -D3DX_PI )
				fDIR += 2.0f * D3DX_PI;

			fDIFF = fabs(m_fDIR - fDIR);
			if( fDIFF > D3DX_PI )
				fDIFF = 2.0f * D3DX_PI - fDIFF;
		}
		else
			bCullView = FALSE;
	}

	for( int i=0; i<9; i++)
		m_bUPDATE[i] = FALSE;

	if( abs(m_vPIVOT.m_nX - vPIVOT.m_nX) < 3 &&
		abs(m_vPIVOT.m_nY - vPIVOT.m_nY) < 3 &&
		fDIFF < D3DX_PI / 6.0f && !m_bResetVB )
		return;

	if( pDevice->m_vCAPS.MaxVertexIndex <= 0x0000FFFF )
	{
		int nMaxUnit = m_nMaxLength / 2;

		vCENTER.m_nX /= nMaxUnit;
		vCENTER.m_nY /= nMaxUnit;

		vCENTER.m_nX *= nMaxUnit;
		vCENTER.m_nY *= nMaxUnit;
	}

	m_vCENTER.m_dwID = vCENTER.m_dwID;
	m_vPIVOT.m_dwID = vPIVOT.m_dwID;
	m_fDIR = fDIR;
	m_bResetVB = FALSE;

	CheckVB( pDevice->m_pDevice, &m_vPIVOT);
	BuildBLOCKIDX(
		&mapTILE,
		&vCENTER,
		fRANGE,
		fDIR,
		bCullView);

	if( pDevice->m_vCAPS.MaxVertexIndex > 0x0000FFFF )
		ResetVB32( pDevice, &mapTILE, &vCENTER);
	else
		ResetVB16( pDevice, &mapTILE, &vCENTER);

	ResetTEX( pDevice->m_pDevice, &vCENTER);
	pCamera->Activate(TRUE);

	mapTILE.clear();
}

void CTachyonHUGEMAP::BuildBLOCKIDX( LPMAPDWORD pTILE,
									 LPIPOINT pCENTER,
									 FLOAT fRANGE,
									 FLOAT fDIR,
									 BYTE bCullView)
{
	m_nBlockCount = 0;

	for( int i=0; i<INT(m_vBLOCK.size()); i++)
		if((!bCullView || BLOCKInVIEW( m_vBLOCK[i], fDIR, fRANGE)) && IsValidBLOCK( m_vBLOCK[i], pCENTER))
		{
			IPOINT vPOINT(
				pCENTER->m_nX + m_vBLOCK[i]->m_vRECT.m_nLEFT,
				pCENTER->m_nY + m_vBLOCK[i]->m_vRECT.m_nTOP);
			WORD wTILE = TILE_NULL;

			if( m_vBLOCK[i]->Width() < 2 )
			{
				m_vBLOCK[i]->m_wTILE = FindDetailID(
					vPOINT.m_nX,
					vPOINT.m_nY);
				wTILE = m_vBLOCK[i]->m_wTILE == TILE_NULL ? TILE_NULL : m_vBLOCK[i]->m_wTILE & TILE_MASK;

				if( wTILE >= INT(m_vDETAILDATA.size()) || !m_vDETAILDATA[wTILE] )
				{
					m_vBLOCK[i]->m_wTILE = TILE_NULL;
					wTILE = TILE_NULL;
				}
			}

			if( pTILE->find(wTILE) == pTILE->end() )
				pTILE->insert( MAPDWORD::value_type( wTILE, 0));

			m_pBLOCK[m_nBlockCount] = m_vBLOCK[i];
			m_nBlockCount++;
		}
}

void CTachyonHUGEMAP::ResetVB32( CD3DDevice *pDevice,
								 LPMAPDWORD pTILE,
								 LPIPOINT pCENTER)
{
	MAPDWORD::iterator itTILE;

	m_vDIFFUSEID.clear();
	m_vDETAILS.clear();
	m_vDETAIL.clear();
	m_vBLEND.clear();
	m_vCOUNT.clear();

	m_vBSTART.clear();
	m_vSTART.clear();

	if(!pTILE->empty())
	{
		int nCount = m_nUnitLength / m_nCellCount;

		VECTORBLOCK vBLEND[TILE_MAX];
		DWORD vSTART[TILE_MAX];
		DWORD vINDEX[TILE_MAX];

		for( int i=0; i<INT(pTILE->size()); i++)
			vBLEND[i].clear();

		if( pTILE->find(TILE_NULL) != pTILE->end() )
		{
			m_vDETAILS.push_back(0.0f);
			m_vDETAIL.push_back(NULL);

			m_vDIFFUSEID.push_back(0);
			m_vBLEND.push_back(0);
			m_vCOUNT.push_back(0);
			vINDEX[TILE_MAX-1] = 0;
		}

		for( itTILE = pTILE->begin(); itTILE != pTILE->end(); itTILE++)
			if( (*itTILE).first != TILE_NULL )
			{
				MAPDWORD::iterator itDIFFUSE = m_mapDIFFUSEINDEX.find((*itTILE).first);

				m_vDETAILS.push_back(m_vDETAILSDATA[(*itTILE).first]);
				m_vDETAIL.push_back(m_vDETAILDATA[(*itTILE).first]);

				m_vDIFFUSEID.push_back(BYTE((*itDIFFUSE).second));
				m_vBLEND.push_back(0);
				m_vCOUNT.push_back(0);
				vINDEX[(*itTILE).first] = m_vDETAIL.size() - 1;
			}

		for(auto i=0; i<m_nBlockCount; i++)
		{
			LPBLOCK pRECT = m_pBLOCK[i];

			DWORD dwIndex = vINDEX[pRECT->m_wTILE == TILE_NULL ? (TILE_MAX-1) : (pRECT->m_wTILE) & TILE_MASK];
			SHORT nWIDTH = pRECT->Width();

			BYTE bREGION = GetRegionID(
				pCENTER->m_nX + pRECT->m_vRECT.m_nLEFT,
				pCENTER->m_nY + pRECT->m_vRECT.m_nTOP);

			if( nWIDTH > 1 || bREGION != BLANK_REGION )
			{
				m_vCOUNT[dwIndex] += INT(pRECT->m_vPOLY.size()) / 3;

				if( nWIDTH < 2 )
				{
					IPOINT vPOINT(
						pCENTER->m_nX + pRECT->m_vRECT.m_nLEFT,
						pCENTER->m_nY + pRECT->m_vRECT.m_nTOP);

					int nCellX = vPOINT.m_nX * m_nCellCount / m_nUnitLength - m_nCellX;
					int nCellZ = vPOINT.m_nY * m_nCellCount / m_nUnitLength - m_nCellZ;
					BYTE bINDEX = m_bINDEX[nCellZ * 3 + nCellX];

					if( bINDEX != 0xFF )
					{
						nCellX += m_nCellX;
						nCellZ += m_nCellZ;

						nCellX *= nCount;
						nCellZ *= nCount;

						vPOINT.m_nX -= nCellX;
						vPOINT.m_nY -= nCellZ;

						for( int j=0; j<INT(m_vBLENDTILE.size()); j++)
						{
							WORD wTILE = ((LPWORD) m_vBLENDTILE[j])[bINDEX * nCount * nCount + vPOINT.m_nY * nCount + vPOINT.m_nX];

							if( wTILE != TILE_NULL && pTILE->find(wTILE) != pTILE->end() )
							{
								m_vBLEND[vINDEX[wTILE]] += INT(pRECT->m_vPOLY.size()) / 3;
								vBLEND[vINDEX[wTILE]].push_back(pRECT);
							}
						}
					}
				}
			}
		}

		LPVOID pBUF = NULL;
		DWORD dwTOTAL = 0;

		for(auto i=0; i<INT(pTILE->size()); i++)
		{
			m_vSTART.push_back(dwTOTAL);
			vSTART[i] = dwTOTAL;

			dwTOTAL += 3 * m_vCOUNT[i];
		}

		for(auto i=0; i<INT(pTILE->size()); i++)
		{
			m_vBSTART.push_back(dwTOTAL);
			dwTOTAL += 3 * m_vBLEND[i];
		}

		if( dwTOTAL > m_nIndexCount )
		{
			m_nIndexCount = dwTOTAL;

			delete[] m_pINDEXBUF;
			m_pINDEX->Release();

			pDevice->m_pDevice->CreateIndexBuffer(
				m_nIndexCount * sizeof(DWORD),
				D3DUSAGE_DYNAMIC|D3DUSAGE_WRITEONLY,
				D3DFMT_INDEX32,
				D3DPOOL_DEFAULT,
				&m_pINDEX, NULL);

			m_pINDEXBUF = new DWORD[m_nIndexCount];
		}

		for(auto i=0; i<m_nBlockCount; i++)
		{
			LPBLOCK pRECT = m_pBLOCK[i];

			DWORD dwIndex = vINDEX[pRECT->m_wTILE == TILE_NULL ? (TILE_MAX-1) : (pRECT->m_wTILE) & TILE_MASK];
			SHORT nWIDTH = pRECT->Width();
			LPDWORD pINDEX = (LPDWORD) m_pINDEXBUF;

			BYTE bREGION = GetRegionID(
				pCENTER->m_nX + pRECT->m_vRECT.m_nLEFT,
				pCENTER->m_nY + pRECT->m_vRECT.m_nTOP);

			if( nWIDTH > 1 || bREGION != BLANK_REGION )
			{
				VECTORDWORD vPOINT;
				vPOINT.clear();

				for( int j=0; j<INT(pRECT->m_vPOINT.size()); j++)
				{
					vPOINT.push_back( GetVBIndex32(
						pCENTER,
						pRECT, j));
				}

				for(auto j=0; j<INT(pRECT->m_vPOLY.size()); j++)
				{
					pINDEX[vSTART[dwIndex]] = vPOINT[pRECT->m_vPOLY[j]];
					vSTART[dwIndex]++;
				}

				vPOINT.clear();
			}
		}

		for(auto i=0; i<INT(pTILE->size()); i++)
		{
			LPDWORD pINDEX = (LPDWORD) m_pINDEXBUF;
			pINDEX += m_vBSTART[i];

			for( int j=0; j<INT(vBLEND[i].size()); j++)
			{
				LPBLOCK pRECT = vBLEND[i][j];

				VECTORDWORD vPOINT;
				vPOINT.clear();

				for( int k=0; k<INT(pRECT->m_vPOINT.size()); k++)
				{
					vPOINT.push_back( GetVBIndex32(
						pCENTER,
						pRECT, k));
				}

				for(auto k=0; k<INT(pRECT->m_vPOLY.size()); k++)
				{
					(*pINDEX) = vPOINT[pRECT->m_vPOLY[k]];
					pINDEX++;
				}

				vPOINT.clear();
			}
		}

		m_pINDEX->Lock( 0, dwTOTAL * sizeof(DWORD), &pBUF, D3DLOCK_NOSYSLOCK|D3DLOCK_DISCARD);
		memcpy( pBUF, m_pINDEXBUF, dwTOTAL * sizeof(DWORD));
		m_pINDEX->Unlock();

		for(auto i=0; i<INT(pTILE->size()); i++)
			vBLEND[i].clear();
	}
}

void CTachyonHUGEMAP::ResetVB16( CD3DDevice *pDevice,
								 LPMAPDWORD pTILE,
								 LPIPOINT pCENTER)
{
	MAPDWORD::iterator itTILE;

	m_vDIFFUSEID.clear();
	m_vDETAILS.clear();
	m_vDETAIL.clear();
	m_vBLEND.clear();
	m_vCOUNT.clear();

	m_vBSTART.clear();
	m_vSTART.clear();

	if(!pTILE->empty())
	{
		int nCount = m_nUnitLength / m_nCellCount;

		VECTORBLOCK vBLEND[9][TILE_MAX];
		DWORD vSTART[9][TILE_MAX];
		DWORD vCOUNT[9][TILE_MAX];

		DWORD vINDEX[TILE_MAX];

		for( int i=0; i<INT(pTILE->size()); i++)
			for( int j=0; j<9; j++)
				vBLEND[j][i].clear();

		if( pTILE->find(TILE_NULL) != pTILE->end() )
		{
			m_vDETAILS.push_back(0.0f);
			m_vDETAIL.push_back(NULL);

			m_vDIFFUSEID.push_back(0);
			vINDEX[TILE_MAX-1] = 0;

			for(auto i=0; i<9; i++)
			{
				m_vBLEND.push_back(0);
				m_vCOUNT.push_back(0);
				vCOUNT[i][TILE_MAX-1] = m_vCOUNT.size() - 1;
			}
		}

		for( itTILE = pTILE->begin(); itTILE != pTILE->end(); itTILE++)
			if( (*itTILE).first != TILE_NULL )
			{
				MAPDWORD::iterator itDIFFUSE = m_mapDIFFUSEINDEX.find((*itTILE).first);

				m_vDETAILS.push_back(m_vDETAILSDATA[(*itTILE).first]);
				m_vDETAIL.push_back(m_vDETAILDATA[(*itTILE).first]);

				m_vDIFFUSEID.push_back(BYTE((*itDIFFUSE).second));
				vINDEX[(*itTILE).first] = m_vDETAIL.size() - 1;

				for(auto i=0; i<9; i++)
				{
					m_vBLEND.push_back(0);
					m_vCOUNT.push_back(0);
					vCOUNT[i][(*itTILE).first] = m_vCOUNT.size() - 1;
				}
			}

		for(auto i=0; i<m_nBlockCount; i++)
		{
			LPBLOCK pRECT = m_pBLOCK[i];

			SHORT nWIDTH = pRECT->Width();
			BYTE bREGION = GetRegionID(
				pCENTER->m_nX + pRECT->m_vRECT.m_nLEFT,
				pCENTER->m_nY + pRECT->m_vRECT.m_nTOP);

			if( nWIDTH > 1 || bREGION != BLANK_REGION )
			{
				WORD wTILE = pRECT->m_wTILE == TILE_NULL ? (TILE_MAX-1) : pRECT->m_wTILE & TILE_MASK;

				IPOINT vPOINT(
					pCENTER->m_nX + pRECT->m_vRECT.m_nLEFT,
					pCENTER->m_nY + pRECT->m_vRECT.m_nTOP);

				int nCellX = vPOINT.m_nX * m_nCellCount / m_nUnitLength - m_nCellX;
				int nCellZ = vPOINT.m_nY * m_nCellCount / m_nUnitLength - m_nCellZ;
				BYTE bINDEX = m_bINDEX[nCellZ * 3 + nCellX];

				m_vCOUNT[vCOUNT[bINDEX][wTILE]] += INT(pRECT->m_vPOLY.size()) / 3;
				if( nWIDTH < 2 )
				{
					nCellX += m_nCellX;
					nCellZ += m_nCellZ;

					nCellX *= nCount;
					nCellZ *= nCount;

					vPOINT.m_nX -= nCellX;
					vPOINT.m_nY -= nCellZ;

					for( int j=0; j<INT(m_vBLENDTILE.size()); j++)
					{
						wTILE = ((LPWORD) m_vBLENDTILE[j])[bINDEX * nCount * nCount + vPOINT.m_nY * nCount + vPOINT.m_nX];

						if( wTILE != TILE_NULL && pTILE->find(wTILE) != pTILE->end() )
						{
							m_vBLEND[vCOUNT[bINDEX][wTILE]] += INT(pRECT->m_vPOLY.size()) / 3;
							vBLEND[bINDEX][vINDEX[wTILE]].push_back(pRECT);
						}
					}
				}
			}
		}

		LPVOID pBUF = NULL;
		DWORD dwTOTAL = 0;

		for(auto i=0; i<INT(pTILE->size()); i++)
			for( int j=0; j<9; j++)
			{
				m_vSTART.push_back(dwTOTAL);
				vSTART[j][i] = dwTOTAL;

				dwTOTAL += 3 * m_vCOUNT[i * 9 + j];
			}

		for(auto i=0; i<INT(pTILE->size()); i++)
			for( int j=0; j<9; j++)
			{
				m_vBSTART.push_back(dwTOTAL);
				dwTOTAL += 3 * m_vBLEND[i * 9 + j];
			}

		if( dwTOTAL > m_nIndexCount )
		{
			m_nIndexCount = dwTOTAL;

			delete[] m_pINDEXBUF;
			m_pINDEX->Release();

			pDevice->m_pDevice->CreateIndexBuffer(
				m_nIndexCount * sizeof(WORD),
				D3DUSAGE_DYNAMIC|D3DUSAGE_WRITEONLY,
				D3DFMT_INDEX16,
				D3DPOOL_DEFAULT,
				&m_pINDEX, NULL);

			m_pINDEXBUF = new WORD[m_nIndexCount];
		}

		for(auto i=0; i<m_nBlockCount; i++)
		{
			LPBLOCK pRECT = m_pBLOCK[i];

			LPWORD pINDEX = (LPWORD) m_pINDEXBUF;
			SHORT nWIDTH = pRECT->Width();

			BYTE bREGION = GetRegionID(
				pCENTER->m_nX + pRECT->m_vRECT.m_nLEFT,
				pCENTER->m_nY + pRECT->m_vRECT.m_nTOP);

			if( nWIDTH > 1 || bREGION != BLANK_REGION )
			{
				WORD wTILE = pRECT->m_wTILE == TILE_NULL ? (TILE_MAX-1) : pRECT->m_wTILE & TILE_MASK;

				IPOINT vPOS(
					pCENTER->m_nX + pRECT->m_vRECT.m_nLEFT,
					pCENTER->m_nY + pRECT->m_vRECT.m_nTOP);

				int nCellX = vPOS.m_nX * m_nCellCount / m_nUnitLength - m_nCellX;
				int nCellZ = vPOS.m_nY * m_nCellCount / m_nUnitLength - m_nCellZ;
				BYTE bINDEX = m_bINDEX[nCellZ * 3 + nCellX];

				VECTORDWORD vPOINT;
				vPOINT.clear();

				for( int j=0; j<INT(pRECT->m_vPOINT.size()); j++)
				{
					vPOINT.push_back( GetVBIndex16(
						pCENTER,
						pRECT, j));
				}

				for(auto j=0; j<INT(pRECT->m_vPOLY.size()); j++)
				{
					pINDEX[vSTART[bINDEX][vINDEX[wTILE]]] = (WORD) vPOINT[pRECT->m_vPOLY[j]];
					vSTART[bINDEX][vINDEX[wTILE]]++;
				}

				vPOINT.clear();
			}
		}

		for(auto i=0; i<INT(pTILE->size()); i++)
			for( int j=0; j<9; j++)
			{
				LPWORD pINDEX = &((LPWORD) m_pINDEXBUF)[m_vBSTART[i * 9 + j]];

				for( int k=0; k<INT(vBLEND[j][i].size()); k++)
				{
					LPBLOCK pRECT = vBLEND[j][i][k];

					VECTORDWORD vPOINT;
					vPOINT.clear();

					for( int l=0; l<INT(pRECT->m_vPOINT.size()); l++)
					{
						vPOINT.push_back( GetVBIndex16(
							pCENTER,
							pRECT, l));
					}

					for(INT l=0; l<INT(pRECT->m_vPOLY.size()); l++)
					{
						(*pINDEX) = (WORD) vPOINT[pRECT->m_vPOLY[l]];
						pINDEX++;
					}

					vPOINT.clear();
				}
			}

		m_pINDEX->Lock( 0, dwTOTAL * sizeof(WORD), &pBUF, D3DLOCK_NOSYSLOCK|D3DLOCK_DISCARD);
		memcpy( pBUF, m_pINDEXBUF, dwTOTAL * sizeof(WORD));
		m_pINDEX->Unlock();

		for(auto i=0; i<INT(pTILE->size()); i++)
			for( int j=0; j<9; j++)
				vBLEND[j][i].clear();
	}
}

void CTachyonHUGEMAP::CheckVB( LPTRENDERDEVICE pDevice,
							   LPIPOINT pPIVOT)
{
	int nCellX = pPIVOT->m_nX * m_nCellCount / m_nUnitLength - (pPIVOT->m_nX < 0 ? 2 : 1);
	int nCellZ = pPIVOT->m_nY * m_nCellCount / m_nUnitLength - (pPIVOT->m_nY < 0 ? 2 : 1);
	int nUnitX = pPIVOT->m_nX / m_nUnitLength - (pPIVOT->m_nX < 0 ? 2 : 1);
	int nUnitZ = pPIVOT->m_nY / m_nUnitLength - (pPIVOT->m_nY < 0 ? 2 : 1);

	if( nUnitX != m_nUnitX ||
		nUnitZ != m_nUnitZ )
	{
		BYTE bUNIT[9];

		for( int i=0; i<9; i++)
		{
			bUNIT[i] = m_bUNIT[i];
			m_bLOAD[i] = FALSE;
		}

		for(auto i=0; i<9; i++)
		{
			int nLocalX = nUnitX - m_nUnitX + i % 3;
			int nLocalZ = nUnitZ - m_nUnitZ + i / 3;

			if( nLocalX < 0 || nLocalX > 2 ||
				nLocalZ < 0 || nLocalZ > 2 )
			{
				m_pUNIT[i] = NULL;
				m_bUNIT[i] = 0xFF;
			}
			else
			{
				int nIndex = nLocalZ * 3 + nLocalX;

				if( bUNIT[nIndex] != 0xFF )
				{
					m_bLOAD[bUNIT[nIndex]] = TRUE;

					m_pUNIT[i] = &m_UNIT[bUNIT[nIndex]];
					m_bUNIT[i] = bUNIT[nIndex];
				}
				else
				{
					m_pUNIT[i] = NULL;
					m_bUNIT[i] = 0xFF;
				}
			}
		}

		m_nUnitX = nUnitX;
		m_nUnitZ = nUnitZ;
	}

	if( nCellX != m_nCellX ||
		nCellZ != m_nCellZ )
	{
		BYTE bINDEX[9];

		for( int i=0; i<9; i++)
		{
			bINDEX[i] = m_bINDEX[i];
			m_bLOCK[i] = FALSE;
		}

		for(auto i=0; i<9; i++)
		{
			int nLocalX = nCellX - m_nCellX + i % 3;
			int nLocalZ = nCellZ - m_nCellZ + i / 3;

			if( nLocalX < 0 || nLocalX > 2 ||
				nLocalZ < 0 || nLocalZ > 2 )
				m_bINDEX[i] = 0xFF;
			else
			{
				int nIndex = nLocalZ * 3 + nLocalX;

				if( bINDEX[nIndex] != 0xFF )
				{
					m_bLOCK[bINDEX[nIndex]] = TRUE;
					m_bINDEX[i] = bINDEX[nIndex];
				}
				else
					m_bINDEX[i] = 0xFF;
			}
		}

		for(auto i=0; i<9; i++)
			if(!m_bLOCK[i])
				FreeDIFFUSE(i);

		m_nCellX = nCellX;
		m_nCellZ = nCellZ;

		for(auto i=0; i<9; i++)
			if( m_bINDEX[i] == 0xFF )
			{
				nCellX = m_nCellX + i % 3;
				nCellZ = m_nCellZ + i / 3;

				nUnitX = nCellX / m_nCellCount - (nCellX < 0 ? 1 : 0);
				nUnitZ = nCellZ / m_nCellCount - (nCellZ < 0 ? 1 : 0);

				if( nUnitX >= 0 && nUnitX < m_nUnitCountX &&
					nUnitZ >= 0 && nUnitZ < m_nUnitCountZ )
				{
					int nIndex = (nUnitZ - m_nUnitZ) * 3 + nUnitX - m_nUnitX;
					int nUnitID = nUnitZ * m_nUnitCountX + nUnitX;

					if(m_pENABLE[nUnitID])
					{
						if( m_bUNIT[nIndex] == 0xFF )
						{
							m_bUNIT[nIndex] = FindFreeUNIT();

							m_pUNIT[nIndex] = &m_UNIT[m_bUNIT[nIndex]];
							m_bLOAD[m_bUNIT[nIndex]] = TRUE;

							LoadUNIT(
								pDevice,
								m_pUNIT[nIndex],
								nUnitID);
							m_bUPDATE[nIndex] = TRUE;
						}

						m_bINDEX[i] = FindFreeCELL();
						m_bLOCK[m_bINDEX[i]] = TRUE;

						LoadVB(
							m_pUNIT[nIndex], i,
							nUnitX,
							nUnitZ,
							nCellX,
							nCellZ);

						BuildDIFFUSE(
							pDevice, i,
							nCellX,
							nCellZ);
					}
				}
			}
		ResetUV();
	}
}

void CTachyonHUGEMAP::FreeDIFFUSE( BYTE bINDEX)
{
	int nCount = m_nUnitLength / m_nCellCount;

	MAPDWORD::iterator itDIFFUSE;
	WORD wTileID[256];
	DWORD dwMASK = ~DWORD(1 << bINDEX);

	for( itDIFFUSE = m_mapDIFFUSEINDEX.begin(); itDIFFUSE != m_mapDIFFUSEINDEX.end(); itDIFFUSE++)
		wTileID[(*itDIFFUSE).second] = WORD((*itDIFFUSE).first);
	nCount = 9 * nCount * nCount;

	for( BYTE i=1; i<BYTE(m_vDIFFUSELOCK.size()); i++)
		if(m_vDIFFUSELOCK[i])
		{
			m_vDIFFUSELOCK[i] &= dwMASK;

			if(!m_vDIFFUSELOCK[i])
			{
				itDIFFUSE = m_mapDIFFUSEINDEX.find(wTileID[i]);

				if( itDIFFUSE != m_mapDIFFUSEINDEX.end() )
					m_mapDIFFUSEINDEX.erase(itDIFFUSE);

				memset( LPWORD(m_vBLENDTILE[i]), 0xFFFF, nCount * sizeof(WORD));
			}
		}
}

void CTachyonHUGEMAP::ComplateBLOCK()
{
	MAPBLOCK mapBLOCK;

	for( int i=0; i<INT(m_vBLOCK.size()); i++)
		mapBLOCK.insert( MAPBLOCK::value_type( m_vBLOCK[i]->GetID(), m_vBLOCK[i]));

	for(auto i=0; i<INT(m_vBLOCK.size()); i++)
	{
		SHORT nWIDTH = m_vBLOCK[i]->Width();

		if( nWIDTH > 1 )
		{
			IPOINT vCENTER = m_vBLOCK[i]->Center();
			BYTE vJOINT[8] = {
				TRUE, FALSE,
				TRUE, FALSE,
				TRUE, FALSE,
				TRUE, FALSE};
			BYTE bJOINT = FALSE;
			nWIDTH /= 2;

			IPOINT vCHECK[4] = {
				IPOINT( vCENTER.m_nX, m_vBLOCK[i]->m_vRECT.m_nTOP - nWIDTH),
				IPOINT( m_vBLOCK[i]->m_vRECT.m_nRIGHT, vCENTER.m_nY),
				IPOINT( vCENTER.m_nX, m_vBLOCK[i]->m_vRECT.m_nBOTTOM),
				IPOINT( m_vBLOCK[i]->m_vRECT.m_nLEFT - nWIDTH, vCENTER.m_nY)};

			for( int j=0; j<4; j++)
				if( mapBLOCK.find(vCHECK[j].m_dwID) != mapBLOCK.end() )
				{
					vJOINT[j * 2 + 1] = TRUE;
					bJOINT = TRUE;
				}

			if(bJOINT)
			{
				BYTE bINDEX = 1;

				for(auto j=0; j<7; j++)
					if(vJOINT[j + 1])
					{
						m_vBLOCK[i]->m_vPOLY.push_back(bINDEX);
						m_vBLOCK[i]->m_vPOLY.push_back(0);
						bINDEX++;
						m_vBLOCK[i]->m_vPOLY.push_back(bINDEX);
					}

				m_vBLOCK[i]->m_vPOLY.push_back(bINDEX);
				m_vBLOCK[i]->m_vPOLY.push_back(0);
				m_vBLOCK[i]->m_vPOLY.push_back(1);

				m_vBLOCK[i]->m_vPOINT.push_back(new IPOINT(
					vCENTER.m_nX,
					vCENTER.m_nY));
			}
			else
			{
				m_vBLOCK[i]->m_vPOLY.push_back(0);
				m_vBLOCK[i]->m_vPOLY.push_back(3);
				m_vBLOCK[i]->m_vPOLY.push_back(1);
				m_vBLOCK[i]->m_vPOLY.push_back(1);
				m_vBLOCK[i]->m_vPOLY.push_back(3);
				m_vBLOCK[i]->m_vPOLY.push_back(2);
			}

			IPOINT vPOINT[8] = {
				IPOINT( m_vBLOCK[i]->m_vRECT.m_nLEFT, m_vBLOCK[i]->m_vRECT.m_nTOP),
				IPOINT( vCENTER.m_nX, m_vBLOCK[i]->m_vRECT.m_nTOP),
				IPOINT( m_vBLOCK[i]->m_vRECT.m_nRIGHT, m_vBLOCK[i]->m_vRECT.m_nTOP),
				IPOINT( m_vBLOCK[i]->m_vRECT.m_nRIGHT, vCENTER.m_nY),
				IPOINT( m_vBLOCK[i]->m_vRECT.m_nRIGHT, m_vBLOCK[i]->m_vRECT.m_nBOTTOM),
				IPOINT( vCENTER.m_nX, m_vBLOCK[i]->m_vRECT.m_nBOTTOM),
				IPOINT( m_vBLOCK[i]->m_vRECT.m_nLEFT, m_vBLOCK[i]->m_vRECT.m_nBOTTOM),
				IPOINT( m_vBLOCK[i]->m_vRECT.m_nLEFT, vCENTER.m_nY)};

			for(auto j=0; j<8; j++)
				if(vJOINT[j])
					m_vBLOCK[i]->m_vPOINT.push_back(new IPOINT( vPOINT[j].m_nX, vPOINT[j].m_nY));
		}
		else
		{
			m_vBLOCK[i]->m_vPOINT.push_back(new IPOINT( m_vBLOCK[i]->m_vRECT.m_nLEFT, m_vBLOCK[i]->m_vRECT.m_nTOP));
			m_vBLOCK[i]->m_vPOINT.push_back(new IPOINT( m_vBLOCK[i]->m_vRECT.m_nRIGHT, m_vBLOCK[i]->m_vRECT.m_nTOP));
			m_vBLOCK[i]->m_vPOINT.push_back(new IPOINT( m_vBLOCK[i]->m_vRECT.m_nRIGHT, m_vBLOCK[i]->m_vRECT.m_nBOTTOM));
			m_vBLOCK[i]->m_vPOINT.push_back(new IPOINT( m_vBLOCK[i]->m_vRECT.m_nLEFT, m_vBLOCK[i]->m_vRECT.m_nBOTTOM));

			m_vBLOCK[i]->m_vPOLY.push_back(0);
			m_vBLOCK[i]->m_vPOLY.push_back(3);
			m_vBLOCK[i]->m_vPOLY.push_back(1);
			m_vBLOCK[i]->m_vPOLY.push_back(1);
			m_vBLOCK[i]->m_vPOLY.push_back(3);
			m_vBLOCK[i]->m_vPOLY.push_back(2);
		}

		BuildBLOCKDIR(m_vBLOCK[i]);
	}

	mapBLOCK.clear();
}

void CTachyonHUGEMAP::BuildBLOCK( CRect rect)
{
	int nLevel = GetLODLevel(rect);
	int nBound = INT(pow( 2, nLevel));

	if( nBound < rect.Width() )
	{
		static BYTE offset[4][2] = { //BYTE ORIGINAL
			{ 0, 0},
			{ 1, 0},
			{ 0, 1},
			{ 1, 1}};

		rect.bottom -= rect.Height() / 2;
		rect.right -= rect.Width() / 2;

		for( int i=0; i<4; i++)
		{
			CRect rc(rect);

			rc.OffsetRect(
				rect.Width() * offset[i][0],
				rect.Height() * offset[i][1]);

			BuildBLOCK(rc);
		}
	}
	else if( !m_nMaxLength || rect.Width() < m_nMaxLength )
	{
		CPoint center = rect.CenterPoint();
		LPBLOCK pBLOCK = new BLOCK();

		pBLOCK->m_fDIST = D3DXVec2Length( TTEMP(D3DXVECTOR2(
			FLOAT(center.x),
			FLOAT(center.y))));
		pBLOCK->m_vRECT.m_nLEFT = SHORT(rect.left);
		pBLOCK->m_vRECT.m_nTOP = SHORT(rect.top);
		pBLOCK->m_vRECT.m_nRIGHT = SHORT(rect.right);
		pBLOCK->m_vRECT.m_nBOTTOM = SHORT(rect.bottom);

		m_vBLOCK.push_back(pBLOCK);
	}
}

void CTachyonHUGEMAP::BuildBLOCKDIR( LPBLOCK pBLOCK)
{
	IPOINT vPOINT[4] = {
		IPOINT( pBLOCK->m_vRECT.m_nLEFT, pBLOCK->m_vRECT.m_nTOP),
		IPOINT( pBLOCK->m_vRECT.m_nRIGHT, pBLOCK->m_vRECT.m_nTOP),
		IPOINT( pBLOCK->m_vRECT.m_nLEFT, pBLOCK->m_vRECT.m_nBOTTOM),
		IPOINT( pBLOCK->m_vRECT.m_nRIGHT, pBLOCK->m_vRECT.m_nBOTTOM)};

	FLOAT fMIN = D3DX_PI;
	FLOAT fMAX = -fMIN;

	for( int i=0; i<4; i++)
		if(vPOINT[i].m_dwID)
		{
			FLOAT fLOCAL = atan2f( FLOAT(vPOINT[i].m_nX), FLOAT(vPOINT[i].m_nY));

			fMIN = min( fMIN, fLOCAL);
			fMAX = max( fMAX, fLOCAL);
		}
	pBLOCK->m_fRANGE = fMAX - fMIN;

	if( pBLOCK->m_fRANGE > D3DX_PI )
	{
		pBLOCK->m_fRANGE = 2.0f * D3DX_PI - pBLOCK->m_fRANGE;
		pBLOCK->m_fDIR = fMAX;
	}
	else
		pBLOCK->m_fDIR = fMIN;
}

int CTachyonHUGEMAP::GetLODLevel( CRect rect)
{
	CPoint center = rect.CenterPoint();
	FLOAT fDist = D3DXVec2Length(TTEMP(D3DXVECTOR2(
		FLOAT(center.x),
		FLOAT(center.y)))) -
		D3DXVec2Length(TTEMP(D3DXVECTOR2(
		FLOAT(rect.Width()),
		FLOAT(rect.Height())))) / 2.0f;
	fDist = max( 0.0f, fDist);

	return min( m_nMaxLevel, INT(fDist) / m_nLODBound);
}

BYTE CTachyonHUGEMAP::IsValidBLOCK( LPBLOCK pBLOCK, LPIPOINT pCENTER)
{
	CPoint vPOINT[4] = {
		CPoint( pCENTER->m_nX + pBLOCK->m_vRECT.m_nLEFT, pCENTER->m_nY + pBLOCK->m_vRECT.m_nTOP),
		CPoint( pCENTER->m_nX + pBLOCK->m_vRECT.m_nRIGHT, pCENTER->m_nY + pBLOCK->m_vRECT.m_nTOP),
		CPoint( pCENTER->m_nX + pBLOCK->m_vRECT.m_nLEFT, pCENTER->m_nY + pBLOCK->m_vRECT.m_nBOTTOM),
		CPoint( pCENTER->m_nX + pBLOCK->m_vRECT.m_nRIGHT, pCENTER->m_nY + pBLOCK->m_vRECT.m_nBOTTOM)};

	for( BYTE i=0; i<4; i++)
	{
		int nCellX = vPOINT[i].x * m_nCellCount / m_nUnitLength - m_nCellX - (vPOINT[i].x < 0 ? 1 : 0);
		int nCellZ = vPOINT[i].y * m_nCellCount / m_nUnitLength - m_nCellZ - (vPOINT[i].y < 0 ? 1 : 0);

		if( nCellX < 0 || nCellX > 2 ||
			nCellZ < 0 || nCellZ > 2 ||
			m_bINDEX[nCellZ * 3 + nCellX] == 0xFF )
			return FALSE;
	}

	return TRUE;
}

BYTE CTachyonHUGEMAP::BLOCKInVIEW( LPBLOCK pBLOCK,
								   FLOAT fDIR,
								   FLOAT fRANGE)
{
	FLOAT fLOCAL = pBLOCK->m_fDIR;

	if( fDIR > 0.0f && fLOCAL < 0.0f )
		fLOCAL += 2.0f * D3DX_PI;

	if( pBLOCK->m_fDIST > m_fCullDIST ||
		fLOCAL + pBLOCK->m_fRANGE < fDIR ||
		fLOCAL > fDIR + fRANGE )
		return FALSE;

	return TRUE;
}

FLOAT CTachyonHUGEMAP::GetHeight( FLOAT fPosX,
								  FLOAT fPosY,
								  FLOAT fPosZ)
{
	fPosX /= FLOAT(m_nTileLength);
	fPosZ /= FLOAT(m_nTileLength);

	int nTileX = INT(fPosX);
	int nTileZ = INT(fPosZ);

	int nUnitX = nTileX / m_nUnitLength - m_nUnitX - (nTileX < 0 ? 1 : 0);
	int nUnitZ = nTileZ / m_nUnitLength - m_nUnitZ - (nTileZ < 0 ? 1 : 0);

	if( nUnitX > 2 || nUnitX < 0 ||
		nUnitZ > 2 || nUnitZ < 0 )
		return TMIN_HEIGHT;
	int nIndex = nUnitZ * 3 + nUnitX;

	fPosX -= FLOAT(nTileX);
	fPosZ -= FLOAT(nTileZ);

	FLOAT fResX = FLOAT(nTileX % m_nUnitLength) + fPosX;
	FLOAT fResZ = FLOAT(nTileZ % m_nUnitLength) + fPosZ;

	return m_pUNIT[nIndex] ? m_pUNIT[nIndex]->GetHeight( fResX, fPosY, fResZ) : 0.0f;
}

DWORD CTachyonHUGEMAP::GetVBIndex32( LPIPOINT pCENTER,
									 LPBLOCK pBLOCK,
									 BYTE bPOINT)
{
	IPOINT vBLOCK(
		pCENTER->m_nX + pBLOCK->m_vRECT.m_nLEFT,
		pCENTER->m_nY + pBLOCK->m_vRECT.m_nTOP);

	IPOINT vPOINT(
		pCENTER->m_nX + pBLOCK->m_vPOINT[bPOINT]->m_nX,
		pCENTER->m_nY + pBLOCK->m_vPOINT[bPOINT]->m_nY);

	IPOINT vBCELL(
		vBLOCK.m_nX * m_nCellCount / m_nUnitLength - m_nCellX,
		vBLOCK.m_nY * m_nCellCount / m_nUnitLength - m_nCellZ);

	IPOINT vPCELL(
		vPOINT.m_nX * m_nCellCount / m_nUnitLength - m_nCellX,
		vPOINT.m_nY * m_nCellCount / m_nUnitLength - m_nCellZ);

	int nCount = m_nUnitLength / m_nCellCount;
	int nResX = vPOINT.m_nX % nCount;
	int nResZ = vPOINT.m_nY % nCount;

	if( vBCELL.m_nX != vPCELL.m_nX && !nResX )
	{
		vPCELL.m_nX = vBCELL.m_nX;
		nResX = nCount;
	}

	if( vBCELL.m_nY != vPCELL.m_nY && !nResZ )
	{
		vPCELL.m_nY = vBCELL.m_nY;
		nResZ = nCount;
	}
	int nIndex = vPCELL.m_nY * 3 + vPCELL.m_nX;

	return DWORD(m_bINDEX[nIndex] * (nCount + 1) * (nCount + 1) + nResZ * (nCount + 1) + nResX);
}

WORD CTachyonHUGEMAP::GetVBIndex16( LPIPOINT pCENTER,
								    LPBLOCK pBLOCK,
									BYTE bPOINT)
{
	IPOINT vBLOCK(
		pCENTER->m_nX + pBLOCK->m_vRECT.m_nLEFT,
		pCENTER->m_nY + pBLOCK->m_vRECT.m_nTOP);

	IPOINT vPOINT(
		pCENTER->m_nX + pBLOCK->m_vPOINT[bPOINT]->m_nX,
		pCENTER->m_nY + pBLOCK->m_vPOINT[bPOINT]->m_nY);

	IPOINT vBCELL(
		vBLOCK.m_nX * m_nCellCount / m_nUnitLength - m_nCellX,
		vBLOCK.m_nY * m_nCellCount / m_nUnitLength - m_nCellZ);

	IPOINT vPCELL(
		vPOINT.m_nX * m_nCellCount / m_nUnitLength - m_nCellX,
		vPOINT.m_nY * m_nCellCount / m_nUnitLength - m_nCellZ);

	int nCount = m_nUnitLength / m_nCellCount;
	int nResX = vPOINT.m_nX % nCount;
	int nResZ = vPOINT.m_nY % nCount;

	if( vBCELL.m_nX != vPCELL.m_nX && !nResX )
		nResX = nCount;

	if( vBCELL.m_nY != vPCELL.m_nY && !nResZ )
		nResZ = nCount;

	return WORD(nResZ * (nCount + 1) + nResX);
}

BYTE CTachyonHUGEMAP::HitTest( LPD3DXVECTOR3 pResult,
							   LPD3DXVECTOR3 pPOS,
							   LPD3DXVECTOR3 pDIR)
{
	D3DXVECTOR3 vUP( 0.0f, 1.0f, 0.0f);

	BYTE bResult = FALSE;
	FLOAT fDist = 0.0f;

	(*pDIR) /= D3DXVec3Length(pDIR);
	for( int i=0; i<9; i++)
		if(m_pUNIT[i])
		{
			D3DXVECTOR3 vPOS = (*pPOS);

			vPOS.x -= FLOAT((m_nUnitX + i % 3) * m_nTileLength * m_nUnitLength);
			vPOS.z -= FLOAT((m_nUnitZ + i / 3) * m_nTileLength * m_nUnitLength);

			if( fabs(D3DXVec3Dot( &vUP, pDIR)) >= 1.0f )
			{
				vPOS /= FLOAT(m_nTileLength);

				if( vPOS.x >= 0.0f && vPOS.z >= 0.0f &&
					vPOS.x <= m_nUnitLength &&
					vPOS.z <= m_nUnitLength )
				{
					(*pResult) = (*pPOS);
					bResult = TRUE;

					pResult->y = m_pUNIT[i]->GetHeight(
						vPOS.x,
						0.0f,
						vPOS.z);
				}
			}
			else
			{
				D3DXPLANE vCUTTERH;
				D3DXPLANE vCUTTERV;

				D3DXPlaneFromPoints(
					&vCUTTERV,
					TTEMP((vPOS + (*pDIR))),
					TTEMP((vPOS + vUP)),
					&vPOS);

				D3DXVec3Cross(
					&vUP,
					pDIR,
					&vUP);

				D3DXPlaneFromPoints(
					&vCUTTERH,
					TTEMP((vPOS + (*pDIR))),
					TTEMP((vPOS + vUP)),
					&vPOS);

				for( int j=0; j<m_nUnitLength; j++)
					for( int k=0; k<m_nUnitLength; k++)
					{
						D3DXVECTOR3 vPoint[4] = {
							D3DXVECTOR3(
								FLOAT(m_nTileLength * k),
								m_pUNIT[i]->m_pDATA[(m_nUnitLength + 1) * j + k],
								FLOAT(m_nTileLength * j)),
							D3DXVECTOR3(
								FLOAT(m_nTileLength * (k + 1)),
								m_pUNIT[i]->m_pDATA[(m_nUnitLength + 1) * j + k + 1],
								FLOAT(m_nTileLength * j)),
							D3DXVECTOR3(
								FLOAT(m_nTileLength * (k + 1)),
								m_pUNIT[i]->m_pDATA[(m_nUnitLength + 1) * (j + 1) + k + 1],
								FLOAT(m_nTileLength * (j + 1))),
							D3DXVECTOR3(
								FLOAT(m_nTileLength * k),
								m_pUNIT[i]->m_pDATA[(m_nUnitLength + 1) * (j + 1) + k],
								FLOAT(m_nTileLength * (j + 1)))};
						BOOL bHIT = FALSE;

						for( int l=0; l<4; l++)
							if( D3DXPlaneDotCoord( &vCUTTERV, &vPoint[l]) *
								D3DXPlaneDotCoord( &vCUTTERV, &vPoint[(l + 1) % 4]) <= 0.0f )
							{
								bHIT = TRUE;
								break;
							}

						if(bHIT)
						{
							bHIT = FALSE;

							for(BYTE l=0; l<4; l++) //BYTE ORIGINAL
								if( D3DXPlaneDotCoord( &vCUTTERH, &vPoint[l]) *
									D3DXPlaneDotCoord( &vCUTTERH, &vPoint[(l + 1) % 4]) <= 0.0f )
								{
									bHIT = TRUE;
									break;
								}

							if(bHIT)
							{
								static int nIndex[2][3] = {
									{ 0, 1, 2},
									{ 2, 3, 0}};

								FLOAT fLocal = 0.0f;
								FLOAT fU = 0.0f;
								FLOAT fV = 0.0f;

								for( int l=0; l<2; l++)
									if( D3DXIntersectTri(
										&vPoint[nIndex[l][0]],
										&vPoint[nIndex[l][1]],
										&vPoint[nIndex[l][2]],
										&vPOS,
										pDIR,
										&fU, &fV,
										&fLocal) && (
										!bResult ||
										fLocal < fDist ))
									{
										(*pResult) = (*pPOS) + fLocal * (*pDIR);

										bResult = TRUE;
										fDist = fLocal;
									}
							}
						}
					}
			}
		}

	return bResult;
}

BYTE CTachyonHUGEMAP::PtInSHADOW( FLOAT fPosX,
								  FLOAT fPosZ)
{
	fPosX /= FLOAT(m_nTileLength);
	fPosZ /= FLOAT(m_nTileLength);

	int nUnitX = INT(fPosX) / m_nUnitLength - m_nUnitX;
	int nUnitZ = INT(fPosZ) / m_nUnitLength - m_nUnitZ;

	if( nUnitX > 2 || nUnitX < 0 ||
		nUnitZ > 2 || nUnitZ < 0 )
		return FALSE;

	int nPixelX = INT((fPosX - INT(fPosX)) * m_nShadowPixel);
	int nPixelZ = INT((fPosZ - INT(fPosZ)) * m_nShadowPixel);
	int nTileX = INT(fPosX) % m_nUnitLength;
	int nTileZ = INT(fPosZ) % m_nUnitLength;

	int nPixelIndex = nPixelZ * m_nShadowPixel + nPixelX;
	int nTileIndex = nTileZ * m_nUnitLength + nTileX;
	int nIndex = nUnitZ * 3 + nUnitX;

	return m_pUNIT[nIndex] && m_pUNIT[nIndex]->m_pSHADOW[nTileIndex] & (0x0001 << nPixelIndex) ? TRUE : FALSE;
}

BYTE CTachyonHUGEMAP::GetRegionID( int nTileX,
								   int nTileZ)
{
	int nUnitX = nTileX / m_nUnitLength - m_nUnitX;
	int nUnitZ = nTileZ / m_nUnitLength - m_nUnitZ;
	int nResX = nTileX % m_nUnitLength;
	int nResZ = nTileZ % m_nUnitLength;

	if( nUnitX > 2 || nUnitX < 0 ||
		nUnitZ > 2 || nUnitZ < 0 )
		return 0;
	int nIndex = nUnitZ * 3 + nUnitX;

	return m_pUNIT[nIndex] ? m_pUNIT[nIndex]->m_pREGION[nResZ * m_nUnitLength + nResX] : 0;
}

WORD CTachyonHUGEMAP::FindDetailID( int nTileX,
								    int nTileZ)
{
	int nUnitX = nTileX / m_nUnitLength - m_nUnitX;
	int nUnitZ = nTileZ / m_nUnitLength - m_nUnitZ;
	int nResX = nTileX % m_nUnitLength;
	int nResZ = nTileZ % m_nUnitLength;

	if( nUnitX > 2 || nUnitX < 0 ||
		nUnitZ > 2 || nUnitZ < 0 ||
		nResX < 0 || nResZ < 0 )
		return TILE_NULL;
	int nIndex = nUnitZ * 3 + nUnitX;

	return m_pUNIT[nIndex] ? m_pUNIT[nIndex]->FindDetailID( nResX, nResZ) : TILE_NULL;
}

BYTE CTachyonHUGEMAP::FindFreeDIFFUSE( LPTRENDERDEVICE pDevice)
{
	LPTVERTEXBUFFER pVB = NULL;

	int nLength = m_nUnitLength / m_nCellCount;
	int nCount = nLength + 1;

	nLength = 9 * nLength * nLength;
	nCount = 9 * nCount * nCount;

	for( BYTE i=1; i<BYTE(m_vDIFFUSELOCK.size()); i++)
		if(!m_vDIFFUSELOCK[i])
		{
			memset( LPDWORD(m_vDIFFUSEBUF[i]), 0x00000000, nCount * sizeof(DWORD));
			memset( LPWORD(m_vBLENDTILE[i]), 0xFFFF, nLength * sizeof(WORD));

			return i;
		}

	pDevice->CreateVertexBuffer(
		nCount * sizeof(DWORD),
		0, D3DFVF_DIFFUSE,
		D3DPOOL_MANAGED,
		&pVB, NULL);

	m_vDIFFUSEBUF.push_back(new DWORD[nCount]);
	m_vDIFFUSE.push_back(pVB);
	m_vDIFFUSELOCK.push_back(0);
	m_vBLENDTILE.push_back(new WORD[nLength]);

	memset( LPDWORD(m_vDIFFUSEBUF.back()), 0x00000000, nCount * sizeof(DWORD));
	memset( LPWORD(m_vBLENDTILE.back()), 0xFFFF, nLength * sizeof(WORD));
	m_nDiffuseCount++;

	return BYTE(m_vDIFFUSE.size() - 1);
}

BYTE CTachyonHUGEMAP::FindFreeCELL()
{
	for( BYTE i=0; i<9; i++)
		if(!m_bLOCK[i])
			return i;

	return 0xFF;
}

BYTE CTachyonHUGEMAP::FindFreeUNIT()
{
	for( BYTE i=0; i<9; i++)
		if(!m_bLOAD[i])
			return i;

	return 0xFF;
}

void CTachyonHUGEMAP::BuildDIFFUSE( LPTRENDERDEVICE pDevice,
									BYTE bCELL,
									int nCellX,
									int nCellZ)
{
	static DWORD vBLEND[2][8][4] = {{
		{ 0xFF000000, 0x00000000, 0x00000000, 0x00000000},
		{ 0xFF000000, 0x00000000, 0xFF000000, 0x00000000},
		{ 0x00000000, 0x00000000, 0xFF000000, 0x00000000},
		{ 0xFF000000, 0xFF000000, 0x00000000, 0x00000000},
		{ 0x00000000, 0x00000000, 0xFF000000, 0xFF000000},
		{ 0x00000000, 0xFF000000, 0x00000000, 0x00000000},
		{ 0x00000000, 0xFF000000, 0x00000000, 0xFF000000},
		{ 0x00000000, 0x00000000, 0x00000000, 0xFF000000}}, {
		{ 0x00000000, 0x00000000, 0x00000000, 0xFF000000},
		{ 0x00000000, 0xFF000000, 0x00000000, 0xFF000000},
		{ 0x00000000, 0xFF000000, 0x00000000, 0x00000000},
		{ 0x00000000, 0x00000000, 0xFF000000, 0xFF000000},
		{ 0xFF000000, 0xFF000000, 0x00000000, 0x00000000},
		{ 0x00000000, 0x00000000, 0xFF000000, 0x00000000},
		{ 0xFF000000, 0x00000000, 0xFF000000, 0x00000000},
		{ 0xFF000000, 0x00000000, 0x00000000, 0x00000000}}};
	int nCount = m_nUnitLength / m_nCellCount;

	for( int i=1; i<INT(m_vDIFFUSEBUF.size()); i++)
		if(m_vDIFFUSELOCK[i])
		{
			memset( &LPDWORD(m_vDIFFUSEBUF[i])[m_bINDEX[bCELL] * (nCount + 1) * (nCount + 1)], 0x00000000, (nCount + 1) * (nCount + 1) * sizeof(DWORD));
			memset( &LPWORD(m_vBLENDTILE[i])[m_bINDEX[bCELL] * nCount * nCount], 0xFFFF, nCount * nCount * sizeof(WORD));
		}

	nCellX = nCellX * m_nUnitLength / m_nCellCount;
	nCellZ = nCellZ * m_nUnitLength / m_nCellCount;

	for(auto i=0; i<nCount; i++)
		for( int j=0; j<nCount; j++)
		{
			static int nBLEND[8][2] = {
				{ -1, -1},
				{  0, -1},
				{  1, -1},
				{ -1,  0},
				{  1,  0},
				{ -1,  1},
				{  0,  1},
				{  1,  1}};

			static int nRECT[4][2] = {
				{ 0, 0},
				{ 0, 1},
				{ 1, 0},
				{ 1, 1}};

			WORD wTileID = FindDetailID(
				nCellX + j,
				nCellZ + i);

			if( wTileID != TILE_NULL )
			{
				LPDWORD pBUF = GetDIFFUSEBUF(
					pDevice,
					bCELL,
					wTileID & TILE_MASK);

				for( int k=0; k<4; k++)
					pBUF[(i + nRECT[k][1]) * (nCount + 1) + j + nRECT[k][0]] = 0xFF000000;

				if(!(wTileID & 0x8000))
					for(auto k=0; k<8; k++)
					{
						WORD wBLEND = FindDetailID(
							nCellX + j + nBLEND[k][0],
							nCellZ + i + nBLEND[k][1]);

						if( !(wBLEND & 0x8000) && (wBLEND & TILE_MASK) > (wTileID & TILE_MASK) )
						{
							BlendTILE(
								pDevice,
								TTEMP(IPOINT(
								nCellX + j,
								nCellZ + i)),
								vBLEND[0][k],
								wBLEND);
						}
						else if( wBLEND == TILE_NULL || (wBLEND & TILE_MASK) < (wTileID & TILE_MASK) )
						{
							BlendTILE(
								pDevice,
								TTEMP(IPOINT(
								nCellX + j + nBLEND[k][0],
								nCellZ + i + nBLEND[k][1])),
								vBLEND[1][k],
								wTileID);
						}
					}
			}
		}

	DWORD dwMASK = DWORD(1 << m_bINDEX[bCELL]);
	nCount++;
	nCount *= nCount;

	for(auto i=1; i<INT(m_vDIFFUSELOCK.size()); i++)
		if(m_vDIFFUSELOCK[i]&dwMASK)
		{
			LPVOID pBUF = NULL;

			m_vDIFFUSE[i]->Lock( m_bINDEX[bCELL] * nCount * sizeof(DWORD), nCount * sizeof(DWORD), &pBUF, 0);
			memcpy( pBUF, LPDWORD(m_vDIFFUSEBUF[i]) + m_bINDEX[bCELL] * nCount, nCount * sizeof(DWORD));
			m_vDIFFUSE[i]->Unlock();
		}
}

void CTachyonHUGEMAP::BlendTILE( LPTRENDERDEVICE pDevice,
								 LPIPOINT pPOINT,
								 LPDWORD pDIFFUSE,
								 WORD wTileID)
{
	static int nRECT[4][2] = {
		{ 0, 0},
		{ 0, 1},
		{ 1, 0},
		{ 1, 1}};

	int nCellX = pPOINT->m_nX * m_nCellCount / m_nUnitLength - m_nCellX;
	int nCellZ = pPOINT->m_nY * m_nCellCount / m_nUnitLength - m_nCellZ;

	int nLength = m_nUnitLength / m_nCellCount;
	int nCount = nLength + 1;

	if( pPOINT->m_nX < 0 || pPOINT->m_nY < 0 ||
		nCellX < 0 || nCellX > 2 ||
		nCellZ < 0 || nCellZ > 2 )
		return;
	BYTE bCELL = nCellZ * 3 + nCellX;

	if( m_bINDEX[bCELL] != 0xFF )
	{
		MAPDWORD::iterator itTILE = m_mapDIFFUSEINDEX.find(DWORD(wTileID & TILE_MASK));

		if( itTILE != m_mapDIFFUSEINDEX.end() )
		{
			LPDWORD pBUF = GetDIFFUSEBUF(
				pDevice,
				bCELL,
				wTileID & TILE_MASK);

			int nLocalX = nCellX + m_nCellX;
			int nLocalZ = nCellZ + m_nCellZ;

			nLocalX *= nLength;
			nLocalZ *= nLength;

			nLocalX = pPOINT->m_nX - nLocalX;
			nLocalZ = pPOINT->m_nY - nLocalZ;

			for( BYTE i=0; i<4; i++)
				pBUF[(nLocalZ + nRECT[i][1]) * nCount + nLocalX + nRECT[i][0]] |= pDIFFUSE[i];

			(LPWORD(m_vBLENDTILE[(*itTILE).second]))[m_bINDEX[bCELL] * nLength * nLength + nLocalZ * nLength + nLocalX] = WORD(wTileID & TILE_MASK);
		}
	}
}

LPDWORD CTachyonHUGEMAP::GetDIFFUSEBUF( LPTRENDERDEVICE pDevice,
									    BYTE bCELL,
										WORD wTileID)
{
	MAPDWORD::iterator finder = m_mapDIFFUSEINDEX.find(wTileID);
	int nCount = m_nUnitLength / m_nCellCount + 1;

	LPDWORD pRESULT = NULL;
	BYTE bINDEX = 0;

	if( finder == m_mapDIFFUSEINDEX.end() )
	{
		bINDEX = FindFreeDIFFUSE(pDevice);
		m_mapDIFFUSEINDEX.insert( MAPDWORD::value_type( wTileID, bINDEX));
	}
	else
		bINDEX = (BYTE) (*finder).second;

	m_vDIFFUSELOCK[bINDEX] |= DWORD(1 << m_bINDEX[bCELL]);
	pRESULT = (LPDWORD) m_vDIFFUSEBUF[bINDEX];

	return pRESULT + m_bINDEX[bCELL] * nCount * nCount;
}

void CTachyonHUGEMAP::LoadVB( CTachyonEXTMAP *pUNIT,
							  BYTE bCELL,
							  int nUnitX,
							  int nUnitZ,
							  int nCellX,
							  int nCellZ)
{
	int nCount = m_nUnitLength / m_nCellCount + 1;
	LPD3DXVECTOR3 pPOSVB = NULL;

	nCellX = nCellX * m_nUnitLength / m_nCellCount;
	nCellZ = nCellZ * m_nUnitLength / m_nCellCount;
	nUnitX *= m_nUnitLength;
	nUnitZ *= m_nUnitLength;

	m_pPOSVB->Lock( m_bINDEX[bCELL] * nCount * nCount * sizeof(D3DXVECTOR3), nCount * nCount * sizeof(D3DXVECTOR3), (LPVOID *) &pPOSVB, 0);
	for( int i=0; i<nCount; i++)
	{
		FLOAT fPosZ = FLOAT(m_nTileLength * (nCellZ + i));
		int nLocalZ = nCellZ - nUnitZ + i;

		for( int j=0; j<nCount; j++)
		{
			FLOAT fPosX = FLOAT(m_nTileLength * (nCellX + j));
			int nLocalX = nCellX - nUnitX + j;

			pPOSVB->y = pUNIT->m_pDATA[nLocalZ * (m_nUnitLength + 1) + nLocalX];
			pPOSVB->x = fPosX;
			pPOSVB->z = fPosZ;

			pPOSVB++;
		}
	}
	m_pPOSVB->Unlock();
}

void CTachyonHUGEMAP::ResetUV()
{
	int nCount = m_nUnitLength / m_nCellCount + 1;
	LPD3DXVECTOR2 pDATA = NULL;

	m_pUVVB->Lock( 0, 0, (LPVOID *) &pDATA, 0);
	for( int i=0; i<9; i++)
		if( m_bINDEX[i] != 0xFF )
		{
			LPD3DXVECTOR2 pUVVB = &pDATA[m_bINDEX[i] * nCount * nCount];

			for( int j=0; j<nCount; j++)
			{
				FLOAT fV = FLOAT((i / 3) * (nCount - 1) + j) / FLOAT(m_nUnitLength);

				for( int k=0; k<nCount; k++)
				{
					pUVVB->x = FLOAT((i % 3) * (nCount - 1) + k) / FLOAT(m_nUnitLength);
					pUVVB->y = fV;

					pUVVB++;
				}
			}
		}
	m_pUVVB->Unlock();
}

void CTachyonHUGEMAP::LoadUNIT( LPTRENDERDEVICE pDevice,
							    CTachyonEXTMAP *pUNIT,
								int nUnitID)
{
	CString strFileName;

	strFileName.Format( ".\\Data\\MAP\\EM%d_%d.tmu", m_dwID, nUnitID);
	CFile file( strFileName, CFile::modeRead|CFile::typeBinary);
	ReleaseUNIT(pUNIT);

	int nSIZE = INT(file.GetLength());
	LPBYTE pBUF = new BYTE[nSIZE];
	LPBYTE pDATA = pBUF;

	file.Read( pDATA, nSIZE);

	nSIZE = *((int *) pDATA);
	pDATA += sizeof(int);

	memcpy( pUNIT->m_pDATA, pDATA, nSIZE * sizeof(FLOAT));
	pDATA += nSIZE * sizeof(FLOAT);

	nSIZE = *((int *) pDATA);
	pDATA += sizeof(int);

	memcpy( pUNIT->m_pREGION, pDATA, nSIZE * sizeof(BYTE));
	pDATA += nSIZE * sizeof(BYTE);

	nSIZE = *((int *) pDATA);
	pDATA += sizeof(int);

	memcpy( pUNIT->m_pSHADOW, pDATA, nSIZE * sizeof(WORD));
	pDATA += nSIZE * sizeof(WORD);

	nSIZE = *((int *) pDATA);
	pDATA += sizeof(int);

	memcpy( pUNIT->m_pDETAIL, pDATA, nSIZE * sizeof(BYTE));
	pDATA += nSIZE * sizeof(BYTE);

	nSIZE = *((int *) pDATA);
	pDATA += sizeof(int);

	for( int i=0; i<nSIZE; i++)
	{
		LPMAPOBJ pOBJ = new MAPOBJ();
		DWORD dwInstID;
		DWORD dwOBJID;

		int nCICount = 0;
		int nATTR = 0;

		dwInstID = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		dwOBJID = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		pOBJ->m_vSCALE = *((LPD3DXVECTOR3) pDATA);
		pDATA += sizeof(D3DXVECTOR3);

		pOBJ->m_vPOS = *((LPD3DXVECTOR3) pDATA);
		pDATA += sizeof(D3DXVECTOR3);

		pOBJ->m_vROT = *((LPD3DXVECTOR3) pDATA);
		pDATA += sizeof(D3DXVECTOR3);

		pOBJ->m_dwOBJFuncID = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		pOBJ->m_dwACTFuncID = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		pOBJ->m_dwANIFuncID = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		pOBJ->m_dwCurACT = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		pOBJ->m_dwCurANI = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		nCICount = *((int *) pDATA);
		pDATA += sizeof(int);

		for( int j=0; j<nCICount; j++)
		{
			LPCLKINST pCI = new CLKINST();
			DWORD dwID;

			dwID = *((LPDWORD) pDATA);
			pDATA += sizeof(DWORD);

			pCI->m_dwCurCL = *((LPDWORD) pDATA);
			pDATA += sizeof(DWORD);

			pCI->m_dwCurMESH = *((LPDWORD) pDATA);
			pDATA += sizeof(DWORD);

			pOBJ->m_mapCLK.insert( MAPCLKINST::value_type( dwID, pCI));
		}

		nATTR = *((int *) pDATA);
		pDATA += sizeof(int);

		for(auto j=0; j<nATTR; j++)
		{
			LPATTRIBUTE pATTR = new ATTRIBUTE();
			DWORD dwATTR;

			dwATTR = *((LPDWORD) pDATA);
			pDATA += sizeof(DWORD);

			pATTR->m_bValueType = *((LPBYTE) pDATA);
			pDATA += sizeof(BYTE);

			pATTR->m_nSize = *((int *) pDATA);
			pDATA += sizeof(int);

			pATTR->m_pValue = new BYTE[pATTR->m_nSize];
			memcpy( pATTR->m_pValue, pDATA, pATTR->m_nSize * sizeof(BYTE));
			pDATA += pATTR->m_nSize * sizeof(BYTE);

			pOBJ->m_mapATTR.insert( MAPATTRIBUTE::value_type( dwATTR, pATTR));
		}

		if(m_pRES)
			pOBJ->m_pOBJ = m_pRES->GetOBJ(dwOBJID);
		pUNIT->m_mapOBJ.insert( MAPMAPOBJ::value_type( dwInstID, pOBJ));
	}

	nSIZE = *((int *) pDATA);
	pDATA += sizeof(int);

	for(auto i=0; i<nSIZE; i++)
	{
		LPMAPSFX pSFX = new MAPSFX();
		DWORD dwInstID;
		DWORD dwID;

		dwInstID = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		dwID = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		pSFX->m_vPOS = *((LPD3DXVECTOR3) pDATA);
		pDATA += sizeof(D3DXVECTOR3);

		pSFX->m_vROT = *((LPD3DXVECTOR3) pDATA);
		pDATA += sizeof(D3DXVECTOR3);

		pSFX->m_bBias = *((LPBYTE) pDATA);
		pDATA += sizeof(BYTE);

		MAPRES::iterator finder = m_pRES->m_mapSFX.find(dwID);
		if( finder != m_pRES->m_mapSFX.end() )
			pSFX->m_pSFX = (LPSFX) (*finder).second;

		pUNIT->m_mapSFX.insert( MAPMAPSFX::value_type( dwInstID, pSFX));
	}

	nSIZE = *((int *) pDATA);
	pDATA += sizeof(int);

	for(auto i=0; i<nSIZE; i++)
	{
		LPMAPSND pSND = new MAPSND();
		DWORD dwInstID;

		dwInstID = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		pSND->m_dwMediaID = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		pSND->m_vPOS = *((LPD3DXVECTOR3) pDATA);
		pDATA += sizeof(D3DXVECTOR3);

		pUNIT->m_mapSND.insert( MAPMAPSND::value_type( dwInstID, pSND));
	}

	DWORD dwCount = *((LPDWORD) pDATA);
	pDATA += sizeof(DWORD);

	if( dwCount > 0 )
	{
		D3DXIMAGE_INFO vTINFO;

		D3DXGetImageInfoFromFileInMemory(
			pDATA,
			dwCount,
			&vTINFO);

		CTachyonRes::m_pDEVICE->m_pDevice->CreateOffscreenPlainSurface(
			vTINFO.Width,
			vTINFO.Height,
			D3DFMT_R5G6B5,
			D3DPOOL_SCRATCH,
			&pUNIT->m_pGEOTEX,
			NULL);

		D3DXLoadSurfaceFromFileInMemory(
			pUNIT->m_pGEOTEX,
			NULL,
			NULL,
			pDATA,
			dwCount,
			NULL,
			D3DX_FILTER_NONE,
			NULL,
			NULL);

		pDATA += dwCount * sizeof(BYTE);
	}

	dwCount = *((LPDWORD) pDATA);
	pDATA += sizeof(DWORD);

	if( dwCount > 0 )
	{
		D3DXIMAGE_INFO vTINFO;

		D3DXGetImageInfoFromFileInMemory(
			pDATA,
			dwCount,
			&vTINFO);

		CTachyonRes::m_pDEVICE->m_pDevice->CreateOffscreenPlainSurface(
			vTINFO.Width,
			vTINFO.Height,
			D3DFMT_R5G6B5,
			D3DPOOL_SCRATCH,
			&pUNIT->m_pTILETEX,
			NULL);

		D3DXLoadSurfaceFromFileInMemory(
			pUNIT->m_pTILETEX,
			NULL,
			NULL,
			pDATA,
			dwCount,
			NULL,
			D3DX_FILTER_NONE,
			NULL,
			NULL);

		pDATA += dwCount * sizeof(BYTE);
	}

	nSIZE = *((int *) pDATA);
	pDATA += sizeof(int);

	for(auto i=0; i<nSIZE; i++)
	{
		LPTSURFACE pTIMG = NULL;
		D3DXIMAGE_INFO vTINFO;

		dwCount = *((LPDWORD) pDATA);
		pDATA += sizeof(DWORD);

		D3DXGetImageInfoFromFileInMemory(
			pDATA,
			dwCount,
			&vTINFO);

		CTachyonRes::m_pDEVICE->m_pDevice->CreateOffscreenPlainSurface(
			vTINFO.Width,
			vTINFO.Height,
			D3DFMT_A8,
			D3DPOOL_SCRATCH,
			&pTIMG,
			NULL);

		D3DXLoadSurfaceFromFileInMemory(
			pTIMG,
			NULL,
			NULL,
			pDATA,
			dwCount,
			NULL,
			D3DX_FILTER_NONE,
			NULL,
			NULL);

		pUNIT->m_vSHADOWTEX.push_back(pTIMG);
		pDATA += dwCount * sizeof(BYTE);
	}

	// DETAIL INDEX.
	pUNIT->m_vDETAIL.clear();
	nSIZE = *((int *) pDATA);
	pDATA += sizeof(int);

	int size = nSIZE / sizeof(WORD);
	for( int i=0; i<size; ++i )
	{
		WORD wDETAIL = 0;
		memcpy( &wDETAIL, pDATA, sizeof(WORD));
		pDATA += sizeof(WORD);

		pUNIT->m_vDETAIL.push_back( wDETAIL );
	}
	// DETAIL INDEX.

	delete[] pBUF;
}

void CTachyonHUGEMAP::ReleaseUNIT( CTachyonEXTMAP *pUNIT)
{
	MAPMAPOBJ::iterator itOBJ;
	MAPMAPSFX::iterator itSFX;
	MAPMAPSND::iterator itSND;

	for( itOBJ = pUNIT->m_mapOBJ.begin(); itOBJ != pUNIT->m_mapOBJ.end(); itOBJ++)
		if((*itOBJ).second)
			delete (*itOBJ).second;
	pUNIT->m_mapOBJ.clear();

	for( itSFX = pUNIT->m_mapSFX.begin(); itSFX != pUNIT->m_mapSFX.end(); itSFX++)
		if((*itSFX).second)
			delete (*itSFX).second;
	pUNIT->m_mapSFX.clear();

	for( itSND = pUNIT->m_mapSND.begin(); itSND != pUNIT->m_mapSND.end(); itSND++)
		if((*itSND).second)
			delete (*itSND).second;
	pUNIT->m_mapSND.clear();

	while(!pUNIT->m_vSHADOWTEX.empty())
	{
		pUNIT->m_vSHADOWTEX.back()->Release();
		pUNIT->m_vSHADOWTEX.pop_back();
	}

	if(pUNIT->m_pTILETEX)
	{
		pUNIT->m_pTILETEX->Release();
		pUNIT->m_pTILETEX = NULL;
	}

	if(pUNIT->m_pGEOTEX)
	{
		pUNIT->m_pGEOTEX->Release();
		pUNIT->m_pGEOTEX = NULL;
	}
}
